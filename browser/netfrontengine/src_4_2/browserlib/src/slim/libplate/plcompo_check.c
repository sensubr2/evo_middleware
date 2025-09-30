/*
	plcompo_check.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PLCHECK_DEFAULT_INTERNALMARGIN_H		0
#define PLCHECK_DEFAULT_INTERNALMARGIN_V		0

#define PLCHECK_COLOR_VISUAL_OUTER_BORDER SLIM_COLOR_RGB(0x00, 0x00, 0x00)
#define PLCHECK_COLOR_VISUAL_INNER_BORDER SLIM_COLOR_RGB(0xAA, 0xAA, 0xAA)

#define PLCHECK_BASECOLOR_ADJUST -0x40
#define PLCHECK_CHECKCOLOR_ADJUST -0x40

/*#define PLCHECK_DEBUG*/

#ifdef PLCHECK_DEBUG
#define PLCHECK_DP SLIM_DP
#else
#define PLCHECK_DP(arg) ((void)0)
#endif


enum {
	PLATE_COMPO_CHECKTYPE_CHECK = 0,
	PLATE_COMPO_CHECKTYPE_RADIO,
	PLATE_COMPO_CHECKTYPES
};

#define PLCHECK_FLAG_NONE		0x0000
#define PLCHECK_FLAG_CHECKED	0x0001
#define PLCHECK_FLAG_PUSHED		0x0002

struct TPLCheckContext_ {
	slim_int fCheckType;
	slim_int fFlag;
	TAWSFont fFont;
	slim_int fInputType;
};
typedef struct TPLCheckContext_ TPLCheckContext;

static void TPLClassCheck_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassCheck_SetDefaultStyle(TPLGlobal *self);

slim_bool
TPLGlobal_ClassCheck_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLCheckContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_CHECK);

	TPLGlobal_Class_Register(self, cls);
	TPLClassCheck_SetInterface(cls);
	/* style */
	TPLGlobal_ClassCheck_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassCheck_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassCheck_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLCheckRadioStyles *checkradio;
	TPLCheckRadioStyle *check, *radio;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_CHECK);
	style = cls->fDefaultStyle;
	checkradio = &style->u.fCheckRadio;
	check = &checkradio->fCheck.fStyle;
	radio = &checkradio->fRadio.fStyle;

	/* fgclor/bgcolor */
	style->fForegroundColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT;
	style->fBackgroundColor = PLATE_COMPO_COLOR_DEFAULT_BASE;
	/* margin */
	checkradio->fCheck.fInternalMargin[SLIM_STYLE_LEFT] = PLCHECK_DEFAULT_INTERNALMARGIN_H;
	checkradio->fCheck.fInternalMargin[SLIM_STYLE_RIGHT] = PLCHECK_DEFAULT_INTERNALMARGIN_H;
	checkradio->fCheck.fInternalMargin[SLIM_STYLE_TOP] = PLCHECK_DEFAULT_INTERNALMARGIN_V;
	checkradio->fCheck.fInternalMargin[SLIM_STYLE_BOTTOM] = PLCHECK_DEFAULT_INTERNALMARGIN_V;
	checkradio->fRadio.fInternalMargin[SLIM_STYLE_LEFT] = PLCHECK_DEFAULT_INTERNALMARGIN_H;
	checkradio->fRadio.fInternalMargin[SLIM_STYLE_RIGHT] = PLCHECK_DEFAULT_INTERNALMARGIN_H;
	checkradio->fRadio.fInternalMargin[SLIM_STYLE_TOP] = PLCHECK_DEFAULT_INTERNALMARGIN_V;
	checkradio->fRadio.fInternalMargin[SLIM_STYLE_BOTTOM] = PLCHECK_DEFAULT_INTERNALMARGIN_V;
	/* etc */
	check->fPadding = 5;		/* not support */
	check->fSizeMax = 20;		/* not support */
	/* text color: check/radio is not use text color */
	slim_memcpy(radio, check, sizeof(*radio));
}

static slim_bool
TPLCheck_Initialize(TPLPlate self)
{
	TPLCheckContext *ctx;
	TPLStyle *style;
	iTPLPlate *iplate;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));
	style = TPLPlate_GetClassStyle(self);

	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	ctx->fCheckType = PLATE_COMPO_CHECKTYPE_CHECK;
	ctx->fFlag = PLCHECK_FLAG_NONE;
	ctx->fFont = slim_nil;
	ctx->fInputType = -1;
	TPLPlate_UnlocateContext(self);

	iplate = TPLPlate_Locate(self);
	slim_memcpy(iplate->fInternalMargin, style->fInternalMargin, sizeof(iplate->fInternalMargin));
	slim_memcpy(iplate->fBorder, style->fBorder, sizeof(iplate->fBorder));
	slim_memcpy(iplate->fPadding, style->fPadding, sizeof(iplate->fPadding));
	TPLPlate_Unlocate(self);
	return slim_true;
}

static void
TPLCheck_Finalize(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));
}

static void
TPLCheck_SetPushed(TPLPlate self, slim_bool in_pushed)
{
	TPLCheckContext *ctx;

	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLCHECK_FLAG_PUSHED, in_pushed);
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLCheck_IsPushed(TPLPlate self)
{
	TPLCheckContext *ctx;
	slim_bool ret;

	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLCHECK_FLAG_PUSHED) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);
	return ret;
}

static slim_bool
TPLCheck_IsChecked(TPLPlate self)
{
	TPLCheckContext *ctx;
	slim_bool checked;

	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	checked = SLIM_FLAG_CK(ctx, PLCHECK_FLAG_CHECKED) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);
	return checked;
}


static slim_int
TPLCheck_GetState(TPLPlate self)
{
	slim_int state;
	TPLCheckContext *ctx;
	
	state = PWS_STATEFLAG_NORMAL;
	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	if (SLIM_FLAG_CK(ctx, PLCHECK_FLAG_PUSHED)) {
		state |= PWS_STATEFLAG_HIT;
	} else if (TPLPlate_GetDisabled(self)) {
		state |= PWS_STATEFLAG_DISABLED;
	}else if (TPLPlate_IsFocused(self)) {
		state |= PWS_STATEFLAG_FOCUSED;
	} else {
		state |= PWS_STATEFLAG_NORMAL;
	}
	if (SLIM_FLAG_CK(ctx, PLCHECK_FLAG_CHECKED)) {
		state |= PWS_STATEFLAG_CHECKED;
	}
	TPLPlate_UnlocateContext(self);
	return state;
}

static slim_int
TPLCheck_GetSkinID(TPLPlate self)
{
	slim_int check_type;
	TPLCheckContext *ctx;
	
	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	check_type = ctx->fCheckType;
	TPLPlate_UnlocateContext(self);

	if (check_type == PLATE_COMPO_CHECKTYPE_RADIO){
		return PWS_SKIN_RADIO_ID_NORMAL;
	}else{
		return PWS_SKIN_CHECK_ID_NORMAL;
	}
}

static slim_int
TPLCheck_GetBackgroundSkinID(TPLPlate self)
{
	slim_int check_type;
	TPLCheckContext *ctx;
	
	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	check_type = ctx->fCheckType;
	TPLPlate_UnlocateContext(self);

	if (check_type == PLATE_COMPO_CHECKTYPE_RADIO){
		return PWS_SKIN_RADIO_ID_BACKGROUND;
	}else{
		return PWS_SKIN_CHECK_ID_BACKGROUND;
	}
}

static slim_int
TPLCheck_GetFontSize(TPLPlate self, TAWSFont in_font)
{
	TFontMetricsInfo met;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	TPLPlate_GetFontMetricsInfo(TPL_GetRootPane(TPLPlate_GetPL(self)), in_font, &met);
	return 	(met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
}

static void
TPLCheck_CalcContentRectFromBoundRect(TPLPlate self)
{
	TRect bound_r, content_r;
	slim_int margin_all[SLIM_STYLE_EDGES];
	slim_int size;

	TPLPlate_GetBoundRect(self, &bound_r);
	TRect_SetRect(&content_r, &bound_r);
	TPLPlate_CalcMarginSum(self, margin_all);
	PLPlate_InsetStyleEdges(&content_r, margin_all);

	if (content_r.fWidth < 0) {
		content_r.fWidth = 0;
		content_r.fX = bound_r.fX;
	}
	if (content_r.fHeight < 0) {
		content_r.fHeight = 0;
		content_r.fY = bound_r.fY;
	}

	if (content_r.fWidth != content_r.fHeight){
		size = SLIM_MIN(content_r.fWidth, content_r.fHeight);
		content_r.fX += (content_r.fWidth - size) / 2;
		content_r.fY += (content_r.fHeight - size) / 2;
		content_r.fWidth = content_r.fHeight = size;
	}
	TPLPlate_SetContentRect(self, &content_r);
}

static void
TPLCheck_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fWidth = in_width;
	iplate->fBoundRect.fHeight = in_height;
	TPLPlate_Unlocate(self);

	TPLCheck_CalcContentRectFromBoundRect(self);
}


static void
TPLCheck_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	slim_int size;
	slim_int margin_all[SLIM_STYLE_EDGES];

	size = TPLCheck_GetFontSize(self, in_info->fAWSFont);
	TPLPlate_CalcMarginSum(self, margin_all);

	*out_width = size + margin_all[SLIM_STYLE_LEFT] + margin_all[SLIM_STYLE_RIGHT];
	*out_height = size + margin_all[SLIM_STYLE_TOP] + margin_all[SLIM_STYLE_BOTTOM];
}

static void
TPLCheck_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLCheckContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	out_info->fInputType = ctx->fInputType;
	out_info->fChecked = SLIM_FLAG_CK(ctx, PLCHECK_FLAG_CHECKED) ? slim_true : slim_false;
	out_info->fAWSFont = ctx->fFont;
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLCheck_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TPLCheckContext *ctx;
	TPLCheckRadioStyles *checkradio;
	TPLStyle *style;
	iTPLPlate *iplate;
	slim_int *border_ptr;
	slim_int *internal_margin_ptr;
	slim_int *padding_ptr;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	iplate = TPLPlate_Lock(self);
	ctx = (TPLCheckContext *)TPLPlate_LockContext(self);
	style = TPLPlate_GetClassStyle(self);
	checkradio = &style->u.fCheckRadio;
	if (in_info->fInputType == SLIM_PAGEINPUT_CHECKBOX){
		ctx->fCheckType = PLATE_COMPO_CHECKTYPE_CHECK;
		internal_margin_ptr = checkradio->fCheck.fInternalMargin;
		border_ptr = checkradio->fCheck.fBorder;
		padding_ptr = checkradio->fCheck.fPadding;
	}else{
		ctx->fCheckType = PLATE_COMPO_CHECKTYPE_RADIO;
		internal_margin_ptr = checkradio->fRadio.fInternalMargin;
		border_ptr = checkradio->fRadio.fBorder;
		padding_ptr = checkradio->fRadio.fPadding;
	}
	slim_memcpy(iplate->fInternalMargin, internal_margin_ptr, sizeof(iplate->fInternalMargin));
	slim_memcpy(iplate->fBorder, border_ptr, sizeof(iplate->fBorder));
	slim_memcpy(iplate->fPadding, padding_ptr, sizeof(iplate->fPadding));

	SLIM_FLAG_OP(ctx, PLCHECK_FLAG_CHECKED, in_info->fChecked);
	ctx->fFont = in_info->fAWSFont;
	ctx->fInputType = in_info->fInputType;

	SLIM_FLAG_OP(iplate, PLATE_FLAG_DISABLED, in_info->fDisabled);

	PLCHECK_DP(("TPLCheck_SetControlInfo:fSize = %d", in_info->fSize));

	/* color */
	TPLPlate_SetContentBackgroundColor(self, in_info->fBackgroundColor);
	TPLPlate_SetContentForegroundColor(self, in_info->fColor);

	TPLPlate_UnlockContext(self);
	TPLPlate_Unlock(self);

	return slim_true;
}

static slim_bool
TPLCheck_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	TPLCheckContext *ctx;
	TRect bound_rect;
	slim_bool done, needdraw;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	done = slim_false;
	needdraw = slim_false;

	ctx = (TPLCheckContext *)TPLPlate_LockContext(self);
	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_CHECKED:
		if ((!SLIM_FLAG_CK(ctx, PLCHECK_FLAG_CHECKED) && in_value->u.fChecked) || (SLIM_FLAG_CK(ctx, PLCHECK_FLAG_CHECKED) && !in_value->u.fChecked)){
			SLIM_FLAG_OP(ctx, PLCHECK_FLAG_CHECKED, in_value->u.fChecked);
			needdraw = slim_true;
			PLCHECK_DP(("SLIM_PAGEINPUT_VALUE_CHECKED: %d", ctx->fChecked));
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_GetBoundRect(self, &bound_rect);
		if (bound_rect.fWidth != in_value->u.fSize.fWidth || bound_rect.fHeight != in_value->u.fSize.fHeight){
			TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
			needdraw = slim_true;
		}
		PLCHECK_DP(("SLIM_PAGEINPUT_STYLE_SIZE:(%d, %d) resized=%d", in_value->u.fSize.fWidth, in_value->u.fSize.fHeight, needdraw));
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		/* doing special for check compo in this case is nothing. This case is processed at TPLPlate_SetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		ctx->fFont = in_value->u.fAWSFont;
		done = slim_true;
		PLCHECK_DP(("SLIM_PAGEINPUT_STYLE_FONT:%p", (void *)in_value->u.fAWSFont));
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		TPLPlate_SetContentBackgroundColor(self, in_value->u.fColor.fBackgroundColor);
		TPLPlate_SetContentForegroundColor(self, in_value->u.fColor.fColor);
		needdraw = slim_true;
		done = slim_true;
		PLCHECK_DP(("SLIM_PAGEINPUT_STYLE_COLOR"));
		break;
	}
	TPLPlate_UnlockContext(self);

	if (needdraw){
		TPLPlate_Inval(self);
	}
	return done;
}

static slim_bool
TPLCheck_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	TPLCheckContext *ctx;
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	done = slim_false;

	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_CHECKED:
		ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
		out_value->u.fChecked = SLIM_FLAG_CK(ctx, PLCHECK_FLAG_CHECKED) ? slim_true : slim_false;
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		/* doing special for check compo in this case is nothing. This case is processed at TPLPlate_GetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		/* TODO */
		PLCHECK_DP(("SLIM_PAGEINPUT_STYLE_NATURALSIZE"));
		TPLCheck_CalcNaturalSize(self, out_value->u.fNaturalSize.fAWSControlInfo, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		done = slim_true;
		break;
	}

	return done;
}

static void
TPLCheck_DrawBuiltinCheck(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	slim_int box_border_width;
	slim_int width;
	TRect inner_border_rect, outer_border_rect;
	TColor base_color, checked_color;

	const slim_int small_threshold = 5;
	const slim_int box_threshold = 15;

	checked_color = TPLPlate_GetDrawColorForeground(self);
	base_color = TPLPlate_GetDrawColorBackground(self);

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	TPLPlate_GetContentRect(self, &outer_border_rect);
	box_border_width = (outer_border_rect.fWidth > box_threshold) ? 2 : 1;

	SLIM_ASSERT(outer_border_rect.fWidth == outer_border_rect.fHeight);
	if (outer_border_rect.fWidth <= small_threshold){ /* small */
		TRect_SetRect(&inner_border_rect, &outer_border_rect);
		TRect_Inset(&inner_border_rect, box_border_width, box_border_width);
		TPLPlate_DrawBorder(in_pane, in_dc, &outer_border_rect, &inner_border_rect, PLCHECK_COLOR_VISUAL_INNER_BORDER, SLIM_STYLE_ENUM_INSET);
		TPLPlate_FillRect(in_pane, in_dc, &inner_border_rect, base_color);

		if (TPLCheck_IsChecked(self)){
			SLIM_ASSERT(inner_border_rect.fWidth == inner_border_rect.fHeight);
			if (inner_border_rect.fWidth > 3){
				TRect_Inset(&inner_border_rect, 1, 1);
			}
			TPLPlate_FillRect(in_pane, in_dc, &inner_border_rect, checked_color);
		}
	}else{						/* normal */
		TRect_SetRect(&inner_border_rect, &outer_border_rect);
		TRect_Inset(&inner_border_rect, 1, 1);
		TPLPlate_DrawBorder(in_pane, in_dc, &outer_border_rect, &inner_border_rect, PLCHECK_COLOR_VISUAL_OUTER_BORDER, SLIM_STYLE_ENUM_SOLID);

		TRect_Inset(&outer_border_rect, 1, 1);
		TRect_SetRect(&inner_border_rect, &outer_border_rect);
		TRect_Inset(&inner_border_rect, box_border_width, box_border_width);
		TPLPlate_DrawBorder(in_pane, in_dc, &outer_border_rect, &inner_border_rect, PLCHECK_COLOR_VISUAL_INNER_BORDER, SLIM_STYLE_ENUM_INSET);
		TPLPlate_FillRect(in_pane, in_dc, &inner_border_rect, base_color);

		if (TPLCheck_IsChecked(self)){
			SLIM_ASSERT(inner_border_rect.fWidth == inner_border_rect.fHeight);
			width = (inner_border_rect.fWidth * 2) / 3;
			if (width < 1){
				inner_border_rect.fX += 1;
				inner_border_rect.fWidth = 1;
				inner_border_rect.fY += 1;
				inner_border_rect.fHeight = 1;
			}else{
				inner_border_rect.fX += inner_border_rect.fWidth / 3;
				inner_border_rect.fWidth -= width;
				inner_border_rect.fY += inner_border_rect.fHeight / 3;
				inner_border_rect.fHeight -= width;
			}
			TPLPlate_FillRect(in_pane, in_dc, &inner_border_rect, checked_color);
		}
	}
}

static void
TPLCheck_DrawBuiltinRadio(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TColor background_color;
	TRect bound, rect;
	slim_int base_radius, check_radius, background_radius;
	slim_int base_center_adjust, check_center_adjust, background_center_adjust;
	slim_int circle_center_x, circle_center_y;
	slim_int circle_scanline_width;
	TColor base_color, checked_color;

	const slim_int small_threshold = 4;

	checked_color = TPLPlate_GetDrawColorForeground(self);
	base_color = TPLPlate_GetDrawColorBackground(self);

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	background_color = PLCHECK_COLOR_VISUAL_OUTER_BORDER;
	TPLPlate_GetContentRect(self, &rect);
	TPLPlate_GetBoundRect(self, &bound);
	SLIM_ASSERT(rect.fWidth == rect.fHeight);

	check_radius = 0;
	background_radius = SLIM_MAX(rect.fWidth / 2, 1);
	circle_center_x = bound.fX + bound.fWidth / 2;
	circle_center_y = bound.fY + bound.fHeight / 2;
	circle_scanline_width = 1;
	base_center_adjust = 0;
	check_center_adjust = 0;
	background_center_adjust = 0;

	/* draw border(rectangle border) */
	/* todo: imple */
	
	/* calc geometries */
	if (background_radius < small_threshold){ /* small */
		background_radius = 3;
		base_radius = 2;
		if (TPLCheck_IsChecked(self)){
			check_radius = base_radius;
		}
	}else{						/* normal */
		base_radius = background_radius - 1;
		base_center_adjust = 1;
		if (TPLCheck_IsChecked(self)){
			if (background_radius > 6){
				check_radius = (background_radius * 2) / 3;
			}else{
				check_radius = (background_radius * 3) / 5;
			}
		}
	}
	/* draw circles */
	TPLPlate_FillCircle(in_pane, in_dc,	/* background */
						circle_center_x + background_center_adjust,
						circle_center_y + background_center_adjust,
						background_radius, circle_scanline_width, background_color);
	TPLPlate_FillCircle(in_pane, in_dc, /* base */
						circle_center_x + base_center_adjust,
						circle_center_y + base_center_adjust,
						base_radius, circle_scanline_width, base_color);
	if (TPLCheck_IsChecked(self)){
		TPLPlate_FillCircle(in_pane, in_dc, /* check */
							circle_center_x + check_center_adjust,
							circle_center_y + check_center_adjust,
							check_radius, circle_scanline_width, checked_color);
	}
}

void
TPLCheck_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	TColor fg_color, bg_color;
	TPLStyle *style;
	TPWSContentColors *content_colors;

	style = TPLPlate_GetClassStyle(self);
	content_colors = in_status->fContentColors;

	if (content_colors->fBackground != SLIM_COLOR_TRANSPARENT){
		bg_color = content_colors->fBackground;
	}else{
		bg_color = style->fBackgroundColor;
	}

	if (content_colors->fForeground != SLIM_COLOR_TRANSPARENT){
		fg_color = content_colors->fForeground;
	}else{
		fg_color = style->fForegroundColor;
	}

	if (in_status->fState & PWS_STATEFLAG_DISABLED){
		fg_color = PLPlate_AdjustColor(fg_color, PLCHECK_CHECKCOLOR_ADJUST);
		bg_color = PLPlate_AdjustColor(bg_color, PLCHECK_BASECOLOR_ADJUST);
	}

	out_colors->fForeground = fg_color;
	out_colors->fBackground = bg_color;

	/* border color */
	slim_memcpy(out_colors->fBorder, style->fBorderColor, sizeof(TColor) * SLIM_STYLE_EDGES);
}

static void
TPLCheck_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLCheckContext *ctx;
	slim_int type;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	ctx = (TPLCheckContext *)TPLPlate_LocateContext(self);
	type = ctx->fCheckType;
	TPLPlate_UnlocateContext(self);

	if (type == PLATE_COMPO_CHECKTYPE_CHECK){
		TPLCheck_DrawBuiltinCheck(self, in_dc, in_pane);
	}else{
		TPLCheck_DrawBuiltinRadio(self, in_dc, in_pane);
	}
}

static TPLSkin
TPLCheck_GetBackgroundSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	slim_int id;
	TRect content;
	slim_int state;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	id = TPLCheck_GetBackgroundSkinID(self);
	TPLPlate_GetContentRect(self, &content);
	state = (TPLCheck_GetState(self) & ~PWS_STATEFLAG_CHECKED); /* TODO: from STATEFLAG */

	return TPLGlobal_Class_GetSkin(global, cls, state, id, content.fWidth);
}

static TPLSkin
TPLCheck_GetForegroundSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	slim_int id;
	TRect content;
	slim_int state;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	id = TPLCheck_GetSkinID(self);
	TPLPlate_GetContentRect(self, &content);
	state = TPLCheck_GetState(self);

	return TPLGlobal_Class_GetSkin(global, cls, state, id, content.fWidth);
}

static void
TPLCheck_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLSkin skin;
	TRect bound, content;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));

	/* background */
	if (TPLPlate_HasInternalMargin(self)){
		TPLPlate_GetBoundRect(self, &bound);
		skin = TPLCheck_GetBackgroundSkin(self);
		if (skin){
			TPLPlate_DrawSkin(in_pane, in_dc, skin, &bound);
		}
	}
	/* check/radio button */
	skin = TPLCheck_GetForegroundSkin(self);
	if (skin){
		TPLPlate_GetContentRect(self, &content);
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &content);
	}
}

static void
TPLCheck_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TRect rect;
	slim_int drawtype;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHECK));
	TPLPlate_GetContentRect(self, &rect);
	if (rect.fWidth <= 0 || rect.fHeight <= 0) {
		return;
	}

	drawtype = TPLPlate_CalcDrawType(self);
	TPLPlate_CalcDrawColors(self, drawtype, TPLCheck_GetState(self), TPLCheck_GetBackgroundSkin(self), TPLCheck_CalcDrawColorsDefaultProc);

	switch (drawtype){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLCheck_DrawBuiltin(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLCheck_DrawSkin(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

static slim_bool
TPLCheck_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate_DefaultControl_OnMouseDown(self, in_event);
	TPLCheck_SetPushed(self, slim_true);
	TPLPlate_Inval(self);
	return slim_true;
}

static slim_bool
TPLCheck_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate_DefaultControl_OnMouseUp(self, in_event);
	if (TPLCheck_IsPushed(self)){
		TPLCheck_SetPushed(self, slim_false);
		TPLPlate_Inval(self);
	}
	return slim_true;
}

static slim_bool
TPLCheck_OnMouseOut(TPLPlate self, TPLEvent *in_event)
{
	if (TPLCheck_IsPushed(self)){
		TPLCheck_SetPushed(self, slim_false);
		TPLPlate_Inval(self);
	}
	return slim_true;
}

static void
TPLClassCheck_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLCheck_Initialize;
	interface.fFinalizeProc = TPLCheck_Finalize;
	interface.fDrawProc = TPLCheck_Draw;
	interface.fResizeProc = TPLCheck_Resize;
	interface.fQueryUIGuidanceProc = TPLPlate_DefaultControl_QueryUIGuidance;
	interface.fSetControlInfoProc = TPLCheck_SetControlInfo;
	interface.fGetControlInfoProc = TPLCheck_GetControlInfo;
	interface.fSetControlValueProc = TPLCheck_SetControlValue;
	interface.fGetControlValueProc = TPLCheck_GetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLCheck_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLCheck_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseOut] = TPLCheck_OnMouseOut;

	TPLClass_SetInterface(in_cls, &interface);
}

#endif
