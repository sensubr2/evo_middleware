/*
	plcompo_button.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PLBUTTON_DEFAULT_PADDING 2
#define PLBUTTON_DEFAULT_BORDER 2
#define PLBUTTON_DEFAULT_MAX_DISPALY_LENGTH	1024

/*#define PLBUTTON_DEBUG*/

#ifdef PLBUTTON_DEBUG
#define PLBUTTON_DP SLIM_DP
#else
#define PLBUTTON_DP(arg) ((void)0)
#endif


#define PLBUTTON_FLAG_NONE		0x0000
#define PLBUTTON_FLAG_PUSHED	0x0001

struct TPLButtonContext_ {
	TString fText;
	slim_int fCharset;
	TAWSFont fFont;
	slim_int fFlag;
	slim_int fTextHeight;
	slim_int fTextWidth;
	slim_int fInputType;
	slim_int fTextAlign;
	slim_char *fMaxText;
};
typedef struct TPLButtonContext_ TPLButtonContext;


static void TPLClassButton_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassButton_SetDefaultStyle(TPLGlobal *self);
static void TPLButton_CalcCharsWidth(TPLPlate self);


slim_bool
TPLGlobal_ClassButton_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLButtonContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}

	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_BUTTON);

	TPLGlobal_Class_Register(self, cls);
	TPLClassButton_SetInterface(cls);
	/* style */
	TPLGlobal_ClassButton_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassButton_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassButton_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLButtonStyle *button_style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_BUTTON);
	style = cls->fDefaultStyle;
	button_style = &style->u.fButton;
	/* fgclor/bgcolor */
	style->fForegroundColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT;
	style->fBackgroundColor = PLATE_COMPO_COLOR_DEFAULT_BASE;
	/* margin */
	style->fPadding[SLIM_STYLE_LEFT] = PLBUTTON_DEFAULT_PADDING;
	style->fPadding[SLIM_STYLE_RIGHT] = PLBUTTON_DEFAULT_PADDING;
	style->fPadding[SLIM_STYLE_TOP] = PLBUTTON_DEFAULT_PADDING;
	style->fPadding[SLIM_STYLE_BOTTOM] = PLBUTTON_DEFAULT_PADDING;
	style->fBorder[SLIM_STYLE_LEFT] = PLBUTTON_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_RIGHT] = PLBUTTON_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_TOP] = PLBUTTON_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_BOTTOM] = PLBUTTON_DEFAULT_BORDER;
	/* border style */
	/* Ugh!: currently this border style is not applied, bacause TPLButton_DrawBuiltin() don't use this value */
	style->fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_OUTSET;
	style->fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_OUTSET;
	style->fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_OUTSET;
	style->fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_OUTSET;
	/* border color */
	style->fBorderColor[SLIM_STYLE_LEFT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_RIGHT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_TOP] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_BOTTOM] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	/* text color */
	button_style->fTextShadowColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT_SHADOW;
	button_style->fDisabledTextColor = PLATE_COMPO_COLOR_DEFAULT_DISABLED_TEXT;
	button_style->fDisabledTextShadowColor = PLATE_COMPO_COLOR_DEFAULT_DISABLED_TEXT_SHADOW;
	button_style->fFocusedTextColor = PLATE_COMPO_COLOR_DEFAULT_FOCUSED_TEXT;
	button_style->fSelectedTextColor = PLATE_COMPO_COLOR_DEFAULT_SELECTED_TEXT;
}

static slim_bool
TPLButton_Initialize(TPLPlate self)
{
	TPLStyle *style;
	TPLButtonContext *ctx;
	iTPLPlate *iplate;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));
	style = TPLPlate_GetClassStyle(self);

	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	ctx->fText = slim_nil;
	ctx->fCharset = SLIM_CHARSET_UNKNOWN;
	ctx->fFont = slim_nil;
	ctx->fFlag = PLBUTTON_FLAG_NONE;
	ctx->fTextHeight = 0;
	ctx->fTextWidth = 0;
	ctx->fInputType = -1;
	ctx->fTextAlign = SLIM_STYLE_ENUM_CENTER;
	ctx->fMaxText = slim_nil;
	TPLPlate_UnlocateContext(self);

	iplate = TPLPlate_Locate(self);
	slim_memcpy(iplate->fInternalMargin, style->fInternalMargin, sizeof(iplate->fInternalMargin));
	slim_memcpy(iplate->fBorder, style->fBorder, sizeof(iplate->fBorder));
	slim_memcpy(iplate->fPadding, style->fPadding, sizeof(iplate->fPadding));
	slim_memcpy(iplate->fBorderStyle, style->fBorderStyle, sizeof(iplate->fBorderStyle));
	TPLPlate_Unlocate(self);
	return slim_true;
}

static void
TPLButton_Finalize(TPLPlate self)
{
	TPLButtonContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	if (ctx->fText){
		TString_Delete(ctx->fText);
		ctx->fText = slim_nil;
	}
	if (ctx->fMaxText != slim_nil) {
		slim_memory_free(ctx->fMaxText);
		ctx->fMaxText = slim_nil;
	}
	TPLPlate_UnlockContext(self);
}

void
TPLButton_CalcControlSize(TPLPlate self, slim_int *out_width, slim_int *out_height)
{
	TPLButtonContext *ctx;
	iTPLPlate *iplate;
	slim_int w, h;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	iplate = TPLPlate_Locate(self);
	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	w = ctx->fTextWidth;
	h = ctx->fTextHeight;
	TPLPlate_UnlocateContext(self);
	*out_width = w + iplate->fInternalMargin[SLIM_STYLE_LEFT] + iplate->fInternalMargin[SLIM_STYLE_RIGHT]
		+ iplate->fBorder[SLIM_STYLE_LEFT] + iplate->fBorder[SLIM_STYLE_RIGHT]
		+ iplate->fPadding[SLIM_STYLE_LEFT] + iplate->fPadding[SLIM_STYLE_RIGHT];
	*out_height = h + iplate->fInternalMargin[SLIM_STYLE_TOP] + iplate->fInternalMargin[SLIM_STYLE_BOTTOM]
		+ iplate->fBorder[SLIM_STYLE_TOP] + iplate->fBorder[SLIM_STYLE_BOTTOM]
		+ iplate->fPadding[SLIM_STYLE_TOP] + iplate->fPadding[SLIM_STYLE_BOTTOM];
	TPLPlate_Unlocate(self);
}

static void
TPLButton_CalcFontSize(TPLPlate self)
{
	TPLButtonContext *ctx;
	TFontMetricsInfo met;

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	TPLPlate_GetFontMetricsInfo(TPL_GetRootPane(TPLPlate_GetPL(self)), ctx->fFont, &met);
	ctx->fTextHeight = (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
	TPLPlate_UnlockContext(self);
	TPLButton_CalcCharsWidth(self);
}

void
TPLButton_SetFont(TPLPlate self, TAWSFont in_font)
{
	TPLButtonContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	ctx->fFont = in_font;
	TPLPlate_UnlocateContext(self);
	TPLButton_CalcFontSize(self);
}

static slim_bool
TPLButton_SetTextX(TPLPlate self, TString in_text)
{
	TPLButtonContext *ctx;
	TString str;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	ret = slim_false;
	if (in_text){
		str = String_NewTS(in_text);
	} else {
		str = String_NewSS(SLIM_T(""), 0);
	}
	if (str) {
		if (ctx->fText) {
			TString_Delete(ctx->fText);
		}
		ctx->fText = str;
		ret = slim_true;
	}
	TPLPlate_UnlockContext(self);

	return ret;
}

slim_bool
TPLButton_SetText(TPLPlate self, TString in_text)
{
	slim_bool ret;

	ret = TPLButton_SetTextX(self, in_text);
	/* TODO: update bound rect */
	TPLButton_CalcCharsWidth(self);
	TPLPlate_Inval(self);
	return ret;
}

TString
TPLButton_GetText(TPLPlate self)
{
	TPLButtonContext *ctx;
	TString str;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	str = ctx->fText;
	TPLPlate_UnlockContext(self);
	return str;
}

static void
TPLButton_SetPushed(TPLPlate self, slim_bool in_pushed)
{
	TPLButtonContext *ctx;

	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLBUTTON_FLAG_PUSHED, in_pushed);
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLButton_IsPushed(TPLPlate self)
{
	TPLButtonContext *ctx;
	slim_bool ret;

	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLBUTTON_FLAG_PUSHED) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);
	return ret;	
}

static void
TPLButton_SetTextAlign(TPLPlate self, slim_int in_textalign)
{
	TPLButtonContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	ctx->fTextAlign = in_textalign;
	TPLPlate_UnlocateContext(self);
}

static void
TPLButton_CalcCharsWidth(TPLPlate self)
{
	TPLButtonContext *ctx;
	slim_char *text;

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	if (ctx->fText){
		text = TString_Lock(ctx->fText);
		ctx->fTextWidth = TPLPlate_GetCharsWidth(TPL_GetRootPane(TPLPlate_GetPL(self)), ctx->fFont, text, slim_strlen(text), ctx->fCharset);
		TString_Unlock(ctx->fText);
	}
	TPLPlate_UnlockContext(self);
}

void
TPLButton_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TFontMetricsInfo met;
	slim_int w, h;
	slim_int margin_all[SLIM_STYLE_EDGES];
	slim_char *text;


	TPLPlate_GetFontMetricsInfo(TPL_GetRootPane(TPLPlate_GetPL(self)), in_info->fAWSFont, &met);
	h = (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
	if (in_info->fText != slim_nil) {
		text = TString_Lock(in_info->fText);
		w = TPLPlate_GetCharsWidth(TPL_GetRootPane(TPLPlate_GetPL(self)), in_info->fAWSFont, text, slim_strlen(text), in_info->fCharset);
		TString_Unlock(in_info->fText);
	} else {
		w = 0;
	}

	TPLPlate_CalcMarginSum(self, margin_all);

	*out_width = w + margin_all[SLIM_STYLE_LEFT] + margin_all[SLIM_STYLE_RIGHT];
	*out_height = h + margin_all[SLIM_STYLE_TOP] + margin_all[SLIM_STYLE_BOTTOM];
}

static void
TPLButton_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLButtonContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LocateContext(self);
	out_info->fAWSFont = ctx->fFont;
	out_info->fCharset = ctx->fCharset;
	out_info->fInputType = ctx->fInputType;
	out_info->fText = ctx->fText;
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLButton_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TPLButtonContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	ctx->fInputType = in_info->fInputType;
	ctx->fCharset = in_info->fCharset;
	if (in_info->fText){
		if (!TPLButton_SetTextX(self, in_info->fText)){
			TPLPlate_UnlockContext(self);
			return slim_false;
		}
	}else{
		ctx->fTextWidth = 0;
	}
	TPLPlate_UnlockContext(self);
	TPLButton_SetFont(self, in_info->fAWSFont);

	/* color */
	TPLPlate_SetContentBackgroundColor(self, in_info->fBackgroundColor);
	TPLPlate_SetContentForegroundColor(self, in_info->fColor);

	return slim_true;
}

static slim_bool
TPLButton_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	slim_bool done, needdraw;
	TPLButtonContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	done = slim_false;
	needdraw = slim_false;

	ctx = (TPLButtonContext *)TPLPlate_LockContext(self);
	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_TEXT:
		if (TPLButton_SetText(self, in_value->u.fText.fText)){
			done = slim_true;
		}
		break;
	case SLIM_PAGEINPUT_VALUE_CHECKED:
		TPLPlate_Focus(self);
		needdraw = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
		done = slim_true;
		needdraw = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		/* doing special for button compo in this case is nothing. This case is processed at TPLPlate_SetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		TPLButton_SetFont(self, in_value->u.fAWSFont);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTALIGN:
		if (ctx->fTextAlign != in_value->u.fTextAlign){
			TPLButton_SetTextAlign(self, in_value->u.fTextAlign);
			needdraw = slim_true;
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTDECORATION:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		TPLPlate_SetContentBackgroundColor(self, in_value->u.fColor.fBackgroundColor);
		TPLPlate_SetContentForegroundColor(self, in_value->u.fColor.fColor);
		needdraw = slim_true;
		done = slim_true;
		break;
	}
	TPLPlate_UnlockContext(self);

	if (needdraw){
		TPLPlate_Inval(self);
	}
	return done;
}

static slim_bool
TPLButton_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	done = slim_false;
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_STYLE_SIZE:
		/* doing special for button compo in this case is nothing. This case is processed at TPLPlate_GetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		TPLButton_CalcNaturalSize(self, out_value->u.fNaturalSize.fAWSControlInfo, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		done = slim_true;
		break;
	}
	return done;
}

static slim_int
TPLButton_GetState(TPLPlate self)
{
	slim_int state;
	
	if (TPLPlate_GetDisabled(self)) {
		state = PWS_STATEFLAG_DISABLED;
	} else if (TPLButton_IsPushed(self)) {
		state = PWS_STATEFLAG_HIT;
	}else if (TPLPlate_IsFocused(self)) {
		state = PWS_STATEFLAG_FOCUSED;
	} else {
		state = PWS_STATEFLAG_NORMAL;
	}
	return state;
}


static void
TPLButton_DrawText(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLButtonContext *ctx;
	TRect content, clip, intersect;
	slim_char *text, *tmp_text;
	slim_int text_width, text_height;
	slim_int x, y, len;
	TPWSDrawColors *draw_colors;
	TDrawTextInfo info;

	ctx = TPLPlate_LockContext(self);

	draw_colors = TPLPlate_GetDrawColors(self);

	if (!ctx->fText){
		TPLPlate_UnlockContext(self);
		return;
	}
	
	/* geometry */
	TPLPlate_GetContentRect(self, &content);
	x = content.fX;
	y = content.fY;
	text_width = ctx->fTextWidth;
	text_height = ctx->fTextHeight;
	if (TPLButton_IsPushed(self)) {
		x += 1;
		y += 1;
	}
	if (text_height < content.fHeight) {
		y += (content.fHeight - text_height) / 2;
	}
	
	PWSGetClipRect(in_pane, in_dc, &clip);
	TRect_IntersectRect(&clip, &content, &intersect);
	PWSSetClipRect(in_pane, in_dc, &intersect);
	/* draw text */
	text = TString_Lock(ctx->fText);
	len = slim_strlen(text);
	
	if (len > PLBUTTON_DEFAULT_MAX_DISPALY_LENGTH) {
		if (ctx->fMaxText == slim_nil) {
			ctx->fMaxText = (slim_char*)slim_memory_zeroalloc(PLBUTTON_DEFAULT_MAX_DISPALY_LENGTH + 1);
			if (ctx->fMaxText == slim_nil) {
				PLBUTTON_DP(("TPLButton_DrawText:Failed to allocate memory"));
				TString_Unlock(ctx->fText);
				TPLPlate_UnlockContext(self);
				return;
			}
		}
		
		slim_memcpy(ctx->fMaxText, text, PLBUTTON_DEFAULT_MAX_DISPALY_LENGTH - 3);
		slim_memcpy(ctx->fMaxText + PLBUTTON_DEFAULT_MAX_DISPALY_LENGTH - 3, SLIM_T("..."), 3);
		tmp_text = ctx->fMaxText;
		len = PLBUTTON_DEFAULT_MAX_DISPALY_LENGTH;
	} else {
		tmp_text = text;
	}

	if (TPLPlate_GetDisabled(self)){ /* text shadow */
		TDrawTextInfo_Initialize(&info, ctx->fCharset, x + 1, y + 1, text_width, text_height, 0, 0, 0, ctx->fFont, draw_colors->u.Button.fTextShadow);
		TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, tmp_text, len, &info);
	}
	TDrawTextInfo_Initialize(&info, ctx->fCharset, x, y, text_width, text_height, 0, 0, 0, ctx->fFont, TPLPlate_GetDrawColorForeground(self));
	TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, tmp_text, len, &info);

	PWSSetClipRect(in_pane, in_dc, &clip);

	TString_Unlock(ctx->fText);
	TPLPlate_UnlockContext(self);
}

static void
TPLButton_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TColor base_color;
	TRect rect, surface;
	iTPLPlate *iplate;
	TColor border_colors[SLIM_STYLE_EDGES];
	slim_int border_style[SLIM_STYLE_EDGES];

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	iplate = TPLPlate_Lock(self);

	base_color = TPLPlate_GetDrawColorBackground(self);
	TPLPlate_GetDrawBorderColors(self, border_colors);

	/* draw */
	TPLPlate_GetSurfaceRect(self, &surface);
	if (surface.fWidth > 4 && surface.fHeight > 4){
		TPLPlate_FillRect(in_pane, in_dc, &surface, base_color);
		TRect_SetRect(&rect, &surface);
		PLPlate_InsetStyleEdges(&rect, iplate->fBorder);
		/* Ugh!: fix this using way same like TPLPlate_SetInitialColor() */
		if (TPLButton_IsPushed(self)){
			border_style[SLIM_STYLE_TOP] = border_style[SLIM_STYLE_BOTTOM] 
				= border_style[SLIM_STYLE_LEFT] = border_style[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_INSET;
		}else{
			border_style[SLIM_STYLE_TOP] = border_style[SLIM_STYLE_BOTTOM] 
				= border_style[SLIM_STYLE_LEFT] = border_style[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_OUTSET;
		}
		PWSDrawBorder((TAWSPane)in_pane, in_dc, &surface, &rect, border_colors, border_style);
	}else{
		TPLPlate_FillRect(in_pane, in_dc, &surface, base_color);
	}

	TPLButton_DrawText(self, in_dc, in_pane);
	TPLPlate_Unlock(self);
}

static TPLSkin
TPLButton_GetSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	slim_int state;
	TRect surface;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TPLPlate_GetSurfaceRect(self, &surface);

	state = TPLButton_GetState(self);
	return TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_BUTTON_ID_NORMAL, surface.fHeight);
}

static void
TPLButton_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLSkin skin;
	TRect surface;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	/* draw face */
	TPLPlate_GetSurfaceRect(self, &surface);
	skin = TPLButton_GetSkin(self);
	if (skin){
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &surface);
	}
	/* draw text */
	TPLButton_DrawText(self, in_dc, in_pane);
}

void
TPLButton_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	TPLButtonStyle *button_style;
	TPLStyle *style;
	TColor active_fg_color;
	TPWSContentColors *content_colors;

	style = TPLPlate_GetClassStyle(self);
	button_style = &style->u.fButton;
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
			out_colors->fForeground = PLPlate_CalcDisabledTextColorByBackgroundColor(content_colors->fBackground);
			break;
		case PWS_STATEFLAG_HIT:
			out_colors->fForeground = PLPlate_CalcSelectedTextColorByBackgroundColor(content_colors->fBackground);
			break;
		case PWS_STATEFLAG_FOCUSED:
			out_colors->fForeground = PLPlate_CalcFocusedTextColorByBackgroundColor(content_colors->fBackground);
			break;
		case PWS_STATEFLAG_NORMAL:
			out_colors->fForeground = active_fg_color;
			break;
		default:
			SLIM_ASSERT(slim_false);
			out_colors->fForeground = active_fg_color;
		}
	}else{
		out_colors->fBackground = style->fBackgroundColor;
		switch(in_status->fState){
		case PWS_STATEFLAG_DISABLED:
			out_colors->fForeground = button_style->fDisabledTextColor;
			break;
		case PWS_STATEFLAG_HIT:
			out_colors->fForeground = button_style->fSelectedTextColor;
			break;
		case PWS_STATEFLAG_FOCUSED:
			out_colors->fForeground = button_style->fFocusedTextColor;
			break;
		case PWS_STATEFLAG_NORMAL:
			out_colors->fForeground = active_fg_color;
			break;
		default:
			SLIM_ASSERT(slim_false);
			out_colors->fForeground = active_fg_color;
		}
	}

	/* shadow text color */
	if (in_status->fState == PWS_STATEFLAG_DISABLED){
		out_colors->u.Button.fTextShadow = button_style->fDisabledTextShadowColor;
	}else{
		out_colors->u.Button.fTextShadow = button_style->fTextShadowColor;
	}

	/* border color */
	slim_memcpy(out_colors->fBorder, style->fBorderColor, sizeof(TColor) * SLIM_STYLE_EDGES);
}

static void
TPLButton_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	slim_int drawtype;
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BUTTON));

	drawtype = TPLPlate_CalcDrawType(self);
	TPLPlate_CalcDrawColors(self, drawtype, TPLButton_GetState(self), TPLButton_GetSkin(self), TPLButton_CalcDrawColorsDefaultProc);

	switch (drawtype){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLButton_DrawBuiltin(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLButton_DrawSkin(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

static slim_bool
TPLButton_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate_DefaultControl_OnMouseDown(self, in_event);
	TPLButton_SetPushed(self, slim_true);
	TPLPlate_Inval(self);

	return slim_true;
}

static slim_bool
TPLButton_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate_DefaultControl_OnMouseUp(self, in_event);
	if (TPLButton_IsPushed(self)){
		TPLButton_SetPushed(self, slim_false);
		TPLPlate_Inval(self);
	}

	return slim_true;
}

static slim_bool
TPLButton_OnMouseOut(TPLPlate self, TPLEvent *in_event)
{
	if (TPLButton_IsPushed(self)){
		TPLButton_SetPushed(self, slim_false);
		TPLPlate_Inval(self);
	}

	return slim_true;
}

static void
TPLClassButton_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLButton_Initialize;
	interface.fFinalizeProc = TPLButton_Finalize;
	interface.fDrawProc = TPLButton_Draw;
	interface.fQueryUIGuidanceProc = TPLPlate_DefaultControl_QueryUIGuidance;
	interface.fSetControlInfoProc = TPLButton_SetControlInfo;
	interface.fGetControlInfoProc = TPLButton_GetControlInfo;
	interface.fSetControlValueProc = TPLButton_SetControlValue;
	interface.fGetControlValueProc = TPLButton_GetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLButton_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLButton_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseOut] = TPLButton_OnMouseOut;
	
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
