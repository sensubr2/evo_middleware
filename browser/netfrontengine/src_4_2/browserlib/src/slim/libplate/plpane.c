/*
	plpane.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

struct TPLInvalRectInfo_ {
	TPLPlate fTarget;
	TRect fInvalRect;
};
typedef struct TPLInvalRectInfo_ TPLInvalRectInfo;

#define PLPANE_FLAG_NONE				0x0000
#define PLPANE_FLAG_HAS_VIEW			0x0001
#define PLPANE_FLAG_RESIZED_EMBED		0x0002

struct TPLPaneContext_ {
	slim_int fType;
	slim_int fDeviceType;
	TFrameSetSchemaHandle fFrameSetSchema;
	TOpaqueList fChildren;
	TOpaqueList fHovers;
	TBrowserPane *fBrowserPane;
	TPLPlate fRootPane;
	TPLPlate fRightScrollBar;
	TPLPlate fBottomScrollBar;
	TPLPlate fDrawingHover;
	TRect fViewRect;
	slim_int fFlag;
	slim_pix fPix;
	slim_int fVirtualWidth;
	slim_int fVirtualHeight;
	slim_int fScrollX;
	slim_int fScrollY;
	slim_int fInvalRectNum;
	slim_int fFrameChildPosition;
	TPLInvalRectInfo fInvalRects[PLATE_CONFIG_PANE_INVALRECT_NUM];
};
typedef struct TPLPaneContext_ TPLPaneContext;

static void TPLClassPane_SetInterface(TPLClass *in_cls);
static slim_bool PLPane_ScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int int_delta);
static TPLPlate TPLPane_NewScrollBar(TPLPlate self, slim_bool in_vertical);
static void TPLPane_DeleteScrollBar(TPLPlate self, TPLPlate in_scrollbar);
static void TPLPane_InsetRectByFrameSelectBorder(TPLPlate self, TRect *inout_rect);

slim_bool
TPLGlobal_ClassPane_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}

	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLPaneContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}

	TPLClass_SetType(cls, PLATE_CLASSTYPE_PANE);
	TPLGlobal_Class_Register(self, cls);
	TPLClassPane_SetInterface(cls);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassPane_Finalize(TPLGlobal *self)
{
}

static slim_bool
TPLPane_Initialize(TPLPlate self)
{
	TPLGlobal *global;
	TPLPlate right_scrollbar, bottom_scrollbar;
	TPLPaneContext *ctx;
	TPLClass *cls;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	right_scrollbar = bottom_scrollbar = slim_nil;

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);

	ret = TOpaqueList_Initialize(&(ctx->fChildren));
	if (!ret){
		TPLPlate_UnlockContext(self);
		return slim_false;
	}
	TOpaqueList_MakeEmpty(&(ctx->fChildren));

	ret = TOpaqueList_Initialize(&(ctx->fHovers));
	if (!ret){
		TOpaqueList_Finalize(&(ctx->fChildren));
		TPLPlate_UnlockContext(self);
		return slim_false;
	}
	TOpaqueList_MakeEmpty(&(ctx->fHovers));

	right_scrollbar = TPLPane_NewScrollBar(self, slim_true);
	if (!right_scrollbar){
		goto escape;
	}
	bottom_scrollbar = TPLPane_NewScrollBar(self, slim_false);
	if (!bottom_scrollbar){
		goto escape;
	}

	ctx->fType = PLATE_PANETYPE_NONE;
	ctx->fDeviceType = SLIM_AWS_DEVICE_DISPLAY;
	ctx->fBrowserPane = slim_nil;
	ctx->fFrameSetSchema = slim_nil;
	ctx->fRootPane = slim_nil;
	ctx->fRightScrollBar = right_scrollbar;
	ctx->fBottomScrollBar = bottom_scrollbar;
	ctx->fDrawingHover = slim_nil;
	ctx->fPix = slim_pix_nil;
	ctx->fVirtualWidth = -1;
	ctx->fVirtualHeight = -1;
	ctx->fScrollX = 0;
	ctx->fScrollY = 0;
	ctx->fInvalRectNum = 0;
	ctx->fFrameChildPosition = -1;
	ctx->fFlag = PLPANE_FLAG_NONE;
	TRect_SetXYWH(&ctx->fViewRect, 0, 0, 0, 0);
	
	cls = TPLPlate_GetClass(self);
	TPLScrollBar_SetKnobMinSize(right_scrollbar, cls->fDefaultStyle->u.fPane.fScrollBarKnobMinSize);
	TPLScrollBar_SetKnobMinSize(bottom_scrollbar, cls->fDefaultStyle->u.fPane.fScrollBarKnobMinSize);
	global = TPLPlate_GetGlobal(self);
	if (global->fPref.fPaneScrollBarWidth != -1) {
		TPLPane_SetScrollBarWidth(self, global->fPref.fPaneScrollBarWidth);
	} else {
		TPLPane_SetScrollBarWidth(self, cls->fDefaultStyle->u.fPane.fScrollBarWidth);
	}

	TPLPlate_UnlockContext(self);
	return slim_true;

escape:
	if (bottom_scrollbar) {
		SLIM_ASSERT_MSG(slim_false, "here is not coming.");
		TPLPane_DeleteScrollBar(self, bottom_scrollbar);
	}
	if (right_scrollbar) {
		TPLPane_DeleteScrollBar(self, right_scrollbar);
	}
	TOpaqueList_Finalize(&(ctx->fHovers));
	TOpaqueList_Finalize(&(ctx->fChildren));
	TPLPlate_UnlockContext(self);
	return slim_false;
}

static void
TPLPane_Finalize(TPLPlate self)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);

	if (ctx->fBottomScrollBar){
		TPLPane_DeleteScrollBar(self, ctx->fBottomScrollBar);
	}
	if (ctx->fRightScrollBar){
		TPLPane_DeleteScrollBar(self, ctx->fRightScrollBar);
	}
	TOpaqueList_MakeEmpty(&(ctx->fHovers));
	TOpaqueList_Finalize(&(ctx->fHovers));
	TOpaqueList_MakeEmpty(&(ctx->fChildren));
	TOpaqueList_Finalize(&(ctx->fChildren));

	TPLPlate_UnlockContext(self);
}

static TFrameSetSchemaHandle
TFrameSetSchemaHandle_New(TFrameSetSchema *in_src)
{
	slim_int size;
	TFrameSetSchemaHandle handle;
	TFrameSetSchema *schema;

	size = TFrameSetSchema_StructSize(in_src);
	handle = slim_handle_alloc(size);
	if (handle){
		schema = TFrameSetSchemaHandle_Locate(handle);
		slim_memcpy(schema, in_src, size);
		TFrameSetSchemaHandle_Unlocate(handle);
	}
	return handle;
}

void
TPLPane_SetType(TPLPlate self, slim_int in_type)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fType = in_type;
	TPLPlate_UnlocateContext(self);
}

void
TPLPane_SetDevice(TPLPlate self, slim_int in_dev)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fDeviceType = in_dev;
	TPLPlate_UnlocateContext(self);
}

void
TPLPane_SetBrowserPane(TPLPlate self, TBrowserPane *in_browser_pane)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fBrowserPane = in_browser_pane;
	TPLPlate_UnlocateContext(self);
}

TBrowserPane *
TPLPane_GetBrowserPane(TPLPlate self)
{
	TPLPaneContext *ctx;
	TBrowserPane *browser_pane;
	
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	browser_pane = ctx->fBrowserPane;
	TPLPlate_UnlocateContext(self);
	return browser_pane;
}

TFrameSetSchemaHandle
TPLPane_GetFrameSetSchemaHandle(TPLPlate self)
{
	TFrameSetSchemaHandle frameset_schema_handle;
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = TPLPlate_LocateContext(self);
	frameset_schema_handle = ctx->fFrameSetSchema;
	TPLPlate_UnlocateContext(self);
	return frameset_schema_handle;
}

slim_int
TPLPane_GetType(TPLPlate self)
{
	return slim_handle_peek_int(self, SLIM_OFFSETOF(iTPLPlate, fContext) + SLIM_OFFSETOF(TPLPaneContext, fType));
}

slim_int
TPLPane_GetDevice(TPLPlate self)
{
	return slim_handle_peek_int(self, SLIM_OFFSETOF(iTPLPlate, fContext) + SLIM_OFFSETOF(TPLPaneContext, fDeviceType));
}

static void
TPLInvalRectInfo_Set(TPLInvalRectInfo *self, TPLPlate in_target, TRect *in_inval)
{
	self->fTarget = in_target;
	TRect_SetRect(&self->fInvalRect, in_inval);
}

static void
TPLPane_InvalRectX(TPLPlate self, TPLPlate in_target, TRect *in_r)
{
	slim_int i;
	TRect rect;
	TPLPaneContext *ctx;
	
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	SLIM_ASSERT(ctx->fInvalRectNum < PLATE_CONFIG_PANE_INVALRECT_NUM);
	if (ctx->fInvalRectNum == (PLATE_CONFIG_PANE_INVALRECT_NUM - 1)){
		for (i = 1; i < ctx->fInvalRectNum; i++) {
			TRect_UnionRect(&ctx->fInvalRects[0].fInvalRect, &ctx->fInvalRects[i].fInvalRect, &rect);
			TPLInvalRectInfo_Set(&ctx->fInvalRects[0], slim_nil, &rect);
		}
		ctx->fInvalRectNum = 1;
	}
	for (i = 0; i < ctx->fInvalRectNum; i++) {
		if (TRect_IsRectIn(&ctx->fInvalRects[i].fInvalRect, in_r)) {
			goto escape;
		}
	}
	TPLInvalRectInfo_Set(&ctx->fInvalRects[ctx->fInvalRectNum], in_target, in_r);
	ctx->fInvalRectNum += 1; 
escape:
	TPLPlate_UnlocateContext(self);
}

void
TPLPane_InvalRect(TPLPlate self, TRect *in_r)
{
	PWSInvalRect(self, in_r);
}

static void
TPLPane_InvalRectNoPanePaint(TPLPlate self, TPLPlate in_target, TRect *in_r)
{
	TRect visible, inval;

	if (TPLPane_IsNeedParentUpdate(self, slim_false)) {
		PWSInvalRect(self, in_r);
		return;
	}
	
	TPLPane_GetViewRect(self, &visible);
	TPLPane_ConvertRectToLocal(self, &visible, &visible);
	TPLPane_InsetRectByFrameSelectBorder(self, &visible);

	if (TRect_IntersectRect(&visible, in_r, &inval)) {
		TPLPane_InvalRectX(self, in_target, &inval);
	}
}

static void
TPLPane_UpdateByInvalRectInfo(TPLPlate self, TAWSDrawContext in_dc, TPLInvalRectInfo *in_info)
{
	if (!in_info->fTarget) {
		return;
	}

	SLIM_ASSERT(TPLPlate_IsClassId(in_info->fTarget, PLATE_CLASSID_SCROLLBAR)
		|| TPLPlate_IsClassId(in_info->fTarget, PLATE_CLASSID_BORDER));
	
	TPLPane_SetDrawingHover(self, in_info->fTarget);
	TPLPlate_Draw(self, in_dc, in_info->fTarget, slim_true);
	TPLPane_SetDrawingHover(self, slim_nil);
}

void
TPLPane_Update(TPLPlate self)
{
	TAWSDrawContext dc;
	TBrowser *browser;
	TBrowserPane *pane;
	TPLPaneContext *ctx;
	TRect rect;
	slim_int i, pane_type;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	pane_type = TPLPane_GetType(self);
	if (pane_type == PLATE_PANETYPE_EMBEDWIN){
		browser = TPLPlate_GetBrowser(self);
		pane = TPLPane_GetBrowserPane(self);
		pix = TPLPane_GetPix(self);
	}else{
		browser = slim_nil;
		pane = slim_nil;
		pix = slim_pix_nil;
	}

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	if (ctx->fInvalRectNum == 0 ) {
		goto escape;
	}

	TPLPlate_GetBoundRect(self, &rect);
	TPLPane_ConvertRectToLocal(self, &rect, &rect);
	dc = TPLPane_GetDrawContext(self, &rect);
	if (!dc) {
		goto escape;
	}

	for (i = 0; i < ctx->fInvalRectNum; i++) {
		if (!TPLPane_GetVisibleRect(self, &ctx->fInvalRects[i].fInvalRect, &rect)) {
			continue;
		}
		PWSSetClipRect(self, dc, &rect);
		if (pane_type == PLATE_PANETYPE_EMBEDWIN){
			TBrowser_EmbedNotifyPaint(browser, pane, pix, &rect, dc);
			TPL_DrawGlobalHover(TPLPlate_GetPL(self), dc);
		}else{
			TPLPane_UpdateByInvalRectInfo(self, dc, &ctx->fInvalRects[i]);
		}
	}
	ctx->fInvalRectNum = 0;
	TPLPane_ReleaseDrawContext(self, dc);

escape:
	TPLPlate_UnlockContext(self);
}

void
TPLPane_Repaint(TPLPlate self, TRect *in_rect)
{
	TAWSDrawContext dc;
	TRect clip;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	dc = TPLPane_GetDrawContext(self, in_rect);
	if (dc) {
		PWSGetRootPaneClipRect(self, dc, &clip);
		PWSSetClipRect(self, dc, in_rect);
		TBrowser_PanePaintByOriginalCoordinate(TPLPlate_GetBrowser(self), TPLPane_GetBrowserPane(self), dc, in_rect);
		PWSSetRootPaneClipRect(self, dc, &clip);
		TPLPane_ReleaseDrawContext(self, dc);
	}
}

static slim_bool
TPLPane_AppendBorder(TPLPlate self, slim_bool in_vertical)
{
	TPLPlate border;
	TAWSControlInfo info;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	border = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_BORDER);
	if (!border){
		return slim_false;
	}

	slim_memset(&info, 0, sizeof(TAWSControlInfo));
	info.fVertical = in_vertical;
	if (!TPLPlate_SetControlInfo(border, &info)){
		goto escape;
	}
	TPLPlate_SetParent(border, self);
	TPLPlate_SetPix(border, slim_pix_nil);

	if (!TPLPane_AppendChild(self, border)) {
		goto escape;
	}
	if (!TPLPane_AppendHover(self, border)) {
		TPLPane_RemoveChild(self, border);
		goto escape;
	}
	return slim_true;

escape:
	TPLPlate_Delete(border);
	return slim_false;
}

static void
TPLPane_RemoveBorder(TPLPlate self, TPLPlate in_border)
{
	TPLPane_RemoveHover(self, in_border);
	TPLPane_RemoveChild(self, in_border);
	TPLPlate_Delete(in_border);
}

static void
TPLPane_SetBorderProperties(TPLPlate self, TPLPlate in_border, TColor in_color, slim_bool in_frameborder, slim_bool in_noresize, slim_int in_index)
{
	TPageInputValue value;

	SLIM_ASSERT(TPLPlate_IsClassId(in_border, PLATE_CLASSID_BORDER));

	value.fValueType = SLIM_PAGEINPUT_STYLE_COLOR;
	value.u.fColor.fColor = in_color;
	TPLPlate_SetControlValue(in_border, &value);

	value.fValueType = SLIM_PAGEINPUT_STYLE_FRAMEBORDER;
	value.u.fFrameBorder = in_frameborder;
	TPLPlate_SetControlValue(in_border, &value);

	value.fValueType = SLIM_PAGEINPUT_STYLE_NORESIZE;
	value.u.fNoResize = in_noresize;
	TPLPlate_SetControlValue(in_border, &value);

	TPLBorder_SetFrameIndex(in_border, in_index);
}

static TPLPlate
TPLPane_NewScrollBar(TPLPlate self, slim_bool in_vertical)
{
	TPLPlate scrollbar;
	TAWSControlInfo info;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	scrollbar = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_SCROLLBAR);
	if (!scrollbar){
		return slim_nil;
	}
	slim_memset(&info, 0, sizeof(TAWSControlInfo));
	info.fVertical = in_vertical;
	if (!TPLPlate_SetControlInfo(scrollbar, &info)) {
		goto escape;
	}

	TPLPlate_SetDisabled(scrollbar, slim_false);
	TPLPlate_SetParent(scrollbar, self);
	TPLScrollBar_SetButtonDelta(scrollbar, 16);
	TPLScrollBar_SetScrollBarProc(scrollbar, PLPane_ScrollCallback, slim_nil);
	TPLPlate_SetPix(scrollbar, slim_pix_nil);
	TPLPlate_SetVisible(scrollbar, slim_false);
	if (!TPLPane_AppendChild(self, scrollbar)) {
		goto escape;
	}
	if (!TPLPane_AppendHover(self, scrollbar)) {
		TPLPane_RemoveChild(self, scrollbar);
		goto escape;
	}
	return scrollbar;

escape:
	TPLPlate_Delete(scrollbar);
	return slim_nil;
}

static void
TPLPane_DeleteScrollBar(TPLPlate self, TPLPlate in_scrollbar)
{
	TPLPane_RemoveHover(self, in_scrollbar);
	TPLPane_RemoveChild(self, in_scrollbar);
	TPLPlate_Delete(in_scrollbar);
}

void
TPLPane_SetScrollBarWidth(TPLPlate self, slim_int in_width)
{
	TPLPlate scrollbar;

	SLIM_ASSERT(in_width != -1);

	scrollbar = TPLPane_GetScrollBar(self, slim_true);
	TPLScrollBar_SetWidth(scrollbar, in_width);
	scrollbar = TPLPane_GetScrollBar(self, slim_false);
	TPLScrollBar_SetWidth(scrollbar, in_width);
}

TPLPlate
TPLPane_GetScrollBar(TPLPlate self, slim_bool in_vertical)
{
	TPLPlate scrollbar;
	TPLPaneContext *ctx;
	
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	if (in_vertical){
		scrollbar = ctx->fRightScrollBar;
	}else{
		scrollbar = ctx->fBottomScrollBar;
	}
	TPLPlate_UnlocateContext(self);

	return scrollbar;
}

static void
TPLPane_SetScrollBarIsDouble(TPLPlate self)
{
	TPLPlate right_scrollbar, bottom_scrollbar;
	slim_bool is_double_bar;

	right_scrollbar = TPLPane_GetScrollBar(self, slim_true);
	bottom_scrollbar = TPLPane_GetScrollBar(self, slim_false);
	if (TPLPlate_IsShow(right_scrollbar) && TPLPlate_IsShow(bottom_scrollbar)){
		is_double_bar = slim_true;
	}else{
		is_double_bar = slim_false;
	}
	TPLScrollBar_SetDoubleBar(right_scrollbar, is_double_bar);
	TPLScrollBar_SetDoubleBar(bottom_scrollbar, is_double_bar);
}
#ifdef STB_PATCHES_111 
slim_bool TPLPane_IsScrollBarShown(TPLPlate self, slim_bool in_vertical)
{
	TPLPlate scrollbar;
	scrollbar = TPLPane_GetScrollBar(self, in_vertical);
	return TPLPlate_IsVisible(scrollbar);
}
#endif /* STB_PATCHES_111 */
void
TPLPane_ShowScrollBar(TPLPlate self, slim_bool in_vertical, slim_bool in_show)
{
	TPLPlate scrollbar;
	TRect rect;

	scrollbar = TPLPane_GetScrollBar(self, in_vertical);
	if (in_show){
		if (!TPLPlate_IsVisible(scrollbar)){
			TPLPlate_SetVisible(scrollbar, slim_true);
			TPLPlate_Show(scrollbar, in_show);
			TPLPlate_GetBoundRect(self, &rect);
			TPLPane_UpdateContentRect(self, &rect);
			TPLPlate_SetDirty(scrollbar, slim_true);
		}
	}else{
		if (TPLPlate_IsVisible(scrollbar)){
			TPLPlate_Show(scrollbar, in_show);
			TPLPlate_SetVisible(scrollbar, slim_false);
			TPLPlate_GetBoundRect(self, &rect);
			TPLPane_UpdateContentRect(self, &rect);
			TPLPlate_SetDirty(scrollbar, slim_false);
		}
	}
	TPLPane_SetScrollBarIsDouble(self);
}

void
TPLPane_SetScrollBarPos(TPLPlate self, slim_bool in_vertical, slim_int in_start, slim_int in_len, slim_int in_denom)
{
	TPageInputValue val;
	TPLPlate scrollbar;
	TRect rect, view_rect, intersect;

	scrollbar = TPLPane_GetScrollBar(self, in_vertical);
	val.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
	val.u.fScrollBar.fStart = in_start;
	val.u.fScrollBar.fLength = in_len;
	val.u.fScrollBar.fDenom = in_denom;
	TPLPlate_SetControlValue(scrollbar, &val);

	if (TPLPlate_IsShow(scrollbar)) {
		TPLPane_GetViewRect(self, &view_rect);
		TPLPane_ConvertRectToLocal(self, &view_rect, &view_rect);
		TPLPlate_GetBoundRect(scrollbar, &rect);
		if (TRect_IntersectRect(&view_rect, &rect, &intersect)) {
			/*
			 * Temporary fix for the nf34-2438.
			 * The function of TBrowserPane_AWSUpdatePane is not called in the case of large scroll.
			 * (See the TPageLayout_ScrollByX in the "slim_layout.c".)
			 */
			TPLPlate_SetDirty(scrollbar, slim_true);
			TPLPane_InvalRectNoPanePaint(self, scrollbar, &intersect);
		}
	}
}

static slim_bool
PLPane_ScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position)
{
	TPLPlate pane;
	slim_int x, y;
	TPageInputValue value;
	TPLPlate vertical_scrollbar, horizontal_scrollbar;
	slim_bool is_vertical;

	pane = TPLPlate_GetParent(in_scrollbar);

	SLIM_ASSERT(TPLPlate_IsClassId(in_scrollbar, PLATE_CLASSID_SCROLLBAR));
	SLIM_ASSERT(TPLPlate_IsClassId(pane, PLATE_CLASSID_PANE));

	is_vertical = TPLScrollBar_IsVertical(in_scrollbar);

	if (is_vertical) {
		vertical_scrollbar = in_scrollbar;
		horizontal_scrollbar = TPLPane_GetScrollBar(pane, slim_false);
	}else{
		vertical_scrollbar = TPLPane_GetScrollBar(pane, slim_true);
		horizontal_scrollbar = in_scrollbar;
	}

	value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
	if (is_vertical) {
		TPLPlate_GetControlValue(horizontal_scrollbar, &value);
		x = value.u.fScrollBar.fStart;
		y = in_position;
	}else{
		TPLPlate_GetControlValue(vertical_scrollbar, &value);
		x = in_position;
		y = value.u.fScrollBar.fStart;
	}

	TBrowser_PaneScrollTo(TPLPlate_GetBrowser(pane), TPLPane_GetBrowserPane(pane), x, y);

	return slim_true;
}

static void
TPLPane_CalcViewRectOne(TPLPlate self)
{
	TPL *pl;
	TRect intersect, bound, view, parent_content, parent_view;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	if (!TPLPlate_IsShow(self)) {
		goto escape;
	}

	pl = TPLPlate_GetPL(self);
	if (TPLPane_IsBottomPane(self)) {
		if (pl->fUseVirtualVisibleRect) {
			TRect_SetRect(&view, &pl->fVirtualVisibleRect);
		} else {
			TPLPlate_GetBoundRect(self, &view);
		}
		TPLPane_SetViewRect(self, &view);
		TPLPane_SetView(self, slim_true);
		return;
	}
	
	TPLPane_GetViewRect(TPLPlate_GetParent(self), &parent_view);
	TPLPlate_GetContentRect(TPLPlate_GetParent(self), &parent_content);
	if (!TRect_IntersectRect(&parent_view, &parent_content, &intersect)) {
		goto escape;
	}

	TPLPlate_GetBoundRect(self, &bound);
	if (TRect_IntersectRect(&intersect, &bound, &view)) {
		TPLPane_SetViewRect(self, &view);
		TPLPane_SetView(self, slim_true);
		return;
	}

escape:
	TRect_SetXYWH(&view, 0, 0, 0, 0);
	TPLPane_SetViewRect(self, &view);
	TPLPane_SetView(self, slim_false);
}

void
TPLPane_CalcViewRect(TPLPlate self)
{
	TPLPlate child;
	TPLPaneContext *ctx;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	/*SLIM_DP(("CalcViewRect() %08x", self));*/
	TPLPane_CalcViewRectOne(self);

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &ctx->fChildren;
	pix = TOpaqueList_First(list);
	while (pix){
		child = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (TPLPlate_IsPane(child)){
			TPLPane_CalcViewRect(child);
		}
		pix = TOpaqueList_Next(list, pix);
	}

	TPLPlate_UnlockContext(self);
}

slim_bool
TPLPane_IsFrameSet(TPLPlate self)
{
	TPLPaneContext *ctx;
	slim_bool ret;

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	if (ctx->fFrameSetSchema || (PLATE_PANETYPE_FRAMESET == ctx->fType)){
		ret = slim_true;
	}else{
		ret = slim_false;
	}
	TPLPlate_UnlocateContext(self);
	return ret;
}

static slim_int
TPLPane_GetFrameChildPosition(TPLPlate self)
{
	/* 
	 * The Scrollbar(vartical and horizontal) is always included in the fChildren.
	 * The fChildren's data structure should change to the Tree from the List.
	 */
	TPLPaneContext *ctx;
	slim_int ret;

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ret = ctx->fFrameChildPosition;
	TPLPlate_UnlocateContext(self);

	return ret;
}

slim_bool
TPLPane_SetFrameSetSchema(TPLPlate self, TFrameSetSchema *in_schema, TAWSPane *in_pane)
{
	TPLPaneContext *ctx;
	slim_int i, frame_item;
	TPLPlate frame_child;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	ctx->fFrameSetSchema = TFrameSetSchemaHandle_New(in_schema);
	if (!ctx->fFrameSetSchema) {
		TPLPlate_UnlockContext(self);
		return slim_false;
	}
	/* 
	 * If you use the PseudoFrame, the SplitPane is made as the InsidePane. 
	 * When the mode is switched, both pane will exist.
	 * Therefore, the starting position of frame datas changes dynamically.(See. nf34-2729)
	 */
	ctx->fFrameChildPosition = TOpaqueList_Items(&(ctx->fChildren));

	TPLPlate_UnlockContext(self);

	frame_item = 0;
	for (i = 0; i < in_schema->fCols * in_schema->fRows; i++){
		frame_child = in_pane[i];
		SLIM_ASSERT(!TPLPlate_IsNative(frame_child));
		SLIM_ASSERT(TPLPlate_IsClassId(frame_child, PLATE_CLASSID_PANE));
		if (!TPLPane_AppendChild(self, frame_child)) {
			goto escape;
		}
		TPLPlate_SetParent(frame_child, self);
		/*SLIM_DP(("SetFrameSetSchema(): pane:%08x, child:%08x", self, frame_child));*/
		TPLPlate_Show(frame_child, slim_true);
		frame_item++;
	}

	for (i = 0; i < in_schema->fCols -1; i++) {
		if (!TPLPane_AppendBorder(self, slim_true)) {
			goto escape;
		}
		frame_item++;
	}
	for (i = 0; i < in_schema->fRows -1; i++ ){
		if (!TPLPane_AppendBorder(self, slim_false)) {
			goto escape;
		}
		frame_item++;
	}
	return slim_true;

escape:
	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &(ctx->fChildren);
	pix = TOpaqueList_Nth(list, TPLPane_GetFrameChildPosition(self));
	for(i = 0; i < frame_item; i++) {
		SLIM_ASSERT(pix);
		frame_child = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (TPLPlate_IsPane(frame_child)) {
			TPLPane_RemoveChild(self, frame_child);
		} else {
			TPLPane_RemoveBorder(self, frame_child);
		}
		pix = TOpaqueList_Next(list, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if (!pix)
			break;
#endif
	}

	TFrameSetSchemaHandle_Delete(ctx->fFrameSetSchema);
	ctx->fFrameSetSchema = slim_nil;
	TPLPlate_UnlockContext(self);
	return slim_false;
}

void
TPLPane_UnsetFrameSetSchema(TPLPlate self)
{
	TPLPaneContext *ctx;
	TFrameSetSchema *frameset_schema;
	TPLPlate frame_child;
	slim_int index, border_index, frame_items;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);

	frameset_schema = TFrameSetSchemaHandle_Lock(ctx->fFrameSetSchema);
	border_index = frameset_schema->fCols * frameset_schema->fRows;
	frame_items = border_index + (frameset_schema->fCols - 1) + (frameset_schema->fRows - 1);
	list = &(ctx->fChildren);
	pix = TOpaqueList_Nth(list, TPLPane_GetFrameChildPosition(self));
	for (index = 0; index < frame_items; index++) {
		SLIM_ASSERT(pix);
		frame_child = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (TPLPlate_IsPane(frame_child)) {
			TPLPane_RemoveChild(self, frame_child);
		} else {
			TPLPane_RemoveBorder(self, frame_child);
		}
		pix = TOpaqueList_Next(list, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if (!pix)
			break;
#endif
	}
	TFrameSetSchemaHandle_Unlock(ctx->fFrameSetSchema);
	TFrameSetSchemaHandle_Delete(ctx->fFrameSetSchema);
	ctx->fInvalRectNum = 0;
	ctx->fFrameChildPosition = -1;
	ctx->fFrameSetSchema = slim_nil;
	TPLPlate_UnlockContext(self);
}

void
TPLPane_Revalidate(TPLPlate self, slim_int in_width, slim_int in_height)
{
	TPLPaneContext *ctx;
	TBrowserWindow *brwin;
	TBrowserPane *brpane;
	slim_int ix, iy, x, y, virtual_width, virtual_height;
	slim_int base_x, base_y;
	TFrameSchema *frame_x, *frame_y;
	TFrameSetSchema *frameset_schema;
	slim_bool noresize, frame_border_style;
	slim_int index, border_index;
	TPLPlate frame_child, right_border, bottom_border;
	TRect rect, bound;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	brpane = TPLPane_GetBrowserPane(self);
	if (!brpane) {
		return;
	}
	brwin = TBrowserPane_BrowserWindow(brpane);
	if (!TPLPane_IsRoot(self)) {
		if ((brpane->fContent == slim_nil)&&(!TPLPane_IsFrameSet(self))) {
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
			if(!brwin->fApp->fEnableDrawAtOnce) {
				TPLPane_ForceFillWhite(self); /* This pane must be drawn. But not drawn by TPageLayout_Resize(). */
			}
#else
			TPLPane_ForceFillWhite(self);
#endif
#else
			TPLPane_ForceFillWhite(self);
#endif
		} else {
			TBrowser_PaneResize(TPLPlate_GetBrowser(self), brpane);
		}
	}

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	if (!ctx->fFrameSetSchema) {
		if (TPLPane_IsFrameSet(self)) {
			TPLPane_ForceFillWhite(self);
		}
		goto escape;
	}

	
	frameset_schema = TFrameSetSchemaHandle_Lock(ctx->fFrameSetSchema);

	PWSGetPaneVirtualGeometryIncludeScrollbar(self, &virtual_width, &virtual_height);

	virtual_width = (virtual_width < 0) ? in_width : virtual_width;
	virtual_height = (virtual_height < 0) ? in_height : virtual_height;
	TFrameSetSchema_ToPixelSizeOnVirtualGeometry(frameset_schema, in_width, in_height, virtual_width, virtual_height);

	TPLPlate_GetBoundRect(self, &bound);
	
	list = &ctx->fChildren;

	border_index = frameset_schema->fCols * frameset_schema->fRows + TPLPane_GetFrameChildPosition(self);
	pix = TOpaqueList_Nth(list, border_index);
	
	x = 0;
	for (ix = 0; ix < frameset_schema->fCols - 1; ix++) {
		frame_x = &frameset_schema->fFrameSchema[ix];
		x += frame_x->fPixelSize;
		if (frameset_schema->fBorderSize > 0) {
			SLIM_ASSERT(pix);
			right_border = (TPLPlate)TOpaqueList_GetItem(list, pix);
			noresize = frame_x->fNoResize || (frame_x + 1)->fNoResize;
			frame_border_style = frame_x->fFrameBorderStyle || (frame_x + 1)->fFrameBorderStyle;
			TPLPlate_MoveTo(right_border, x, 0);
			TPLPlate_Resize(right_border, frameset_schema->fBorderSize, bound.fHeight);
			TPLPane_SetBorderProperties(self, right_border, frame_x->fBorderColor, frame_border_style, noresize, ix);
			TPLPlate_Show(right_border, slim_true);
			TPLPlate_GetBoundRect(right_border, &rect);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
			if(!brwin->fApp->fEnableDrawAtOnce) {
 				TPLPane_InvalRectNoPanePaint(self, right_border, &rect);
			}
#else
			TPLPane_InvalRectNoPanePaint(self, right_border, &rect);
#endif
#else
			TPLPane_InvalRectNoPanePaint(self, right_border, &rect);
#endif
			x += frameset_schema->fBorderSize;
		}
		border_index++;
		pix = TOpaqueList_Next(list, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if(!pix)
			break;
#endif
	}

	border_index = frameset_schema->fCols * frameset_schema->fRows + (frameset_schema->fCols - 1) + TPLPane_GetFrameChildPosition(self);
	pix = TOpaqueList_Nth(list, border_index);
	y = 0;
	for (iy = 0; iy < frameset_schema->fRows -1; iy++) {
		frame_y = &frameset_schema->fFrameSchema[frameset_schema->fCols + iy];
		y += frame_y->fPixelSize;
		if (frameset_schema->fBorderSize > 0) {
			SLIM_ASSERT(pix);
			bottom_border = (TPLPlate)TOpaqueList_GetItem(list, pix);
			noresize = frame_y->fNoResize || (frame_y + 1)->fNoResize;
			frame_border_style = frame_y->fFrameBorderStyle || (frame_y + 1)->fFrameBorderStyle;
			TPLPlate_MoveTo(bottom_border, 0, y);
			TPLPlate_Resize(bottom_border, bound.fWidth, frameset_schema->fBorderSize);
			TPLPane_SetBorderProperties(self, bottom_border, frame_y->fBorderColor, frame_border_style, noresize, iy);
			TPLPlate_Show(bottom_border, slim_true);
			TPLPlate_GetBoundRect(bottom_border, &rect);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
			if(!brwin->fApp->fEnableDrawAtOnce) {
				TPLPane_InvalRectNoPanePaint(self, bottom_border, &rect);
			}
#else
			TPLPane_InvalRectNoPanePaint(self, bottom_border, &rect);
#endif
#else
			TPLPane_InvalRectNoPanePaint(self, bottom_border, &rect);
#endif
			y += frameset_schema->fBorderSize;
		}
		border_index++;
		pix = TOpaqueList_Next(list, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if(!pix)
			break;
#endif
	}

	base_x = bound.fX;
	base_y = bound.fY;
	index = 0;
	pix = TOpaqueList_Nth(list, TPLPane_GetFrameChildPosition(self));
	y = base_y;
	for (iy = 0; iy < frameset_schema->fRows; iy++){
		frame_y = &frameset_schema->fFrameSchema[frameset_schema->fCols + iy];
		x = base_x;
		for (ix = 0; ix < frameset_schema->fCols; ix++){
			SLIM_ASSERT(pix);
			frame_child =(TPLPlate)TOpaqueList_GetItem(list, pix);
			frame_x = &frameset_schema->fFrameSchema[ix];
			if (TBrowserWindow_SelectedPane(brwin) != TPLPane_GetBrowserPane(frame_child)){
				TRect_SetXYWH(&rect, x, y, frame_x->fPixelSize, frame_y->fPixelSize);
				TPLPane_SetBoundRect(frame_child, &rect);
				TPLPane_CalcViewRect(frame_child);
			}

			if (TBrowserWindow_SelectedPane(brwin) != TPLPane_GetBrowserPane(frame_child)){
				TPLPane_SetVirtualSize(frame_child, frame_x->fVirtualPixelSize, frame_y->fVirtualPixelSize);
				TPLPane_Revalidate(frame_child, frame_x->fPixelSize, frame_y->fPixelSize);
			}
			x += frame_x->fPixelSize + frameset_schema->fBorderSize;
			index++;
			pix = TOpaqueList_Next(list, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
			if(!pix)
				break;
#endif
		}
		y += frame_y->fPixelSize + frameset_schema->fBorderSize;
	}
	TFrameSetSchemaHandle_Unlock(ctx->fFrameSetSchema);

escape:
	if (TPLPlate_IsFocused(self)) {
		/* force update the frameselectborder */
		TPLPane_InvalFrameSelectBorder(self);
	}
	
	TPLPlate_UnlockContext(self);
	TPLPane_Update(self);
}

slim_pix
TPLPane_AppendChild(TPLPlate self, TPLPlate in_plate)
{
	TPLPaneContext *ctx;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	pix = TOpaqueList_Append(&(ctx->fChildren), (slim_opaque)in_plate);
	TPLPlate_UnlockContext(self);
	return pix;
}

void
TPLPane_RemoveChild(TPLPlate self, TPLPlate in_plate)
{
	TPLPaneContext *ctx;
	TPLPlate child;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &ctx->fChildren;
	pix = TOpaqueList_First(list);
	while (pix){
		child = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (child == in_plate){
			if (TPLPlate_IsFocused(in_plate)) {
				TPLPlate_Blur(in_plate);
			}
			TOpaqueList_Remove(list, pix);
			break;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	TPLPlate_UnlockContext(self);

	SLIM_ASSERT(pix != 0); /* if pix == 0, self is not appended. */
}

void
TPLPane_SetDrawingHover(TPLPlate self, TPLPlate in_hover)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fDrawingHover = in_hover;
	TPLPlate_UnlocateContext(self);
}

TPLPlate
TPLPane_GetDrawingHover(TPLPlate self)
{
	TPLPaneContext *ctx;
	TPLPlate hover;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	hover = ctx->fDrawingHover;
	TPLPlate_UnlocateContext(self);
	return hover;
}

slim_bool
TPLPane_IsDrawingHover(TPLPlate self)
{
	TPLPaneContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ret = (ctx->fDrawingHover? slim_true: slim_false);
	TPLPlate_UnlocateContext(self);
	return ret;
}

slim_pix
TPLPane_AppendHover(TPLPlate self, TPLPlate in_plate)
{
	TPLPaneContext *ctx;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	pix = TOpaqueList_Append(&(ctx->fHovers), (slim_opaque)in_plate);
	TPLPlate_UnlockContext(self);
	return pix;
}

void
TPLPane_RemoveHover(TPLPlate self, TPLPlate in_plate)
{
	TPLPaneContext *ctx;
	TPLPlate hover;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &ctx->fHovers;
	pix = TOpaqueList_First(list);
	while (pix){
		hover = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (hover == in_plate){
			TOpaqueList_Remove(list, pix);
			break;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	TPLPlate_UnlockContext(self);
}

void
TPLPane_SetRoot(TPLPlate self, TPLPlate in_rootpane)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fRootPane = in_rootpane;
	TPLPlate_UnlocateContext(self);
}

TPLPlate
TPLPane_GetRoot(TPLPlate self)
{
	TPLPlate pane;
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	pane = ctx->fRootPane;
	TPLPlate_UnlocateContext(self);
	return pane;
}

slim_bool
TPLPane_IsRoot(TPLPlate self)
{
	TPLPaneContext *ctx;
	slim_bool is_root;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	is_root = (self == ctx->fRootPane);
	TPLPlate_UnlocateContext(self);
	return is_root;
}

void
TPLPane_ConvertPositionToGlobal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y)
{
	TRect rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	TPLPlate_GetBoundRect(self, &rect);
	*out_x = in_x + rect.fX;
	*out_y = in_y + rect.fY;
}

void
TPLPane_ConvertPositionToLocal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y)
{
	TRect rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	TPLPlate_GetBoundRect(self, &rect);
	*out_x = in_x - rect.fX;
	*out_y = in_y - rect.fY;
}

void
TPLPane_ConvertRectToGlobal(TPLPlate self, TRect *in_r, TRect *out_r)
{
	TRect rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	TPLPlate_GetBoundRect(self, &rect);
	out_r->fX = in_r->fX + rect.fX;
	out_r->fY = in_r->fY + rect.fY;
	out_r->fWidth = in_r->fWidth;
	out_r->fHeight = in_r->fHeight;
}

void
TPLPane_ConvertRectToLocal(TPLPlate self, TRect *in_r, TRect *out_r)
{
	TRect rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	TPLPlate_GetBoundRect(self, &rect);
	out_r->fX = in_r->fX - rect.fX;
	out_r->fY = in_r->fY - rect.fY;
	out_r->fWidth = in_r->fWidth;
	out_r->fHeight = in_r->fHeight;
}

slim_bool
TPLPane_IsBottomPane(TPLPlate self)
{
	TPLPlate selected_pane;

	selected_pane = TPL_GetSelectedPane(TPLPlate_GetPL(self));
	if (selected_pane){
		return (self == selected_pane? slim_true: slim_false);
	}else{
		return TPLPane_IsRoot(self);
	}
}

#ifdef PLATE_CONFIG_SPEEDUP_IFRAMESCROLL
/*
 * The simple method to check the object overlap.
 * But it is not considered, except for the "position:fixed" and the "position:absolute".
 * In those case, the problem of drawing is occur. (See the reproduction contents of nf34-2878.)
 */
static slim_bool
TPageEditor_HasZOrderContext(TPageEditor *self)
{
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir;
	slim_bool found;
	TEditorItem *item;

	TTreeTraverse_Initialize(&trav, self->fContextRoot, SLIM_DOWN);
	found = slim_false;
	for (;;) {
		if (TTreeTraverse_Visited(&trav, self->fContextRoot, SLIM_UP)) {
			break;
		}
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
				if (self->fContextRoot != pix) {
					found = slim_true;
				}
				break;
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
			case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
			case SLIM_EDITOR_TYPEID_INLINECONTEXT:
				break;
			default:
				TPageEditorTraverse_SkipDescendants(&trav);
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (found) {
				break;
			}
		}
	}

	return found;
}

static slim_bool
TPLPane_IsObjectOverlap(TPLPlate self)
{
	TBrowserPane *brpane;
	TPLPlate pane, bottom;

	bottom = TPL_GetBottomPane(TPLPlate_GetPL(self));

	pane = self;
	for (;;) {
		pane = TPLPlate_GetParent(pane);
		if (!pane) {
			break;
		}
		brpane = TPLPane_GetBrowserPane(pane); 
		if (TPageEditor_HasZOrderContext(&(brpane->fPageLayout.fPageEditor))) {
			return slim_true;
		}
		SLIM_ASSERT(TPLPlate_IsClassId(pane, PLATE_CLASSID_PANE));
		if (pane == bottom) {
			break;
		}
	}
	return slim_false;
}
#endif /* PLATE_CONFIG_SPEEDUP_IFRAMESCROLL */

slim_bool
TPLPane_IsNeedParentUpdate(TPLPlate self, slim_bool in_check_overlap)
{
	TPLPlate pane, bottom;

	bottom = TPL_GetBottomPane(TPLPlate_GetPL(self));
	if (self == bottom) {
		return slim_false;
	}

	pane = self;
	for (;;) {
		if (TPLPane_GetType(pane) == PLATE_PANETYPE_IFRAME) {
#ifdef PLATE_CONFIG_SPEEDUP_IFRAMESCROLL
			if (in_check_overlap) {
				if (!TPLPane_IsObjectOverlap(pane)) { 
					return slim_false;
				}
			}
#endif
			return slim_true;
		}
		pane = TPLPlate_GetParent(pane);
		if (!pane) {
			break;
		}
		SLIM_ASSERT(TPLPlate_IsClassId(pane, PLATE_CLASSID_PANE));
		if (pane == bottom) {
			break;
		}
	}
	return slim_false;
}

void
TPLPane_UpdateContentRect(TPLPlate self, TRect *in_r)
{
	TRect rect, content_r;
	TPLPlate scrollbar;

	/*SLIM_DP(("UpdateContentRect() %08x (%d,%d)-(%d,%d)", self, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));*/
	TRect_SetRect(&content_r, in_r);

	TRect_SetRect(&rect, in_r);
	scrollbar = TPLPane_GetScrollBar(self, slim_true);
	rect.fX = in_r->fWidth - TPLScrollBar_GetWidth(scrollbar);
	rect.fY = 0;
	rect.fWidth = TPLScrollBar_GetWidth(scrollbar);
	rect.fHeight = in_r->fHeight;
	TPLPlate_SetBoundRect(scrollbar, &rect);
	if (TPLPlate_IsShow(scrollbar)){
		content_r.fWidth -= rect.fWidth;
	}

	TRect_SetRect(&rect, in_r);
	scrollbar = TPLPane_GetScrollBar(self, slim_false);
	rect.fX = 0;
	rect.fY = in_r->fHeight - TPLScrollBar_GetWidth(scrollbar);
	rect.fWidth = in_r->fWidth;
	rect.fHeight = TPLScrollBar_GetWidth(scrollbar);
	TPLPlate_SetBoundRect(scrollbar, &rect);
	if (TPLPlate_IsShow(scrollbar)){
		content_r.fHeight -= rect.fHeight;
	}

	TPLPlate_SetContentRect(self, &content_r);
	TPLPane_CalcViewRect(self);
}

void
TPLPane_SetBoundRect(TPLPlate self, TRect *in_r)
{
	TRect rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	TPLPlate_SetBoundRect(self, in_r);

	TPLPane_UpdateContentRect(self, in_r);

	TRect_SetRect(&rect, in_r);
	TRect_Offset0(&rect);
}

void
TPLPane_SetVirtualSize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	TPLPaneContext *ctx;

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fVirtualWidth = in_width;
	ctx->fVirtualHeight = in_height;
	TPLPlate_UnlocateContext(self);
}

void
TPLPane_GetVirtualSize(TPLPlate self, slim_int *out_width, slim_int *out_height)
{
	TPLPaneContext *ctx;

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	*out_width = ctx->fVirtualWidth;
	*out_height = ctx->fVirtualHeight;
	TPLPlate_UnlocateContext(self);
}

void
TPLPane_SetView(TPLPlate self, slim_bool in_has_view)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLPANE_FLAG_HAS_VIEW, in_has_view);
	TPLPlate_UnlocateContext(self);
}

slim_bool
TPLPane_HasView(TPLPlate self)
{
	slim_bool ret;
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	if (TPLPane_IsFrameSet(self)
		&& TPLPane_IsDrawingHover(self)){
		ret = slim_true;
	}else{
		ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
		ret = SLIM_FLAG_CK(ctx, PLPANE_FLAG_HAS_VIEW) ? slim_true : slim_false;
		TPLPlate_UnlocateContext(self);
	}
	return ret;
}

void
TPLPane_SetResizedEmbed(TPLPlate self, slim_bool in_resized)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	SLIM_ASSERT(TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN);

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLPANE_FLAG_RESIZED_EMBED, in_resized);
	TPLPlate_UnlocateContext(self);
}

slim_bool
TPLPane_IsResizedEmbed(TPLPlate self)
{
	slim_bool ret;
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	SLIM_ASSERT(TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN);

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLPANE_FLAG_RESIZED_EMBED) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}


void
TPLPane_SetViewRect(TPLPlate self, TRect *in_r)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	TRect_SetRect(&ctx->fViewRect, in_r);
	TPLPlate_UnlocateContext(self);
}

void
TPLPane_GetViewRect(TPLPlate self, TRect *out_r)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	TRect_SetRect(out_r, &ctx->fViewRect);
	TPLPlate_UnlocateContext(self);
}

static void
TPLPane_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TRect rect;
	TPLPlate child;
	TPLPaneContext *ctx;
	TOpaqueList *list;
	slim_pix pix;
	slim_int dx, dy;

	/* move self */
	TPLPlate_GetBoundRect(self, &rect);
	dx = in_x - rect.fX;
	dy = in_y - rect.fY;
	rect.fX = in_x;
	rect.fY = in_y;
	TPLPane_SetBoundRect(self, &rect);

	/* move children */
	if (PLATE_PANETYPE_IFRAME == TPLPane_GetType(self)
		|| TPLPane_IsFrameSet(self)){
		ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
		list = &ctx->fChildren;
		pix = TOpaqueList_First(list);
		while (pix){
			child = (TPLPlate)TOpaqueList_GetItem(list, pix);
			if (TPLPlate_IsClassId(child, PLATE_CLASSID_PANE)){
				TPLPlate_GetBoundRect(child, &rect);
				TPLPlate_MoveTo(child, rect.fX + dx, rect.fY + dy);
			}
			pix = TOpaqueList_Next(list, pix);
		}
		TPLPlate_UnlockContext(self);
	}
	TPLPane_CalcViewRect(self);
}

void
TPLPane_SetPix(TPLPlate self, slim_pix in_pix)
{
	TPLPaneContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	ctx->fPix = in_pix;
	TPLPlate_UnlocateContext(self);
}

slim_pix
TPLPane_GetPix(TPLPlate self)
{
	TPLPaneContext *ctx;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	pix = ctx->fPix;
	TPLPlate_UnlocateContext(self);
	return pix;
}

static slim_bool
TPLPane_Focus(TPLPlate self)
{
	TPL *pl;
	TPLPlate focused;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	pl = TPLPlate_GetPL(self);
	if (TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN) {
		focused = TPL_GetFocusedTarget(pl);
		if (focused) {
			if (TPLPlate_Blur(focused)) {
				TPLPlate_Inval(focused);
			}
		}
		TPL_SetFocusedTarget(pl, self);
		return slim_false;
	}

	focused = TPL_GetFocusedPane(pl);
	if (focused) {
		TPLPlate_Blur(focused);
	}
	TPL_SetFocusedPane(pl, self);

	return slim_false;
}

static slim_bool
TPLPane_Blur(TPLPlate self)
{
	TPL *pl;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	pl = TPLPlate_GetPL(self);
	if (TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN) {
		TPL_SetFocusedTarget(pl, slim_nil);
		return slim_false;
	}
	TPL_SetFocusedPane(TPLPlate_GetPL(self), slim_nil);
	return slim_false;
}

static slim_bool
TPLPane_IsInsideFrameSelectedBorder(TPLPlate self)
{
	TPLPlate focused_pane, pane;
	slim_bool ret;
	
	focused_pane = TPL_GetFocusedPane(TPLPlate_GetPL((self)));
	if (!focused_pane) {
		return slim_false;
	}
	if (TPLPane_IsBottomPane(focused_pane)) {
		return slim_false;
	}
	
	ret = slim_false;
	pane = self;
	while (!TPLPane_IsBottomPane(pane)) {
		if (pane == focused_pane) {
			ret = slim_true;
			break;
		}
		pane = TPLPlate_GetParent(pane);
		if (!pane) { 
			break;
		}
	}
	
	return ret;
}

static void
TPLPane_GetFrameSelectBorderRect(TPLPlate self, TRect *out_inner, TRect *out_outer)
{
	TPLGlobal *global;
	TRect inner, outer;

	TPLPlate_GetBoundRect(self, &outer);
	TPLPane_ConvertRectToLocal(self, &outer, &outer);
	global = TPLPlate_GetGlobal(self);
	TRect_SetRect(&inner, &outer);
	TRect_Inset(&inner, global->fPref.fFrameSelectBorderWidth, global->fPref.fFrameSelectBorderWidth);

	if (out_inner) {
		TRect_SetRect(out_inner, &inner);
	}
	if (out_outer) {
		TRect_SetRect(out_outer, &outer);
	}
}

static void
TPLPane_InsetRectByFrameSelectBorder(TPLPlate self, TRect *inout_rect)
{
	TPLPlate focused_pane;
	TRect rect, inner, intersect;

	if (TPLPane_IsInsideFrameSelectedBorder(self)){
		focused_pane = TPL_GetFocusedPane(TPLPlate_GetPL((self)));
		TPLPane_GetFrameSelectBorderRect(focused_pane, &inner, slim_nil);
		TRect_SetRect(&rect, inout_rect);
		TPLPane_ConvertRectToGlobal(focused_pane, &inner, &inner);
		TPLPane_ConvertRectToGlobal(self, &rect, &rect);
		TRect_IntersectRect(&inner, &rect, &intersect);
		TPLPane_ConvertRectToLocal(self, &intersect, &rect);
		TRect_SetRect(inout_rect, &rect);
	}
}

slim_bool
TPLPane_GetVisibleRect(TPLPlate self, TRect *in_inval, TRect *out_visible)
{
	TRect view_rect, rect;
	slim_bool ret;
	
	ret = slim_false;
	TRect_SetXYWH(&rect, 0, 0, 0, 0);
	TPLPane_GetViewRect(self, &view_rect);
	TPLPane_ConvertRectToLocal(self, &view_rect, &view_rect);
	TPLPane_InsetRectByFrameSelectBorder(self, &view_rect);

	if (in_inval) {
		TRect_IntersectRect(&view_rect, in_inval, &rect);
	} else {
		TRect_SetRect(&rect, &view_rect);
	}

	if (!TRect_IsEmpty(&rect)) {
		TRect_SetRect(out_visible, &rect);
		ret = slim_true;
	}

	return ret;
}

slim_bool
TPLPane_GetVisibleContentRect(TPLPlate self, TRect *in_inval, TRect *out_visible)
{
	TRect content, visible, rect, intersect;
	slim_bool ret;
	
	ret = slim_false;
	TRect_SetXYWH(&rect, 0, 0, 0, 0);
	TPLPlate_GetContentRect(self, &content);
	TPLPane_ConvertRectToLocal(self, &content, &content);

	TPLPane_GetViewRect(self, &visible);
	TPLPane_ConvertRectToLocal(self, &visible, &visible);
	TPLPane_InsetRectByFrameSelectBorder(self, &visible);
	
	if (TRect_IntersectRect(&visible, &content, &intersect)) {
		if (in_inval) {
			TRect_IntersectRect(&intersect, in_inval, &rect);
		} else {
			TRect_SetRect(&rect, &intersect);
		}
		if (!TRect_IsEmpty(&rect)) {
			TRect_SetRect(out_visible, &rect);
			ret = slim_true;
		}
	}

	return ret;
}

void
TPLPane_DrawFrameSelectBorder(TPLPlate self, TPLDrawContext in_dc)
{
	TPLGlobal *global;
	TRect outer_r, inner_r;
	slim_int style[SLIM_STYLE_EDGES];
	TColor color[SLIM_STYLE_EDGES];

	TPLPane_GetFrameSelectBorderRect(self, &inner_r, &outer_r);

	global = TPLPlate_GetGlobal(self);
	switch (global->fPref.fFrameSelectType){
	case PLATE_FRAMESELECTTYPE_OUTLINE:
		if (TPLPlate_IsFocused(self)){
			style[SLIM_STYLE_TOP] = style[SLIM_STYLE_RIGHT] = style[SLIM_STYLE_BOTTOM] = style[SLIM_STYLE_LEFT] = global->fPref.fFrameSelectBorderStyle;
			color[SLIM_STYLE_TOP] = color[SLIM_STYLE_RIGHT] = color[SLIM_STYLE_BOTTOM] = color[SLIM_STYLE_LEFT] = global->fPref.fFrameSelectFocusColor;
			PWSDrawBorder(self, in_dc, &outer_r, &inner_r, color, style);
		}
		break;
	case PLATE_FRAMESELECTTYPE_NONE:
	default:
		break;
	}
}

void
TPLPane_InvalFrameSelectBorder(TPLPlate self)
{
	TPLGlobal *global;
	TRect outer_r, rect;
	slim_int border_width;

	TPLPane_GetFrameSelectBorderRect(self, slim_nil, &outer_r);

	global = TPLPlate_GetGlobal(self);
	border_width = global->fPref.fFrameSelectBorderWidth;
	switch (global->fPref.fFrameSelectType){
	case PLATE_FRAMESELECTTYPE_OUTLINE:
		/* left */
		TRect_SetXYWH(&rect, 0, 0, border_width, outer_r.fHeight);
		PWSInvalRect(self, &rect);
		/* up */
		TRect_SetXYWH(&rect, 0, 0, outer_r.fWidth, border_width);
		PWSInvalRect(self, &rect);
		/* right */
		TRect_SetXYWH(&rect, outer_r.fWidth - border_width, 0, border_width, outer_r.fHeight);
		PWSInvalRect(self, &rect);
		/* down */
		TRect_SetXYWH(&rect, 0, outer_r.fHeight - border_width, outer_r.fWidth, border_width);
		PWSInvalRect(self, &rect);
		break;
	case PLATE_FRAMESELECTTYPE_NONE:
	default:
		break;
	}
}

void
TPLPane_DrawHover(TPLPlate self, TPLDrawContext in_dc)
{
	TPLPaneContext *ctx;
	TPLPlate hover;
	TOpaqueList *list;
	TRect hover_r, clip;
	slim_pix pix;

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &ctx->fHovers;

	PWSGetRootPaneClipRect(self, in_dc, &clip);
	/* draw under border hovers */
	pix = TOpaqueList_First(list);
	while (pix){
		hover = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (TPLPlate_GetHoverLevel(hover) < PLATE_HOVERLEVEL_FRAMESELECTBORDER){
			if (TPLPlate_IsDirty(hover) && TPLPlate_IsShow(hover)){
				TPLPlate_GetDirtyRect(hover, &hover_r);
				TPLPlate_SetDirtyRect(hover, slim_nil);
				PWSSetRootPaneClipRect(self, in_dc, &hover_r);
				TPLPane_SetDrawingHover(self, hover);
				TPLPlate_Draw(self, in_dc, hover, slim_true);
				TPLPane_SetDrawingHover(self, slim_nil);
				PWSSetRootPaneClipRect(self, in_dc, &clip);
				TPLPlate_SetDirty(hover, slim_false);
			}
		}
		pix = TOpaqueList_Next(list, pix);
	}

	/* draw select border */
	if ((!TPLPane_IsBottomPane(self)) && (TPLPane_GetType(self) != PLATE_PANETYPE_EMBEDWIN)
		&& TPLPlate_IsFocused(self)){

		TPLPane_SetDrawingHover(self, self);
		TPLPlate_SetHoverLevel(self, PLATE_HOVERLEVEL_FRAMESELECTBORDER);
		TPLPane_DrawFrameSelectBorder(self, in_dc);
		TPLPlate_SetHoverLevel(self, PLATE_HOVERLEVEL_NONE);
		TPLPane_SetDrawingHover(self, slim_nil);
	}

	TPLPlate_UnlockContext(self);
}

void
TPLPane_Scroll(TPLPlate self, TPLDrawContext in_dc, slim_int in_dx, slim_int in_dy)
{
	TRect rect;
	TPLPaneContext *ctx;
	TPLPlate children;
	TOpaqueList *list;
	slim_pix pix;

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);

	ctx->fScrollX += in_dx;
	ctx->fScrollY += in_dy;

	list = &ctx->fChildren;
	pix = TOpaqueList_First(list);
	while (pix){
		children = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (!TPLPlate_IsClassId(children, PLATE_CLASSID_SCROLLBAR)) {
			TPLPlate_GetBoundRect(children, &rect);
			TPLPlate_MoveTo(children, rect.fX + in_dx, rect.fY + in_dy);
		}
		pix = TOpaqueList_Next(list, pix);
	}
	TPLPlate_UnlockContext(self);
}

void
TPLPane_DisplayScroll(TPLPlate self, TAWSDrawContext in_dc)
{
	TRect rect;
	TPLPaneContext *ctx;

	if (!TPLPane_HasView(self)) {
		return;
	}

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	if (ctx->fScrollX != 0 || ctx->fScrollY != 0) {
		if (TPLPane_IsRoot(self)) {
			TPLPlate_GetContentRect(self, &rect);
		} else {
			TPLPane_GetVisibleContentRect(self, slim_nil, &rect);
		}
		if (!TPLPane_DrawMagDisplayScroll(self, in_dc, &rect, ctx->fScrollX, ctx->fScrollY)) {
			PWSCopyArea(self, in_dc, &rect, ctx->fScrollX, ctx->fScrollY);
		}
		ctx->fScrollX = 0;
		ctx->fScrollY = 0;
	}
	TPLPlate_UnlockContext(self);
}

static TPLPlate
TPLPane_GetTargetByXY(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLPaneContext *ctx;
	TPLPlate child, target;
	TOpaqueList *list;
	TRect rect;
	slim_pix pix;

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &ctx->fChildren;
	target = slim_nil;
	pix = TOpaqueList_First(list);
	while (pix){
		child = (TPLPlate)TOpaqueList_GetItem(list, pix);
		if (TPLPlate_IsShow(child)) {
			TPLPlate_GetBoundRect(child, &rect);
			/* The pane's BoundRect is global coordinate.  */
			if (TPLPlate_IsPane(child) && TPLPlate_GetParent(child)){
				TPLPane_ConvertRectToLocal(TPLPlate_GetParent(child), &rect, &rect);
			}
			if (TRect_IsPointIn(&rect, in_x, in_y)) {
				target = child;
				goto found;
			}
		}
		pix = TOpaqueList_Next(list, pix);
	}
found:
	TPLPlate_UnlockContext(self);

	return target;
}

static TPLPlate
TPLPane_GetEventTargetByXY(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPageElementInfo info;
	TBrowserPane *brpane;
	TPLPlate target;
	slim_int type;

	brpane = TPLPane_GetBrowserPane(self);

	target = slim_nil;
	if (!TBrowser_PanePageElementInfo(TBrowserPane_Browser(brpane), brpane, in_x, in_y, &info)) {
		return slim_nil;
	}

	type = TPageElementInfo_Type(&info);
	switch (type) {
	case SLIM_PAGEELEMINFO_TYPE_ELEMENT:
	case SLIM_PAGEELEMINFO_TYPE_TEXT:
	case SLIM_PAGEELEMINFO_TYPE_IMAGE:
		break;
	case SLIM_PAGEELEMINFO_TYPE_EMBED:
		target = (TPLPlate)TPageElementInfo_EmbedAWSEmbedWindow(&info);
		break;
	case SLIM_PAGEELEMINFO_TYPE_INPUT:
		target = (TPLPlate)TPageElementInfo_InputAWSControl(&info);
		break;
	case SLIM_PAGEELEMINFO_TYPE_IFRAME:
		brpane = TPageElementInfo_IFramePane(&info);
		if (brpane != slim_nil) {
			target = (TPLPlate)TBrowserPane_AWSPane(brpane);
		}
		break;
	default:
		break;
	}
	TPageElementInfo_Tidy(&info);

	return target;
}

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
static slim_int
TPageEditor_GetZOrder(TPageEditor *self, TEditorItem *in_item)
{
	TEditorItem *item;
	slim_pix pix, parent_pix;
	slim_int zorder = 0;

	pix = parent_pix = TEditorItem_ParentItem(in_item);
	while (slim_pix_nil != pix) {
		item = TPageEditor_LocateItem(self, pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CONTEXT) {
			zorder = item->uContextBase.fZOrder;
			TPageEditor_UnlocateItem(self, pix);
			break;
		}
		parent_pix = TEditorItem_ParentItem(item);
		TPageEditor_UnlocateItem(self, pix);
		pix = parent_pix;
	}
	return zorder;
}

#define PERFORMANCE_MOUSE_EVENT_FLAG (SLIM_EVT_MASK_ANCHOR|SLIM_EVT_MASK_CONTROL|SLIM_PAGEEVENT_TARGET_PLUGIN|SLIM_PAGEEVENT_TARGET_IFRAME)
static TPLPlate
TPLPane_GetEventTargetByXY_Performance(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPageDepot *depot;
	TBrowserPane *brpane, *target_pane;
	TPLPlate target;
	TEditorItem *item;
	TPageEditor *editor;
	TPageEventTarget *evt_target;
	TPageFocusTarget *focus_target;
	TPageEmbed *page_embed;
	TPageInput *input;
	TPageFrame *frame;
	TRect rect, cr;
	slim_pix pix, item_pix;
	slim_int x, y, zorder, temp_zorder;
	slim_bool point_in, have_rect;

	brpane = TPLPane_GetBrowserPane(self);
	depot = TBrowserPane_PageDepot(brpane);
	if (slim_nil == depot) {
		return slim_nil;
	}
	if (slim_pix_nil == depot->fEventTargetList) {
		return slim_nil;
	}
	editor = TBrowserPane_PageEditor(brpane);
	if (slim_nil == editor) {
		return slim_nil;
	}
	if (slim_pix_nil == editor->fContextRoot) {
		return slim_nil;
	}
	TPLPlate_GetContentRect(self, &cr);
	x = in_x - cr.fX + brpane->fPageLayout.fDisplayLeft;
	y = in_y - cr.fY + brpane->fPageLayout.fDisplayTop;
	target = slim_nil;
	zorder = temp_zorder = SLIM_INT_MIN;

	/* Search EventTarget */
	TPageDepot_SyncEventTargetRect(depot);
	pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	while (slim_pix_nil != pix) {
		evt_target = TPageDepot_LocateItem(depot, pix);
		/* Check EventTarget Type */
		if (evt_target->fEventTargetFlag & PERFORMANCE_MOUSE_EVENT_FLAG) {
			if (evt_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FIXED_POSITION) {
				have_rect = TPageEditor_CollectElementRect(editor, evt_target->fEditorElement, &rect, 
						slim_nil, slim_nil, slim_nil, (evt_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INCLUDESELF) != 0);
				if (!have_rect) {
					TRect_SetRect(&rect, &evt_target->fBoundRect); 
				}
			} else {
				TRect_SetRect(&rect, &evt_target->fBoundRect); 
			}
			point_in = TRect_IsPointIn(&rect, x, y);
			if (!point_in) {
				goto next_item_check;
			}
		} else {
			goto next_item_check;
		}
		/* Get Box Pix */
		item_pix = slim_pix_nil;
		focus_target = (TPageFocusTarget *)evt_target;
		switch (focus_target->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
			page_embed = TPageDepot_LocateItem(depot, focus_target->uNPStreamEntry.fPageEmbed);
			if (page_embed->fPluginPix != slim_pix_nil) {
				item_pix = TNSPlugin_EmbedPix(TPageEditor_NSPlugin(editor), page_embed->fPluginPix, slim_nil);
			}
			TPageDepot_UnlocateItem(depot, focus_target->uNPStreamEntry.fPageEmbed);
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET:
			item = TPageEditor_LocateItem(editor, evt_target->fEditorElement);
			item_pix = TPageEditor_CollectElemRect_GetBoxPix(editor, item);
			TPageEditor_UnlocateItem(editor, evt_target->fEditorElement);
			break;
		}
		if (slim_pix_nil == item_pix) {
			goto next_item_check;
		}
		item = TPageEditor_LocateItem(editor, item_pix);
		/* Get ZOrder */
		zorder = TPageEditor_GetZOrder(editor, item);
		if (zorder < 0) {
			TPageEditor_UnlocateItem(editor, item_pix);
			goto next_item_check;
		} else if (zorder < temp_zorder) {
			TPageEditor_UnlocateItem(editor, item_pix);
			goto next_item_check;
		}
		temp_zorder = zorder;
		/* Get AWS Event */
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_EMBED:
			page_embed = TPageDepot_LocateItem(depot, item->uEmbed.fPageEmbed);
			if (slim_pix_nil != page_embed->fPluginPix) {
				target = (TPLPlate)TNSPlugin_Window(TPageEditor_NSPlugin(editor), page_embed->fPluginPix);
			}
			TPageDepot_UnlocateItem(depot, item->uEmbed.fPageEmbed);
			break;
		case SLIM_EDITOR_TYPEID_INPUT:
			input = TPageDepot_LocateItem(depot, item->uInput.fPageInput);
			target = (TPLPlate)(input->uInputCommon.fAWSControl);
			TPageDepot_UnlocateItem(depot, item->uInput.fPageInput);
			break;
		case SLIM_EDITOR_TYPEID_IFRAME:
			frame = TPageDepot_LocateItem(depot, item->uIFrame.fPageFrame);
			target_pane = frame->fBrowserPane;
			TPageDepot_UnlocateItem(depot, item->uIFrame.fPageFrame);
			if (slim_nil != target_pane) {
				target = (TPLPlate)TBrowserPane_AWSPane(target_pane);
			}
			break;
		default:
			target = slim_nil;
			break;
		}
		TPageEditor_UnlocateItem(editor, item_pix);
next_item_check:
		TPageDepot_UnlocateItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	return target;
}
#endif

static TPLPlate
TPLPane_GetTargeByXY_WithoutNested(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLPlate pane, target;
	slim_int x, y;

	pane = self;
	TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
	target = TPLPane_GetTargetByXY(self, x, y);
	while (target) {
		if (!TPLPlate_IsPane(target)) {
			break;
		}
		if (TPLPane_GetType(target) == PLATE_PANETYPE_EMBEDWIN ||
			TPLPane_GetType(target) == PLATE_PANETYPE_IFRAME) {
			break;
		}
		pane = target;
		TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
		target = TPLPane_GetTargetByXY(pane, x, y);
	}

	if (!target) {
		target = pane;
	}
	
	return target;
}

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
TPLPlate
TPLPane_GetNestedTargetByXY(TPLPlate self, slim_int in_x, slim_int in_y, slim_bool in_performance)
{
	TPLPlate pane, target;
	slim_int x, y;

	pane = self;
	x = in_x;
	y = in_y;
	for (;;) {
		target = TPLPane_GetTargeByXY_WithoutNested(pane, in_x, in_y);
		if (target) {
			if (TPLPlate_IsClassId(target, PLATE_CLASSID_SCROLLBAR) ||
				TPLPlate_IsClassId(target, PLATE_CLASSID_BORDER)){
				break;
			}
			if (TPLPlate_IsPane(target)) {
				if (pane == target && TPLPane_GetType(target) == PLATE_PANETYPE_IFRAME) {
					break;
				}
				pane = target;
				if (TPLPane_GetType(target) == PLATE_PANETYPE_EMBEDWIN ||
					TPLPane_GetType(target) == PLATE_PANETYPE_IFRAME) {
					pane = TPLPlate_GetParent(target);
				}
			} else {
				pane = TPLPlate_GetParent(target);
			}
		}

		if (in_performance) {
			target = TPLPane_GetEventTargetByXY_Performance(pane, in_x, in_y);
#ifdef SLIM_CONFIG_DEBUG
			TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
			SLIM_ASSERT(target == TPLPane_GetEventTargetByXY(pane, x, y)); /* frame border and control space occur assert */
#endif
		} else {
			TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
			target = TPLPane_GetEventTargetByXY(pane, x, y);	/* from core */
		}
		if (!target) {
			target = pane;
			break;		
		}
		if (!TPLPlate_IsPane(target)) {
			/* control */
			break;
		}
		if (TPLPane_GetType(target) != PLATE_PANETYPE_IFRAME) {
			/* embed */
			break;
		}
		pane = target;
		TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
	}
	
	return target;
}
#else
TPLPlate
TPLPane_GetNestedTargetByXY(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLPlate pane, target;
	slim_int x, y;

	pane = self;
	x = in_x;
	y = in_y;
	for (;;) {
		target = TPLPane_GetTargeByXY_WithoutNested(pane, in_x, in_y);
		if (target) {
			if (TPLPlate_IsClassId(target, PLATE_CLASSID_SCROLLBAR) ||
				TPLPlate_IsClassId(target, PLATE_CLASSID_BORDER)){
				break;
			}
			if (TPLPlate_IsPane(target)) {
				if (pane == target && TPLPane_GetType(target) == PLATE_PANETYPE_IFRAME) {
					break;
				}
				pane = target;
				if (TPLPane_GetType(target) == PLATE_PANETYPE_EMBEDWIN ||
					TPLPane_GetType(target) == PLATE_PANETYPE_IFRAME) {
					pane = TPLPlate_GetParent(target);
				}
			} else {
				pane = TPLPlate_GetParent(target);
			}
		}

		TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
		target = TPLPane_GetEventTargetByXY(pane, x, y);	/* from core */
		if (!target) {
			target = pane;
			break;		
		}
		if (!TPLPlate_IsPane(target)) {
			/* control */
			break;
		}
		if (TPLPane_GetType(target) != PLATE_PANETYPE_IFRAME) {
			/* embed */
			break;
		}
		pane = target;
		TPLPane_ConvertPositionToLocal(pane, in_x, in_y, &x, &y);
	}
	
	return target;
}
#endif

TPLDrawContext
TPLPane_GetDrawContext(TPLPlate self, TRect *in_r)
{
	if (TPLPane_GetDevice(self) != SLIM_AWS_DEVICE_DISPLAY){
		return slim_nil;
	}
	return (TPLDrawContext)PWSGetDrawContext((TAWSPane)self, in_r);
}

void
TPLPane_ReleaseDrawContext(TPLPlate self, TPLDrawContext in_dc)
{
	if (TPLPane_GetDevice(self) != SLIM_AWS_DEVICE_DISPLAY){
		return;
	}
	PWSReleaseDrawContext((TAWSPane)self, (TAWSDrawContext)in_dc);
}

void
TPLPane_ForceFillWhite(TPLPlate self)
{
	TRect rect, rect2, orig;
	TAWSDrawContext dc;

	TPLPane_GetViewRect(self, &rect);
	TPLPane_ConvertRectToLocal(self, &rect, &rect2);

	dc = TPLPane_GetDrawContext(self, &rect2);
	if (dc) {
		TPLPane_SetDrawingHover(self, self);

		PWSGetRootPaneClipRect(self, dc, &orig);
		PWSSetClipRect(self, dc, &rect2);
		PWSFillRect(self, dc, &rect2, SLIM_COLOR_WHITE);
		PWSSetRootPaneClipRect(self, dc, &orig);
		TPLPane_SetDrawingHover(self, slim_nil);
		TPLPane_ReleaseDrawContext(self, dc);
	}
}

void
TPLPane_PaintFrameSet(TPLPlate self, TPLDrawContext in_dc, TRect *in_r)
{
	TBrowser *browser;
	TBrowserPane *browser_pane;
	TFrameSetSchema *frameset_schema;
	TPLPaneContext *ctx;
	slim_int index, ix, iy;
	TPLPlate frame_child;
	TRect child_r, rect, inter_r, intersect, clip, view;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	SLIM_ASSERT(in_r);

	PWSFillRect(self, in_dc, in_r, SLIM_COLOR_WHITE);
	/* fix for the nf34-2805. To erase pane which is frameset and don't have FrameSetScheama, filling rect call is moved. */

	browser = TPLPlate_GetBrowser(self);
	browser_pane = TPLPane_GetBrowserPane(self);

	if(!TPLPane_IsFrameSet(self) && TBrowserPane_IsFrameSet(browser_pane)){
		/* If the frame panes are too many and the number is over ASE_SLIM_CONFIG_BROWSER_MAX_PANES, */
		/* the browser core don't call fApplyFrameSetSchema(). so this case occur. */
		return;
	}
	
	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	if (!ctx->fFrameSetSchema){
		goto escape;
	}

	TPLPane_SetHoversDirty(self, in_r);
	TPLPane_ConvertRectToGlobal(self, in_r, &rect);

	PWSGetRootPaneClipRect(self, in_dc, &clip);

	list = &ctx->fChildren;
	index = 0;
	pix = TOpaqueList_Nth(list, TPLPane_GetFrameChildPosition(self));
	frameset_schema = TFrameSetSchemaHandle_Lock(ctx->fFrameSetSchema);
	for (iy = 0; iy < frameset_schema->fRows; iy++){
		for (ix = 0; ix < frameset_schema->fCols; ix++){
			SLIM_ASSERT(pix);
			frame_child = (TPLPlate)TOpaqueList_GetItem(list, pix);
			TPLPlate_GetBoundRect(frame_child, &child_r);
			if (TRect_IntersectRect(&rect, &child_r, &inter_r)){
				TPLPane_ConvertRectToLocal(frame_child, &inter_r, &inter_r);
				if (TPLPane_IsFrameSet(frame_child)){
					TPLPane_PaintFrameSet(frame_child, in_dc, &inter_r);
				}else{
					TPLPane_GetViewRect(frame_child, &view);
					if (TRect_IntersectRect(&view, &clip, &intersect)) {
						TPLPane_ConvertRectToLocal(frame_child, &intersect, &intersect);
						PWSSetClipRect(frame_child, in_dc, &intersect);
						browser_pane = TPLPane_GetBrowserPane(frame_child);
						TBrowser_PanePaint(browser, browser_pane, in_dc, &intersect);
						PWSSetRootPaneClipRect(self, in_dc, &clip);
					}
				}
			}
			index++;
			pix = TOpaqueList_Next(list, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
			if (!pix)
				break;
#endif
		}
	}
	TFrameSetSchemaHandle_Unlock(ctx->fFrameSetSchema);
	TPLPane_DrawHover(self, in_dc);
escape:
	TPLPlate_UnlockContext(self);
}

void
TPLPane_SetHoversDirty(TPLPlate self, TRect *in_r)
{
	TPLPaneContext *ctx;
	TPLPlate hover;
	TOpaqueList *list;
	TRect rect, intersect, inval;
	slim_pix pix;

	ctx = (TPLPaneContext *)TPLPlate_LocateContext(self);
	list = &ctx->fHovers;
	pix = TOpaqueList_First(list);
	while (pix) {
		hover = (TPLPlate)TOpaqueList_GetItem(list, pix);
		TPLPlate_GetBoundRect(hover, &rect);
		if (TPLPlate_IsShow(hover) && TPLPane_GetVisibleRect(self, &rect, &rect)) {
			if (TRect_IntersectRect(in_r, &rect, &intersect)) {
				TPLPane_ConvertRectToGlobal(self, &intersect, &intersect);
				TPLPlate_SetDirtyRect(hover, &intersect);
				TPLPlate_SetDirty(hover, slim_true);
			}
		}
		pix = TOpaqueList_Next(list, pix);
	}
	TPLPlate_UnlocateContext(self);

	if (TPLPane_IsBottomPane(self)) {
		TPLPane_ConvertRectToGlobal(self, in_r, &inval);
		TPL_CheckGlobalHoverOverwrite(TPLPlate_GetPL(self), self, &inval);
	}
}

static void
TPLPane_Show(TPLPlate self, slim_bool in_show)
{
	TPLPaneContext *ctx;
	TPLPlate child;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	TPLPlate_SetShow(self, in_show);
	TPLPane_CalcViewRect(self);

	ctx = (TPLPaneContext *)TPLPlate_LockContext(self);
	list = &ctx->fChildren;
	pix = TOpaqueList_First(list);
	while (pix) {
		child = (TPLPlate)TOpaqueList_GetItem(list, pix);
		TPLPlate_Show(child, in_show);
		pix = TOpaqueList_Next(list, pix);
	}
	TPLPlate_UnlockContext(self);
}

static void
TPLPane_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	TRect rect;

	TPLPlate_GetBoundRect(self, &rect);
	rect.fWidth = in_width;
	rect.fHeight = in_height;
	TPLPane_SetBoundRect(self, &rect);

	TPLPane_CalcViewRect(self);
}

static slim_bool
TPLPane_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	if (TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN){
		SLIM_ASSERT(self == TPL_GetCapturing(TPLPlate_GetPL(self)));
		TPL_ReleaseCapture(TPLPlate_GetPL(self));
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TPLPane_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	TPL *pl;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	pl = TPLPlate_GetPL(self);

	if (TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN){
		TPLPlate_Focus(self);
		TPL_SetCapture(pl, self);
		return slim_true;
	}

	/* For to update at the end of event-process. See the TPLEvent_Dispatch. */
	return TPL_HasInvalRects(pl);
}

static void
TPLClassPane_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	interface.fInitializeProc = TPLPane_Initialize;
	interface.fFinalizeProc = TPLPane_Finalize;
	interface.fShowProc = TPLPane_Show;
	interface.fFocusProc = TPLPane_Focus;
	interface.fBlurProc = TPLPane_Blur;
	interface.fMoveToProc = TPLPane_MoveTo;
	interface.fResizeProc = TPLPane_Resize;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLPane_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLPane_OnMouseUp;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
