/*
	plcompo_list_common.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PLLIST_TEXTLINE_CHUNK			5

/* -- size */

#define PLLIST_DEFAULT_MAX_ITEM_WIDTH		30
#define PLLIST_DEFAULT_MAX_LINE_HEIGHT		17

#define PLLISTITEM_BORDERWIDTH_TOP			0
#define PLLISTITEM_BORDERWIDTH_BOTTOM		1
#define PLLISTITEM_TEXTINDENTLEFT_NORMAL			0	/* Ugh!: must be left padding of item */
#define PLLISTITEM_TEXTINDENTLEFT_OPTGROUP_LABEL	0
#define PLLISTITEM_TEXTINDENTLEFT_OPTGROUP_ITEM	10
#define PLLISTITEM_PADDING	2

/* -- color */

#define PLLISTITEM_COLOR_BORDER SLIM_COLOR_RGB(0xAA, 0xAA, 0xAA)

#define PLLISTITEM_COLOR_NORMAL_TEXT SLIM_COLOR_RGB(0x00, 0x00, 0x00)
#define PLLISTITEM_COLOR_NORMAL_BASE SLIM_COLOR_RGB(0xFF, 0xFF, 0xFF)

#define PLLISTITEM_COLOR_SELECTED_TEXT SLIM_COLOR_RGB(0x00, 0x00, 0x00)
#define PLLISTITEM_COLOR_SELECTED_BASE SLIM_COLOR_RGB(0x9D, 0xAD, 0xFF)

#define PLLISTITEM_COLOR_DISABLED_TEXT SLIM_COLOR_RGB(0x7F, 0x7F, 0x7F)
#define PLLISTITEM_COLOR_DISABLED_BASE SLIM_COLOR_RGB(0xFF, 0xFF, 0xFF)

#define PLLISTITEM_COLOR_DISABLEDSELECTED_TEXT SLIM_COLOR_RGB(0x7F, 0x7F, 0x7F)
#define PLLISTITEM_COLOR_DISABLEDSELECTED_BASE SLIM_COLOR_RGB(0x9D, 0xAD, 0xFF)

#define PLLISTITEM_COLOR_FOCUSEDNORMAL_TEXT SLIM_COLOR_RGB(0xFF, 0xFF, 0xFF)
#define PLLISTITEM_COLOR_FOCUSEDNORMAL_BASE SLIM_COLOR_RGB(0x3C, 0x3C, 0xFF)

#define PLLISTITEM_COLOR_FOCUSEDSELECTED_TEXT SLIM_COLOR_RGB(0xFF, 0xFF, 0xFF)
#define PLLISTITEM_COLOR_FOCUSEDSELECTED_BASE SLIM_COLOR_RGB(0x21, 0x31, 0x83)

#define PLLISTITEM_COLOR_FOCUSEDDISABLED_TEXT SLIM_COLOR_RGB(0x7F, 0x7F, 0x7F)
#define PLLISTITEM_COLOR_FOCUSEDDISABLED_BASE SLIM_COLOR_RGB(0x3C, 0x3C, 0xFF)

#define PLLISTITEM_COLOR_FOCUSEDDISABLEDSELECTED_TEXT SLIM_COLOR_RGB(0x7F, 0x7F, 0x7F)
#define PLLISTITEM_COLOR_FOCUSEDDISABLEDSELECTED_BASE SLIM_COLOR_RGB(0x21, 0x31, 0x83)

/* TPLListItemList */
#define TPLListItemList_Initialize(self) (TSpecList_Initialize((self), sizeof(TPLListItem)))
#define TPLListItemList_Finalize(self) (TSpecList_Finalize((self)))
#define TPLListItemList_Length(self) (TSpecList_Length((self)))
#define TPLListItemList_First(self) (TSpecList_First((self)))
#define TPLListItemList_Last(self) (TSpecList_Last((self)))
#define TPLListItemList_Next(self, in_pix) (TSpecList_Next((self), (in_pix)))
#define TPLListItemList_Prev(self, in_pix) (TSpecList_Prev((self), (in_pix)))
#define TPLListItemList_Nth(self, in_n) (TSpecList_Nth((self), (in_n)))
#define TPLListItemList_LockItem(self, in_pix) ((TPLListItem *)(TSpecList_LockItem((self), (in_pix))))
#define TPLListItemList_UnlockItem(self, in_pix) (TSpecList_UnlockItem((self), (in_pix)))
#define TPLListItemList_LocateItem(self, in_pix) ((TPLListItem *)(TSpecList_LocateItem((self), (in_pix))))
#define TPLListItemList_UnlocateItem(self, in_pix) (TSpecList_UnlocateItem((self), (in_pix)))
#define TPLListItemList_InsertBefore(self, in_pix, in_item) (TSpecList_InsertBefore((self), (in_pix), (in_item)))
#define TPLListItemList_Remove(self, in_pix) (TSpecList_Remove((self), (in_pix)))

/*#define PLLIST_DEBUG*/
#ifdef PLLIST_DEBUG
#define PLLIST_DP SLIM_DP
#else
#define PLLIST_DP(arg) ((void)0)
#endif

#define PLLIST_ITEMFLAG_NONE			0x0000
#define PLLIST_ITEMFLAG_NORMAL			0x0001
#define PLLIST_ITEMFLAG_OPTGROUP_LABEL	0x0002
#define PLLIST_ITEMFLAG_OPTGROUP_ITEM	0x0004
#define PLLIST_ITEMFLAG_SELECTED		0x0010
#define PLLIST_ITEMFLAG_DISABLED		0x0020


struct TPLListItem_ {
	TString fText;
	TString fLabel;
	slim_int fFlag;
	TAWSFont fFont;
	slim_int fWidth;
	slim_int fHeight;
	slim_pix fPageInputPix;
	slim_pix fOptGroup;
	slim_int fLineNum;
	slim_int fLineInfoChunkNum;
	slim_vhandle fLineInfo;
	TColor fColor;
};
typedef struct TPLListItem_ TPLListItem;
typedef TSpecList TPLListItemList;
typedef TListVisit TPLListItemListVisit;

#define PLLIST_FLAG_NONE			0x0000
#define PLLIST_FLAG_EDITING			0x0001
#define PLLIST_FLAG_MULTIPLE		0x0002
#define PLLIST_FLAG_DROPDOWN		0x0004
#define PLLIST_FLAG_CLOSING			0x0008

struct TPLListContext_ {
	slim_int fCharset;
	TAWSFont fFont;
	slim_int fRows;
	slim_int fMaxItemWidth;
	slim_int fMaxLineHeight;
	slim_int fItems;
	slim_int fFlag;
	slim_pix fSelectedPix;
	slim_pix fCaretPix;
	slim_int fCaretPos;
	slim_pix fTopPix;
	slim_int fTopPos;
	slim_int fTopLine;
	TPLPlate fScrollBar;
	TPLPlate fChoice;	/* TPLChoice, owner of drop down list */
	TPLListItemList fItemList;
	slim_int fInputType;
	slim_int fTextAlign;
	TPLListStyle *fStyle;
};
typedef struct TPLListContext_ TPLListContext;

struct TPLListLineInfo_ {
	slim_int fOff;
	slim_int fLen;
};
typedef struct TPLListLineInfo_ TPLListLineInfo;

static void TPLList_Common_UpdateMaxItemSize(TPLPlate self);
static slim_int TPLList_Common_GetMaxItemWidth(TPLPlate self);
static void TPLList_Common_SetMaxItemWidth(TPLPlate self, slim_int in_width);
static void TPLList_Common_SetMaxLineHeight(TPLPlate self, slim_int in_width);
static slim_int TPLList_Common_CalcItemWidth(TPLPlate self, TPLListItem *in_item);
static slim_int TPLList_Common_CalcItemLineHeight(TPLPlate self, TPLListItem *in_item);
static slim_bool TPLListItem_Common_NewLineInfo(TPLListItem *self);
static void TPLListItem_Common_DeleteLineInfo(TPLListItem *self);
static slim_bool TPLListItem_Common_ExpandLineInfo(TPLListItem *self);

static slim_bool PLList_Common_ScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position);

static slim_bool TPLList_Common_IsSelectedItemByPix(TPLPlate self, slim_pix in_pix);
static slim_int TPLList_Common_GetRows(TPLPlate self);
static void TPLList_Common_NotifyOnPick(TPLPlate self, slim_pix in_pix);

static slim_bool TPLList_Common_GetNextCaretableItemByPix(TPLPlate self, slim_pix in_start_pix, slim_int *out_distance, slim_pix *out_pix);
static slim_bool TPLList_Common_GetPrevCaretableItemByPix(TPLPlate self, slim_pix in_start_pix, slim_int *out_distance, slim_pix *out_pix);

static slim_int TPLList_Common_GetLowestScrollTopLine(TPLPlate self);
static slim_int TPLList_Common_TransLineToPos(TPLPlate self, slim_int in_line);
static slim_int TPLList_Common_GetScrollTopLine(TPLPlate self, slim_pix in_bottom_pix);
static slim_pix TPLList_Common_TransLineToPix(TPLPlate self, slim_int in_line);
static slim_int TPLList_Common_SetCaretPosX(TPLPlate self, slim_int in_caret_pos, slim_bool in_recalc, slim_bool in_nocaret_scroll, slim_int in_direction, slim_bool in_need_update_top);
static slim_int TPLList_Common_TransPixToPos(TPLPlate self, slim_pix in_pix);

static void TPLList_Common_UpdateMaxItemWidth(TPLPlate self);
static void TPLList_Common_UpdateMaxLineHeight(TPLPlate self);

static slim_bool TPLList_Common_SetItemSelectedByPix(TPLPlate self, slim_pix in_pix, slim_bool in_select, slim_bool in_need_notify);
static slim_bool TPLList_Common_SetItemSelectedByPixForMultiple(TPLPlate self, slim_pix in_pix, slim_bool in_select, slim_bool in_need_notify);
static slim_bool TPLList_Common_SetItemSelectedByPixForSingle(TPLPlate self, slim_pix in_pix, slim_bool in_select, slim_bool in_need_notify);
static slim_bool TPLList_Common_SetFont(TPLPlate self, TAWSFont in_font);
static slim_int TPLList_Common_GetHeightOverContentRect(TPLPlate self);

static slim_bool TPLList_Common_IsDisabledItemByPix(TPLPlate self, slim_pix in_pix);
static slim_pix TPLList_Common_GetCaretPix(TPLPlate self);

static void TPLList_Common_GetItemColor(TPLPlate self, slim_pix in_pix, TColor *out_fg, TColor *out_bg);

/* -- list compo */

void
PLList_Common_SetDefaultStyle(TPLListStyle *out_style)
{
	/* text color */
	out_style->fDisabledTextColor = PLLISTITEM_COLOR_DISABLED_TEXT;
	out_style->fSelectedTextColor = PLLISTITEM_COLOR_SELECTED_TEXT;
	out_style->fFocusedTextColor = PLLISTITEM_COLOR_FOCUSEDNORMAL_TEXT;
	out_style->fSelectedFocusedTextColor = PLLISTITEM_COLOR_FOCUSEDSELECTED_TEXT;
	out_style->fDisabledFocusedTextColor = PLLISTITEM_COLOR_FOCUSEDDISABLED_TEXT;
	out_style->fDisabledSelectedTextColor = PLLISTITEM_COLOR_DISABLEDSELECTED_TEXT;
	out_style->fDisabledFocusedSelectedTextColor = PLLISTITEM_COLOR_FOCUSEDDISABLEDSELECTED_TEXT;
	/* background color */
	out_style->fDisabledBackgroundColor = PLLISTITEM_COLOR_DISABLED_BASE;
	out_style->fSelectedBackgroundColor = PLLISTITEM_COLOR_SELECTED_BASE;
	out_style->fFocusedBackgroundColor = PLLISTITEM_COLOR_FOCUSEDNORMAL_BASE;
	out_style->fSelectedFocusedBackgroundColor = PLLISTITEM_COLOR_FOCUSEDSELECTED_BASE;
	out_style->fDisabledFocusedBackgroundColor = PLLISTITEM_COLOR_FOCUSEDDISABLED_BASE;
	out_style->fDisabledSelectedBackgroundColor = PLLISTITEM_COLOR_DISABLEDSELECTED_BASE;
	out_style->fDisabledFocusedSelectedBackgroundColor = PLLISTITEM_COLOR_FOCUSEDDISABLEDSELECTED_BASE;
}

slim_bool
TPLList_Common_Initialize(TPLPlate self)
{
	TPLStyle *style;
	TPLPlate scrollbar;
	TPLListContext *ctx;
	TAWSControlInfo info;
	iTPLPlate *iplate;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	style = TPLPlate_GetClassStyle(self);

	scrollbar = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_SCROLLBAR);
	if (!scrollbar){
		return slim_false;
	}
	TPLScrollBar_SetScrollBarProc(scrollbar, PLList_Common_ScrollCallback, self);
	TPLScrollBar_SetButtonDelta(scrollbar, 1);
	TPLScrollBar_SetWidth(scrollbar, style->u.fList.fScrollBarWidth);
	TPLScrollBar_SetKnobMinSize(scrollbar, style->u.fText.fScrollBarKnobMinSize);
	TPLPlate_SetVisible(scrollbar, slim_false);

	slim_memset(&info, 0, sizeof(TAWSControlInfo));
	info.fVertical = slim_true;
	if (!TPLPlate_SetControlInfo(scrollbar, &info)){
		TPLPlate_Delete(scrollbar);
		return slim_false;
	}
	TPLPlate_SetPix(scrollbar, slim_pix_nil);

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	ctx->fFlag = PLLIST_FLAG_NONE;
	ctx->fRows = 0;
	ctx->fItems = 0;
	ctx->fMaxItemWidth = PLLIST_DEFAULT_MAX_ITEM_WIDTH;
	ctx->fMaxLineHeight = PLLIST_DEFAULT_MAX_LINE_HEIGHT;
	ctx->fFont = 0;
	ctx->fCharset = SLIM_CHARSET_UNKNOWN;
	ctx->fScrollBar = scrollbar;
	ctx->fChoice = slim_nil;
	ctx->fCaretPos = -1;
	ctx->fCaretPix = slim_pix_nil;
	ctx->fTopLine = 0;
	ctx->fTopPos = 0;
	ctx->fTopPix = slim_pix_nil;
	ctx->fTextAlign = SLIM_STYLE_ENUM_LEFT;
	ctx->fSelectedPix = slim_pix_nil;
	ctx->fInputType = -1;
	ctx->fStyle = slim_nil;

	iplate = TPLPlate_Lock(self);
	slim_memcpy(iplate->fInternalMargin, style->fInternalMargin, sizeof(iplate->fInternalMargin));
	slim_memcpy(iplate->fBorder, style->fBorder, sizeof(iplate->fBorder));
	slim_memcpy(iplate->fPadding, style->fPadding, sizeof(iplate->fPadding));
	slim_memcpy(iplate->fBorderStyle, style->fBorderStyle, sizeof(iplate->fBorderStyle));
	TPLPlate_Unlock(self);

	if (!TPLListItemList_Initialize(&ctx->fItemList)){
		TPLPlate_UnlockContext(self);
		TPLPlate_Delete(scrollbar);
		return slim_false;
	}
	TPLPlate_UnlockContext(self);

	return slim_true;
}

void
TPLList_Common_Finalize(TPLPlate self)
{
	slim_pix pix;
	TPLListContext *ctx;
	TPLListItem *item;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (TPLListItemList_Length(&ctx->fItemList) > 0){
		pix = TPLListItemList_First(&ctx->fItemList);
		while (pix){
			item = TPLListItemList_LockItem(&ctx->fItemList, pix);
			if (item->fText){
				TString_Delete(item->fText);
				item->fText = slim_nil;
			}
			if (item->fLabel){
				TString_Delete(item->fLabel);
				item->fLabel = slim_nil;
			}
			if (item->fLineInfo){
				TPLListItem_Common_DeleteLineInfo(item);
			}
			TPLListItemList_UnlockItem(&ctx->fItemList, pix);
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
		}
	}
	TPLListItemList_Finalize(&ctx->fItemList);
	TPLPlate_Delete(ctx->fScrollBar);
	TPLPlate_UnlockContext(self);
}

void
TPLList_Common_SetStyle(TPLPlate self, TPLListStyle *in_style)
{
	TPLListContext *ctx;
	ctx = TPLPlate_LocateContext(self);
	ctx->fStyle = in_style;
	TPLPlate_UnlocateContext(self);
}

slim_int
PLList_Common_GetListContextSize(void)
{
	return sizeof(TPLListContext);
}

/* -- list item */

slim_pix
TPLList_Common_GetItemPix(TPLPlate self, slim_int in_item_pos)
{
	TPLListContext *ctx;
	slim_pix pix;

	if (in_item_pos < 0 || TPLList_Common_GetItemNum(self) <= 0){
		return slim_pix_nil;
	}

	ctx = TPLPlate_LockContext(self);
	pix = TPLListItemList_Nth(&ctx->fItemList, in_item_pos);
	TPLPlate_UnlockContext(self);

	return pix;
}

slim_pix
TPLList_Common_GetNextItemPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	slim_pix pix;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	pix = TPLListItemList_Next(&ctx->fItemList, in_pix);
	TPLPlate_UnlockContext(self);

	return pix;
}

slim_int
TPLList_Common_GetItemLineNumByPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int num;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
	num = item->fLineNum;	
	TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlocateContext(self);

	return num;
}


static slim_bool
TPLList_Common_CanScrollUp(TPLPlate self)
{
	return ((TPLList_Common_GetTopLine(self) > 0) ? slim_true: slim_false);
}

static slim_bool
TPLList_Common_CanScrollDown(TPLPlate self)
{
	slim_int max_top_line;

	max_top_line = TPLList_Common_GetLowestScrollTopLine(self);
	if(TPLList_Common_GetTopLine(self) < max_top_line){
		return slim_true;
	}
	return slim_false;
}

static slim_int
TPLList_Common_CalcLineByPix(TPLPlate self, slim_pix in_pix)
{
	slim_pix pix;
	TPLListContext *ctx;
	slim_int line;

	line = 0;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	while (pix){
		if (pix == in_pix){
			break;
		}
		line += TPLList_Common_GetItemLineNumByPix(self, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}
	TPLPlate_UnlockContext(self);

	return line;
}

static slim_bool
TPLList_Common_SetItemAllFlagsByPix(TPLPlate self, slim_int in_flag, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_bool ret;

	ret = slim_false;
	if (in_pix){
		ctx = (TPLListContext *)TPLPlate_LocateContext(self);
		item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
		item->fFlag = in_flag;
		TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
		TPLPlate_UnlocateContext(self);
		ret = slim_true;
	}
	return ret;
}

static slim_int
TPLList_Common_GetItemAllFlagsByPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int flag;

	flag = PLLIST_ITEMFLAG_NONE;
	if (in_pix){
		ctx = (TPLListContext *)TPLPlate_LocateContext(self);
		item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
		flag = item->fFlag;
		TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
		TPLPlate_UnlocateContext(self);
	}
	return flag;
}

slim_int
TPLList_Common_GetItemAllFlags(TPLPlate self, slim_int in_item_pos)
{
	return TPLList_Common_GetItemAllFlagsByPix(self, TPLList_Common_GetItemPix(self, in_item_pos));
}

static TColor
TPLList_Common_GetItemColorByPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	TColor color;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	ctx = TPLPlate_LocateContext(self);
	item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
	color = item->fColor;
	TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlocateContext(self);

	return color;
}

static void
TPLList_Common_SetItemWidthByPix(TPLPlate self, slim_int in_width, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	ctx = TPLPlate_LocateContext(self);
	item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
	item->fWidth = in_width;
	TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlocateContext(self);
}

static slim_int
TPLList_Common_GetItemWidthByPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int width;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	width = 0;
	ctx = TPLPlate_LocateContext(self);
	item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
	width = item->fWidth;
	TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlocateContext(self);

	return width;
}

static void
TPLList_Common_SetItemHeightByPix(TPLPlate self, slim_int in_height, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	ctx = TPLPlate_LocateContext(self);
	item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
	item->fHeight = in_height;
	TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLList_Common_GetLineHeightByPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int height;

	height = 0;
	if (in_pix){
		ctx = TPLPlate_LocateContext(self);
		item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
		height = item->fHeight;
		TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
		TPLPlate_UnlocateContext(self);
	}
	return height;
}

/**
 * Get line index on in_y(relative in item)
 *
 * @param  in_pix  target item pix
 * @param  in_start_line  start index
 * @param  in_y  y
 * 
 * @retval  !=-1  line index(0-)
 * @retval  ==-1  in_y over the last line or in_start_line is over the number of item
 */
slim_int
TPLList_Common_GetLineInItemByY(TPLPlate self, slim_pix in_pix, slim_int in_start_line, slim_int in_y)
{
	slim_int found;
	TPLListItem *item;
	TPLListContext *ctx;
	slim_int i;
	slim_int sum;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(in_start_line >= 0);
	SLIM_ASSERT(in_y >= 0);

	ctx = TPLPlate_LocateContext(self);
	item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);

	found = -1;
	sum = 0;
	for(i = in_start_line; i < item->fLineNum; i++){
		sum += item->fHeight;
		if (in_y < sum){
			found = i;
			break;
		}
	}
	TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlocateContext(self);

	return found;
}

slim_int
TPLList_Common_GetItemHeightByPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int height, line_height;

	height = 0;
	if (in_pix){
		line_height = TPLList_Common_GetLineHeightByPix(self, in_pix);
		ctx = (TPLListContext *)TPLPlate_LocateContext(self);
		item = TPLListItemList_LocateItem(&ctx->fItemList, in_pix);
		height = line_height * item->fLineNum;
		TPLListItemList_UnlocateItem(&ctx->fItemList, in_pix);
		TPLPlate_UnlocateContext(self);
	}

	return height;
}

static slim_int
TPLList_Common_GetItemHeight(TPLPlate self, slim_int in_item_pos)
{
	return TPLList_Common_GetItemHeightByPix(self, TPLList_Common_GetItemPix(self, in_item_pos));
}

static void
TPLList_Common_SetItemFlag(TPLPlate self, slim_pix in_pix, slim_int in_flag)
{
	slim_int flag;

	flag = TPLList_Common_GetItemAllFlagsByPix(self, in_pix);
	SLIM_ASSERT(flag != PLLIST_ITEMFLAG_NONE);

	flag |= in_flag;
	TPLList_Common_SetItemAllFlagsByPix(self, flag, in_pix);
}

static void
TPLList_Common_UnsetItemFlag(TPLPlate self, slim_pix in_pix, slim_int in_flag)
{
	slim_int flag;

	flag = TPLList_Common_GetItemAllFlagsByPix(self, in_pix);
	SLIM_ASSERT(flag != PLLIST_ITEMFLAG_NONE);

	flag &= ~in_flag;
	TPLList_Common_SetItemAllFlagsByPix(self, flag, in_pix);
}

static slim_bool
TPLList_Common_IsDisabledItem(TPLPlate self, slim_int in_item_pos)
{
	slim_bool ret;
	slim_int flag;

	SLIM_ASSERT(in_item_pos >= 0);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));

	ret = slim_false;
	flag = TPLList_Common_GetItemAllFlags(self, in_item_pos);
	if (flag != -1 && flag & PLLIST_ITEMFLAG_DISABLED){
		ret = slim_true;
	}
	return ret;
}

static slim_bool
TPLList_Common_IsDisabledItemByPix(TPLPlate self, slim_pix in_pix)
{
	slim_int flag;

	flag = TPLList_Common_GetItemAllFlagsByPix(self, in_pix);
	return (flag & PLLIST_ITEMFLAG_DISABLED) ? slim_true: slim_false;
}

static slim_int
TPLList_Common_GetUncaretableFlag(TPLPlate self)
{
	slim_int flag;
	TPLGlobal *global;
	flag = 0;

	global = TPLPlate_GetGlobal(self);
	if(global->fPref.fListControlSkipOptGroupLabel){
		flag |= PLLIST_ITEMFLAG_OPTGROUP_LABEL;
	}
	if(global->fPref.fListControlSkipDisabled){
		flag |= PLLIST_ITEMFLAG_DISABLED;
	}
	return flag;
}

static slim_bool
TPLList_Common_IsCaretableItemByPix(TPLPlate self, slim_pix in_pix)
{
	slim_int flag;
	slim_int caretable_flag;

	flag = TPLList_Common_GetItemAllFlagsByPix(self, in_pix);
	caretable_flag = TPLList_Common_GetUncaretableFlag(self);

	return (flag & caretable_flag) ? slim_false: slim_true;
}

static slim_bool
TPLList_Common_IsSelectableItemByPix(TPLPlate self, slim_pix in_pix)
{
	slim_int flag;

	flag = TPLList_Common_GetItemAllFlagsByPix(self, in_pix);
	return !((flag & PLLIST_ITEMFLAG_OPTGROUP_LABEL) || (flag & PLLIST_ITEMFLAG_DISABLED)) ? slim_true: slim_false;
}

static slim_int
TPLList_Common_TransPixToPos(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;
	slim_pix pix;
	slim_int pos, found_pos;

	found_pos = -1;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	pos = 0;
	while (pix != slim_pix_nil){
		if(in_pix == pix){
			found_pos = pos;
			break;
		}
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
		pos++;
	}
	TPLPlate_UnlocateContext(self);

	return found_pos;
}


static slim_pix 
TPLList_Common_TransLineToPix(TPLPlate self, slim_int in_line)
{
	TPLListContext *ctx;
	slim_pix pix, found_pix;
	slim_int line, lines;

	lines = 0;
	found_pix = slim_pix_nil;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	while (pix){
		line = TPLList_Common_GetItemLineNumByPix(self, pix);
		if (in_line < lines + line){
			found_pix = pix;
			break;
		}
		lines += line;
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);
	return found_pix;
}

static slim_int
TPLList_Common_TransLineToPos(TPLPlate self, slim_int in_line)
{
	TPLListContext *ctx;
	slim_pix pix;
	slim_int pos, line, lines;

	pos = lines = 0;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	while (pix){
		line = TPLList_Common_GetItemLineNumByPix(self, pix);
		if (in_line < lines + line){
			break;
		}
		lines += line;
		pos++;
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);
	return pos;
}

/* -- list item text */

static slim_int
TPLListItem_Common_GetTextIndent(TPLListItem *self)
{
	slim_int margin;

	if (SLIM_FLAG_CK(self, PLLIST_ITEMFLAG_OPTGROUP_LABEL)) {
		margin = PLLISTITEM_TEXTINDENTLEFT_OPTGROUP_LABEL;
	}else if (SLIM_FLAG_CK(self,  PLLIST_ITEMFLAG_OPTGROUP_ITEM)) {
		margin = PLLISTITEM_TEXTINDENTLEFT_OPTGROUP_ITEM;
	}else{
		margin = PLLISTITEM_TEXTINDENTLEFT_NORMAL;
	}
	return margin;
}

static slim_bool
TPLList_Common_SetItemText(TPLPlate self, slim_int in_item_pos, slim_char *in_text, slim_int in_len)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_bool ret;
	slim_int width;
	slim_bool need_update_maxwidth;

	SLIM_ASSERT(in_item_pos >= -1);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));

	need_update_maxwidth = slim_false;
	ret = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	pix = TPLList_Common_GetItemPix(self, in_item_pos);
	if (pix != slim_pix_nil){
		item = TPLListItemList_LockItem(&ctx->fItemList, pix);
		if (item->fText){
			width = TPLList_Common_GetItemWidthByPix(self, pix);
			if(width >= TPLList_Common_GetMaxItemWidth(self)){
				need_update_maxwidth = slim_true;
			}
			TString_Delete(item->fText);
			item->fText = slim_nil;
		}
		item->fText = String_NewSS(in_text, in_len);
		if (item->fText){
			ret = slim_true;
		}else{
			ret = slim_false;
		}
		width = TPLList_Common_CalcItemWidth(self, item);
		TPLList_Common_SetItemWidthByPix(self, width, pix);
		if(need_update_maxwidth){
			TPLList_Common_UpdateMaxItemWidth(self);
		}
		TPLListItemList_UnlockItem(&ctx->fItemList, pix);
	}
	TPLPlate_UnlockContext(self);

	TPLList_Common_UpdateMaxItemSize(self);
	return ret;
}

TString
TPLList_Common_GetItemText(TPLPlate self, slim_int in_item_pos)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	TString ret;

	SLIM_ASSERT(in_item_pos >= -1);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));
	
	ret = slim_nil;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLList_Common_GetItemPix(self, in_item_pos);
	if (pix != slim_pix_nil){
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		ret = item->fText;
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);

	return ret;
}

static slim_bool
TPLList_Common_SetItemLabel(TPLPlate self, slim_int in_item_pos, slim_char *in_text, slim_int in_len)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_bool ret;

	SLIM_ASSERT(in_item_pos >= -1);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));

	ret = slim_true;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	pix = TPLList_Common_GetItemPix(self, in_item_pos);
	if (pix != slim_pix_nil){
		item = TPLListItemList_LockItem(&ctx->fItemList, pix);
		if (item->fLabel){
			TString_Delete(item->fLabel);
			item->fLabel = slim_nil;
		}
		item->fLabel = String_NewSS(in_text, in_len);
		if (item->fLabel){
			ret = slim_true;
		}else{
			ret = slim_false;
		}
		TPLListItemList_UnlockItem(&ctx->fItemList, pix);
	}
	TPLPlate_UnlockContext(self);

	return ret;
}

static TString
TPLList_Common_GetItemLabel(TPLPlate self, slim_int in_item_pos)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	TString ret;

	SLIM_ASSERT(in_item_pos >= -1);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));

	ret = slim_nil;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLList_Common_GetItemPix(self, in_item_pos);
	if (pix != slim_pix_nil){
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		ret = item->fLabel;
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);

	return ret;
}

static slim_bool
TPLListItem_Common_NewLineInfo(TPLListItem *self)
{
	slim_bool ret;
	slim_vhandle handle;
	TPLListLineInfo *lineinfo;

	handle = slim_vhandle_alloc(sizeof(TPLListLineInfo) * PLLIST_TEXTLINE_CHUNK);
	if (handle){
		self->fLineInfo = handle;
		self->fLineInfoChunkNum = 1;
		self->fLineNum = 1;
		lineinfo = (TPLListLineInfo *)slim_vhandle_locate(self->fLineInfo);
		lineinfo[0].fLen = 0;
		lineinfo[0].fOff = 0;
		slim_vhandle_unlocate(self->fLineInfo);
		ret = slim_true;
	}else{
		self->fLineInfo = slim_nil;
		self->fLineInfoChunkNum = 0;
		self->fLineNum = 0;
		ret = slim_false;
	}

	return ret;
}

static void
TPLListItem_Common_DeleteLineInfo(TPLListItem *self)
{
	SLIM_ASSERT(self->fLineInfo);

	if (self->fLineInfo){
		slim_vhandle_free(self->fLineInfo);
		self->fLineInfo = slim_nil;
		self->fLineInfoChunkNum = 0;
		self->fLineNum = 0;
	}
}

static slim_bool
TPLListItem_Common_ExpandLineInfo(TPLListItem *self)
{
	slim_bool ret;
	slim_int new_size;

	self->fLineInfoChunkNum = self->fLineInfoChunkNum + 1;
	new_size = sizeof(TPLListLineInfo) * PLLIST_TEXTLINE_CHUNK * self->fLineInfoChunkNum;
	ret = slim_vhandle_realloc(self->fLineInfo, new_size);
	if (!ret){
		slim_vhandle_free(self->fLineInfo);
		self->fLineInfo = slim_nil;
		self->fLineInfoChunkNum = 0;
		self->fLineNum = 0;
	}

	return ret;
}

/* call this function only when the folding is on */
static slim_bool
TPLList_Common_ReformatItemText(TPLPlate self, slim_pix in_pix, slim_int in_max_width)
{
	TPLListContext *ctx;
	TPLListItem *item;
	TPLListLineInfo *lineinfo;
	slim_int i, j, n, text_len, line, len, width, width_limit, charset, line_limit;
	slim_char *text;
	TI18NCharLenInfo leninfo;
	TPLGlobal *global;

	if (!TPLList_Common_IsTextFolding(self)){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	charset = ctx->fCharset;

	item = TPLListItemList_LockItem(&ctx->fItemList, in_pix);
	if (!item->fText){
		goto escape;
	}
	text = TString_Lock(item->fText);
	text_len = slim_strlen(text);
	item->fLineNum = 0;
	TI18NCharLenInfo_Init(&leninfo, charset);
	lineinfo = (TPLListLineInfo *)slim_vhandle_lock(item->fLineInfo);
	width_limit = in_max_width - TPLListItem_Common_GetTextIndent(item);
	global = TPLPlate_GetGlobal(self);
	line_limit = global->fPref.fListControlTextFoldingLimit;
	for (i = 0, line = 0; i < text_len && line < line_limit; line++){
		if (line >= item->fLineInfoChunkNum * PLLIST_TEXTLINE_CHUNK){
			slim_vhandle_unlock(item->fLineInfo);
			if (!TPLListItem_Common_ExpandLineInfo(item)){
				TString_Unlock(item->fText);
				TPLListItemList_UnlockItem(&ctx->fItemList, in_pix);
				TPLPlate_UnlockContext(self);
				return slim_false;
			}
			lineinfo = (TPLListLineInfo *)slim_vhandle_lock(item->fLineInfo);
		}
		lineinfo[line].fOff = i;
		len = text_len - i;
		width = 0;
		for (j = 0; j < len;){
			n = slim_i18n_fastcharlen(&text[i + j], len - j, &leninfo);
			n = SLIM_ABS(n);
			if (j + n > len || n == 0 || width > width_limit){
				break;
			}
			width += TPLPlate_GetCharsWidth(TPLPlate_GetParent(self), item->fFont, &text[i + j], n, charset);
			if (width > width_limit){
				break;
			}
			j += n;
		}
		lineinfo[line].fLen = j;
		i += lineinfo[line].fLen;
		if (j == 0){
			line = 0;
			break;
		}
	}
	item->fLineNum = line;
	if (item->fLineNum == 0){
		item->fLineNum = 1;
		lineinfo[0].fLen = 0;
		lineinfo[0].fOff = 0;
	}
	slim_vhandle_unlock(item->fLineInfo);
	TString_Unlock(item->fText);
escape:
	TPLListItemList_UnlockItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlockContext(self);

	return slim_true;
}

slim_bool
TPLList_Common_ReformatItemTextAll(TPLPlate self, slim_int in_max_width)
{
	TPLListContext *ctx;
	slim_pix pix;
	slim_int num;
	slim_bool ret;

	ret = slim_true;
	num = TPLList_Common_GetItemNum(self);
	if (num > 0 && TPLList_Common_IsTextFolding(self)){
		ctx = (TPLListContext *)TPLPlate_LockContext(self);
		pix = TPLListItemList_First(&ctx->fItemList);
		while (pix){
			ret = TPLList_Common_ReformatItemText(self, pix, in_max_width);
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
		}
		TPLPlate_UnlockContext(self);
	}
	return ret;
}


/* -- list */

slim_int
TPLList_Common_GetTotalLines(TPLPlate self)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_int lines;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	lines = 0;
	if (TPLList_Common_IsTextFolding(self)){
		if (TPLList_Common_GetItemNum(self) > 0){
			pix = TPLListItemList_First(&ctx->fItemList);
			while (pix){
				item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
				lines += item->fLineNum;
				TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
				pix = TPLListItemList_Next(&ctx->fItemList, pix);
			}
		}
	}else{
		lines = TPLList_Common_GetItemNum(self);
	}
	TPLPlate_UnlocateContext(self);

	return lines;
}

void
TPLList_Common_GetItemPadding(TPLPlate self, slim_int *out_padding)
{
	out_padding[SLIM_STYLE_LEFT] = PLLISTITEM_PADDING;
	out_padding[SLIM_STYLE_RIGHT] = PLLISTITEM_PADDING;
	out_padding[SLIM_STYLE_TOP] = PLLISTITEM_PADDING;
	out_padding[SLIM_STYLE_BOTTOM] = PLLISTITEM_PADDING;
}

static slim_int
TPLList_Common_GetFontHeight(TPLPlate self, TAWSPane in_pane, TAWSFont in_font)
{
	TFontMetricsInfo met;
	slim_int font_h;

	TPLPlate_GetFontMetricsInfo(in_pane, in_font, &met);
	font_h = (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;

	return font_h;
}

static slim_int
TPLList_Common_GetState(TPLPlate self)
{
	slim_int state;

	state = PWS_STATEFLAG_NORMAL;

	if (TPLPlate_GetDisabled(self)){
		state = PWS_STATEFLAG_DISABLED;
		PLLIST_DP(("DISABLED"));
	}else if (TPLPlate_IsFocused(self)){
		state = PWS_STATEFLAG_FOCUSED;
		PLLIST_DP(("FOCUSED"));
	}else if (TPLList_Common_IsEditing(self)){
		state = PWS_STATEFLAG_SELECTED;
		PLLIST_DP(("SELECTED"));
	}else{
		PLLIST_DP(("NORMAL"));
	}
	return state;
}

void
TPLList_Common_CalcNaturalSize(TPLPlate self, TAWSPane in_pane, TAWSFont in_font, slim_int *out_width, slim_int *out_height)
{
	slim_int width, height;
	slim_int margin_all[SLIM_STYLE_EDGES];

	TPLPlate_CalcMarginSum(self, margin_all);

	width = TPLList_Common_GetMaxItemWidth(self);
	width += TPLScrollBar_GetWidth(TPLList_Common_GetScrollBar(self));
	width += margin_all[SLIM_STYLE_LEFT] + margin_all[SLIM_STYLE_RIGHT];
	height = TPLList_Common_GetRows(self) * TPLList_Common_GetMaxLineHeight(self);
	height += margin_all[SLIM_STYLE_TOP] + margin_all[SLIM_STYLE_BOTTOM];
	*out_width = width;
	*out_height = height;
}

/**
 * Find next caretable item pix
 *
 * @param  in_start_pix[in]  pix to start(usually current caret pix)
 * @param  out_distance[out]  distance between pix to start and next pix
 *
 * @retval  !=slim_nil  the next item is found
 * @retval  ==slim_nil  the next item is nothing, or arguments is wrong
 */
static slim_bool
TPLList_Common_GetNextCaretableItemByPix(TPLPlate self, slim_pix in_start_pix, slim_int *out_distance, slim_pix *out_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int distance;
	slim_pix found_pix;
	slim_pix pix;
	slim_int flag;

	found_pix = slim_pix_nil;

	if(!in_start_pix){
		return slim_false;
	}

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_Next(&ctx->fItemList, in_start_pix);
	distance = 1;
	flag = TPLList_Common_GetUncaretableFlag(self);
	while (pix) {
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		if (!SLIM_FLAG_CK(item, flag)) {
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
			found_pix = pix;
			break;
		}
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
		distance++;
	}
	TPLPlate_UnlocateContext(self);

	if (found_pix) {
		*out_distance = distance;
		*out_pix = found_pix;
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TPLList_Common_GetPrevCaretableItemByPix(TPLPlate self, slim_pix in_start_pix, slim_int *out_distance, slim_pix *out_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int distance = 0;
	slim_pix found_pix = slim_pix_nil;
	slim_pix pix;
	slim_int flag;

	if(!in_start_pix){
		return slim_false;
	}

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_Prev(&ctx->fItemList, in_start_pix);
	distance++;
	flag = TPLList_Common_GetUncaretableFlag(self);
	while (pix) {
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		if (!SLIM_FLAG_CK(item, flag)) {
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
			found_pix = pix;
			break;
		}
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
		pix = TPLListItemList_Prev(&ctx->fItemList, pix);
		distance++;
	}
	TPLPlate_UnlocateContext(self);

	if (found_pix) {
		*out_distance = distance;
		*out_pix = found_pix;
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(TPLPlate self, slim_int in_pos, slim_int *out_index, slim_pix *out_pix)
{
	/* Example:
	 *
	 *  [List]                  [in_pos]    [out_index]
	 *  0: item                    0            0
	 *  1: optgroup                1            2
	 *  2:     item                2            3
	 *  3: item                    3            5
	 *  4: optgroup                4           -1 (not found)
	 *  5:     item                5           -1 (not found)
	 */
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_int count_no_optg, count_normal;
	slim_bool found;

	SLIM_ASSERT(in_pos >= 0);
	SLIM_ASSERT(in_pos < TPLList_Common_GetItemNum(self));

	found = slim_false;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	count_normal = -1;
	count_no_optg = -1;
	while (pix){
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		count_normal++;
		if (!SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_OPTGROUP_LABEL)){
			count_no_optg++;
		}
		if (count_no_optg == in_pos){
			found = slim_true;
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
			break;
		}
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);

	if (out_index){
		*out_index = found ? count_normal : -1;
	}
	if (out_pix){
		*out_pix = found ? pix : slim_pix_nil;
	}
	return found;
}

static slim_bool
TPLList_Common_GetItemIndexNormalToWithoutOptGroupLabel(TPLPlate self, slim_int in_pos, slim_int *out_index, slim_pix *out_pix)
{
	/* Example:
	 *
	 *  [List]                  [in_pos]    [out_index]
	 *  0: item                    0            0
	 *  1: optgroup                1           -1 (not found)
	 *  2:     item                2            1
	 *  3: item                    3            2
	 *  4: optgroup                4           -1 (not found)
	 *  5:     item                5            3
	 */
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_int count_normal;
	slim_int count_no_optg;
	slim_bool found;

	SLIM_ASSERT(in_pos >= 0);
	SLIM_ASSERT(in_pos < TPLList_Common_GetItemNum(self));

	found = slim_false;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	count_no_optg = -1;
	count_normal = -1;
	while (pix){
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		count_normal++;
		if (!SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_OPTGROUP_LABEL)) {
			count_no_optg++;
		}
		if (count_normal == in_pos){
			if (!SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_OPTGROUP_LABEL)) {
				found = slim_true;
			}else{
				found = slim_false;
			}
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
			break;
		}
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);

	if (out_index){
		*out_index = found ? count_no_optg : -1;
	}
	if (out_pix){
		*out_pix = found ? pix : slim_pix_nil;
	}
	return found;
}

static slim_bool
TPLList_Common_FindOptGroup(TPLPlate self, slim_opaque in_optgroup, slim_int *out_index, slim_pix *out_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_int index;
	slim_bool found;

	SLIM_ASSERT(in_optgroup != slim_nil);

	found = slim_false;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	index = -1;
	while (pix){
		item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
		index++;
		if (item->fOptGroup == (slim_pix)in_optgroup){
			found = slim_true;
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
			break;
		}
		TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}
	TPLPlate_UnlocateContext(self);

	if (out_index){
		*out_index = found ? index : -1;
	}
	if (out_pix){
		*out_pix = found ? pix : slim_pix_nil;
	}
	return found;
}

static slim_int
TPLList_Common_GetPosByXY(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLListContext *ctx;
	TRect content_r;
	slim_pix pix;
	slim_int item_height, height_sum, pos, found_pos;
	slim_int top_linenum_in_item;

	TPLPlate_GetContentRect(self, &content_r);
	if (in_x < 0 || content_r.fWidth < in_x
		|| in_y < 0 || content_r.fHeight < in_y){
		return -1;
	}

	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	pos = TPLList_Common_GetTopPos(self);
	found_pos = -1;
	height_sum = 0;
	pix = TPLListItemList_Nth(&ctx->fItemList, pos);
	if (TPLList_Common_IsTextFolding(self)) {
		top_linenum_in_item = TPLList_Common_GetTopLine(self) - TPLList_Common_CalcLineByPix(self, TPLList_Common_GetTopPix(self));
		if (TPLList_Common_GetLineInItemByY(self, pix, top_linenum_in_item, in_y) != -1) {
			found_pos = pos;
			goto found;
		}else{
			height_sum += TPLList_Common_GetItemHeightByPix(self, pix) - TPLList_Common_GetHeightOverContentRect(self);
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
			pos++;
		}
	}
	while (pix && height_sum < content_r.fHeight){
			item_height = TPLList_Common_GetItemHeightByPix(self, pix);
		if (height_sum <= in_y && in_y < height_sum + item_height){
			found_pos = pos;
			break;
		}
		pos++;
		height_sum += item_height;
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}

found:
	TPLPlate_UnlockContext(self);
	return found_pos;
}

slim_bool
TPLList_Common_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(in_info->fSize > 0);

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fCharset = in_info->fCharset;
	TPLList_Common_SetFont(self, in_info->fAWSFont);
	ctx->fRows = in_info->fSize;
	if (TPLPlate_IsRTL(self)){
		ctx->fTextAlign = SLIM_STYLE_ENUM_RIGHT;
	}
	TPLPlate_SetMode(ctx->fScrollBar, in_info->fMode);
	SLIM_FLAG_OP(ctx, PLLIST_FLAG_MULTIPLE, in_info->fMultiple);
	TPLPlate_SetParent(ctx->fScrollBar, (TPLPlate)in_info->fAWSPane);
	TPLPlate_UnlocateContext(self);

	TPLPlate_SetContentBackgroundColor(self, in_info->fBackgroundColor);
	TPLPlate_SetContentForegroundColor(self, in_info->fColor);

	return slim_true;
}

void
TPLList_Common_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	out_info->fAWSFont = ctx->fFont;
	out_info->fInputType = ctx->fInputType;
	out_info->fSize = ctx->fItems;
	out_info->fMultiple = TPLList_Common_IsMultiple(self);
	TPLPlate_UnlocateContext(self);
}

slim_bool
TPLList_Common_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	TPLListContext *ctx;
	TAWSControlInfo *info;
	TRect r;
	slim_int index;
	slim_bool done;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	done = slim_false;
	
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SELECTED:
		if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOption.fIndex, slim_nil, &pix)){
			out_value->u.fOption.fSelected = TPLList_Common_IsSelectedItemByPix(self, pix);
			done = slim_true;
		}
		break;
	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOptionText.fIndex, &index, slim_nil)){
			out_value->u.fOptionText.fText = String_NewTS(TPLList_Common_GetItemText(self, index));
			out_value->u.fOptionText.fCharset = ctx->fCharset;
			done = (out_value->u.fOptionText.fText != slim_nil);
		}
		break;
	case SLIM_PAGEINPUT_VALUE_OPTION_LABEL:
		if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOptionLabel.fIndex, &index, slim_nil)){
			out_value->u.fOptionLabel.fLabel = String_NewTS(TPLList_Common_GetItemLabel(self, index));
			out_value->u.fOptionLabel.fCharset = ctx->fCharset;
			done = (out_value->u.fOptionLabel.fLabel != slim_nil);
		}
		break;
	case SLIM_PAGEINPUT_VALUE_OPTGROUP_LABEL:
		if (TPLList_Common_FindOptGroup(self, out_value->u.fOptGroupLabel.fAWSOptGroup, &index, slim_nil)){
			out_value->u.fOptionText.fText = String_NewTS(TPLList_Common_GetItemText(self, index));
			out_value->u.fOptionText.fCharset = ctx->fCharset;
			done = (out_value->u.fOptionText.fText != slim_nil);
		}
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_GetBoundRect(self, &r);
		out_value->u.fSize.fWidth = r.fWidth;
		out_value->u.fSize.fHeight = r.fHeight;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		info = out_value->u.fNaturalSize.fAWSControlInfo;
		TPLList_Common_CalcNaturalSize(self, info->fAWSPane, info->fAWSFont, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		done = slim_true;
		break;
	}
	TPLPlate_UnlockContext(self);
	return done;
}

void
TPLList_Common_SetEditing(TPLPlate self, slim_bool in_edit)
{
	TPLListContext *ctx;
	slim_bool changed, editing;

	PLLIST_DP(("TPLList_Common_SetEditing(): %s", (in_edit ? SLIM_T("On") : SLIM_T("Off"))));

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	editing = SLIM_FLAG_CK(ctx, PLLIST_FLAG_EDITING) ? slim_true : slim_false;
	changed = ((in_edit && !editing) || (!in_edit && editing));
	if (changed){
		if (in_edit){
			SLIM_FLAG_OP(ctx, PLLIST_FLAG_EDITING, slim_true);
			if (TPLList_Common_GetTotalLines(self) > 0
				&& TPLList_Common_GetCaretPos(self) < 0){
				TPLList_Common_SetCaretPos(self, 0, SLIM_DOWN);
			}else{
				if(TPLList_Common_IsDropDownList(self)){
					TPLList_Common_SetCaretPosX(self, TPLList_Common_GetSelectedItemPos(self), slim_true, slim_false, SLIM_DOWN, slim_true);
				}
			}
			TPLList_Common_UpdateScrollBar(self);
		}else{
			SLIM_FLAG_OP(ctx, PLLIST_FLAG_EDITING, slim_false);
		}
		if (!TPLList_Common_IsDropDownList(self)){
			TPLPlate_NotifyEnterControl(self, in_edit);
		}
	}
	TPLPlate_UnlockContext(self);
}

slim_bool
TPLList_Common_IsEditing(TPLPlate self)
{
	TPLListContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLLIST_FLAG_EDITING) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

void
TPLList_Common_SetDropDownList(TPLPlate self, slim_bool in_isdropdown)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLLIST_FLAG_DROPDOWN, in_isdropdown);
	TPLPlate_UnlocateContext(self);
}

slim_bool
TPLList_Common_IsDropDownList(TPLPlate self)
{
	TPLListContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLLIST_FLAG_DROPDOWN) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

slim_bool
TPLList_Common_IsMultiple(TPLPlate self)
{
	TPLListContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLLIST_FLAG_MULTIPLE) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

slim_bool
TPLList_Common_IsTextFolding(TPLPlate self)
{
	TPLGlobal *global;

	global = TPLPlate_GetGlobal(self);
	if (global->fPref.fListControlTextFoldingLimit > 1){
		return slim_true;
	}
	return slim_false;
}

void
TPLList_Common_SetClose(TPLPlate self, slim_bool in_close)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLLIST_FLAG_CLOSING, in_close);
	TPLPlate_UnlocateContext(self);
}

slim_bool
TPLList_Common_IsClosing(TPLPlate self)
{
	TPLListContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLLIST_FLAG_CLOSING) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);
	return ret;
}

void
TPLList_Common_SetOwnerChoice(TPLPlate self, TPLPlate in_choice)
{
	TPLListContext *ctx;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fChoice = in_choice;
	TPLPlate_UnlocateContext(self);
}

TPLPlate
TPLList_Common_GetOwnerChoice(TPLPlate self)
{
	TPLListContext *ctx;
	TPLPlate ret;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = ctx->fChoice;
	TPLPlate_UnlocateContext(self);
	return ret;
}

void
TPLList_Common_SetRows(TPLPlate self, slim_int in_rows)
{
	TPLListContext *ctx;

	ctx = TPLPlate_LocateContext(self);
	ctx->fRows = in_rows;
	TPLPlate_UnlocateContext(self);
}

static slim_int
TPLList_Common_GetRows(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int rows;

	ctx = TPLPlate_LocateContext(self);
	rows = ctx->fRows;
	TPLPlate_UnlocateContext(self);
	return rows;
}

slim_int
TPLList_Common_GetItemNum(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = ctx->fItems;
	TPLPlate_UnlocateContext(self);
	return ret;
}

static slim_int
TPLList_Common_GetItemRangeHeight(TPLPlate self, slim_int in_start, slim_int in_end)
{
	slim_int i, height;

	height = 0;
	for (i = in_start; i <= in_end; i++){
		height += TPLList_Common_GetItemHeight(self, i);
	}
	return height;
}

static slim_int
TPLList_Common_GetMaxItemWidth(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int width;

	ctx = TPLPlate_LocateContext(self);
	width = ctx->fMaxItemWidth;
	TPLPlate_UnlocateContext(self);
	return width;
}

slim_int
TPLList_Common_GetMaxLineHeight(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int height;

	ctx = TPLPlate_LocateContext(self);
	height = ctx->fMaxLineHeight;
	TPLPlate_UnlocateContext(self);
	return height;
}

static void
TPLList_Common_SetMaxItemWidth(TPLPlate self, slim_int in_width)
{
	TPLListContext *ctx;
	ctx = TPLPlate_LocateContext(self);
	ctx->fMaxItemWidth = in_width;
	TPLPlate_UnlocateContext(self);
}

static void
TPLList_Common_SetMaxLineHeight(TPLPlate self, slim_int in_height)
{
	TPLListContext *ctx;
	ctx = TPLPlate_LocateContext(self);
	ctx->fMaxLineHeight = in_height;
	TPLPlate_UnlocateContext(self);
}

static void
TPLList_Common_UpdateMaxItemWidth(TPLPlate self)
{
	TPLListContext *ctx;
	slim_pix pix;
	slim_int width;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	if (ctx->fItems == 0){
		ctx->fMaxItemWidth = PLLIST_DEFAULT_MAX_ITEM_WIDTH;
	}else{
		ctx->fMaxItemWidth = 0;
		pix = TPLListItemList_First(&ctx->fItemList);
		while (pix){
			width = TPLList_Common_GetItemWidthByPix(self, pix);
			if (width > ctx->fMaxItemWidth){
				ctx->fMaxItemWidth = width; 
			}
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
		}
	}

	TPLPlate_UnlocateContext(self);
}

static void
TPLList_Common_UpdateMaxLineHeight(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int i, items, height;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	if (ctx->fItems == 0){
		ctx->fMaxLineHeight = PLLIST_DEFAULT_MAX_LINE_HEIGHT;
	}else{
		ctx->fMaxLineHeight = 0;
		items = TPLList_Common_GetItemNum(self);
		for (i = 0; i < items; i++){
			height = TPLList_Common_GetItemHeight(self, i);
			if (height >= 0){
				if (height > ctx->fMaxLineHeight){
					ctx->fMaxLineHeight = height;
				}
			}
		}
	}
	TPLPlate_UnlocateContext(self);
}

static void
TPLList_Common_UpdateMaxItemSize(TPLPlate self)
{
	TPLList_Common_UpdateMaxItemWidth(self);
	TPLList_Common_UpdateMaxLineHeight(self);
}

TAWSFont
TPLList_Common_GetItemFont(TPLPlate self, slim_int in_pos)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	TAWSFont ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(in_pos >= -1);
	SLIM_ASSERT(in_pos < TPLList_Common_GetItemNum(self));

	ret = slim_nil;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	if (in_pos >= 0){
		pix = TPLList_Common_GetItemPix(self, in_pos);
		if (pix != slim_pix_nil) {
			item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
			ret = item->fFont;
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
		}
	}
	TPLPlate_UnlocateContext(self);
	return ret;
}

static void
TPLList_Common_SetItemFont(TPLPlate self, TAWSFont in_font, slim_int in_pos)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_int width, height;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(in_pos >= -1);
	SLIM_ASSERT(in_pos < TPLList_Common_GetItemNum(self));

	if (in_pos >= 0){
		pix = TPLList_Common_GetItemPix(self, in_pos);
		if (pix != slim_pix_nil) {
			ctx = (TPLListContext *)TPLPlate_LocateContext(self);
			item = TPLListItemList_LocateItem(&ctx->fItemList, pix);
			item->fFont = in_font;
			width = TPLList_Common_CalcItemWidth(self, item);
			height = TPLList_Common_CalcItemLineHeight(self, item);
			TPLList_Common_SetItemWidthByPix(self, width, pix);
			TPLList_Common_SetItemHeightByPix(self, height, pix);
			TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
			TPLPlate_UnlocateContext(self);
		}
	}
}

static slim_pix
TPLList_Common_GetItemOptGroup(TPLPlate self, slim_int in_item_pos)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix ret, pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(in_item_pos >= -1);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));

	ret = slim_nil;
	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	if (in_item_pos >= 0){
		pix = TPLList_Common_GetItemPix(self, in_item_pos);
		if (pix != slim_pix_nil){
			item = TPLListItemList_LockItem(&ctx->fItemList, pix);
			ret = (slim_pix)item->fOptGroup;
			SLIM_ASSERT(ret == slim_pix_nil || ret == pix);
			TPLListItemList_UnlockItem(&ctx->fItemList, pix);
		}
	}
	TPLPlate_UnlocateContext(self);
	return ret;
}

/* -- caret movement */

void
TPLList_Common_SetTopLine(TPLPlate self, slim_int in_top_line)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fTopLine = in_top_line;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLList_Common_GetTopLine(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int line;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	line = ctx->fTopLine;
	TPLPlate_UnlocateContext(self);

	return line;
}

void
TPLList_Common_SetTopPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fTopPix = in_pix;
	TPLPlate_UnlocateContext(self);
}

slim_pix
TPLList_Common_GetTopPix(TPLPlate self)
{
	TPLListContext *ctx;
	slim_pix ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = ctx->fTopPix;
	TPLPlate_UnlocateContext(self);

	return ret;
}

void
TPLList_Common_SetTopPos(TPLPlate self, slim_int in_toppos)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fTopPos = in_toppos;
	ctx->fTopPix = TPLList_Common_GetItemPix(self, in_toppos);
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLList_Common_GetTopPos(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ret = ctx->fTopPos;
	TPLPlate_UnlocateContext(self);

	return ret;
}

static void
TPLList_Common_SetCaretPix(TPLPlate self, slim_pix in_pix)
{
	TPLListContext *ctx;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fCaretPix = in_pix;
	TPLPlate_UnlocateContext(self);
}

static slim_pix
TPLList_Common_GetCaretPix(TPLPlate self)
{
	TPLListContext *ctx;
	slim_pix pix;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pix = ctx->fCaretPix;
	TPLPlate_UnlocateContext(self);

	return pix;
}

slim_int
TPLList_Common_GetCaretPos(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int caret_pos;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	caret_pos = ctx->fCaretPos;
	TPLPlate_UnlocateContext(self);

	return caret_pos;
}

static void
TPLList_Common_ClearCaretPos(TPLPlate self)
{
	TPLListContext *ctx;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	ctx->fCaretPos = -1;
	TPLList_Common_SetCaretPix(self, slim_pix_nil);
	TPLList_Common_SetTopPos(self, 0);
	TPLPlate_UnlockContext(self);
}

static void
TPLList_Common_SetTopByCaret(TPLPlate self, slim_pix in_caret_pix, slim_int in_caret_pos)
{
	TPLListContext *ctx;
	slim_int topline, toppos, caret_line;
	slim_int max_height, under_caret_height;
	TRect content_r;
	slim_pix pix;

	/* get size */
	TPLPlate_GetContentRect(self, &content_r);
	max_height = content_r.fHeight;

	/* get toppos */
	toppos = TPLList_Common_GetTopPos(self);
	SLIM_ASSERT(toppos >= 0);

	/* get topline */
	topline = TPLList_Common_GetTopLine(self);
	SLIM_ASSERT(topline >= 0);

	caret_line = TPLList_Common_CalcLineByPix(self, in_caret_pix);
	if (caret_line < topline){
		/* topline must go up */
		topline = caret_line;
		TPLList_Common_SetTopLine(self, topline);
		toppos = in_caret_pos;
		TPLList_Common_SetTopPos(self, toppos);

		ctx = (TPLListContext *)TPLPlate_LocateContext(self);
		under_caret_height = 0;
		pix = ctx->fTopPix;
		while (pix != slim_pix_nil){
			under_caret_height += TPLList_Common_GetItemHeightByPix(self, pix);
			if (under_caret_height >= max_height){
				TPLPlate_UnlocateContext(self);
				return;
			}
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
		}
		TPLPlate_UnlocateContext(self);

		topline = TPLList_Common_GetLowestScrollTopLine(self);
		TPLList_Common_SetTopLine(self, 0);
		TPLList_Common_SetTopPos(self, 0);
	}else{
		if (TPLList_Common_GetItemRangeHeight(self, toppos, in_caret_pos) > max_height){
			/* topline must go down */
			topline = TPLList_Common_GetScrollTopLine(self, TPLList_Common_TransLineToPix(self, caret_line));
			TPLList_Common_SetTopLine(self, topline);
			TPLList_Common_SetTopPos(self, TPLList_Common_TransLineToPos(self, topline));
		}
	}
}

/**
 * Get top line in case of that scroll bar is on the bottom of list.
 *
 * @retval  Top line in case of that scroll bar is on the bottom of list.
 */
static slim_int
TPLList_Common_GetLowestScrollTopLine(TPLPlate self)
{
	slim_pix pix;
	TPLListContext *ctx;
	slim_int line;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	pix = TPLListItemList_Last(&ctx->fItemList);
	line = TPLList_Common_GetScrollTopLine(self, pix);
	TPLPlate_UnlockContext(self);

	return line;
}

/**
 * Get top line in case of that the bottom pix is specified.
 *
 * @param  in_bottom_pix  bottom pix
 * 
 * @retval  top line
 */
static slim_int
TPLList_Common_GetScrollTopLine(TPLPlate self, slim_pix in_bottom_pix)
{
	TPLListContext *ctx;
	slim_int height_sum, topline, max_height;
	TRect content_r;
	slim_pix pix;

	SLIM_ASSERT(in_bottom_pix != slim_pix_nil);

	topline = 0;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	TPLPlate_GetContentRect(self, &content_r);
	max_height = content_r.fHeight;

	pix = in_bottom_pix;
	height_sum = 0;
	if (TPLList_Common_GetItemHeightByPix(self, in_bottom_pix) > max_height){
		topline = TPLList_Common_CalcLineByPix(self, pix);
	}else{
	  while(pix != slim_pix_nil){
		  height_sum += TPLList_Common_GetItemHeightByPix(self, pix);
		  if (height_sum >= max_height){	/* pix is top pix */
			  slim_int line_in_item;
  
			  line_in_item = TPLList_Common_GetLineInItemByY(self, pix, 0, height_sum - max_height);
			  topline = TPLList_Common_CalcLineByPix(self, pix) + line_in_item;
			  break;
		  }
		  pix = TPLListItemList_Prev(&ctx->fItemList, pix);
	  }
	}
	TPLPlate_UnlockContext(self);

	return topline;
}

/**
 * Set caret position
 *
 * @param  in_caret_pos[in]  new caret position
 * @param  in_recalc[in]  slim_true  If new caret position(in_caret_pos) is same with current caret position, Recalculate fTopPos and fTopLine.
 *                        slim_false  If new caret position(in_caret_pos) is same with current caret position, Don't recalculate fTopPos and fTopLine.
 * @param  in_nocaret_scroll[in]  slim_true  If next caretable item is not found, scroll to top or last accoding to direction(in_direction).
 *                                slim_false  If next caretable item is not found, don't scroll.
 * @param  in_direction[in]  If new caret position(in_caret_pos) is not caretable item, direction is used to search next caretable item.
 * @param  in_need_update_top[in]  slim_true  update top line/position
 *                                 slm_false  don't update top line/position
 *
 * @retval  new caret position. If in_caret_pos is not caretable item, This value may not be in_caret_pos.
 */
static slim_int
TPLList_Common_SetCaretPosX(TPLPlate self, slim_int in_caret_pos, slim_bool in_recalc, slim_bool in_nocaret_scroll, slim_int in_direction, slim_bool in_need_update_top)
{
	TPLListContext *ctx;
	slim_pix pix;
	slim_int caret_pos;
	slim_bool can_caret;
	slim_pix caret_pix;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	if (in_caret_pos >= TPLList_Common_GetItemNum(self)){
		goto escape;
	}
	if (in_direction != SLIM_DOWN && in_direction != SLIM_UP){
		goto escape;
	}
	caret_pos = TPLList_Common_GetCaretPos(self);
	if (!in_recalc && (caret_pos == in_caret_pos)){
		goto escape;
	}

	/* clear top */
	if (TPLList_Common_GetTopPos(self) < 0){
		TPLList_Common_SetTopPos(self, 0);
	}
	if (TPLList_Common_GetTopLine(self) < 0){
		TPLList_Common_SetTopLine(self, 0);
	}

	/* clear caret */
	if (in_caret_pos < 0){
		SLIM_ASSERT(in_caret_pos == -1);
		TPLList_Common_ClearCaretPos(self);
		goto escape;
	}
	
	/* set caret */
	pix = TPLList_Common_GetItemPix(self, in_caret_pos);
	can_caret = TPLList_Common_IsCaretableItemByPix(self, pix);
	if (can_caret) {
		ctx->fCaretPos = in_caret_pos;
		TPLList_Common_SetCaretPix(self, pix);
		if(in_need_update_top){
			TPLList_Common_SetTopByCaret(self, pix, ctx->fCaretPos);
		}
	} else {
		slim_int distance = 0;

		if (in_direction == SLIM_DOWN) {
			if (TPLList_Common_GetNextCaretableItemByPix(self, pix, &distance, &caret_pix)) {
				ctx->fCaretPos = in_caret_pos + distance;
				TPLList_Common_SetCaretPix(self, caret_pix);
				if(in_need_update_top){
					TPLList_Common_SetTopByCaret(self, caret_pix, ctx->fCaretPos);
				}
			}else{
				if(in_nocaret_scroll && in_need_update_top){
					/* scroll to last of list */
					slim_int topline;

					topline = TPLList_Common_GetLowestScrollTopLine(self);
					TPLList_Common_SetTopLine(self, topline);
					TPLList_Common_SetTopPos(self, TPLList_Common_TransLineToPos(self, topline));
				}
			}
		} else if (in_direction == SLIM_UP) {
			if (TPLList_Common_GetPrevCaretableItemByPix(self, pix, &distance, &caret_pix)) {
				ctx->fCaretPos = in_caret_pos - distance;
				TPLList_Common_SetCaretPix(self, caret_pix);
				if(in_need_update_top){
					TPLList_Common_SetTopByCaret(self, caret_pix, ctx->fCaretPos);
				}
			}else{
				if(in_nocaret_scroll && in_need_update_top){
					/* scroll to top of list */
					TPLList_Common_SetTopLine(self, 0);
					TPLList_Common_SetTopPos(self, 0);
				}
			}
		} else {
			SLIM_ASSERT(slim_false);
			goto escape;
		}
	}

escape:
	caret_pos = ctx->fCaretPos;
	TPLPlate_UnlockContext(self);

	if (caret_pos >= 0 && TPLList_Common_IsEditing(self)){
		TPLPlate_NotifyControlUpdateFocusProc(self);
	}
	return caret_pos;
}

slim_int
TPLList_Common_SetCaretPos(TPLPlate self, slim_int in_pos, slim_int in_direction)
{
	return TPLList_Common_SetCaretPosX(self, in_pos, slim_false, slim_false, in_direction, slim_true);
}

static void
TPLList_Common_SetCaretPosByResize(TPLPlate self)
{
	TPLList_Common_SetTopLine(self, 0);
	TPLList_Common_SetTopPos(self, 0);
	TPLList_Common_SetCaretPosX(self, TPLList_Common_GetCaretPos(self), slim_true, slim_false, SLIM_UP, slim_true);
	TPLList_Common_UpdateScrollBar(self);
}

static slim_bool
TPLList_Common_UpCaret(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	slim_int cur_pos, next_pos, item_num;

	ret = slim_false;
	cur_pos = TPLList_Common_GetCaretPos(self);
	item_num = TPLList_Common_GetItemNum(self);

	if (TPLList_Common_IsEditing(self) && item_num > 0){
		if (cur_pos < 0){
			/* even if the caretable item don't exist, scroll may move. */
			SLIM_ASSERT(cur_pos == -1);
			TPLList_Common_SetCaretPosX(self, 0, slim_false, slim_true, SLIM_UP, slim_true);
			ret = slim_true;
		}else{
			next_pos = cur_pos - 1;
			if (next_pos >= 0){
				TPLList_Common_SetCaretPosX(self, next_pos, slim_false, slim_true, SLIM_UP, slim_true);
				ret = slim_true;
			}else{
				/* scroll only, don't move caret */
				SLIM_ASSERT(next_pos == -1);
				if(TPLList_Common_CanScrollUp(self)){
					TPLList_Common_SetCaretPosX(self, 0, slim_true, slim_true, SLIM_UP, slim_true);
					ret = slim_true;
				}
			}
		}
	}
	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	return ret;
}

static slim_bool
TPLList_Common_DownCaret(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	slim_int cur_pos, next_pos, item_num;

	ret = slim_false;
	cur_pos = TPLList_Common_GetCaretPos(self);
	item_num = TPLList_Common_GetItemNum(self);

	if (TPLList_Common_IsEditing(self) && item_num > 0){
		if (cur_pos < 0){
			/* even if the caretable item don't exist, scroll may move. */
			SLIM_ASSERT(cur_pos == -1);
			TPLList_Common_SetCaretPosX(self, 0, slim_false, slim_true, SLIM_DOWN, slim_true);
			ret = slim_true;
		}else{
			next_pos = cur_pos + 1;
			if (next_pos < item_num){
				TPLList_Common_SetCaretPosX(self, next_pos, slim_false, slim_true, SLIM_DOWN, slim_true);
				ret = slim_true;
			}else{
				/* scroll only, don't move caret */
				SLIM_ASSERT(next_pos == item_num);
				if(TPLList_Common_CanScrollDown(self)){
					TPLList_Common_SetCaretPosX(self, item_num - 1, slim_true, slim_true, SLIM_DOWN, slim_true);
					ret = slim_true;
				}
			}
		}
	}
	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	return ret;
}

/* -- item selection */

static slim_int
TPLList_Common_SetFirstSelectableItem(TPLPlate self)
{
	TPLListContext *ctx;
	slim_pix pix;
	slim_int pos;
	slim_int found_pos;

	found_pos = -1;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	ctx->fSelectedPix = slim_pix_nil;
	pos = 0;
	pix = TPLListItemList_First(&ctx->fItemList);
	while (pix){
		if (TPLList_Common_IsSelectableItemByPix(self, pix)){
			found_pos = pos;
			TPLList_Common_SetItemSelectedByPix(self, pix, slim_true, slim_false);
			break;
		}
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
		pos++;
	}

	TPLPlate_UnlockContext(self);

	return found_pos;
}

void
TPLList_Common_GetFirstSelectedFlagItem(TPLPlate self, slim_int *out_pos, slim_pix *out_pix)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int pos;
	slim_pix pix;
	slim_int found_pos;
	slim_pix found_pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	pix = TPLListItemList_First(&ctx->fItemList);
	pos = 0;
	found_pix = slim_pix_nil;
	found_pos = -1;
	while (pix){
		item = TPLListItemList_LockItem(&ctx->fItemList, pix);
		if (SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_SELECTED)){
			TPLListItemList_UnlockItem(&ctx->fItemList, pix);
			found_pix = pix;
			found_pos = pos;
			break;
		}
		TPLListItemList_UnlockItem(&ctx->fItemList, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
		pos++;
	}

	if (out_pos){
		*out_pos = found_pos;
	}
	if (out_pix){
		*out_pix = found_pix;
	}

	TPLPlate_UnlockContext(self);
}

slim_int
TPLList_Common_GetSelectedItemPos(TPLPlate self)
{
	TPLListContext *ctx;
	slim_int selected_pos;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	if (TPLList_Common_IsMultiple(self)){
		TPLList_Common_GetFirstSelectedFlagItem(self, &selected_pos, slim_nil);
	}else{
		ctx = (TPLListContext *)TPLPlate_LocateContext(self);
		selected_pos = TPLList_Common_TransPixToPos(self, ctx->fSelectedPix);
		TPLPlate_UnlocateContext(self);
	}
	return selected_pos;
}

slim_pix
TPLList_Common_GetSelectedItemPixForSingle(TPLPlate self)
{
	TPLListContext *ctx;
	slim_pix selected_pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(!TPLList_Common_IsMultiple(self));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	selected_pix = ctx->fSelectedPix;
	TPLPlate_UnlocateContext(self);
	return selected_pix;
}

slim_bool
TPLList_Common_SetItemSelected(TPLPlate self, slim_int in_item_pos, slim_bool in_select, slim_bool in_need_notify)
{
	return TPLList_Common_SetItemSelectedByPix(self, TPLList_Common_GetItemPix(self, in_item_pos), in_select, in_need_notify);
}

static slim_bool
TPLList_Common_SetItemSelectedByPix(TPLPlate self, slim_pix in_pix, slim_bool in_select, slim_bool in_need_notify)
{
	if (TPLList_Common_IsMultiple(self)){
		return TPLList_Common_SetItemSelectedByPixForMultiple(self, in_pix, in_select, in_need_notify);
	}else{
		return TPLList_Common_SetItemSelectedByPixForSingle(self, in_pix, in_select, in_need_notify);
	}
}

static slim_bool
TPLList_Common_SetItemSelectedByPixForMultiple(TPLPlate self, slim_pix in_pix, slim_bool in_select, slim_bool in_need_notify)
{
	SLIM_ASSERT(TPLList_Common_IsMultiple(self));

	if (in_select){
		TPLList_Common_SetItemFlag(self, in_pix, PLLIST_ITEMFLAG_SELECTED);
		if (in_need_notify){
			TPLList_Common_NotifyOnPick(self, in_pix);
		}
		return slim_true;
	}else{
		TPLList_Common_UnsetItemFlag(self, in_pix, PLLIST_ITEMFLAG_SELECTED);
		if (in_need_notify){
			TPLList_Common_NotifyOnPick(self, in_pix);
		}
		return slim_false;
	}
}

static slim_bool
TPLList_Common_SetItemSelectedByPixForSingle(TPLPlate self, slim_pix in_pix, slim_bool in_select, slim_bool in_need_notify)
{
	TPLListContext *ctx;
	slim_pix selected_pix;
	slim_int ret;

	SLIM_ASSERT(!TPLList_Common_IsMultiple(self));

	ret = slim_true;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	selected_pix = TPLList_Common_GetSelectedItemPixForSingle(self);

	if (in_select){
		if (selected_pix){
			TPLList_Common_UnsetItemFlag(self, selected_pix, PLLIST_ITEMFLAG_SELECTED);
		}
		TPLList_Common_SetItemFlag(self, in_pix, PLLIST_ITEMFLAG_SELECTED);
		ctx->fSelectedPix = in_pix;
		if (in_need_notify){
			TPLList_Common_NotifyOnPick(self, in_pix);
		}
		ret = slim_true;
	}else{
		TPLList_Common_UnsetItemFlag(self, in_pix, PLLIST_ITEMFLAG_SELECTED);
		if (selected_pix == in_pix){
			ctx->fSelectedPix = slim_pix_nil;
		}
		ret = slim_false;
	}
	TPLPlate_UnlockContext(self);
	return ret;
}

static slim_bool
TPLList_Common_ToggleItemSelectedForMultiple(TPLPlate self, slim_int in_item_pos, slim_bool in_need_notify)
{
	slim_pix pix;
	slim_bool select;
	slim_int flag;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(in_item_pos >= -1);
	SLIM_ASSERT(in_item_pos < TPLList_Common_GetItemNum(self));
	SLIM_ASSERT(TPLList_Common_IsMultiple(self));

	if (in_item_pos != -1){
		pix = TPLList_Common_GetItemPix(self, in_item_pos);
		if (pix != slim_pix_nil) {
			if (TPLList_Common_IsSelectableItemByPix(self, pix)){
				flag = TPLList_Common_GetItemAllFlagsByPix(self, pix);
				select = !(flag & PLLIST_ITEMFLAG_SELECTED) ? slim_true : slim_false;
				TPLList_Common_SetItemSelectedByPix(self, pix, select, in_need_notify);
				return slim_true;
			}
		}
	}
	return slim_false;
}

static slim_bool
TPLList_Common_IsSelectedItemByPix(TPLPlate self, slim_pix in_pix)
{
	slim_bool ret;
	slim_int flag;

	ret = slim_false;
	if (in_pix != slim_pix_nil){
		flag = TPLList_Common_GetItemAllFlagsByPix(self, in_pix); 
		ret = (flag & PLLIST_ITEMFLAG_SELECTED) ? (slim_true) : (slim_false);
	}
	return ret;
}

/* -- list item management */

static slim_pix
TPLList_Common_FindInsertPos(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_bool in_optgroup, slim_int *out_type, slim_int *out_index)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_int length;
	slim_int index;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	index = -1;
	pix = slim_pix_nil;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	length = TPLListItemList_Length(&ctx->fItemList);
	if (length > 0){
		if (in_next_info->fOptGroupPix != slim_pix_nil){
			/* insert before in_next_info->fOptGroupPix */
			pix = TPLListItemList_First(&ctx->fItemList);
			index = -1;
			while (pix){
				index++;
				item = TPLListItemList_LockItem(&ctx->fItemList, pix);
				if (item->fOptGroup == (slim_pix)in_next_info->fAWSOptGroup){
					SLIM_ASSERT(item->fPageInputPix == in_next_info->fOptGroupPix);
					TPLListItemList_UnlockItem(&ctx->fItemList, pix);
					break;
				}
				TPLListItemList_UnlockItem(&ctx->fItemList, pix);
				pix = TPLListItemList_Next(&ctx->fItemList, pix);
			}
		}else if (in_next_info->fOptionIsDescendantOfParent){
			/* insert before in_next_info->fOptionPix */
			pix = TPLListItemList_First(&ctx->fItemList);
			index = -1;
			while (pix){
				index++;
				item = TPLListItemList_LockItem(&ctx->fItemList, pix);
				if (item->fPageInputPix == in_next_info->fOptionPix){
					TPLListItemList_UnlockItem(&ctx->fItemList, pix);
					break;
				}
				TPLListItemList_UnlockItem(&ctx->fItemList, pix);
				pix = TPLListItemList_Next(&ctx->fItemList, pix);
			}
		}else{
			/* append last */
			index = length;
		}
	}
	TPLPlate_UnlockContext(self);
	if (index == -1){
		index = length;
	}
	if (out_type){
		if (in_optgroup){
			*out_type = PLLIST_ITEMFLAG_OPTGROUP_LABEL;
		}else{
			*out_type = (in_info->fAWSOptGroup != slim_nil) ? PLLIST_ITEMFLAG_OPTGROUP_ITEM : PLLIST_ITEMFLAG_NORMAL;
		}
	}
	if (out_index){
		*out_index = index;
	}
	return pix;
}

static slim_int
TPLList_Common_CalcItemWidth(TPLPlate self, TPLListItem *in_item)
{
	TPLListContext *ctx;
	slim_int width;
	slim_int item_padding[SLIM_STYLE_EDGES];
	slim_char *str;

	if (in_item->fText){
		ctx = (TPLListContext *)TPLPlate_LockContext(self);
		str = TString_Lock(in_item->fText);
		width = TPLPlate_GetCharsWidth(TPLPlate_GetParent(self), in_item->fFont, str, slim_strlen(str), ctx->fCharset);
		TString_Unlock(in_item->fText);
		TPLPlate_UnlockContext(self);
	}else{
		width = 0;
	}

	width += TPLListItem_Common_GetTextIndent(in_item);
	TPLList_Common_GetItemPadding(self, item_padding);
	width += item_padding[SLIM_STYLE_LEFT] + item_padding[SLIM_STYLE_RIGHT];
	if (SLIM_FLAG_CK(in_item, PLLIST_ITEMFLAG_OPTGROUP_LABEL)) {
		width ++;	/* Ugh!: 1 means poor man's bold style offset */
	}
	return width;
}

static slim_int
TPLList_Common_CalcItemLineHeight(TPLPlate self, TPLListItem *in_item)
{
	slim_int font_h, height;
	slim_int item_padding[SLIM_STYLE_EDGES];

	font_h = TPLList_Common_GetFontHeight(self, TPLPlate_GetParent(self), in_item->fFont);
	TPLList_Common_GetItemPadding(self, item_padding);
	height = font_h + item_padding[SLIM_STYLE_TOP] + item_padding[SLIM_STYLE_BOTTOM];

	return height;
}

static slim_bool
TPLList_Common_SetItemValueX(TPLPlate self, TPLListItem *out_item, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_int in_type, slim_bool *out_needselect, slim_bool in_is_opt)
{
	slim_bool ret;
	slim_int optg_index, flag;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	out_item->fText = slim_nil;
	out_item->fLabel = slim_nil;
	out_item->fFlag = PLLIST_ITEMFLAG_NONE;
	out_item->fFont = slim_nil;
	out_item->fPageInputPix = slim_pix_nil;
	out_item->fOptGroup = slim_pix_nil;

	ret = slim_true;
	*out_needselect = slim_false;
	SLIM_FLAG_OP(out_item, in_type, slim_true);
	if (TPLList_Common_IsMultiple(self)){
		if (in_info->fSelected){
			SLIM_FLAG_OP(out_item, PLLIST_ITEMFLAG_SELECTED, slim_true);
		}
	}else{
		if (in_info->fSelected){
			*out_needselect = slim_true;
		}
		if (!in_info->fDisabled && TPLList_Common_GetSelectedItemPos(self) == -1){
			*out_needselect = slim_true;
		}
	}
	if (in_info->fDisabled){
		SLIM_FLAG_OP(out_item, PLLIST_ITEMFLAG_DISABLED, slim_true);
	}
	if (in_info->fAWSOptGroup != slim_nil){
		if (TPLList_Common_FindOptGroup(self, in_info->fAWSOptGroup, &optg_index, slim_nil)){
			flag = TPLList_Common_GetItemAllFlags(self, optg_index);
			if (flag != -1 && flag & PLLIST_ITEMFLAG_DISABLED){
				SLIM_FLAG_OP(out_item, PLLIST_ITEMFLAG_DISABLED, slim_true);	/* inherit optgroup's disabled state */
			}
		}
	}
	out_item->fFont = in_info->fAWSFont;
	out_item->fPageInputPix = in_info->fPageInputPix;
	if (in_is_opt && in_info->fLabel){
		out_item->fText = String_NewTS(in_info->fLabel);
	}else if (in_info->fCDATA){
		out_item->fText = String_NewTS(in_info->fCDATA);
	}else{
		out_item->fText = String_NewSS(SLIM_T(""), 0);
	}
	if (out_item->fText == slim_nil){
		ret = slim_false;
	}
	if (in_info->fLabel) {
		out_item->fLabel = String_NewTS(in_info->fLabel);
	} else {
		out_item->fLabel = String_NewSS(SLIM_T(""), 0);
	}
	if (out_item->fLabel == slim_nil) {
		if (out_item->fText != slim_nil) {
			TString_Delete(out_item->fText);
		}
		ret = slim_false;
	}
	if (!TPLListItem_Common_NewLineInfo(out_item)){
		if (out_item->fText != slim_nil) {
			TString_Delete(out_item->fText);
			out_item->fText = slim_nil;
		}
		if (out_item->fLabel != slim_nil) {
			TString_Delete(out_item->fLabel);
			out_item->fLabel = slim_nil;
		}
		ret = slim_false;
	}
	out_item->fColor = in_info->fColor;

	return ret;
}

static slim_bool
TPLList_Common_SetItemValue(TPLPlate self, TPLListItem *out_item, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_int in_type, slim_bool *out_needselect)
{
	return TPLList_Common_SetItemValueX(self, out_item , in_info, in_next_info, in_type, out_needselect, slim_false);
}

static slim_bool
TPLList_Common_SetOptGroupValue(TPLPlate self, TPLListItem *out_item, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_int in_type, slim_bool *out_needselect)
{
	return TPLList_Common_SetItemValueX(self, out_item , in_info, in_next_info, in_type, out_needselect, slim_true);
}

static slim_bool
TPLList_Common_InsertItem(TPLPlate self, TPLListItem *in_item, slim_pix in_insert_pix, slim_pix *out_pix)
{
	TPLListContext *ctx;
	slim_bool ret;

	ret = slim_true;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	*out_pix = TPLListItemList_InsertBefore(&ctx->fItemList, in_insert_pix, in_item);
	if (*out_pix){
		ctx->fItems += 1;
	}else{
		ret = slim_false;
	}
	TPLPlate_UnlockContext(self);
	return ret;
}

slim_bool
TPLList_Common_AddItem(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_bool *out_needselect, slim_int *out_index)
{
	TPLListItem item;
	slim_pix insert_pix, pix;
	slim_bool ret;
	slim_int width, height, type, index;
	slim_int selected_pos;
	TRect content_rect;

	insert_pix = TPLList_Common_FindInsertPos(self, in_info, in_next_info, slim_false, &type, &index);
	SLIM_ASSERT(type == PLLIST_ITEMFLAG_NORMAL || type == PLLIST_ITEMFLAG_OPTGROUP_ITEM);

	pix = slim_pix_nil;
	ret = TPLList_Common_SetItemValue(self, &item, in_info, in_next_info, type, out_needselect);
	ret = ret && TPLList_Common_InsertItem(self, &item, insert_pix, &pix);
	if (!ret){
		if (item.fText){
			TString_Delete(item.fText);
			item.fText = slim_nil;
		}
		if (item.fLabel){
			TString_Delete(item.fLabel);
			item.fLabel = slim_nil;
		}
		if (item.fLineInfo){
			TPLListItem_Common_DeleteLineInfo(&item);
		}
		goto escape;
	}

	/* set width / height */
	width = TPLList_Common_CalcItemWidth(self, &item);
	height = TPLList_Common_CalcItemLineHeight(self, &item);

	TPLList_Common_SetItemWidthByPix(self, width, pix);
	TPLList_Common_SetItemHeightByPix(self, height, pix);

	if(TPLList_Common_GetItemNum(self) == 1 || width > TPLList_Common_GetMaxItemWidth(self)){
		TPLList_Common_SetMaxItemWidth(self, width);
	}
	if(TPLList_Common_GetItemNum(self) == 1 || height > TPLList_Common_GetMaxLineHeight(self)){
		TPLList_Common_SetMaxLineHeight(self, height);
	}

	/* update selected item */
	if (!TPLList_Common_IsMultiple(self)){
		if (in_info->fSelected || (TPLList_Common_GetSelectedItemPos(self) < 0 && !in_info->fDisabled)){
			TPLList_Common_SetItemSelectedByPixForSingle(self, pix, slim_true, slim_false);
		}
	}

	/* update caret */
	TPLList_Common_ClearCaretPos(self);
	selected_pos = TPLList_Common_GetSelectedItemPos(self);
	if(TPLList_Common_IsDropDownList(self) && !TPLList_Common_IsEditing(self)){
		/* need not to update top position/row */
		TPLList_Common_SetCaretPosX(self, selected_pos, slim_false, slim_false, SLIM_DOWN, slim_false);
	}else{
		TPLList_Common_SetCaretPos(self, selected_pos, SLIM_DOWN);
	}

	TPLList_Common_UpdateScrollBar(self);
	*out_index = index;

	TPLPlate_GetContentRect(self, &content_rect);
	if (TPLList_Common_IsTextFolding(self)){
		TPLList_Common_ReformatItemText(self, pix, content_rect.fWidth);
	}
escape:
	return ret;
}

static slim_int
TPLList_Common_CalcCaretPos(TPLPlate self, slim_int in_index, slim_int in_caret_pos)
{
	slim_int ret;

	ret = in_caret_pos;
	if (in_index <= in_caret_pos){
		if (TPLList_Common_GetItemNum(self) == 0){
			ret = -1;
		}else{
			ret --;
			if (ret < 0) {
				ret = 0;
			}
		}
	}
	return ret;
}

slim_bool
TPLList_Common_RemoveItem(TPLPlate self, slim_pix in_option_pix, slim_int in_index)
{
	TPLListContext *ctx;
	TPLListItem *item;
	slim_pix pix;
	slim_bool needselect;
	slim_int new_caret_pos;
	slim_int width;
	slim_int height;
	width = -1;
	height = -1;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (ctx->fItems > 0){
		needselect = slim_false;
		pix = TPLListItemList_First(&ctx->fItemList);
		while (pix){
			item = TPLListItemList_LockItem(&ctx->fItemList, pix);
			if (item->fPageInputPix == in_option_pix){
				width = TPLList_Common_CalcItemWidth(self, item);
				height = TPLList_Common_CalcItemLineHeight(self, item);
				if (item->fText){
					TString_Delete(item->fText);
					item->fText = slim_nil;
				}
				if (item->fLabel){
					TString_Delete(item->fLabel);
					item->fLabel = slim_nil;
				}
				if (item->fLineInfo){
					TPLListItem_Common_DeleteLineInfo(item);
				}
				if (SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_SELECTED)){
					ctx->fSelectedPix = slim_nil;
					needselect = TPLList_Common_IsDropDownList(self);
				}
				TPLListItemList_UnlockItem(&ctx->fItemList, pix);
				TPLListItemList_Remove(&ctx->fItemList, pix);
				ctx->fItems--;
				break;
			}
			TPLListItemList_UnlockItem(&ctx->fItemList, pix);
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
		}

		new_caret_pos = TPLList_Common_CalcCaretPos(self, in_index, ctx->fCaretPos);
		/* need not to update top position/row */
		TPLList_Common_SetCaretPosX(self, new_caret_pos, slim_false, slim_false, SLIM_DOWN, slim_false);
		
		if (ctx->fItems >= 0){
			TPLList_Common_SetTopPos(self, 0);
		}
		if (needselect){
			slim_int pos;
			pos = TPLList_Common_SetFirstSelectableItem(self);
			if (pos < 0){
				TPLList_Common_ClearCaretPos(self);
			}else{
				TPLList_Common_SetCaretPos(self, pos, SLIM_DOWN);
			}
		}
	}

	/* update max width & height */
	if (TPLList_Common_GetItemNum(self) == 0){
		TPLList_Common_SetMaxItemWidth(self, PLLIST_DEFAULT_MAX_ITEM_WIDTH);
		TPLList_Common_SetMaxLineHeight(self, PLLIST_DEFAULT_MAX_LINE_HEIGHT);
	}else{
		if (width >= TPLList_Common_GetMaxItemWidth(self)){
			TPLList_Common_UpdateMaxItemWidth(self);
		}
		if(height >= TPLList_Common_GetMaxLineHeight(self)){
			TPLList_Common_UpdateMaxLineHeight(self);
		}
	}
	TPLPlate_UnlockContext(self);

	TPLList_Common_UpdateScrollBar(self);
	return slim_true;
}

slim_bool
TPLList_Common_AddOptGroup(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup)
{
	TPLListContext *ctx;
	TPLListItem item, *pitem;
	slim_pix insert_pix, pix;
	slim_bool ret, dummy;
	slim_int type, width, height;
	slim_int selected_pos;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	insert_pix = TPLList_Common_FindInsertPos(self, in_info, in_next_info, slim_true, &type, slim_nil);
	SLIM_ASSERT(type == PLLIST_ITEMFLAG_OPTGROUP_LABEL);

	pix = slim_pix_nil;
	ret = TPLList_Common_SetOptGroupValue(self, &item, in_info, in_next_info, type, &dummy);
	ret = ret && TPLList_Common_InsertItem(self, &item, insert_pix, &pix);
	if (!ret){
		if (item.fText){
			TString_Delete(item.fText);
			item.fText = slim_nil;
		}
		if (item.fLabel){
			TString_Delete(item.fLabel);
			item.fLabel = slim_nil;
		}
		if (item.fLineInfo){
			TPLListItem_Common_DeleteLineInfo(&item);
		}
		goto escape;
	}

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	pitem = TPLListItemList_LocateItem(&ctx->fItemList, pix);
	pitem->fOptGroup = pix;
	TPLListItemList_UnlocateItem(&ctx->fItemList, pix);
	TPLPlate_UnlocateContext(self);

	/* set width / height */
	width = TPLList_Common_CalcItemWidth(self, &item);
	height = TPLList_Common_CalcItemLineHeight(self, &item);
	TPLList_Common_SetItemWidthByPix(self, width, pix);
	TPLList_Common_SetItemHeightByPix(self, height, pix);
	if(TPLList_Common_GetItemNum(self) == 1 || width > TPLList_Common_GetMaxItemWidth(self)){
		TPLList_Common_SetMaxItemWidth(self, width);
	}
	if(TPLList_Common_GetItemNum(self) == 1 || height > TPLList_Common_GetMaxLineHeight(self)){
		TPLList_Common_SetMaxLineHeight(self, height);
	}

	/* update selected item */
	if (!TPLList_Common_IsMultiple(self)){
		if (in_info->fSelected){
			TPLList_Common_SetItemSelectedByPixForSingle(self, pix, slim_true, slim_false);
		}
	}

	/* update caret */
	TPLList_Common_ClearCaretPos(self);
	selected_pos = TPLList_Common_GetSelectedItemPos(self);
	if(TPLList_Common_IsDropDownList(self) && !TPLList_Common_IsEditing(self)){
		/* need not to update top position/row */
		TPLList_Common_SetCaretPosX(self, selected_pos, slim_false, slim_false, SLIM_DOWN, slim_false);
	}else{
		TPLList_Common_SetCaretPos(self, selected_pos, SLIM_DOWN);
	}

	TPLList_Common_UpdateScrollBar(self);

	*out_awsoptgroup = (slim_opaque)pix;
escape:
	return ret;
}

slim_bool
TPLList_Common_RemoveOptGroup(TPLPlate self, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	slim_pix pix;
	TPLListContext *ctx;
	TPLListItem *item;
	slim_int width;
	slim_int height;
	slim_int pos;
	slim_int found_pos;
	slim_int new_caret_pos;

	found_pos = -1;
	width = -1;
	height = -1;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	pos = 0;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (TPLListItemList_Length(&ctx->fItemList) > 0){
		pix = TPLListItemList_First(&ctx->fItemList);
		while (pix){
			item = TPLListItemList_LockItem(&ctx->fItemList, pix);
			if (item->fPageInputPix == in_optgroup_pix){
				SLIM_ASSERT((slim_opaque)pix == in_awsoptgroup);
				width = TPLList_Common_CalcItemWidth(self, item);
				height = TPLList_Common_CalcItemLineHeight(self, item);
				if (item->fText){
					TString_Delete(item->fText);
					item->fText = slim_nil;
					found_pos = pos;
				}
				if (item->fLabel){
					TString_Delete(item->fLabel);
					item->fLabel = slim_nil;
				}
				if (item->fLineInfo){
					TPLListItem_Common_DeleteLineInfo(item);
				}
				TPLListItemList_UnlockItem(&ctx->fItemList, pix);
				TPLListItemList_Remove(&ctx->fItemList, pix);
				ctx->fItems--;
				if (ctx->fCaretPos >= ctx->fItems){
					ctx->fCaretPos = ctx->fItems - 1;
				}
				break;
			}
			TPLListItemList_UnlockItem(&ctx->fItemList, pix);
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
			pos ++;
		}

		if(found_pos != -1){
			new_caret_pos = TPLList_Common_CalcCaretPos(self, found_pos, ctx->fCaretPos);
			/* need not to update top position/row */
			TPLList_Common_SetCaretPosX(self, new_caret_pos, slim_false, slim_false, SLIM_DOWN, slim_false);
		}

		if (ctx->fItems >= 0){
			TPLList_Common_SetTopPos(self, 0);
		}
	}

	/* update max width & height */
	if (TPLList_Common_GetItemNum(self) == 0){
		TPLList_Common_SetMaxItemWidth(self, PLLIST_DEFAULT_MAX_ITEM_WIDTH);
		TPLList_Common_SetMaxLineHeight(self, PLLIST_DEFAULT_MAX_LINE_HEIGHT);
	}else{
		if(width >= TPLList_Common_GetMaxItemWidth(self)){
			TPLList_Common_UpdateMaxItemWidth(self);
		}
		if(height >= TPLList_Common_GetMaxLineHeight(self)){
			TPLList_Common_UpdateMaxLineHeight(self);
		}
	}
	TPLPlate_UnlockContext(self);
	TPLList_Common_UpdateScrollBar(self);
	return slim_true;
}

void
TPLList_Common_EnterControl(TPLPlate self)
{
	slim_bool selecting;

	PLLIST_DP(("TPLList_Common_EnterControl()", slimGetTickCount()));

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	selecting = TPLList_Common_IsEditing(self);
	if (!selecting){
		TPLList_Common_SetEditing(self, slim_true);
	}
}

static void
TPLList_Common_UpdateScrollbarRect(TPLPlate self)
{
	TPLPlate scrollbar;
	iTPLPlate *iplate;
	slim_int x, y, width, height, scrollbar_width;
	TRect bound_r, scrollbar_r;

	TPLPlate_GetBoundRect(self, &bound_r);

	scrollbar = TPLList_Common_GetScrollBar(self);
	scrollbar_width = TPLScrollBar_GetWidth(scrollbar);

	iplate = TPLPlate_Locate(self);
	x = bound_r.fX + bound_r.fWidth - scrollbar_width - iplate->fInternalMargin[SLIM_STYLE_RIGHT] - iplate->fBorder[SLIM_STYLE_RIGHT];
	y = bound_r.fY + iplate->fInternalMargin[SLIM_STYLE_TOP] + iplate->fBorder[SLIM_STYLE_TOP];
	width = scrollbar_width;
	height = bound_r.fHeight - (iplate->fInternalMargin[SLIM_STYLE_TOP] + iplate->fInternalMargin[SLIM_STYLE_BOTTOM] + iplate->fBorder[SLIM_STYLE_TOP] + iplate->fBorder[SLIM_STYLE_BOTTOM]);
	TPLPlate_Unlocate(self);

	TRect_SetXYWH(&scrollbar_r, x, y, width, height);
	TPLPlate_SetBoundRect(scrollbar, &scrollbar_r);

	if (TPLPlate_IsRTL(self)){
		TPLPlate_ChangeScrollBarPosition(self, scrollbar);
	}
}

static void
TPLList_Common_CalcContentRectFromBoundRect(TPLPlate self)
{
	TPLPlate scrollbar;
	TRect content_r, bound_r;
	slim_int margin_all[SLIM_STYLE_EDGES];


	TPLPlate_GetBoundRect(self, &bound_r);
	TRect_SetRect(&content_r, &bound_r);
	TPLPlate_CalcMarginSum(self, margin_all);
	PLPlate_InsetStyleEdges(&content_r, margin_all);

	scrollbar = TPLList_Common_GetScrollBar(self);
	if (TPLPlate_IsVisible(scrollbar)){
		content_r.fWidth -= TPLScrollBar_GetWidth(scrollbar);
		if (TPLPlate_IsRTL(self))
			content_r.fX += TPLScrollBar_GetWidth(scrollbar);
	}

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

void
TPLList_Common_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fX = in_x;
	iplate->fBoundRect.fY = in_y;
	TPLPlate_Unlocate(self);

	TPLList_Common_CalcContentRectFromBoundRect(self);
	TPLList_Common_UpdateScrollbarRect(self);
}

void
TPLList_Common_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	iplate->fBoundRect.fWidth = in_width;
	iplate->fBoundRect.fHeight = in_height;

	TPLList_Common_CalcContentRectFromBoundRect(self);
	TPLList_Common_UpdateScrollbarRect(self);

	TPLList_Common_ReformatItemTextAll(self, iplate->fContentRect.fWidth);

	TPLList_Common_SetCaretPosByResize(self);
	TPLPlate_Unlock(self);
}

void
TPLList_Common_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	TPLPlate scrollbar;
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_DISABLED, in_disabled);
	TPLPlate_Unlocate(self);

	scrollbar = TPLList_Common_GetScrollBar(self);
	TPLPlate_SetDisabled(scrollbar, in_disabled);
}

void
TPLList_Common_Show(TPLPlate self, slim_bool in_show)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLPlate_SetShow(self, in_show);
	TPLPlate_Show(TPLList_Common_GetScrollBar(self), in_show);
}

/* scrollbar */

TPLPlate
TPLList_Common_GetScrollBar(TPLPlate self)
{
	TPLListContext *ctx;
	TPLPlate scrollbar;

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	scrollbar = ctx->fScrollBar;
	TPLPlate_UnlocateContext(self);

	return scrollbar;
}

static void
TPLList_Common_SetShowScrollBar(TPLPlate self, slim_bool in_show)
{
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = TPLPlate_LockContext(self);
	if (in_show){
		TPLPlate_SetVisible(ctx->fScrollBar, slim_true);
		if (TPLPlate_IsShow(self))
			TPLPlate_Show(ctx->fScrollBar, slim_true);
	}else{
		TPLPlate_Show(ctx->fScrollBar, slim_false);
		TPLPlate_SetVisible(ctx->fScrollBar, slim_false);
	}
	TPLPlate_UnlockContext(self);

	TPLList_Common_CalcContentRectFromBoundRect(self);
}

slim_int
TPLList_Common_CalcLinesInContentRect(TPLPlate self)
{
	slim_int height, topline, lines_in_contentrect;
	TRect content_r;
	slim_pix toppix, pix;
	TPLListContext *ctx;
	slim_int item_lines;
	slim_int i;
	slim_int line_height;
	slim_int line;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	topline = TPLList_Common_GetTopLine(self);
	toppix = TPLList_Common_GetTopPix(self);
	TPLPlate_GetContentRect(self, &content_r);
	height = 0;
	lines_in_contentrect = 0;

	if (toppix == slim_pix_nil){
		goto escape;
	}

	line = TPLList_Common_CalcLineByPix(self, toppix);
	pix = toppix;

	while (pix != slim_pix_nil){
		item_lines = TPLList_Common_GetItemLineNumByPix(self, pix);
		line_height = TPLList_Common_GetLineHeightByPix(self, pix);
		for (i = 0; i < item_lines; i++){
			if (line >= topline){
				height += line_height;
				if (height > content_r.fHeight){
					goto escape;
				}
				lines_in_contentrect ++;
			}
			line ++;
		}
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
	}

escape:
	TPLPlate_UnlockContext(self);

	/* If the scrolling based on pixel is implemented(currentlly the scrolling based on line), you have to remove this code. */
	if (lines_in_contentrect == 0){
		lines_in_contentrect = 1;
	}

	return lines_in_contentrect;
}

void
TPLList_Common_UpdateScrollBar(TPLPlate self)
{
	TPLPlate scrollbar;
	TPageInputValue value;
	slim_int total_lines;
	slim_int lines_in_contentrect;

	/* update values */
	lines_in_contentrect = TPLList_Common_CalcLinesInContentRect(self);
	scrollbar = TPLList_Common_GetScrollBar(self);
	total_lines = TPLList_Common_GetTotalLines(self);
	if (lines_in_contentrect > total_lines){
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = slim_true;
		TPLPlate_SetControlValue(scrollbar, &value);
		value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
		value.u.fScrollBar.fStart = 0;
		value.u.fScrollBar.fLength = 1;
		value.u.fScrollBar.fDenom = 1;
		TPLPlate_SetControlValue(scrollbar, &value);
	}else{
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = slim_false;
		TPLPlate_SetControlValue(scrollbar, &value);
		value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
		value.u.fScrollBar.fStart = TPLList_Common_GetTopLine(self);
		value.u.fScrollBar.fLength = lines_in_contentrect;
		value.u.fScrollBar.fDenom = total_lines;
		TPLPlate_SetControlValue(scrollbar, &value);
	}
	/* show scrollbar if needed */
	if (lines_in_contentrect >= total_lines){
		TPLList_Common_SetShowScrollBar(self, slim_false);
	}else{
		TPLList_Common_SetShowScrollBar(self, slim_true);
	}
}

static slim_bool
PLList_Common_ScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position)
{
	TPLPlate listbox;
	slim_int topline, new_topline;
	slim_int total_lines;
	slim_int lines_in_contentrect;

	listbox = (TPLPlate)in_aux_data;

	SLIM_ASSERT(TPLPlate_IsClassId(in_scrollbar, PLATE_CLASSID_SCROLLBAR));
	SLIM_ASSERT(TPLPlate_IsClassId(listbox, PLATE_CLASSID_LIST));

	new_topline = in_position;
	topline = TPLList_Common_GetTopLine(listbox);
	if (topline == new_topline){
		return slim_true;
	}

	total_lines = TPLList_Common_GetTotalLines(listbox);
	lines_in_contentrect = TPLList_Common_CalcLinesInContentRect(listbox);

	if (new_topline + lines_in_contentrect > total_lines){
		new_topline = total_lines - lines_in_contentrect;
	}
	if (new_topline < 0){
		new_topline = 0;
	}

	TPLList_Common_SetTopLine(listbox, new_topline);
	TPLList_Common_SetTopPos(listbox, TPLList_Common_TransLineToPos(listbox, new_topline));

	TPLList_Common_UpdateScrollBar(listbox);
	TPLPlate_Inval(listbox);

	return slim_true;
}

/* -- event */

void
TPLList_Common_NotifyEvent(TPLPlate self, TPLEvent *in_event, slim_int in_item_index)
{
	iTPLPlate *iself;
	slim_pix optgroup;
	slim_int index;

	iself = TPLPlate_Lock(self);
	if (in_item_index == -1 || TPLList_Common_IsDisabledItem(self, in_item_index)){
		TAWSPageInputEventListener_SetOptionIndex(&iself->fEventListener, -1);
	} else {
		optgroup = TPLList_Common_GetItemOptGroup(self, in_item_index);
		if (optgroup){
			TAWSPageInputEventListener_SetOptGroup(&iself->fEventListener, (slim_opaque)optgroup);
		} else if (TPLList_Common_GetItemIndexNormalToWithoutOptGroupLabel(self, in_item_index, &index, slim_nil)){
			TAWSPageInputEventListener_SetOptionIndex(&iself->fEventListener, index);
		} else {
			SLIM_ASSERT(slim_false);
		}
	}

	switch (in_event->fType){
	case PLATE_EVENT_KeyPress:
		TAWSEventListener_OnKeyPressWithParam(&iself->fEventListener, in_event->u.Key.fCode, 
			in_event->u.Key.fChar, in_event->u.Key.fModifier, in_event->u.Key.fParamHolderPix);
		break;
	case PLATE_EVENT_KeyRelease:
		TAWSEventListener_OnKeyReleaseWithParam(&iself->fEventListener, in_event->u.Key.fCode, 
			in_event->u.Key.fChar, in_event->u.Key.fModifier, in_event->u.Key.fParamHolderPix);
		break;
	case PLATE_EVENT_MouseMove:
		TAWSEventListener_OnMouseMoveWithParam(&iself->fEventListener, in_event->u.Mouse.fX, 
			in_event->u.Mouse.fY, in_event->u.Mouse.fModifier, in_event->u.Mouse.fParamHolderPix);
		break;
	case PLATE_EVENT_MouseDrag:
		TAWSEventListener_OnMouseDragWithParam(&iself->fEventListener, in_event->u.Mouse.fX,
			in_event->u.Mouse.fY, in_event->u.Mouse.fModifier, in_event->u.Mouse.fParamHolderPix);
		break;
	case PLATE_EVENT_MouseDown:
		TAWSEventListener_OnMouseDownWithParam(&iself->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
			in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
		break;
	case PLATE_EVENT_MouseUp:
		TAWSEventListener_OnMouseUpWithParam(&iself->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
			in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
		break;
	case PLATE_EVENT_MouseWheel:
		TAWSEventListener_OnMouseWheelWithParam(&iself->fEventListener, in_event->u.Wheel.fX, in_event->u.Wheel.fY,
			in_event->u.Wheel.fModifier, in_event->u.Wheel.fDelta, in_event->u.Wheel.fDetail, in_event->u.Wheel.fParamHolderPix);
		break;
	case PLATE_EVENT_DblClick:
		TAWSEventListener_OnDblClickWithParam(&iself->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
			in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fParamHolderPix);
		break;
	case PLATE_EVENT_ContextMenu:
		TAWSEventListener_OnContextMenuWithParam(&iself->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
			in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
		break;
	case PLATE_EVENT_Click:
		TAWSEventListener_OnClickWithParam(&iself->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
			in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	TPLPlate_Unlock(self);
}

void
TPLList_Common_NotifyKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_int item_index;

	item_index = -1;
	if (TPLList_Common_IsEditing(self)){
		item_index = TPLList_Common_GetCaretPos(self);
	}
	
	TPLList_Common_NotifyEvent(self, in_event, item_index);
}

slim_bool
TPLList_Common_NotifyMouseEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_int item_index, mouse_pos;
	slim_bool is_onscrollbar, ret;
	TPLPlate scrollbar;
	TPLEvent event;

	item_index = -1;
	scrollbar = TPLList_Common_GetScrollBar(self);
	is_onscrollbar = TPLPlate_IsOnScrollBar(self, scrollbar, in_event->u.Mouse.fX, in_event->u.Mouse.fY);
	if (!is_onscrollbar){
		mouse_pos = TPLList_Common_GetPosByXY(self, in_event->u.Mouse.fX, in_event->u.Mouse.fY);
		if (mouse_pos != -1){
			item_index = mouse_pos;
		}
	}
	TPLList_Common_NotifyEvent(self, in_event, item_index);

	ret = slim_false;
	if (is_onscrollbar){
		if (!TPLPlate_GetDisabled(scrollbar)){
			TPLEvent_Duplicate(&event, in_event);
			TPLPlate_ConvertPositionToScrollbarLocal(self, scrollbar, &event.u.Mouse.fX, &event.u.Mouse.fY);
			TPLEvent_Redirect(&event, scrollbar);
			ret = slim_true;
		}
	}
	return ret;
}

/* 
 * Don't call this function before changing selected item.
 * Call this function after changing selected item.
 * Because TPageEditor_NotifyUIEvent() check whether the item is selected or not using PWSGetControlValue().
*/
static void
TPLList_Common_NotifyOnPick(TPLPlate self, slim_pix in_pix)
{
	iTPLPlate *iself;
	slim_int index;
	slim_int pos;

	if (in_pix != slim_pix_nil){
		pos = TPLList_Common_TransPixToPos(self, in_pix);
		if (TPLList_Common_GetItemIndexNormalToWithoutOptGroupLabel(self, pos, &index, slim_nil)){
			iself = TPLPlate_Lock(self);
			TAWSPageInputEventListener_SetOptionIndex(&iself->fEventListener, index);
			TAWSEventListener_OnPick(&iself->fEventListener);
			TPLPlate_Unlock(self);
		}
	}
}

slim_bool
TPLList_Common_DisposeEnterKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_int cur_caret;
	slim_pix caret_pix;

	SLIM_ASSERT(TPLList_Common_IsEditing(self));

	cur_caret = TPLList_Common_GetCaretPos(self);
	caret_pix = TPLList_Common_GetCaretPix(self);
	if (cur_caret == -1){
		TPLList_Common_SetClose(self, slim_true);
		goto escape;
	}
	if (TPLList_Common_IsSelectableItemByPix(self, caret_pix)){
		if (TPLList_Common_IsMultiple(self)){
			TPLList_Common_ToggleItemSelectedForMultiple(self, cur_caret, slim_true);
		}else{
			TPLList_Common_SetItemSelectedByPix(self, caret_pix, slim_true, slim_true);
			TPLList_Common_SetClose(self, slim_true);
		}
	}

escape:
	return slim_true;
}

slim_bool
TPLList_Common_DisposeEscapeKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	if (TPLList_Common_IsEditing(self)){
		TPLList_Common_SetClose(self, slim_true);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TPLList_Common_DisposePageUpKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	TPLListContext *ctx;
	slim_int item_num;
	slim_int height;
	TRect content_r;
	slim_pix pix;

	ret = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	item_num = TPLList_Common_GetItemNum(self);

	if (TPLList_Common_IsEditing(self) && item_num > 0){

		if(TPLList_Common_GetCaretPos(self) < 0){
			/* In case of that all items are optgroup label or disabled item. */
			/* even if the caretable item don't exist, scroll may move. */
			TPLList_Common_SetCaretPosX(self, 0, slim_false, slim_true, SLIM_UP, slim_true);
			ret = slim_true;
			goto escape;
		}

		TPLPlate_GetContentRect(self, &content_r);
		pix = TPLList_Common_GetCaretPix(self);
		height = TPLList_Common_GetItemHeightByPix(self, pix);
		pix = TPLListItemList_Prev(&ctx->fItemList, pix);
		while(pix != slim_pix_nil){
			height += TPLList_Common_GetItemHeightByPix(self, pix);
			if(height >= content_r.fHeight){
				break;
			}
			pix = TPLListItemList_Prev(&ctx->fItemList, pix);
		}
		if(pix == slim_pix_nil){
			pix = TPLListItemList_First(&ctx->fItemList);
		}
		TPLList_Common_SetCaretPosX(self, TPLList_Common_TransPixToPos(self, pix), slim_false, slim_true, SLIM_UP, slim_true);
		ret = slim_true;
	}
escape:
	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	TPLPlate_UnlockContext(self);
	return ret;
}

slim_bool
TPLList_Common_DisposePageDownKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	TPLListContext *ctx;
	slim_int item_num;
	slim_int height;
	TRect content_r;
	slim_pix pix;

	ret = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	item_num = TPLList_Common_GetItemNum(self);

	if (TPLList_Common_IsEditing(self) && item_num > 0){

		if(TPLList_Common_GetCaretPos(self) < 0){
			/* In case of that all items are optgroup label or disabled item. */
			/* even if the caretable item don't exist, scroll may move. */
			TPLList_Common_SetCaretPosX(self, 0, slim_false, slim_true, SLIM_DOWN, slim_true);
			ret = slim_true;
			goto escape;
		}

		TPLPlate_GetContentRect(self, &content_r);
		pix = TPLList_Common_GetCaretPix(self);
		height = TPLList_Common_GetItemHeightByPix(self, pix);
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
		while(pix != slim_pix_nil){
			height += TPLList_Common_GetItemHeightByPix(self, pix);
			if(height >= content_r.fHeight){
				break;
				}
			pix = TPLListItemList_Next(&ctx->fItemList, pix);
			}
		if(pix == slim_pix_nil){
			pix = TPLListItemList_Last(&ctx->fItemList);
		}
		TPLList_Common_SetCaretPosX(self, TPLList_Common_TransPixToPos(self, pix), slim_false, slim_true, SLIM_DOWN, slim_true);
		ret = slim_true;
	}
escape:
	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	TPLPlate_UnlockContext(self);
	return ret;
}

slim_bool
TPLList_Common_DisposeLeftKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	return TPLList_Common_UpCaret(self, in_event);
}

slim_bool
TPLList_Common_DisposeUpKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	return TPLList_Common_UpCaret(self, in_event);
}

slim_bool
TPLList_Common_DisposeRightKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	return TPLList_Common_DownCaret(self, in_event);
}

slim_bool
TPLList_Common_DisposeDownKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	return TPLList_Common_DownCaret(self, in_event);
}

slim_bool
TPLList_Common_DisposeHomeKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	slim_int items, cur_line;

	ret = slim_false;
	items = TPLList_Common_GetTotalLines(self);
	cur_line = TPLList_Common_GetCaretPos(self);
	if (TPLList_Common_IsEditing(self) && items > 0){
		if (cur_line >= 0){
			TPLList_Common_SetCaretPos(self, 0, SLIM_DOWN);
		}else{
			SLIM_ASSERT(cur_line == -1);
			TPLList_Common_SetCaretPos(self, 0, SLIM_DOWN);
		}
		ret = slim_true;
	}
	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	return ret;
}

slim_bool
TPLList_Common_DisposeEndKeyEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	slim_int line, items, cur_line;

	ret = slim_false;
	items = TPLList_Common_GetTotalLines(self);
	cur_line = TPLList_Common_GetCaretPos(self);
	if (TPLList_Common_IsEditing(self) && items > 0){
		if (cur_line >= 0){
			if (cur_line != items - 1){
				line = items - 1;
				TPLList_Common_SetCaretPos(self, line, SLIM_UP);
			}
		}else{
			SLIM_ASSERT(cur_line == -1);
			TPLList_Common_SetCaretPos(self, items - 1, SLIM_UP);
		}
		ret = slim_true;
	}
	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	return ret;
}

slim_bool
TPLList_Common_OnKeyRelease(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	ret = slim_false;
	if (TPLList_Common_IsEditing(self)){
		if (in_event->u.Key.fCode == SLIM_VK_ENTER || in_event->u.Key.fCode == SLIM_VK_ESCAPE){
			if (TPLList_Common_IsClosing(self)){
				TPLList_Common_SetEditing(self, slim_false);
				TPLList_Common_SetClose(self, slim_false);
				ret = slim_true;
			}
		}
	}
	return ret;
}

slim_bool
TPLList_Common_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{
	PLLIST_DP(("TPLList_Common_OnMouseMove(): (%d, %d) modifier:%08x",
				in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fModifier));

	return slim_false;
}

slim_bool
TPLList_Common_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	slim_int mouse_pos;
	slim_bool ret;
	slim_pix mouse_pix;

	PLLIST_DP(("TPLList_Common_OnMouseDown(): (%d, %d) button:%d modifier:%08x",
				in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	if (TPLPlate_GetDisabled(self)){
		return slim_false;
	}

	if (!TPLList_Common_IsEditing(self)){
		TPLList_Common_SetEditing(self, slim_true);
	}
	ret = slim_false;
	mouse_pos = TPLList_Common_GetPosByXY(self, in_event->u.Mouse.fX, in_event->u.Mouse.fY);
	mouse_pix = TPLList_Common_GetItemPix(self, mouse_pos);
	if (mouse_pos != -1){
		if (TPLList_Common_IsSelectableItemByPix(self, mouse_pix)){
			if (TPLList_Common_IsMultiple(self)){
				TPLList_Common_ToggleItemSelectedForMultiple(self, mouse_pos, slim_true);
				TPLList_Common_SetCaretPos(self, mouse_pos, SLIM_DOWN);
			}else{
				TPLList_Common_SetItemSelectedByPix(self, mouse_pix, slim_true, slim_true);
				TPLList_Common_SetCaretPos(self, mouse_pos, SLIM_DOWN);
				if (TPLList_Common_IsDropDownList(self)){
					TPLList_Common_SetClose(self, slim_true);
				}
			}
			ret = slim_true;
		}
	}else{
		if (TPLList_Common_IsDropDownList(self)){
			TPLList_Common_SetClose(self, slim_true);
		}
	}

	if (ret){
		TPLList_Common_UpdateScrollBar(self);
	}
	return ret;
}

slim_bool
TPLList_Common_OnMouseWheel(TPLPlate self, TPLEvent *in_event)
{
	PLLIST_DP(("TPLList_Common_OnMouseWheel(): (%d, %d) modifier:%08x delta:%d detail:%d",
				in_event->u.Wheel.fX, in_event->u.Wheel.fY, in_event->u.Wheel.fModifier, in_event->u.Wheel.fDelta, in_event->u.Wheel.fDetail));
	return slim_false;
}

slim_bool
TPLList_Common_OnClick(TPLPlate self, TPLEvent *in_event)
{
	TPLPlate choice;
	slim_bool ret;

	PLLIST_DP(("TPLList_Common_OnClick(): (%d, %d) button:%d modifier:%08x",
			   in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));
	
	ret = slim_false;
	if (TPLList_Common_IsClosing(self)){
		TPLList_Common_SetEditing(self, slim_false);
		choice = TPLList_Common_GetOwnerChoice(self);
		if (choice && TPLList_Common_IsDropDownList(self)){
			TPLChoice_SetEditing(choice, slim_false);/*TODO*/
		}
		TPLList_Common_SetClose(self, slim_false);
		ret = slim_true;
	}
	return ret;
}

slim_int
TPLList_Common_QueryUIGuidance(TPLPlate self)
{
	slim_int ret, caret;
	slim_pix caret_pix;
	slim_pix next_caret;
	slim_int distance;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ret = PWS_UIGUIDANCE_FLAG_NONE;
	if (TPLPlate_GetDisabled(self))
		return ret;

	ret |= PWS_UIGUIDANCE_FLAG_ENTER;
	if (!TPLList_Common_IsEditing(self))
		return ret;

	caret =	TPLList_Common_GetCaretPos(self);
	caret_pix = TPLList_Common_GetCaretPix(self);
	if (TPLList_Common_CanScrollUp(self) ||
		(caret >= 0 && TPLList_Common_GetPrevCaretableItemByPix(self, caret_pix, &distance, &next_caret))) {
			ret |= PWS_UIGUIDANCE_FLAG_UP;
			ret |= PWS_UIGUIDANCE_FLAG_LEFT;
		}
	if (TPLList_Common_CanScrollDown(self) ||
		(caret >= 0 && TPLList_Common_GetNextCaretableItemByPix(self, caret_pix, &distance, &next_caret))) {
			ret |= PWS_UIGUIDANCE_FLAG_DOWN;
			ret |= PWS_UIGUIDANCE_FLAG_RIGHT;
		}
	return ret;
}

/* -- set control info */

slim_bool
TPLList_Common_SetPageInputValueSelected(TPLPlate self, TPageInputValue *in_value)
{
	slim_pix pix;
	slim_int index;

	if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, in_value->u.fOption.fIndex, &index, &pix)){
		TPLList_Common_SetItemSelectedByPix(self, pix, in_value->u.fOption.fSelected, slim_false);
		if (in_value->u.fOption.fSelected){
			TPLList_Common_SetCaretPos(self, index, SLIM_DOWN);
			TPLList_Common_UpdateScrollBar(self);
		}
		return slim_true;
	}
	return slim_false;
}

slim_bool
TPLList_Common_SetPageInputStyleSize(TPLPlate self, TPageInputValue *in_value)
{
	TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
	return slim_true;
}

slim_bool
TPLList_Common_SetPageInputValueOptionText(TPLPlate self, TPageInputValue *in_value)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int index;
	slim_char *str;

	done = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (ctx->fCharset == in_value->u.fOptionText.fCharset){
		if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, in_value->u.fOptionText.fIndex, &index, slim_nil)){
			if (in_value->u.fOptionText.fText){
				str = TString_Lock(in_value->u.fOptionText.fText);
				TPLList_Common_SetItemText(self, index, str, slim_strlen(str));
				TString_Unlock(in_value->u.fOptionText.fText);
			}else{
				TPLList_Common_SetItemText(self, index, SLIM_T(""), 0);
			}
		}
		done = slim_true;
	}else{
		SLIM_DP(("TPLList: Charset mismatch"));
	}
	TPLPlate_UnlockContext(self);
	return done;
}

slim_bool
TPLList_Common_SetPageInputValueOptionLabel(TPLPlate self, TPageInputValue *in_value)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int index;
	slim_char *str;

	done = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (ctx->fCharset == in_value->u.fOptionLabel.fCharset){
		if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, in_value->u.fOptionLabel.fIndex, &index, slim_nil)){
			if (in_value->u.fOptionLabel.fLabel){
				str = TString_Lock(in_value->u.fOptionLabel.fLabel);
				TPLList_Common_SetItemLabel(self, index, str, slim_strlen(str));
				TString_Unlock(in_value->u.fOptionLabel.fLabel);
			} else {
				TPLList_Common_SetItemLabel(self, index, SLIM_T(""), 0);
			}
		}
		done = slim_true;
	} else {
		SLIM_DP(("TPLList: Charset mismatch"));
	}
	TPLPlate_UnlockContext(self);
	return done;
}

slim_bool
TPLList_Common_SetPageInputValueOptGroupLabel(TPLPlate self, TPageInputValue *in_value)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int index;
	slim_char *str;

	done = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (ctx->fCharset == in_value->u.fOptGroupLabel.fCharset){
		if (TPLList_Common_FindOptGroup(self, in_value->u.fOptGroupLabel.fAWSOptGroup, &index, slim_nil)){
			if (in_value->u.fOptGroupLabel.fLabel){
				str = TString_Lock(in_value->u.fOptGroupLabel.fLabel);
				TPLList_Common_SetItemText(self, index, str, slim_strlen(str));
				TString_Unlock(in_value->u.fOptGroupLabel.fLabel);
			}else{
				TPLList_Common_SetItemText(self, index, SLIM_T(""), 0);
			}
		}
		done = slim_true;
	}else{
		SLIM_DP(("TPLList: Charset mismatch"));
	}
	TPLPlate_UnlockContext(self);
	return done;
}

slim_bool
TPLList_Common_SetPageInputStyleDisabled(TPLPlate self, TPageInputValue *in_value)
{
	TPLPlate_SetDisabled(self, in_value->u.fDisabled);
	return slim_true;
}

slim_bool
TPLList_Common_GetPageInputStyleOptionDisabled(TPLPlate self, TPageInputValue *out_value)
{
	slim_pix pix;
	slim_bool done;
	slim_int index;
	
	done = slim_false;
	if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOptionDisabled.fIndex, &index, slim_nil)) {
		pix = TPLList_Common_GetItemPix(self, index);
		if (pix != slim_pix_nil) {
			out_value->u.fOptionDisabled.fDisabled = TPLList_Common_IsDisabledItemByPix(self, pix);
			done = slim_true;
		}
	}
	return done;
}

slim_bool
TPLList_Common_SetPageInputStyleOptionDisabled(TPLPlate self, TPageInputValue *in_value)
{
	slim_pix pix;
	slim_bool done;
	slim_int index;

	done = slim_false;
	if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, in_value->u.fOptionDisabled.fIndex, &index, slim_nil)){
		pix = TPLList_Common_GetItemPix(self, index);
		if (pix != slim_pix_nil) {
			if (in_value->u.fOptionDisabled.fDisabled){
				TPLList_Common_SetItemFlag(self, pix, PLLIST_ITEMFLAG_DISABLED);
			}else{
				TPLList_Common_UnsetItemFlag(self, pix, PLLIST_ITEMFLAG_DISABLED);
			}
			done = slim_true;
		}
	}
	return done;
}

slim_bool
TPLList_Common_SetPageInputStyleOptGroupDisabled(TPLPlate self, TPageInputValue *in_value)
{
	slim_pix pix;
	slim_bool done;
	slim_int index;

	done = slim_false;
	if (TPLList_Common_FindOptGroup(self, in_value->u.fOptGroupDisabled.fAWSOptGroup, &index, slim_nil)){
		pix = TPLList_Common_GetItemPix(self, index);
		if (pix != slim_pix_nil) {
			if (in_value->u.fOptGroupDisabled.fDisabled){
				TPLList_Common_SetItemFlag(self, pix, PLLIST_ITEMFLAG_DISABLED);
			}else{
				TPLList_Common_UnsetItemFlag(self, pix, PLLIST_ITEMFLAG_DISABLED);
			}
			done = slim_true;
		}
	}
	return done;
}

static slim_bool
TPLList_Common_SetFont(TPLPlate self, TAWSFont in_font)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int i, items;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	ctx->fFont = in_font;
	TPLPlate_UnlockContext(self);
	done = slim_true;

	items = TPLList_Common_GetItemNum(self);
	for (i = 0; i < items; i++){
		TPLList_Common_SetItemFont(self, in_font, i);
	}
	TPLList_Common_UpdateMaxItemSize(self);

	return done;
}

slim_bool
TPLList_Common_SetPageInputStyleAWSFont(TPLPlate self, TPageInputValue *in_value)
{
	return TPLList_Common_SetFont(self, in_value->u.fAWSFont);
}

slim_bool
TPLList_Common_SetPageInputStyleTextAlign(TPLPlate self, TPageInputValue *in_value)
{
		TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ctx = (TPLListContext *)TPLPlate_LocateContext(self);
	ctx->fTextAlign = in_value->u.fTextAlign;
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

/* -- get control info */

slim_bool
TPLList_Common_GetPageInputValueSelected(TPLPlate self, TPageInputValue *out_value)
{
	slim_bool done;
	slim_pix pix;

	done = slim_false;
	if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOption.fIndex, slim_nil, &pix)){
		out_value->u.fOption.fSelected = TPLList_Common_IsSelectedItemByPix(self, pix);
		done = slim_true;
	}
	return done;
}

slim_bool
TPLList_Common_GetPageInputValueOptionText(TPLPlate self, TPageInputValue *out_value)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int index;
	
	done = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOptionText.fIndex, &index, slim_nil)){
		out_value->u.fOptionText.fText = String_NewTS(TPLList_Common_GetItemText(self, index));
		out_value->u.fOptionText.fCharset = ctx->fCharset;
		done = (out_value->u.fOptionText.fText != slim_nil);
	}
	TPLPlate_UnlockContext(self);
	return done;
}

slim_bool
TPLList_Common_GetPageInputValueOptionLabel(TPLPlate self, TPageInputValue *out_value)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int index;
	
	done = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (TPLList_Common_GetItemIndexWithoutOptGroupLabelToNormal(self, out_value->u.fOptionLabel.fIndex, &index, slim_nil)) {
		out_value->u.fOptionLabel.fLabel= String_NewTS(TPLList_Common_GetItemLabel(self, index));
		out_value->u.fOptionLabel.fCharset = ctx->fCharset;
		done = (out_value->u.fOptionLabel.fLabel != slim_nil);
	}
	TPLPlate_UnlockContext(self);
	return done;
}

slim_bool
TPLList_Common_GetPageInputValueOptGroupLabel(TPLPlate self, TPageInputValue *out_value)
{
	TPLListContext *ctx;
	slim_bool done;
	slim_int index;
	
	done = slim_false;
	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (TPLList_Common_FindOptGroup(self, out_value->u.fOptGroupLabel.fAWSOptGroup, &index, slim_nil)){
		out_value->u.fOptionText.fText = String_NewTS(TPLList_Common_GetItemText(self, index));
		out_value->u.fOptionText.fCharset = ctx->fCharset;
		done = (out_value->u.fOptionText.fText != slim_nil);
	}
	TPLPlate_UnlockContext(self);
	return done;
}

slim_bool
TPLList_Common_GetPageInputStyleNaturalSize(TPLPlate self, TPageInputValue *out_value)
{
	TAWSControlInfo *info;

	info = out_value->u.fNaturalSize.fAWSControlInfo;
	TPLList_Common_CalcNaturalSize(self, info->fAWSPane, info->fAWSFont, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
	return slim_true;
}

/* -- draw */

static void
TPLList_Common_DrawText(TPLPlate self, slim_pix in_pix, TRect *in_r, TColor in_text_color, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLListContext *ctx;
	TRect old_clip, new_clip;
	TPLListLineInfo *lineinfo;
	slim_int len, text_margin, i, height, x, y;
	slim_char *label;
	slim_int item_padding[SLIM_STYLE_EDGES];
	TPLListItem *item;
	TDrawTextInfo info;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	item = TPLListItemList_LockItem(&ctx->fItemList, in_pix);

	if (item->fText){
		len = TString_Length(item->fText);
		TPLList_Common_GetItemPadding(self, item_padding);
		text_margin = TPLListItem_Common_GetTextIndent(item);

		text_margin += item_padding[SLIM_STYLE_LEFT];

		PWSGetClipRect(in_pane, in_dc, &old_clip);
		TRect_IntersectRect(&old_clip, in_r, &new_clip);
		PWSSetClipRect(in_pane, in_dc, &new_clip);
		label = TString_Lock(item->fText);

		x = in_r->fX + text_margin;
		if (TPLList_Common_IsTextFolding(self)){
			if (item->fLineInfo){
				lineinfo = slim_vhandle_lock(item->fLineInfo);
				height = item->fHeight;
				y = (in_r->fY + item_padding[SLIM_STYLE_TOP]);
				for (i = 0; i < item->fLineNum; i++){
					if (SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_OPTGROUP_LABEL)) {
						/* Ugh!: poor mans' bold style for optgroup label... */
						TDrawTextInfo_Initialize(&info, ctx->fCharset, x + 1, y, in_r->fWidth, in_r->fHeight, 0, 0, 0, item->fFont, in_text_color);
						TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, label, lineinfo[i].fLen, &info);
					}
					/*SLIM_DP(("label = %s, len = %d", &label[lineinfo[i].fOff], lineinfo[i].fLen));*/
					TDrawTextInfo_Initialize(&info, ctx->fCharset, x, y, in_r->fWidth, in_r->fHeight, 0, 0, 0, item->fFont, in_text_color);
					TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, &label[lineinfo[i].fOff], lineinfo[i].fLen, &info);
					y += height;
				}
				slim_vhandle_unlock(item->fLineInfo);
			}
		}else{
			if (SLIM_FLAG_CK(item, PLLIST_ITEMFLAG_OPTGROUP_LABEL)) {
				/* Ugh!: poor mans' bold style for optgroup label... */
				TDrawTextInfo_Initialize(&info, ctx->fCharset, x + 1, in_r->fY + item_padding[SLIM_STYLE_TOP], in_r->fWidth, in_r->fHeight,
							0, 0, 0, item->fFont, in_text_color);
				TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, label, len, &info);
			}
			/*SLIM_DP(("label = %s, len = %d", &label[lineinfo[i].fOff], lineinfo[i].fLen));*/
			TDrawTextInfo_Initialize(&info, ctx->fCharset, x, in_r->fY + item_padding[SLIM_STYLE_TOP], in_r->fWidth, in_r->fHeight,
							0, 0, 0, item->fFont, in_text_color);
			TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, label, len, &info);
		}
		TString_Unlock(item->fText);
		PWSSetClipRect(in_pane, in_dc, &old_clip);
	}
	TPLListItemList_UnlockItem(&ctx->fItemList, in_pix);
	TPLPlate_UnlockContext(self);
}

static slim_int
TPLList_Common_GetHeightOverContentRect(TPLPlate self)
{
	slim_int line_height;
	slim_int over_lines;
	slim_pix top_pix;

	top_pix = TPLList_Common_GetTopPix(self);
	line_height = TPLList_Common_GetLineHeightByPix(self, top_pix);
	over_lines = TPLList_Common_GetTopLine(self) - TPLList_Common_CalcLineByPix(self, top_pix);
	return (line_height * over_lines);
}

static void
TPLList_Common_DrawBuiltinBackground(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TRect outer_rect, inner_rect;
	iTPLPlate *iplate;
	TColor border_colors[SLIM_STYLE_EDGES];

	iplate = TPLPlate_Lock(self);
	TPLPlate_GetBoundRect(self, &outer_rect);
	TRect_SetRect(&inner_rect, &outer_rect);
	PLPlate_InsetStyleEdges(&inner_rect, iplate->fBorder);
	TPLPlate_GetDrawBorderColors(self, border_colors);
	PWSDrawBorder((TAWSPane)in_pane, in_dc, &outer_rect, &inner_rect, border_colors, iplate->fBorderStyle);
	TPLPlate_FillRect(in_pane, in_dc, &inner_rect, TPLPlate_GetDrawColorBackground(self));
	TPLPlate_Unlock(self);
}

static TPLSkin
TPLList_Common_GetBackgroundSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	slim_int bg_id, state;

	global = TPLPlate_GetGlobal(self);
	if (TPLList_Common_IsDropDownList(self)){
		cls = TPLGlobal_Class_GetById(global, PLATE_CLASSID_CHOICE);
		bg_id = PWS_SKIN_CHOICE_ID_LIST_BACKGROUND;
	}else{
		cls = TPLPlate_GetClass(self);
		bg_id = PWS_SKIN_LIST_ID_BACKGROUND;
	}
	state = TPLList_Common_GetState(self);

	return TPLGlobal_Class_GetSkin(global, cls, state, bg_id, 0);
}

static void
TPLList_Common_DrawSkinBackground(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLSkin skin;
	TRect bound;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLPlate_GetBoundRect(self, &bound);
	skin = TPLList_Common_GetBackgroundSkin(self);
	if (skin){
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &bound);
	}else{
		TPLList_Common_DrawBuiltinBackground(self, in_dc, in_pane);
	}
}

static void
TPLList_Common_DrawBuiltinItem(TPLPlate self, slim_pix in_pix, TPLDrawContext in_dc, TPLPlate in_pane, TRect *in_item_rect)
{
	TColor base_color;
	TColor text_color;
	slim_int item_padding[SLIM_STYLE_EDGES];
	TRect item_border_outer, item_border_inner;
	slim_int border_style_width[SLIM_STYLE_EDGES];

	TPLList_Common_GetItemColor(self, in_pix, &text_color, &base_color);

	TRect_SetRect(&item_border_outer, in_item_rect);
	TRect_SetRect(&item_border_inner, &item_border_outer);
	if (in_item_rect->fHeight > 0){
		border_style_width[SLIM_STYLE_TOP] = PLLISTITEM_BORDERWIDTH_TOP;
	}else{
		border_style_width[SLIM_STYLE_TOP] = 0;
	}
	if (in_item_rect->fHeight > PLLISTITEM_BORDERWIDTH_TOP){
		border_style_width[SLIM_STYLE_BOTTOM] = PLLISTITEM_BORDERWIDTH_BOTTOM;
	}else{
		border_style_width[SLIM_STYLE_BOTTOM] = 0;
	}
	border_style_width[SLIM_STYLE_LEFT] = border_style_width[SLIM_STYLE_RIGHT] = 0;
	PLPlate_InsetStyleEdges(&item_border_inner, border_style_width);
	TPLPlate_DrawBorder(in_pane, in_dc, &item_border_outer, &item_border_inner, PLLISTITEM_COLOR_BORDER, SLIM_STYLE_ENUM_SOLID);
	TPLPlate_FillRect(in_pane, in_dc, &item_border_inner, base_color);

	TPLList_Common_GetItemPadding(self, item_padding);
	if (in_item_rect->fHeight > (item_padding[SLIM_STYLE_TOP] + item_padding[SLIM_STYLE_BOTTOM])){
		/* label */
		TPLList_Common_DrawText(self, in_pix, in_item_rect, text_color, in_dc, in_pane);
	}
}

static slim_int
TPLList_Common_GetItemState(TPLPlate self, slim_pix in_pix)
{
	slim_int state;

	state = PWS_STATEFLAG_NORMAL;

	if (TPLPlate_GetDisabled(self) || TPLList_Common_IsDisabledItemByPix(self, in_pix)){
		state |= PWS_STATEFLAG_DISABLED;
	}
	if (TPLList_Common_IsEditing(self) && (TPLList_Common_GetCaretPix(self) == in_pix)){
		state |= PWS_STATEFLAG_FOCUSED;
	}
	if (TPLList_Common_IsSelectedItemByPix(self, in_pix)){
		state |= PWS_STATEFLAG_SELECTED;
	}
	return state;
}

static void
TPLList_Common_DrawSkinItem(TPLPlate self, slim_pix in_pix, TPLDrawContext in_dc, TPLPlate in_pane, TRect *in_item_rect)
{
	TPLSkin skin;
	TColor text_color;
	TPLGlobal *global;
	TPLClass *cls;
	slim_int id;
	slim_int item_padding[SLIM_STYLE_EDGES];

	global = TPLPlate_GetGlobal(self);
	if (TPLList_Common_IsDropDownList(self)){
		cls = TPLGlobal_Class_GetById(global, PLATE_CLASSID_CHOICE);
		id = PWS_SKIN_CHOICE_ID_LIST_ITEM;
	}else{
		cls = TPLPlate_GetClass(self);
		id = PWS_SKIN_LIST_ID_NORMAL;
	}

	skin = TPLGlobal_Class_GetSkin(global, cls, TPLList_Common_GetItemState(self, in_pix), id, in_item_rect->fHeight);
	if (skin){
		TPLPlate_DrawSkin(in_pane, in_dc, skin, in_item_rect);
	}
	TPLList_Common_GetItemPadding(self, item_padding);
	if (in_item_rect->fHeight > item_padding[SLIM_STYLE_TOP] + item_padding[SLIM_STYLE_BOTTOM]){
		TColor dummy;
		TPLList_Common_GetItemColor(self, in_pix, &text_color, &dummy);
		TPLList_Common_DrawText(self, in_pix, in_item_rect, text_color, in_dc, in_pane);
	}
}

static void
TPLList_Common_DrawItems(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, slim_int in_drawtype)
{
	TPLListContext *ctx;
	TRect content_r, old_clip, new_clip;
	slim_pix pix;
	slim_int x, y, width, item_height, caret, toppos;
	slim_int total_height;
	TRect item_rect;

	ctx = (TPLListContext *)TPLPlate_LockContext(self);

	total_height = 0;
	TPLPlate_GetContentRect(self, &content_r);
	x = content_r.fX;
	y = content_r.fY;
	width = content_r.fWidth;

	PWSGetClipRect(in_pane, in_dc, &old_clip);
	TRect_IntersectRect(&old_clip, &content_r, &new_clip);
	PWSSetClipRect(in_pane, in_dc, &new_clip);

	toppos = TPLList_Common_GetTopPos(self);
	pix = TPLList_Common_GetTopPix(self);

	/* fix caret position */
	caret = TPLList_Common_GetCaretPos(self);
	if (caret < 0 && toppos < 0){
		TPLList_Common_SetCaretPix(self, pix);
		ctx->fCaretPos = toppos;
	}

	/* offset start y position and total height */
	if (pix && TPLList_Common_IsTextFolding(self)){
		slim_int over_height;
		over_height = TPLList_Common_GetHeightOverContentRect(self);
		y -= over_height;
		total_height -= over_height;
	}

	while (total_height < content_r.fHeight && pix){
		item_height = TPLList_Common_GetItemHeightByPix(self, pix);

		TRect_SetXYWH(&item_rect, x, y, width, item_height);

		switch (in_drawtype){
		case PWS_CONTROL_DRAWTYPE_BUILTIN:
			TPLList_Common_DrawBuiltinItem(self, pix, in_dc, in_pane, &item_rect);
			break;
		case PWS_CONTROL_DRAWTYPE_SKIN:
			TPLList_Common_DrawSkinItem(self, pix, in_dc, in_pane, &item_rect);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}

		y += item_height;
		pix = TPLListItemList_Next(&ctx->fItemList, pix);
		total_height += item_height;
	}

	PWSSetClipRect(in_pane, in_dc, &old_clip);
	TPLPlate_UnlockContext(self);
}

static void
TPLList_Common_GetItemColor(TPLPlate self, slim_pix in_pix, TColor *out_fg, TColor *out_bg)
{
	slim_int state;
	TPWSDrawColors *draw_colors;

	state = TPLList_Common_GetItemState(self, in_pix);
	draw_colors = TPLPlate_GetDrawColors(self);

	if (state & PWS_STATEFLAG_DISABLED){
		if (state & PWS_STATEFLAG_FOCUSED){
			if (state & PWS_STATEFLAG_SELECTED){
				*out_fg = draw_colors->u.List.fDisabledFocusedSelectedItemForeground;
				*out_bg = draw_colors->u.List.fDisabledFocusedSelectedItemBackground;
			}else{
				*out_fg = draw_colors->u.List.fDisabledFocusedItemForeground;
				*out_bg = draw_colors->u.List.fDisabledFocusedItemBackground;
			}
		}else{
			if (state & PWS_STATEFLAG_SELECTED){
				*out_fg = draw_colors->u.List.fDisabledSelectedItemForeground;
				*out_bg = draw_colors->u.List.fDisabledSelectedItemBackground;
			}else{
				*out_fg = draw_colors->u.List.fDisabledItemForeground;
				*out_bg = draw_colors->u.List.fDisabledItemBackground;
			}
		}
	}else{
		if (state & PWS_STATEFLAG_FOCUSED){
			if (state & PWS_STATEFLAG_SELECTED){
				*out_fg = draw_colors->u.List.fSelectedFocusedItemForeground;
				*out_bg = draw_colors->u.List.fSelectedFocusedItemBackground;
			}else{
				*out_fg = draw_colors->u.List.fFocusedItemForeground;
				*out_bg = draw_colors->u.List.fFocusedItemBackground;
			}
		}else{
			if (state & PWS_STATEFLAG_SELECTED){
				*out_fg = draw_colors->u.List.fSelectedItemForeground;
				*out_bg = draw_colors->u.List.fSelectedItemBackground;
			}else{
				SLIM_ASSERT(state == PWS_STATEFLAG_NORMAL);
				*out_fg = TPLList_Common_GetItemColorByPix(self, in_pix);
				if (*out_fg == SLIM_COLOR_TRANSPARENT) {
					*out_fg = draw_colors->fForeground;
				}
				*out_bg = draw_colors->fBackground;
			}
		}
	}
}

void
TPLList_Common_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	TPLListStyle *list_style;
	TPLStyle *style;
	TColor style_color_border[SLIM_STYLE_EDGES];
	TColor style_color_fg, style_color_bg;
	TPWSContentColors *content_colors;

	content_colors = in_status->fContentColors;
	if(TPLList_Common_IsDropDownList(self)){
		TPLPlate choice;
		choice = TPLList_Common_GetOwnerChoice(self);
		style = TPLPlate_GetClassStyle(choice);
		style_color_fg = style->u.fChoice.fDropDownList.fForegroundColor;
		style_color_bg = style->u.fChoice.fDropDownList.fBackgroundColor;
		slim_memcpy(style_color_border, &style->u.fChoice.fDropDownList.fBorderColor, sizeof(TColor) * SLIM_STYLE_EDGES);
		list_style = &style->u.fChoice.fDropDownList.fStyle;
	}else{
		style = TPLPlate_GetClassStyle(self);
		style_color_fg = style->fForegroundColor;
		style_color_bg = style->fBackgroundColor;
		slim_memcpy(style_color_border, &style->fBorderColor, sizeof(TColor) * SLIM_STYLE_EDGES);
		list_style = &style->u.fList;
	}

	/* normal item color */
	if (in_status->fState == PWS_STATEFLAG_DISABLED){
		out_colors->fForeground = list_style->fDisabledTextColor;
		if (content_colors->fBackground != SLIM_COLOR_TRANSPARENT){
			out_colors->fBackground = content_colors->fBackground;
		}else{
			out_colors->fBackground = list_style->fDisabledBackgroundColor;
		}
	}else{
		if (content_colors->fBackground != SLIM_COLOR_TRANSPARENT){
			out_colors->fBackground = content_colors->fBackground;
		}else{
			out_colors->fBackground = style_color_bg;
		}
		if (content_colors->fForeground != SLIM_COLOR_TRANSPARENT){
			out_colors->fForeground = content_colors->fForeground;
		}else{
			out_colors->fForeground = style_color_fg;
		}
	}

	/* disabled item color */
	out_colors->u.List.fDisabledItemForeground = list_style->fDisabledTextColor;
	if (content_colors->fBackground != SLIM_COLOR_TRANSPARENT){
		out_colors->u.List.fDisabledItemBackground = content_colors->fBackground;
	}else{
		out_colors->u.List.fDisabledItemBackground = list_style->fDisabledBackgroundColor;
	}

	/* other item colors */
	out_colors->u.List.fSelectedItemForeground = list_style->fSelectedTextColor;
	out_colors->u.List.fSelectedItemBackground = list_style->fSelectedBackgroundColor;
	out_colors->u.List.fFocusedItemForeground = list_style->fFocusedTextColor;
	out_colors->u.List.fFocusedItemBackground = list_style->fFocusedBackgroundColor;
	out_colors->u.List.fSelectedFocusedItemForeground = list_style->fSelectedFocusedTextColor;
	out_colors->u.List.fSelectedFocusedItemBackground = list_style->fSelectedFocusedBackgroundColor;
	out_colors->u.List.fDisabledFocusedItemForeground = list_style->fDisabledFocusedTextColor;
	out_colors->u.List.fDisabledFocusedItemBackground = list_style->fDisabledFocusedBackgroundColor;
	out_colors->u.List.fDisabledSelectedItemForeground = list_style->fDisabledSelectedTextColor;
	out_colors->u.List.fDisabledSelectedItemBackground = list_style->fDisabledSelectedBackgroundColor;
	out_colors->u.List.fDisabledFocusedSelectedItemForeground = list_style->fDisabledFocusedSelectedTextColor;
	out_colors->u.List.fDisabledFocusedSelectedItemBackground = list_style->fDisabledFocusedSelectedBackgroundColor;

	/* border color */
	slim_memcpy(out_colors->fBorder, style_color_border, sizeof(TColor) * SLIM_STYLE_EDGES);
}

void
TPLList_Common_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	slim_int drawtype;
	TPLListContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	drawtype = TPLPlate_CalcDrawType(self);

	ctx = (TPLListContext *)TPLPlate_LockContext(self);
	if (drawtype == PWS_CONTROL_DRAWTYPE_BUILTIN){
		TPLScrollBar_SetDrawType(ctx->fScrollBar, drawtype);
	}else{
		TPLScrollBar_SetDrawType(ctx->fScrollBar, PWS_CONTROL_DRAWTYPE_DEFAULT);
	}
	TPLPlate_CalcDrawColors(self, drawtype, TPLList_Common_GetState(self), TPLList_Common_GetBackgroundSkin(self), TPLList_Common_CalcDrawColorsDefaultProc);
	TPLPlate_UnlockContext(self);

	/* draw border and background */
	switch (drawtype){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLList_Common_DrawBuiltinBackground(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLList_Common_DrawSkinBackground(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	/* draw items */
	TPLList_Common_DrawItems(self, in_dc, in_pane, drawtype);

	/* draw scrollbar */
	TPLPlate_Draw(in_pane, in_dc, TPLList_Common_GetScrollBar(self), slim_true);
}

#endif /* SLIM_CONFIG_USE_PLATE */
