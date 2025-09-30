/*
	plcompo_choice.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

/* -- size */

#define PLCHOICE_LIST_DROPDOWN_MAX_LINES	10
#define PLCHOICE_LIST_HEIGHT_NOLIMIT		-1

#define PLCHOICE_DEFAULT_INTERNALMARGIN_H	0
#define PLCHOICE_DEFAULT_INTERNALMARGIN_V	0
#define PLCHOICE_DEFAULT_BORDER			2

#define PLCHOICE_DEFAULT_PADDING_H			0
#define PLCHOICE_DEFAULT_PADDING_V			0

#define PLCHOICE_DEFAULT_DROPDOWNLIST_INTERNALMARGIN	0
#define PLCHOICE_DEFAULT_DROPDOWNLIST_PADDING			0
#define PLCHOICE_DEFAULT_DROPDOWNLIST_BORDER			2

#define PLCHOICE_BORDERWIDTH				2
#define PLCHOICE_DROPDOWN_BUTTON_WIDTH		10
#define PLCHOICE_DROPDOWN_BUTTONARROW_SIZE	6
#define PLCHOICE_BUTTON_BORDER_WIDTH	2

/* -- color */
#define PLCHOICE_COLOR_NORMAL_TEXT SLIM_COLOR_RGB(0, 0, 0)
#define PLCHOICE_COLOR_NORMAL_BASE SLIM_COLOR_RGB(239, 240, 245)
#define PLCHOICE_COLOR_NORMAL_BUTTON_BASE SLIM_COLOR_RGB(221, 223, 233)
#define PLCHOICE_COLOR_NORMAL_BUTTON_BORDER PLCHOICE_COLOR_NORMAL_BUTTON_BASE
#define PLCHOICE_COLOR_NORMAL_BUTTON_ARROW SLIM_COLOR_RGB(45, 48, 73)
#define PLCHOICE_COLOR_NORMAL_BUTTON_ARROW_SHADOW SLIM_COLOR_RGB(252, 252, 253)

#define PLCHOICE_COLOR_FOCUSED_TEXT SLIM_COLOR_RGB(255, 255, 253)
#define PLCHOICE_COLOR_FOCUSED_BASE SLIM_COLOR_RGB(60, 60, 255)
#define PLCHOICE_COLOR_FOCUSED_BUTTON_BASE SLIM_COLOR_RGB(153, 165, 254)
#define PLCHOICE_COLOR_FOCUSED_BUTTON_BORDER PLCHOICE_COLOR_FOCUSED_BUTTON_BASE
#define PLCHOICE_COLOR_FOCUSED_BUTTON_ARROW SLIM_COLOR_RGB(3, 5, 95)
#define PLCHOICE_COLOR_FOCUSED_BUTTON_ARROW_SHADOW SLIM_COLOR_RGB(200, 207, 255)

#define PLCHOICE_COLOR_SELECTING_BUTTON_BASE SLIM_COLOR_RGB(153, 165, 254)
#define PLCHOICE_COLOR_SELECTING_BUTTON_BORDER PLCHOICE_COLOR_SELECTING_BUTTON_BASE
#define PLCHOICE_COLOR_SELECTING_BUTTON_ARROW SLIM_COLOR_RGB(3, 5, 95)
#define PLCHOICE_COLOR_SELECTING_BUTTON_ARROW_SHADOW SLIM_COLOR_RGB(200, 207, 255)

#define PLCHOICE_COLOR_DISABLED_TEXT SLIM_COLOR_RGB(127, 127, 127)
#define PLCHOICE_COLOR_DISABLED_BASE SLIM_COLOR_RGB(249, 249, 251)
#define PLCHOICE_COLOR_DISABLED_BUTTON_BASE SLIM_COLOR_RGB(241, 242, 246)
#define PLCHOICE_COLOR_DISABLED_BUTTON_BORDER PLCHOICE_COLOR_DISABLED_BASE
#define PLCHOICE_COLOR_DISABLED_BUTTON_ARROW SLIM_COLOR_RGB(171, 171, 182)
#define PLCHOICE_COLOR_DISABLED_BUTTON_ARROW_SHADOW SLIM_COLOR_RGB(254, 254, 254)

/*#define PLCHOICE_DEBUG*/
#ifdef PLCHOICE_DEBUG
#define PLCHOICE_DP SLIM_DP
#else
#define PLCHOICE_DP(arg) ((void)0)
#endif

#define PLCHOICE_FLAG_NONE			0x0000
#define PLCHOICE_FLAG_EDITING		0x0001

struct TPLChoiceContext_ {
	slim_int fFlag;
	slim_int fCharset;
	TAWSFont fFont;
	TPLPlate fDropDownList;
	slim_int fInputType;
	slim_int fSize;
	slim_int fTextAlign;
};
typedef struct TPLChoiceContext_ TPLChoiceContext;


static TPLChoiceStyle *TPLChoice_GetStyle(TPLPlate self);
static void TPLClassChoice_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassChoice_SetDefaultStyle(TPLGlobal *self);
static void TPLChoice_SetDisabled(TPLPlate self, slim_bool in_disabled);
static void TPLChoice_DrawBuiltinArrow(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TColor in_button_arrow, TColor in_button_arrow_shadow);

slim_bool
TPLGlobal_ClassChoice_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLChoiceContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_CHOICE);

	TPLGlobal_Class_Register(self, cls);
	TPLClassChoice_SetInterface(cls);
	/* style */
	TPLGlobal_ClassChoice_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassChoice_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassChoice_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLChoiceStyle *choice_style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_CHOICE);
	style = cls->fDefaultStyle;
	choice_style = &style->u.fChoice;

	/* fgclor/bgcolor */
	style->fForegroundColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT;
	style->fBackgroundColor = SLIM_COLOR_WHITE;
	/* margin */
	style->fInternalMargin[SLIM_STYLE_LEFT] = PLCHOICE_DEFAULT_INTERNALMARGIN_H;
	style->fInternalMargin[SLIM_STYLE_RIGHT] = PLCHOICE_DEFAULT_INTERNALMARGIN_H;
	style->fInternalMargin[SLIM_STYLE_TOP] = PLCHOICE_DEFAULT_INTERNALMARGIN_V;
	style->fInternalMargin[SLIM_STYLE_BOTTOM] = PLCHOICE_DEFAULT_INTERNALMARGIN_V;
	/* padding */
	style->fPadding[SLIM_STYLE_LEFT] = PLCHOICE_DEFAULT_PADDING_H;
	style->fPadding[SLIM_STYLE_RIGHT] = PLCHOICE_DEFAULT_PADDING_H;
	style->fPadding[SLIM_STYLE_TOP] = PLCHOICE_DEFAULT_PADDING_V;
	style->fPadding[SLIM_STYLE_BOTTOM] = PLCHOICE_DEFAULT_PADDING_V;
	/* border */
	style->fBorder[SLIM_STYLE_LEFT] = PLCHOICE_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_RIGHT] = PLCHOICE_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_TOP] = PLCHOICE_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_BOTTOM] = PLCHOICE_DEFAULT_BORDER;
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
	choice_style->fDisabledTextColor = PLCHOICE_COLOR_DISABLED_TEXT;
	choice_style->fFocusedTextColor = PLCHOICE_COLOR_FOCUSED_TEXT;
	/* surface color */
	choice_style->fDisabledBackgroundColor = PLCHOICE_COLOR_DISABLED_BASE;
	choice_style->fFocusedBackgroundColor = PLCHOICE_COLOR_FOCUSED_BASE;

	/* list style */
	PLList_Common_SetDefaultStyle(&choice_style->fDropDownList.fStyle);
	/* override dropdown list */
	choice_style->fDropDownList.fForegroundColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT;
	choice_style->fDropDownList.fBackgroundColor = SLIM_COLOR_WHITE;
	choice_style->fDropDownList.fBorderColor[SLIM_STYLE_LEFT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	choice_style->fDropDownList.fBorderColor[SLIM_STYLE_RIGHT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	choice_style->fDropDownList.fBorderColor[SLIM_STYLE_TOP] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	choice_style->fDropDownList.fBorderColor[SLIM_STYLE_BOTTOM] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	choice_style->fDropDownList.fInternalMargin[SLIM_STYLE_LEFT] = PLCHOICE_DEFAULT_DROPDOWNLIST_INTERNALMARGIN;
	choice_style->fDropDownList.fInternalMargin[SLIM_STYLE_RIGHT] = PLCHOICE_DEFAULT_DROPDOWNLIST_INTERNALMARGIN;
	choice_style->fDropDownList.fInternalMargin[SLIM_STYLE_TOP] = PLCHOICE_DEFAULT_DROPDOWNLIST_INTERNALMARGIN;
	choice_style->fDropDownList.fInternalMargin[SLIM_STYLE_BOTTOM] = PLCHOICE_DEFAULT_DROPDOWNLIST_INTERNALMARGIN;
	choice_style->fDropDownList.fPadding[SLIM_STYLE_LEFT] = PLCHOICE_DEFAULT_DROPDOWNLIST_PADDING;
	choice_style->fDropDownList.fPadding[SLIM_STYLE_RIGHT] = PLCHOICE_DEFAULT_DROPDOWNLIST_PADDING;
	choice_style->fDropDownList.fPadding[SLIM_STYLE_TOP] = PLCHOICE_DEFAULT_DROPDOWNLIST_PADDING;
	choice_style->fDropDownList.fPadding[SLIM_STYLE_BOTTOM] = PLCHOICE_DEFAULT_DROPDOWNLIST_PADDING;
	choice_style->fDropDownList.fBorder[SLIM_STYLE_LEFT] = PLCHOICE_DEFAULT_DROPDOWNLIST_BORDER;
	choice_style->fDropDownList.fBorder[SLIM_STYLE_RIGHT] = PLCHOICE_DEFAULT_DROPDOWNLIST_BORDER;
	choice_style->fDropDownList.fBorder[SLIM_STYLE_TOP] = PLCHOICE_DEFAULT_DROPDOWNLIST_BORDER;
	choice_style->fDropDownList.fBorder[SLIM_STYLE_BOTTOM] = PLCHOICE_DEFAULT_DROPDOWNLIST_BORDER;
	choice_style->fDropDownList.fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_SOLID;
	choice_style->fDropDownList.fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_SOLID;
	choice_style->fDropDownList.fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_SOLID;
	choice_style->fDropDownList.fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_SOLID;
	/* etc */
	choice_style->fButtonWidth = PLCHOICE_DROPDOWN_BUTTON_WIDTH;
}

static slim_bool
TPLChoice_Initialize(TPLPlate self)
{
	TPLChoiceContext *ctx;
	TPLChoiceStyle *choice_style;
	TPLStyle *style;
	TPLPlate list;
	iTPLPlate *iplate;
	iTPLPlate *list_iplate;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));
	style = TPLPlate_GetClassStyle(self);
	choice_style = TPLChoice_GetStyle(self);

	list = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_LIST);
	if (!list){
		return slim_false;
	}
	TPLList_Common_SetDropDownList(list, slim_true);
	TPLPlate_SetVisible(list, slim_false);

	TPLList_Common_SetOwnerChoice(list, self);
	TPLList_Common_SetStyle(list, &choice_style->fDropDownList.fStyle);
	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);
	ctx->fFlag = PLCHOICE_FLAG_NONE;
	ctx->fCharset = SLIM_CHARSET_UNKNOWN;
	ctx->fFont = slim_nil;
	ctx->fDropDownList = list;
	ctx->fTextAlign = SLIM_STYLE_ENUM_LEFT;
	ctx->fInputType = -1;
	ctx->fSize = 0;

	TPLPlate_SetHoverLevel(list, PLATE_HOVERLEVEL_DROPDOWN);
	TPLPlate_SetPix(list, slim_pix_nil);

	iplate = TPLPlate_Lock(self);
	slim_memcpy(iplate->fInternalMargin, style->fInternalMargin, sizeof(iplate->fInternalMargin));
	slim_memcpy(iplate->fBorder, style->fBorder, sizeof(iplate->fBorder));
	slim_memcpy(iplate->fPadding, style->fPadding, sizeof(iplate->fPadding));
	slim_memcpy(iplate->fBorderStyle, style->fBorderStyle, sizeof(iplate->fBorderStyle));
	TPLPlate_Unlock(self);

	list_iplate = TPLPlate_Lock(list);
	slim_memcpy(list_iplate->fInternalMargin, choice_style->fDropDownList.fInternalMargin, sizeof(list_iplate->fInternalMargin));
	slim_memcpy(list_iplate->fBorder, choice_style->fDropDownList.fBorder, sizeof(list_iplate->fBorder));
	slim_memcpy(list_iplate->fPadding, choice_style->fDropDownList.fPadding, sizeof(list_iplate->fPadding));
	slim_memcpy(list_iplate->fBorderStyle, choice_style->fDropDownList.fBorderStyle, sizeof(list_iplate->fBorderStyle));
	TPLPlate_Unlock(list);

	TPLPlate_UnlockContext(self);
	return slim_true;
}

static void
TPLChoice_Finalize(TPLPlate self)
{
	TPLChoiceContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	if (TPLChoice_IsEditing(self)){
		TPLChoice_SetEditing(self, slim_false);
	}
	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);
	TPLPlate_Delete(ctx->fDropDownList);
	TPLPlate_UnlockContext(self);
}

static TPLChoiceStyle *
TPLChoice_GetStyle(TPLPlate self)
{
	TPLStyle *style;
	style = TPLPlate_GetClassStyle(self);
	return &style->u.fChoice;
}

static slim_int
TPLChoice_CalcDropDownListHeight(TPLPlate self, slim_int in_height_limit)
{
	TPLPlate dropdown;
	iTPLPlate *iplate;
	slim_pix pix;
	slim_int max_lines, lines, line_num, height, line_height, item_height, i;
	
	dropdown = TPLChoice_GetDropDownList(self);
	max_lines = SLIM_MIN(TPLList_Common_GetTotalLines(dropdown), PLCHOICE_LIST_DROPDOWN_MAX_LINES);

	height = 0;
	lines = 0;
	pix = TPLList_Common_GetItemPix(dropdown, 0);
	while (pix){
		item_height = TPLList_Common_GetItemHeightByPix(dropdown, pix);
		line_height = TPLList_Common_GetLineHeightByPix(dropdown, pix);
		line_num = TPLList_Common_GetItemLineNumByPix(dropdown, pix);
		if (in_height_limit != PLCHOICE_LIST_HEIGHT_NOLIMIT){
			if (height + item_height > in_height_limit){
				for (i = 0; i < line_num; i++){
					if (height + line_height > in_height_limit){
						goto escape;
					}
					height += line_height;
					lines++;
				}
				goto escape;
			}
		}
		if (lines + line_num > max_lines){
			height += line_height * (max_lines - lines); /* TODO: */
			lines = max_lines;
			break;
		}
		height += item_height;
		lines += line_num;
		pix = TPLList_Common_GetNextItemPix(dropdown, pix);
	}
escape:

	if (height > 0){
		iplate = TPLPlate_Locate(dropdown);
		height += iplate->fBorder[SLIM_STYLE_TOP] + iplate->fBorder[SLIM_STYLE_BOTTOM];
		height += iplate->fInternalMargin[SLIM_STYLE_TOP] + iplate->fInternalMargin[SLIM_STYLE_BOTTOM];
		TPLPlate_Unlocate(dropdown);
	}

	TPLList_Common_SetRows(dropdown, lines);

	return height;
}

static void
TPLChoice_UpdateDropDownListRect(TPLPlate self)
{
	TPLPlate root_pane, pane, dropdown;
	TRect pane_r, choice_local_r, choice_r, dropdown_r;
	slim_bool drop_under;

	pane = TPLPlate_GetParent(self);
	dropdown = TPLChoice_GetDropDownList(self);
	root_pane = TPLPane_GetRoot(pane);

	TPLPlate_GetContentRect(root_pane, &pane_r);

	TPLPlate_GetBoundRect(self, &choice_local_r);
	TPLPane_ConvertRectToGlobal(pane, &choice_local_r, &choice_r);

	dropdown_r.fX = choice_local_r.fX;
	dropdown_r.fWidth = choice_r.fWidth;
	TPLList_Common_ReformatItemTextAll(dropdown, dropdown_r.fWidth);
	dropdown_r.fHeight = TPLChoice_CalcDropDownListHeight(self, PLCHOICE_LIST_HEIGHT_NOLIMIT);

	if (dropdown_r.fHeight < pane_r.fHeight - (choice_r.fY + choice_r.fHeight)){
		/* bottom area of choice is larger than dropdown's height */
		drop_under = slim_true;
	}else if (dropdown_r.fHeight < choice_r.fY){
		/* upper area of choice is larger than dropdown's height */
		drop_under = slim_false;
	}else{
		/* both bottom and upper area of choice are smaller than dropdown's height, so select larger area... */
		if (choice_r.fY < (pane_r.fHeight - choice_r.fHeight) / 2){
			drop_under = slim_true;
		}else{
			drop_under = slim_false;
		}
		/* TODO: should adjust dropdown's height */
	}

	if (drop_under){
		/* show under the choice list */
		dropdown_r.fHeight = TPLChoice_CalcDropDownListHeight(self, (pane_r.fHeight - (choice_r.fY + choice_r.fHeight)));
		dropdown_r.fY = choice_local_r.fY + choice_local_r.fHeight;
	}else{
		/* show over the choice list */
		dropdown_r.fHeight = TPLChoice_CalcDropDownListHeight(self, choice_r.fY);
		dropdown_r.fY = choice_local_r.fY - dropdown_r.fHeight;
	}

	TPLList_Common_UpdateScrollBar(dropdown);

	TPLPane_ConvertRectToGlobal(pane, &dropdown_r, &dropdown_r);
	TPLPlate_MoveTo(dropdown, dropdown_r.fX, dropdown_r.fY);
	TPLPlate_Resize(dropdown, dropdown_r.fWidth, dropdown_r.fHeight);
}

static void
TPLChoice_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	slim_int dropdown_width, dropdown_height, scrollbar_width;
	slim_int item_padding[SLIM_STYLE_EDGES];
	TPLChoiceContext *ctx;
	TFontMetricsInfo met;
	TPLChoiceStyle *choice_style;
	slim_int list_margin_all[SLIM_STYLE_EDGES];
	slim_int choice_margin_all[SLIM_STYLE_EDGES];

	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);

	TPLList_Common_CalcNaturalSize(ctx->fDropDownList, in_info->fAWSPane, in_info->fAWSFont, &dropdown_width, &dropdown_height);

	scrollbar_width = TPLScrollBar_GetWidth(TPLList_Common_GetScrollBar(ctx->fDropDownList));
	choice_style = TPLChoice_GetStyle(self);
	*out_width = dropdown_width - scrollbar_width + choice_style->fButtonWidth;

	TPLPlate_CalcMarginSum(self, choice_margin_all);
	TPLPlate_CalcMarginSum(ctx->fDropDownList, list_margin_all);
	if(choice_margin_all[SLIM_STYLE_LEFT] +  choice_margin_all[SLIM_STYLE_RIGHT] > list_margin_all[SLIM_STYLE_LEFT] + list_margin_all[SLIM_STYLE_RIGHT]){
		*out_width += choice_margin_all[SLIM_STYLE_LEFT] +  choice_margin_all[SLIM_STYLE_RIGHT] - list_margin_all[SLIM_STYLE_LEFT] - list_margin_all[SLIM_STYLE_RIGHT];
	}

	TPLList_Common_GetItemPadding(ctx->fDropDownList, item_padding);
	TPLPlate_GetFontMetricsInfo(in_info->fAWSPane, in_info->fAWSFont, &met);
	*out_height = (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
	*out_height += item_padding[SLIM_STYLE_TOP] + item_padding[SLIM_STYLE_BOTTOM];
	if (*out_height < TPLList_Common_GetMaxLineHeight(self)){
		*out_height = TPLList_Common_GetMaxLineHeight(self);
	}
	*out_height += choice_margin_all[SLIM_STYLE_TOP] +  choice_margin_all[SLIM_STYLE_BOTTOM];

	TPLPlate_UnlockContext(self);
}

static slim_bool
TPLChoice_SetFont(TPLPlate self, TAWSFont in_font)
{
	TPLChoiceContext *ctx;

	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);
	ctx->fFont = in_font;
	TPLPlate_UnlockContext(self);

	return slim_true;
}

static void
TPLChoice_SetTextAlign(TPLPlate self, slim_int in_textalign)
{
	TPLChoiceContext *ctx;

	ctx = (TPLChoiceContext *)TPLPlate_LocateContext(self);
	ctx->fTextAlign = in_textalign;
	TPLPlate_UnlocateContext(self);
}

static void
TPLChoice_CalcContentRectFromBoundRect(TPLPlate self)
{
	TRect bound_r, content_r;
	TPLChoiceStyle *choice_style;
	slim_int margin_all[SLIM_STYLE_EDGES];

	TPLPlate_GetBoundRect(self, &bound_r);
	TRect_SetRect(&content_r, &bound_r);
	TPLPlate_CalcMarginSum(self, margin_all);
	PLPlate_InsetStyleEdges(&content_r, margin_all);

	choice_style = TPLChoice_GetStyle(self);
	if (TPLPlate_IsRTL(self)){
		content_r.fX += choice_style->fButtonWidth;
	}
	content_r.fWidth -= choice_style->fButtonWidth;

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
TPLChoice_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fWidth = in_width;
	iplate->fBoundRect.fHeight = in_height;
	TPLPlate_Unlocate(self);

	TPLChoice_CalcContentRectFromBoundRect(self);
}

static slim_bool
TPLChoice_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TPLChoiceContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);

	if (!TPLPlate_SetControlInfo(ctx->fDropDownList, in_info)){
		TPLPlate_UnlockContext(self);
		return slim_false;
	}

	/* info */
	ctx->fCharset = in_info->fCharset;
	ctx->fInputType = in_info->fInputType;
	ctx->fSize = in_info->fSize;
	TPLChoice_SetFont(self, in_info->fAWSFont);
	if (TPLPlate_IsRTL(self)){
		ctx->fTextAlign = SLIM_STYLE_ENUM_RIGHT;
	}

	/* color */
	TPLPlate_SetContentForegroundColor(self, in_info->fColor);
	TPLPlate_SetContentBackgroundColor(self, in_info->fBackgroundColor);
	TPLPlate_SetContentForegroundColor(TPLChoice_GetDropDownList(self), in_info->fColor);
	TPLPlate_SetContentBackgroundColor(TPLChoice_GetDropDownList(self), in_info->fBackgroundColor);

	TPLPlate_UnlockContext(self);

	return slim_true;
}

void
TPLChoice_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLChoiceContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ctx = (TPLChoiceContext *)TPLPlate_LocateContext(self);
	out_info->fAWSFont = ctx->fFont;
	out_info->fInputType = ctx->fInputType;
	out_info->fSize = ctx->fSize;
	out_info->fMultiple = TPLList_Common_IsMultiple(ctx->fDropDownList);
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLChoice_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	TPLPlate dropdown;
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	dropdown = TPLChoice_GetDropDownList(self);
	done = slim_false;
	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SELECTED:
		done = TPLList_Common_SetPageInputValueSelected(dropdown, in_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		done = TPLList_Common_SetPageInputValueOptionText(dropdown, in_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTGROUP_LABEL:
		done = TPLList_Common_SetPageInputValueOptGroupLabel(dropdown, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		/* The LeaveControlProc is already called by the PWSSetControlValue */
		if (TPLPlate_GetDisabled(self) != in_value->u.fDisabled) {
			TPLChoice_SetDisabled(self, in_value->u.fDisabled);
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_OPTION_DISABLED:
		done = TPLList_Common_SetPageInputStyleOptionDisabled(dropdown, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_OPTGROUP_DISABLED:
		done = TPLList_Common_SetPageInputStyleOptGroupDisabled(dropdown, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		TPLList_Common_SetPageInputStyleAWSFont(dropdown, in_value);
		done = TPLChoice_SetFont(self, in_value->u.fAWSFont);
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTALIGN:
		TPLList_Common_SetPageInputStyleTextAlign(dropdown, in_value);
		TPLChoice_SetTextAlign(self, in_value->u.fTextAlign);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		TPLPlate_SetContentBackgroundColor(self, in_value->u.fColor.fBackgroundColor);
		TPLPlate_SetContentForegroundColor(self, in_value->u.fColor.fColor);
		TPLPlate_SetContentBackgroundColor(TPLChoice_GetDropDownList(self), in_value->u.fColor.fBackgroundColor);
		TPLPlate_SetContentForegroundColor(TPLChoice_GetDropDownList(self), in_value->u.fColor.fColor);
		done = slim_true;
		break;
	}

	if (done){
		TPLPlate_Inval(self);
		if (TPLChoice_IsEditing(self) || in_value->fValueType == SLIM_PAGEINPUT_VALUE_SELECTED){
			TPLPlate_Inval(dropdown);
		}
	}
	return done;
}

static slim_bool
TPLChoice_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	TPLChoiceContext *ctx;
	TPLPlate dropdown;
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);
	dropdown = ctx->fDropDownList;
	done = slim_false;
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SELECTED:
		done = TPLList_Common_GetPageInputValueSelected(dropdown, out_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		done = TPLList_Common_GetPageInputValueOptionText(dropdown, out_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTGROUP_LABEL:
		done = TPLList_Common_GetPageInputValueOptGroupLabel(dropdown, out_value);
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		/* doing special for choice compo in this case is nothing. This case is processed at TPLPlate_GetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		TPLChoice_CalcNaturalSize(self, out_value->u.fNaturalSize.fAWSControlInfo, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		done = slim_true;
		break;
	}
	TPLPlate_UnlockContext(self);

	return done;
}

slim_bool
TPLChoice_AddItem(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	TPLPlate dropdown;
	slim_bool ret, needselect;
	slim_int index;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));
	dropdown = TPLChoice_GetDropDownList(self);
	ret = TPLList_Common_AddItem(dropdown, in_info, in_next_info, &needselect, &index);

	if (ret && needselect){
		TPLChoice_UpdateDropDownListRect(self);
		TPLList_Common_SetItemSelected(dropdown, index, slim_true, slim_false);
		TPLList_Common_SetCaretPos(dropdown, index, SLIM_DOWN);
	}

	return ret;
}

slim_bool
TPLChoice_RemoveItem(TPLPlate self, slim_pix in_option_pix, slim_int in_index)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ret = TPLList_Common_RemoveItem(TPLChoice_GetDropDownList(self), in_option_pix, in_index);

	return ret;
}

slim_bool
TPLChoice_AddOptGroup(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ret = TPLList_Common_AddOptGroup(TPLChoice_GetDropDownList(self), in_info, in_next_info, out_awsoptgroup);

	return ret;
}

slim_bool
TPLChoice_RemoveOptGroup(TPLPlate self, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ret = TPLList_Common_RemoveOptGroup(TPLChoice_GetDropDownList(self), in_optgroup_pix, in_awsoptgroup);

	return ret;
}

TPLPlate
TPLChoice_GetDropDownList(TPLPlate self)
{
	TPLChoiceContext *ctx;
	TPLPlate ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);
	ret = ctx->fDropDownList;
	TPLPlate_UnlockContext(self);
	return ret;
}

void
TPLChoice_SetEditing(TPLPlate self, slim_bool in_edit)
{
	TPLChoiceContext *ctx;
	TPLPlate dropdown, pane, scrollbar;
	slim_bool changed, selected, ret;
	slim_int index;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_SetEditing(): %s", (in_edit ? SLIM_T("On") : SLIM_T("Off"))));

	ret = slim_true;
	ctx = (TPLChoiceContext *)TPLPlate_LockContext(self);
	dropdown = ctx->fDropDownList;
	scrollbar = TPLList_Common_GetScrollBar(dropdown);

	selected = SLIM_FLAG_CK(ctx, PLCHOICE_FLAG_EDITING) ? slim_true : slim_false;
	changed = ((in_edit && !selected) || (!in_edit && selected));
	SLIM_FLAG_OP(ctx, PLCHOICE_FLAG_EDITING, in_edit);

	if (changed){
		pane = TPLPlate_GetParent(self);
		if (in_edit){
			if (TPLList_Common_GetItemNum(dropdown) <= 0){
				SLIM_FLAG_OP(ctx, PLCHOICE_FLAG_EDITING, slim_false);
				TPLPlate_UnlockContext(self);
				return;
			}
			TPLPlate_SetParent(dropdown, TPL_GetBottomPane(TPLPlate_GetPL(pane)));
			TPLPlate_SetParent(scrollbar, TPL_GetBottomPane(TPLPlate_GetPL(pane)));
			TPL_SetDropDownList(TPLPlate_GetPL(pane), dropdown);
			TPLChoice_UpdateDropDownListRect(self);
			if (TPL_GetCapturing(TPLPlate_GetPL(self)) != self) {
				TPL_SetCapture(TPLPlate_GetPL(self), dropdown);
			}
			TPLPlate_SetVisible(dropdown, slim_true);
			TPL_ShowDropDownList(TPLPlate_GetPL(pane), slim_true);
			TPLList_Common_SetEditing(dropdown, slim_true);
		}else{
			/* this code is used even if the item is nothing. */
			TPL_ShowDropDownList(TPLPlate_GetPL(pane), slim_false);
			if (TPLList_Common_IsEditing(dropdown)){
				index = TPLList_Common_GetSelectedItemPos(dropdown);
				if (index == -1){
					index = 0;
				}
				TPLList_Common_SetCaretPos(dropdown, index, SLIM_DOWN);
				TPLList_Common_SetEditing(dropdown, slim_false);
				TPLPlate_SetVisible(dropdown, slim_false);
			}
			TPL_SetDropDownList(TPLPlate_GetPL(pane), slim_nil);
			if (TPL_GetCapturing(TPLPlate_GetPL(self)) == dropdown){
				TPL_ReleaseCapture(TPLPlate_GetPL(self));
			}
			TPLPlate_SetParent(scrollbar, TPLPane_GetRoot(pane));
			TPLPlate_SetParent(dropdown, TPLPane_GetRoot(pane));
		}
		TPLPlate_Inval(self);
		TPLPlate_NotifyEnterControl(self, in_edit);
	}
	if (ret){
		TPLPlate_Inval(dropdown);
		TPLPlate_Inval(self);
	}

	TPLPlate_UnlockContext(self);
}

slim_bool
TPLChoice_IsEditing(TPLPlate self)
{
	TPLChoiceContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	ctx = (TPLChoiceContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLCHOICE_FLAG_EDITING) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

static void
TPLChoice_GetDisplayItemInfo(TPLPlate self, slim_int *out_item_flag, TString *out_text, TAWSFont *out_font)
{
	TPLPlate dropdown;
	slim_int pos;

	dropdown = TPLChoice_GetDropDownList(self);
	if (TPLList_Common_GetItemNum(dropdown) <= 0){
		*out_item_flag = 0;
		*out_text = slim_nil;
		*out_font = slim_nil;
	}else{
		if (TPLChoice_IsEditing(self)){
			pos = TPLList_Common_GetCaretPos(dropdown);
		}else{
			pos = TPLList_Common_GetSelectedItemPos(dropdown);
		}
		if (pos < 0){
			*out_item_flag = 0;
			*out_text = slim_nil;
			*out_font = slim_nil;
			return;
		}
		*out_item_flag = TPLList_Common_GetItemAllFlags(dropdown, pos);
		*out_text = TPLList_Common_GetItemText(dropdown, pos);
		*out_font = TPLList_Common_GetItemFont(dropdown, pos);
	}
}

static void
TPLChoice_ChangeMouseOrigin(TPLPlate self, TPLPlate in_list, TPLEvent *out_event)
{
	TRect cr, lr;
	slim_int x, y;

	TPLPlate_GetBoundRect(self, &cr);
	TPLPlate_GetBoundRect(in_list, &lr);
	x = out_event->u.Mouse.fX + cr.fX - lr.fX;
	y = out_event->u.Mouse.fY + cr.fY - lr.fY;
	out_event->u.Mouse.fX = x;
	out_event->u.Mouse.fY = y;
}

static slim_bool
TPLChoice_Blur(TPLPlate self)
{
	TPLPlate dropdown;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	if (TPLChoice_IsEditing(self)){
		TPLChoice_SetEditing(self, slim_false);
		dropdown = TPLChoice_GetDropDownList(self);
		TPLList_Common_SetClose(dropdown, slim_false);
	}
	return slim_true;
}

static void
TPLChoice_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	iTPLPlate *iplate;
	slim_int dx, dy;
	TPLPlate dropdown;
	iTPLPlate *iplate_dropdown;
	slim_int new_x, new_y;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	iplate = TPLPlate_Locate(self);
	dx = in_x - iplate->fBoundRect.fX;
	dy = in_y - iplate->fBoundRect.fY;
	iplate->fBoundRect.fX += dx;
	iplate->fBoundRect.fY += dy;
	iplate->fContentRect.fX += dx;
	iplate->fContentRect.fY += dy;
	TPLPlate_Unlocate(self);


	dropdown = TPLChoice_GetDropDownList(self);

	iplate_dropdown = TPLPlate_Locate(dropdown);
	new_x = iplate_dropdown->fBoundRect.fX + dx;
	new_y = iplate_dropdown->fBoundRect.fY + dy;
	TPLPlate_Unlocate(dropdown);

	TPLList_Common_MoveTo(dropdown, new_x, new_y);

	if (TPLChoice_IsEditing(self)) {
		TPLPlate_ResetDirtyRect(dropdown);
	}
}

static void
TPLChoice_EnterControl(TPLPlate self)
{
	slim_bool selecting;

	PLCHOICE_DP(("TPLChoice_EnterControl()", slimGetTickCount()));

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	selecting = TPLChoice_IsEditing(self);
	if (!selecting){
		TPLChoice_SetEditing(self, slim_true);
	}
}

static void
TPLChoice_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	TPLPlate dropdown;
	iTPLPlate *iplate;

	if (TPLChoice_IsEditing(self)){
		TPLChoice_SetEditing(self, slim_false);
	}

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_DISABLED, in_disabled);
	TPLPlate_Unlocate(self);

	dropdown = TPLChoice_GetDropDownList(self);
	TPLPlate_SetDisabled(dropdown, in_disabled);
}

static void
TPLChoice_LeaveControl(TPLPlate self)
{
	if (TPLChoice_IsEditing(self)){
		TPLChoice_SetEditing(self, slim_false);
	}
}

static slim_int
TPLChoice_QueryUIGuidance(TPLPlate self)
{
	slim_int ret;

	ret = PWS_UIGUIDANCE_FLAG_NONE;
	if (!TPLPlate_GetDisabled(self)){
		if (!TPLChoice_IsEditing(self)){
			ret |= PWS_UIGUIDANCE_FLAG_ENTER;
		} else {
			ret = TPLList_Common_QueryUIGuidance(TPLChoice_GetDropDownList(self));
		}
	}

	return ret;
}

/* draw */

static slim_int
TPLChoice_GetState(TPLPlate self)
{
	slim_int state;

	if (TPLPlate_GetDisabled(self)){
		state = PWS_STATEFLAG_DISABLED;
	}else if (TPLChoice_IsEditing(self) && TPLPlate_IsFocused(self)){
		state = PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_SELECTED;
	}else if (TPLChoice_IsEditing(self)){
		state = PWS_STATEFLAG_FOCUSED;
	}else if (TPLPlate_IsFocused(self)){
		state = PWS_STATEFLAG_FOCUSED;
	}else{
		state = PWS_STATEFLAG_NORMAL;
	}
	return state;
}

static slim_int
TPLChoice_GetButtonSkinState(TPLPlate self)
{
	slim_int state;

	if (TPLPlate_GetDisabled(self)){
		state = PWS_STATEFLAG_DISABLED;
	}else if (TPLChoice_IsEditing(self)){
		state = PWS_STATEFLAG_HIT;
	}else if (TPLPlate_IsFocused(self)){
		state = PWS_STATEFLAG_FOCUSED;
	}else{
		state = PWS_STATEFLAG_NORMAL;
	}
	return state;
}

static slim_int
TPLChoice_GetBackgroundSkinState(TPLPlate self)
{
	slim_int state;

	if (TPLPlate_GetDisabled(self)){
		state = PWS_STATEFLAG_DISABLED;
	}else if (TPLChoice_IsEditing(self) || TPLPlate_IsFocused(self)){
		state = PWS_STATEFLAG_FOCUSED;
	}else{
		state = PWS_STATEFLAG_NORMAL;
	}
	return state;
}


static void
TPLChoice_DrawBuiltinBody(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TColor in_base)
{
	TRect outer_rect, inner_rect;
	iTPLPlate *iplate;
	TColor border_colors[SLIM_STYLE_EDGES];

	iplate = TPLPlate_Lock(self);

	TPLPlate_GetDrawBorderColors(self, border_colors);

	TPLPlate_GetBoundRect(self, &outer_rect);
	PLPlate_InsetStyleEdges(&outer_rect, iplate->fInternalMargin);

	TRect_SetRect(&inner_rect, &outer_rect);
	PLPlate_InsetStyleEdges(&inner_rect, iplate->fBorder);

	PWSDrawBorder((TAWSPane)in_pane, in_dc, &outer_rect, &inner_rect, border_colors, iplate->fBorderStyle);
	TPLPlate_FillRect(in_pane, in_dc, &inner_rect, in_base);

	TPLPlate_Unlock(self);
}

static void
TPLChoice_CalcButtonRect(TPLPlate self, TRect *out_rect)
{
	TPLChoiceStyle *choice_style;
	iTPLPlate *iplate;
	TRect rect;

	iplate = TPLPlate_Locate(self);

	TPLPlate_GetBoundRect(self, &rect);
	PLPlate_InsetStyleEdges(&rect, iplate->fInternalMargin);
	PLPlate_InsetStyleEdges(&rect, iplate->fBorder);

	choice_style = TPLChoice_GetStyle(self);

	if (TPLPlate_IsRTL(self)){
		out_rect->fX = rect.fX;
	}else{	
		out_rect->fX = rect.fX + rect.fWidth - choice_style->fButtonWidth;
	}
	out_rect->fY = rect.fY;
	out_rect->fWidth = choice_style->fButtonWidth;
	out_rect->fHeight = rect.fHeight;

	TPLPlate_Unlocate(self);
}

static void
TPLChoice_DrawBuiltinButton(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TColor in_button_base, TColor in_button_border, TColor in_button_arrow, TColor in_button_arrow_shadow)
{
	TRect inner_rect, outer_rect;

	TPLChoice_CalcButtonRect(self, &outer_rect);

	TRect_SetRect(&inner_rect, &outer_rect);
	TRect_Inset(&inner_rect, PLCHOICE_BUTTON_BORDER_WIDTH, PLCHOICE_BUTTON_BORDER_WIDTH);	
	if (TPLChoice_IsEditing(self)){
		TPLPlate_DrawBorder(in_pane, in_dc, &outer_rect, &inner_rect, in_button_border, SLIM_STYLE_ENUM_SOLID);
	}else{
		TPLPlate_DrawBorder(in_pane, in_dc, &outer_rect, &inner_rect, in_button_border, SLIM_STYLE_ENUM_OUTSET);
	}
	TPLPlate_FillRect(in_pane, in_dc, &inner_rect, in_button_base);

	/* arrow */
	TPLChoice_DrawBuiltinArrow(self, in_dc, in_pane, in_button_arrow, in_button_arrow_shadow);
}

static void
TPLChoice_DrawBuiltinArrow(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TColor in_button_arrow, TColor in_button_arrow_shadow)
{
	TPLChoiceStyle *choice_style;
	TRect rect;
	TRect button_rect;

	TPLChoice_CalcButtonRect(self, &button_rect);

	choice_style = TPLChoice_GetStyle(self);
	rect.fX = button_rect.fX + button_rect.fWidth - choice_style->fButtonWidth;
	rect.fX += (choice_style->fButtonWidth - PLCHOICE_DROPDOWN_BUTTONARROW_SIZE) / 2;
	rect.fY = button_rect.fY;
	rect.fY += (button_rect.fHeight - PLCHOICE_DROPDOWN_BUTTONARROW_SIZE) / 2 + 2;
	rect.fWidth = PLCHOICE_DROPDOWN_BUTTONARROW_SIZE;
	rect.fHeight = 1;
	while (rect.fWidth > 0){
		TPLPlate_FillRect(in_pane, in_dc, &rect, in_button_arrow);
		rect.fY++;
		TPLPlate_FillRect(in_pane, in_dc, &rect, in_button_arrow_shadow);
		rect.fX++;
		rect.fWidth -= 2;
	}
}

static void
TPLChoice_DrawText(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TAWSFont font;
	TPLChoiceContext *ctx;
	TRect clip, content, rect;
	TString text;
	slim_char *label;
	slim_int item_flag;
	slim_int item_padding[SLIM_STYLE_EDGES];
	slim_int x, y;
	TColor text_color;
	TDrawTextInfo info;

	text_color = TPLPlate_GetDrawColorForeground(self);

	TPLChoice_GetDisplayItemInfo(self, &item_flag, &text, &font);
	if (text == slim_nil){
		return;
	}

	PWSGetClipRect(in_pane, in_dc, &clip);
	TPLPlate_GetContentRect(self, &content);
	TRect_IntersectRect(&clip, &content, &rect);
	PWSSetClipRect(in_pane, in_dc, &rect);

	ctx = TPLPlate_LockContext(self);
	label = TString_Lock(text);
	TPLList_Common_GetItemPadding(ctx->fDropDownList, item_padding);
	x = content.fX + item_padding[SLIM_STYLE_LEFT];
	y = content.fY + item_padding[SLIM_STYLE_TOP];
	TDrawTextInfo_Initialize(&info, ctx->fCharset, x, y, content.fWidth, content.fHeight, 0, 0, 0, font, text_color);
	TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, label, slim_strlen(label), &info);
	TString_Unlock(text);
	TPLPlate_UnlockContext(self);
	
	PWSSetClipRect(in_pane, in_dc, &clip);

}

static void
TPLChoice_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPWSDrawColors *draw_colors;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	draw_colors = TPLPlate_GetDrawColors(self);

	/* body */
	TPLChoice_DrawBuiltinBody(self, in_dc, in_pane, TPLPlate_GetDrawColorBackground(self));

	/* button */
	TPLChoice_DrawBuiltinButton(self, in_dc, in_pane, draw_colors->u.Choice.fButtonBackground, 
		draw_colors->u.Choice.fButtonBorder, draw_colors->u.Choice.fButtonArrow, draw_colors->u.Choice.fButtonArrowShadow);

	TPLChoice_DrawText(self, in_dc, in_pane);
}

static TPLSkin
TPLChoice_GetBackgroundSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	TRect bound;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TPLPlate_GetBoundRect(self, &bound);

	return TPLGlobal_Class_GetSkin(global, cls, TPLChoice_GetBackgroundSkinState(self), PWS_SKIN_CHOICE_ID_BOX_BACKGROUND, bound.fHeight);
}

static TPLSkin
TPLChoice_GetForegroundSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	TRect bound;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TPLPlate_GetBoundRect(self, &bound);

	return TPLGlobal_Class_GetSkin(global, cls, TPLChoice_GetState(self), PWS_SKIN_CHOICE_ID_BOX_SURFACE, bound.fHeight);
}

static TPLSkin
TPLChoice_GetButtonSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	TRect button_rect;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TPLChoice_CalcButtonRect(self, &button_rect);

	/* Ugh!: todo: fix other places that pass bound.fHeight as require_skin_size to TPLGlobal_Class_GetSkin() */
	return TPLGlobal_Class_GetSkin(global, cls, TPLChoice_GetButtonSkinState(self), PWS_SKIN_CHOICE_ID_BUTTON, button_rect.fHeight);
}

static void
TPLChoice_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLSkin skin;
	TRect bound, button_rect, surface_rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	/* background */
	TPLPlate_GetBoundRect(self, &bound);
	if (TPLPlate_HasInternalMargin(self)){
		skin = TPLChoice_GetBackgroundSkin(self);
		if (skin){
			TPLPlate_DrawSkin(in_pane, in_dc, skin, &bound);
		}
	}
	/* text field */
	TPLPlate_GetSurfaceRect(self, &surface_rect);
	skin = TPLChoice_GetForegroundSkin(self);
	if (skin){
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &surface_rect);
	}
	/* button */
	TPLChoice_CalcButtonRect(self, &button_rect);
	skin = TPLChoice_GetButtonSkin(self);
	if (skin){
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &button_rect);
	}
	/* draw text */
	TPLChoice_DrawText(self, in_dc, in_pane);
}

void
TPLChoice_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	TPLStyle *style;
	TPLChoiceStyle *choice_style;
	TColor active_fg_color;
	TPWSContentColors *content_colors;

	style = TPLPlate_GetClassStyle(self);
	choice_style = &style->u.fChoice;
	content_colors = in_status->fContentColors;

	/* fg and bg color */
	/* similar with TPLText_CalcDrawColors() */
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
		case (PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_SELECTED):
			out_colors->fForeground = PLPlate_CalcSelectedTextColorByBackgroundColor(out_colors->fBackground);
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
			out_colors->fForeground = choice_style->fDisabledTextColor;
			out_colors->fBackground = choice_style->fDisabledBackgroundColor;
			break;
		case (PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_SELECTED):
			out_colors->fForeground = choice_style->fFocusedTextColor;
			out_colors->fBackground = choice_style->fFocusedBackgroundColor;
			break;
		case PWS_STATEFLAG_FOCUSED:
			out_colors->fForeground = choice_style->fFocusedTextColor;
			out_colors->fBackground = choice_style->fFocusedBackgroundColor;
			break;
		case PWS_STATEFLAG_NORMAL:
			out_colors->fForeground = active_fg_color;
			out_colors->fBackground = style->fBackgroundColor;
			break;
		default:
			SLIM_ASSERT(slim_false);
			out_colors->fForeground = content_colors->fForeground;
		}
	}

	/* button color */
	switch(in_status->fState){
	case PWS_STATEFLAG_DISABLED:
		out_colors->u.Choice.fButtonBackground = PLCHOICE_COLOR_DISABLED_BUTTON_BASE;
		out_colors->u.Choice.fButtonBorder = PLCHOICE_COLOR_DISABLED_BUTTON_BORDER;
		out_colors->u.Choice.fButtonArrow = PLCHOICE_COLOR_DISABLED_BUTTON_ARROW;
		out_colors->u.Choice.fButtonArrowShadow = PLCHOICE_COLOR_DISABLED_BUTTON_ARROW_SHADOW;
		break;
	case (PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_SELECTED):
		out_colors->u.Choice.fButtonBackground = PLCHOICE_COLOR_SELECTING_BUTTON_BASE;
		out_colors->u.Choice.fButtonBorder = PLCHOICE_COLOR_SELECTING_BUTTON_BORDER;
		out_colors->u.Choice.fButtonArrow = PLCHOICE_COLOR_SELECTING_BUTTON_ARROW;
		out_colors->u.Choice.fButtonArrowShadow = PLCHOICE_COLOR_SELECTING_BUTTON_ARROW_SHADOW;
		break;
	case PWS_STATEFLAG_FOCUSED:
		out_colors->u.Choice.fButtonBackground = PLCHOICE_COLOR_FOCUSED_BUTTON_BASE;
		out_colors->u.Choice.fButtonBorder = PLCHOICE_COLOR_FOCUSED_BUTTON_BORDER;
		out_colors->u.Choice.fButtonArrow = PLCHOICE_COLOR_FOCUSED_BUTTON_ARROW;
		out_colors->u.Choice.fButtonArrowShadow = PLCHOICE_COLOR_FOCUSED_BUTTON_ARROW_SHADOW;
		break;
	case PWS_STATEFLAG_NORMAL:
		out_colors->u.Choice.fButtonBackground = PLCHOICE_COLOR_NORMAL_BUTTON_BASE;
		out_colors->u.Choice.fButtonBorder = PLCHOICE_COLOR_NORMAL_BUTTON_BORDER;
		out_colors->u.Choice.fButtonArrow = PLCHOICE_COLOR_NORMAL_BUTTON_ARROW;
		out_colors->u.Choice.fButtonArrowShadow = PLCHOICE_COLOR_NORMAL_BUTTON_ARROW_SHADOW;
		break;
	default:
		SLIM_ASSERT(slim_false);
		out_colors->u.Choice.fButtonBackground = PLCHOICE_COLOR_NORMAL_BUTTON_BASE;
		out_colors->u.Choice.fButtonBorder = PLCHOICE_COLOR_NORMAL_BUTTON_BORDER;
		out_colors->u.Choice.fButtonArrow = PLCHOICE_COLOR_NORMAL_BUTTON_ARROW;
		out_colors->u.Choice.fButtonArrowShadow = PLCHOICE_COLOR_NORMAL_BUTTON_ARROW_SHADOW;
	}

	/* border color */
	slim_memcpy(out_colors->fBorder, style->fBorderColor, sizeof(TColor) * SLIM_STYLE_EDGES);
}


static void
TPLChoice_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	slim_int drawtype;
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	drawtype = TPLPlate_CalcDrawType(self);
	TPLPlate_CalcDrawColors(self, drawtype, TPLChoice_GetState(self), TPLChoice_GetForegroundSkin(self), TPLChoice_CalcDrawColorsDefaultProc);

	switch (drawtype){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLChoice_DrawBuiltin(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLChoice_DrawSkin(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

static void
TPLChoice_Show(TPLPlate self, slim_bool in_show)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	TPLPlate_SetShow(self, in_show);
	if (!in_show || TPLChoice_IsEditing(self)) {
		TPLPlate_Show(TPLChoice_GetDropDownList(self), in_show);
	}
}

/* event */
static slim_bool
TPLChoice_OnKeyPress(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate dropdown;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnKeyPress(): code:%08x, char:%08x, modifier:%08x", in_event->u.Key.fCode, in_event->u.Key.fChar, in_event->u.Key.fModifier));

	dropdown = TPLChoice_GetDropDownList(self);

	TPLList_Common_NotifyKeyEvent(dropdown, in_event);

	ret = slim_false;
	switch (in_event->u.Key.fCode){
	case SLIM_VK_ENTER:
		ret = TPLList_Common_DisposeEnterKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_ESCAPE:
		ret = TPLList_Common_DisposeEscapeKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_PAGE_UP:
		ret = TPLList_Common_DisposePageUpKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_PAGE_DOWN:
		ret = TPLList_Common_DisposePageDownKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_LEFT:
		ret = TPLList_Common_DisposeLeftKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_UP:
		ret = TPLList_Common_DisposeUpKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_RIGHT:
		ret = TPLList_Common_DisposeRightKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_DOWN:
		ret = TPLList_Common_DisposeDownKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_HOME:
		ret = TPLList_Common_DisposeHomeKeyEvent(dropdown, in_event);
		break;
	case SLIM_VK_END:
		ret = TPLList_Common_DisposeEndKeyEvent(dropdown, in_event);
		break;
	default:
		break;
	}
	PLCHOICE_DP(("TPLChoice_OnKeyPress(): %s", (ret ? SLIM_T("Handled") : SLIM_T("Not Handled"))));
	if (ret){
		TPLPlate_Inval(self);
		if (TPLChoice_IsEditing(self))
			TPLPlate_Inval(dropdown);
	}
	return ret;
}

static slim_bool
TPLChoice_OnKeyRelease(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate dropdown;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnKeyRelease(): code:%08x, char:%08x, modifier:%08x", in_event->u.Key.fCode, in_event->u.Key.fChar, in_event->u.Key.fModifier));

	dropdown = TPLChoice_GetDropDownList(self);

	TPLList_Common_NotifyKeyEvent(dropdown, in_event);

	ret = slim_false;
	if (TPLChoice_IsEditing(self)){
		if (TPLList_Common_IsClosing(dropdown)){
			if (in_event->u.Key.fCode == SLIM_VK_ENTER || in_event->u.Key.fCode == SLIM_VK_ESCAPE){
				TPLChoice_SetEditing(self, slim_false);
				TPLList_Common_SetClose(dropdown, slim_false);
			}
			ret = slim_true;
		}else{
			ret = TPLList_Common_OnKeyRelease(dropdown, in_event);
		}
	}
	if (ret){
		TPLPlate_Inval(self);
	}
	PLCHOICE_DP(("TPLList_Common_OnKeyRelease(): %s", (ret ? SLIM_T("Handled") : SLIM_T("Not Handled"))));
	return ret;
}

static void
TPLChoice_NotifyMouseEvent(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate dropdown;

	dropdown = TPLChoice_GetDropDownList(self);
	if (!TPLChoice_IsEditing(self)){
		TPLList_Common_NotifyEvent(dropdown, in_event, -1);
	} else {
		SLIM_ASSERT(slim_false);
	}
}

static slim_bool
TPLChoice_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate dropdown;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnMouseMove(): (%d, %d) button:%d modifier:%08x",
				inout_event->u.Mouse.fX, inout_event->u.Mouse.fY, inout_event->u.Mouse.fButton, inout_event->u.Mouse.fModifier));

	ret = slim_false;
	dropdown = TPLChoice_GetDropDownList(self);
	TPLChoice_NotifyMouseEvent(self, in_event);
	if (TPLChoice_IsEditing(self)){
		if (TPL_GetCapturing(TPLPlate_GetPL(self)) == self){
			TPLChoice_ChangeMouseOrigin(self, dropdown, in_event);
			ret = TPLList_Common_OnMouseMove(dropdown, in_event);
		}
	}
	PLCHOICE_DP(("TPLList_Common_OnKeyMove(): %s", (ret ? SLIM_T("Handled") : SLIM_T("Not Handled"))));

	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;
}

static slim_bool
TPLChoice_OnMouseDrag(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnMouseDrag(): (%d, %d) button:%d modifier:%08x",
				inout_event->u.Mouse.fX, inout_event->u.Mouse.fY, inout_event->u.Mouse.fButton, inout_event->u.Mouse.fModifier));

	TPLChoice_NotifyMouseEvent(self, in_event);
	return slim_true;
}

static slim_bool
TPLChoice_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnMouseDown(): (%d, %d) button:%d modifier:%08x",
				inout_event->u.Mouse.fX, inout_event->u.Mouse.fY, inout_event->u.Mouse.fButton, inout_event->u.Mouse.fModifier));

	TPLChoice_NotifyMouseEvent(self, in_event);

	ret = slim_false;
	if (!TPLChoice_IsEditing(self)){
		TPLChoice_SetEditing(self, slim_true);
		ret = slim_true;
	}
	if (ret){
		TPLPlate_Inval(self);
	}
	PLCHOICE_DP(("TPLList_Common_OnMouseDown(): %s", (ret ? SLIM_T("Handled") : SLIM_T("Not Handled"))));

	return slim_true;
}

static slim_bool
TPLChoice_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnMouseUp(): (%d, %d) button:%d modifier:%08x",
				in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	TPLChoice_NotifyMouseEvent(self, in_event);
	return slim_true;
}

static slim_bool
TPLChoice_OnMouseWheel(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnMouseWheel(): (%d, %d) modifier:%08x delta:%d detail:%d",
				in_event->u.Wheel.fX, in_event->u.Wheel.fY, in_event->u.Wheel.fModifier, in_event->u.Wheel.fDelta, in_event->u.Wheel.fDetail));

	TPLChoice_NotifyMouseEvent(self, in_event);

	ret = slim_false;
	if (TPLChoice_IsEditing(self)){
		TPLChoice_SetEditing(self, slim_false);
		TPLList_Common_SetClose(TPLChoice_GetDropDownList(self), slim_false);
		ret = slim_true;
	}
	if (ret){
		TPLPlate_Inval(self);
	}
	
	return ret;
}

static slim_bool
TPLChoice_OnClick(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate dropdown;
	slim_bool ret, is_close;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnClick(): (%d, %d) button:%d modifier:%08x",
				 in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	TPLChoice_NotifyMouseEvent(self, in_event);
	dropdown = TPLChoice_GetDropDownList(self);
	is_close = TPLList_Common_IsClosing(dropdown);
	TPLChoice_ChangeMouseOrigin(self, dropdown, in_event);
	ret = TPLList_Common_OnClick(dropdown, in_event);
	if (ret){
		if (TPLChoice_IsEditing(self) && is_close){
			TPLChoice_SetEditing(self, slim_false);
			TPLList_Common_SetClose(dropdown, slim_false);
		}
	}
	if (ret){
		TPLPlate_Inval(self);
	}
	return slim_true;
}

static slim_bool
TPLChoice_OnDblClick(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	PLCHOICE_DP(("TPLChoice_OnDblClick(): (%d, %d) button:%d modifier:%08x",
				 in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	TPLChoice_NotifyMouseEvent(self, in_event);
	return slim_true;
}

static slim_bool
TPLChoice_OnContextMenu(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CHOICE));

	TPLChoice_NotifyMouseEvent(self, in_event);
	return slim_true;
}

static void
TPLClassChoice_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;

	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlKeyEventProc(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLChoice_Initialize;
	interface.fFinalizeProc = TPLChoice_Finalize;
	interface.fDrawProc = TPLChoice_Draw;
	interface.fShowProc = TPLChoice_Show;
	interface.fBlurProc = TPLChoice_Blur;
	interface.fMoveToProc = TPLChoice_MoveTo;
	interface.fResizeProc = TPLChoice_Resize;
	interface.fEnterControlProc = TPLChoice_EnterControl;
	interface.fLeaveControlProc = TPLChoice_LeaveControl;
	interface.fSetDisabledProc = TPLChoice_SetDisabled;
	interface.fQueryUIGuidanceProc = TPLChoice_QueryUIGuidance;
	interface.fSetControlInfoProc = TPLChoice_SetControlInfo;
	interface.fGetControlInfoProc = TPLChoice_GetControlInfo;
	interface.fSetControlValueProc = TPLChoice_SetControlValue;
	interface.fGetControlValueProc = TPLChoice_GetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_KeyPress] = TPLChoice_OnKeyPress;
	interface.fHandleEventProc[PLATE_EVENT_KeyRelease] = TPLChoice_OnKeyRelease;
	interface.fHandleEventProc[PLATE_EVENT_MouseMove] = TPLChoice_OnMouseMove;
	interface.fHandleEventProc[PLATE_EVENT_MouseDrag] = TPLChoice_OnMouseDrag;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLChoice_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLChoice_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseWheel] = TPLChoice_OnMouseWheel;
	interface.fHandleEventProc[PLATE_EVENT_Click] = TPLChoice_OnClick;
	interface.fHandleEventProc[PLATE_EVENT_DblClick] = TPLChoice_OnDblClick;
	interface.fHandleEventProc[PLATE_EVENT_ContextMenu] = TPLChoice_OnContextMenu;
	TPLClass_SetInterface(in_cls, &interface);
}
#endif /* SLIM_CONFIG_USE_PLATE */
