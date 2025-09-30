/*
	plplate.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

static TPLPlate
PLPlate_New0(TPL *in_pl, slim_int in_auxlen)
{
	TPLPlate plate;
	iTPLPlate *iplate;

	plate = slim_handle_alloc(SLIM_OFFSETOF(iTPLPlate, fContext) + (in_auxlen));
	if (plate) {
		iplate = TPLPlate_Locate(plate);
		iplate->fParent = slim_nil;
		TPLPlate_Unlocate(plate);
	}

	return plate;
}

TPLPlate
PLPlate_New(TPL *in_pl, TPLClassId in_id)
{
	TPLPlate self;
	TPLClass *cls;
	iTPLPlate *iplate;

	cls = TPL_Class_GetById(in_pl, in_id);
	self = PLPlate_New0(in_pl, cls->fContextSize);
	if (self == slim_nil){
		return slim_nil;
	}

	iplate = TPLPlate_Locate(self);
	iplate->fPL = in_pl;
	iplate->fHoverLevel = PLATE_HOVERLEVEL_NONE;
	iplate->fClass = cls;
	iplate->fNative = slim_nil;
	iplate->fMode = SLIM_AWS_TEXT_DIRECTION_LTR;
	iplate->fInternalMargin[SLIM_STYLE_TOP] = 0;
	iplate->fInternalMargin[SLIM_STYLE_BOTTOM] = 0;
	iplate->fInternalMargin[SLIM_STYLE_LEFT] = 0;
	iplate->fInternalMargin[SLIM_STYLE_RIGHT] = 0;
	iplate->fBorder[SLIM_STYLE_TOP] = -1;
	iplate->fBorder[SLIM_STYLE_BOTTOM] = -1;
	iplate->fBorder[SLIM_STYLE_LEFT] = -1;
	iplate->fBorder[SLIM_STYLE_RIGHT] = -1;
	iplate->fPadding[SLIM_STYLE_TOP] = -1;
	iplate->fPadding[SLIM_STYLE_BOTTOM] = -1;
	iplate->fPadding[SLIM_STYLE_LEFT] = -1;
	iplate->fPadding[SLIM_STYLE_RIGHT] = -1;
	iplate->fBorderStyle[SLIM_STYLE_TOP] = -1;
	iplate->fBorderStyle[SLIM_STYLE_BOTTOM] = -1;
	iplate->fBorderStyle[SLIM_STYLE_LEFT] = -1;
	iplate->fBorderStyle[SLIM_STYLE_RIGHT] = -1;
	iplate->fContentColors.fForeground = SLIM_COLOR_TRANSPARENT;
	iplate->fContentColors.fBackground = SLIM_COLOR_TRANSPARENT;
	iplate->fContentColors.fBorder[SLIM_STYLE_TOP] = SLIM_COLOR_TRANSPARENT;
	iplate->fContentColors.fBorder[SLIM_STYLE_BOTTOM] = SLIM_COLOR_TRANSPARENT;
	iplate->fContentColors.fBorder[SLIM_STYLE_LEFT] = SLIM_COLOR_TRANSPARENT;
	iplate->fContentColors.fBorder[SLIM_STYLE_RIGHT] = SLIM_COLOR_TRANSPARENT;
	iplate->fFlag = PLATE_FLAG_VISIBLE;
	TRect_SetXYWH(&iplate->fBoundRect, 0, 0, 0, 0);
	TRect_SetXYWH(&iplate->fContentRect, 0, 0, 0, 0);
	TRect_SetXYWH(&iplate->fDirtyRect, 0, 0, 0, 0);
	slim_memset(iplate->fContext, 0, cls->fContextSize);
	TPLPlate_Unlocate(self);

	if (!cls->fInterface.fInitializeProc(self)){
		slim_handle_free(self);
		return slim_nil;
	}

	return self;
}

void
TPLPlate_Delete(TPLPlate self)
{
	TPL	*pl;
	TPLClass *cls;
	TPLPlate target;

	TPLPlate_Blur(self);

	cls = TPLPlate_GetClass(self);
	cls->fInterface.fFinalizeProc(self);

	pl = TPLPlate_GetPL(self);
	target = TPL_GetMouseTargettingCompo(pl);
	if (target == self){
		TPL_SetMouseTargettingCompo(pl, slim_nil);
	}
	if (TPL_GetCapturing(pl) == self) {
		TPL_ReleaseCapture(pl);
	}
	
	SLIM_ASSERT(self != TPL_GetSelectedPane(pl));
	SLIM_ASSERT(self != TPL_GetDropDownList(pl));

	slim_handle_free(self);
}

slim_object
TPLPlate_LockContext(TPLPlate self)
{
	return (void *)(&TPLPlate_Lock(self)->fContext[0]);
}

void
TPLPlate_UnlockContext(TPLPlate self)
{
	TPLPlate_Unlock(self);
}

slim_object
TPLPlate_LocateContext(TPLPlate self)
{
	return (void *)(&TPLPlate_Locate(self)->fContext[0]);
}

void
TPLPlate_UnlocateContext(TPLPlate self)
{
	TPLPlate_Unlocate(self);
}

void
TPLPlate_SetUserData(TPLPlate self, slim_object in_userdata)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	iplate->fUserData = in_userdata;
	TPLPlate_Unlocate(self);
}

slim_object
TPLPlate_GetUserData(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_object userdata;
	iplate = TPLPlate_Locate(self);
	userdata = iplate->fUserData;
	TPLPlate_Unlocate(self);
	return userdata;
}

void
TPLPlate_SetPix(TPLPlate self, slim_pix in_pix)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	iplate->fPix = in_pix;
	TPLPlate_Unlocate(self);
}

slim_pix
TPLPlate_GetPix(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_pix pix;
	iplate = TPLPlate_Locate(self);
	pix = iplate->fPix;
	TPLPlate_Unlocate(self);
	return pix;
}

TPLClass *
TPLPlate_GetClass(TPLPlate self)
{
	iTPLPlate *iplate;
	TPLClass *cls;

	iplate = TPLPlate_Locate(self);
	cls = iplate->fClass;
	TPLPlate_Unlocate(self);
	return cls;
}

void
TPLPlate_GetBoundRect(TPLPlate self, TRect *out_rect)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	TRect_SetRect(out_rect, &iplate->fBoundRect);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_SetBoundRect(TPLPlate self, TRect *in_rect)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	TRect_SetRect(&iplate->fBoundRect, in_rect);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_GetContentRect(TPLPlate self, TRect *out_rect)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	TRect_SetRect(out_rect, &iplate->fContentRect);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_SetContentRect(TPLPlate self, TRect *in_rect)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	SLIM_ASSERT(in_rect->fWidth >= 0 && in_rect->fHeight >= 0);
	TRect_SetRect(&iplate->fContentRect, in_rect);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_GetSurfaceRect(TPLPlate self, TRect *out_rect)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	TRect_SetRect(out_rect, &iplate->fBoundRect);
	PLPlate_InsetStyleEdges(out_rect, iplate->fInternalMargin);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_SetBorderStyle(TPLPlate self, slim_int in_style[SLIM_STYLE_EDGES])
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	slim_memcpy(iplate->fBorderStyle, in_style, sizeof(slim_int) * SLIM_STYLE_EDGES);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_SetContentForegroundColor(TPLPlate self, TColor in_fg_color)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	iplate->fContentColors.fForeground = in_fg_color;
	TPLPlate_Unlocate(self);
}

TColor
TPLPlate_GetContentForegroundColor(TPLPlate self)
{
	iTPLPlate *iplate;
	TColor color;
	iplate = TPLPlate_Locate(self);
	color = iplate->fContentColors.fForeground;
	TPLPlate_Unlocate(self);
	return color;
}

void
TPLPlate_SetContentBackgroundColor(TPLPlate self, TColor in_bg_color)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	iplate->fContentColors.fBackground = in_bg_color;
	TPLPlate_Unlocate(self);
}

TColor
TPLPlate_GetContentBackgroundColor(TPLPlate self)
{
	iTPLPlate *iplate;
	TColor color;
	iplate = TPLPlate_Locate(self);
	color = iplate->fContentColors.fBackground;
	TPLPlate_Unlocate(self);
	return color;
}

void
TPLPlate_ConvertPositionToLocal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y)
{
	TRect rect;

	if (TPLPlate_IsCompo(self)){
		TPLPane_ConvertPositionToLocal(TPLPlate_GetParent(self), in_x, in_y, out_x, out_y);
		TPLPlate_GetBoundRect(self, &rect);
		*out_x -= rect.fX;
		*out_y -= rect.fY;
	}else{
		TPLPane_ConvertPositionToLocal(self, in_x, in_y, out_x, out_y);
	}
}

TPLStyle *
TPLPlate_GetClassStyle(TPLPlate self)
{
	return TPLClass_GetStyle(TPLPlate_GetClass(self));
}

slim_int
TPLPlate_HasInternalMargin(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_bool ret;

	iplate = TPLPlate_Locate(self);
	if (iplate->fInternalMargin[SLIM_STYLE_LEFT] == 0
		&& iplate->fInternalMargin[SLIM_STYLE_RIGHT] == 0
		&& iplate->fInternalMargin[SLIM_STYLE_TOP] == 0
		&& iplate->fInternalMargin[SLIM_STYLE_BOTTOM] == 0){
		ret = slim_false;
	}else{
		ret = slim_true;
	}
	TPLPlate_Unlocate(self);
	return ret;
}

void
TPLPlate_CalcContentRectFromBoundRect(TPLPlate self)
{
	TRect bound_r, content_r;
	slim_int margin_all[SLIM_STYLE_EDGES];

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
	TPLPlate_SetContentRect(self, &content_r);
}

void
TPLPlate_SetNative(TPLPlate self, slim_opaque in_native)
{
	iTPLPlate *iplate;
	iplate = TPLPlate_Locate(self);
	iplate->fNative = in_native;
	TPLPlate_Unlocate(self);
}

#ifndef SLIM_CONFIG_INLINE_TPLPlate_GetPL
TPL *
TPLPlate_GetPL(TPLPlate self)
{
	TPL *pl;
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	pl = iplate->fPL;
	TPLPlate_Unlocate(self);

	return pl;
}
#endif /* end SLIM_CONFIG_INLINE_TPLPlate_GetPL */

TPLGlobal *
TPLPlate_GetGlobal(TPLPlate self)
{
	TPLGlobal *global;
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	global = (TPLGlobal *)iplate->fPL->fGlobal->fImplementation;
	TPLPlate_Unlocate(self);

	return global;
}

TBrowser *
TPLPlate_GetBrowser(TPLPlate self)
{
	TBrowserWindow *brwin;
	brwin = TPL_GetBrowserWindow(TPLPlate_GetPL(self)); 
	return brwin->fApp;
}

void
TPLPlate_SetHoverLevel(TPLPlate self, slim_int in_level)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	if (in_level < 0) {
		iplate->fHoverLevel = PLATE_HOVERLEVEL_NONE;
	} else {
		iplate->fHoverLevel = in_level;
	}
	TPLPlate_Unlocate(self);
}

slim_int
TPLPlate_GetHoverLevel(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_int ret;

	iplate = TPLPlate_Locate(self);
	ret = iplate->fHoverLevel;
	TPLPlate_Unlocate(self);

	return ret;
}

void
TPLPlate_SetShow(TPLPlate self, slim_bool in_show)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_SHOW, in_show);
	TPLPlate_Unlocate(self);
}

slim_bool
TPLPlate_IsShow(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_bool ret;

	iplate = TPLPlate_Locate(self);
	ret = SLIM_FLAG_CK(iplate, PLATE_FLAG_SHOW) ? slim_true : slim_false;
	TPLPlate_Unlocate(self);

	return ret;
}

void
TPLPlate_Show(TPLPlate self, slim_bool in_show)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	if (TPLPlate_IsVisible(self))
		cls->fInterface.fShowProc(self, in_show);
}

void
TPLPlate_SetVisible(TPLPlate self, slim_bool in_visible)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_VISIBLE, in_visible);
	TPLPlate_Unlocate(self);

	SLIM_ASSERT(!(!in_visible && TPLPlate_IsShow(self)));
}

slim_bool
TPLPlate_IsVisible(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_bool ret;

	iplate = TPLPlate_Locate(self);
	ret = SLIM_FLAG_CK(iplate, PLATE_FLAG_VISIBLE) ? slim_true : slim_false;
	TPLPlate_Unlocate(self);

	return ret;
}

void
TPLPlate_SetDirty(TPLPlate self, slim_bool in_dirty)
{
	iTPLPlate *iplate;
	TRect rect;

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_DIRTY, in_dirty);

	if (!in_dirty) {
 		TRect_SetXYWH(&iplate->fDirtyRect, 0, 0, 0, 0);
	} else {
		if (TRect_IsEmpty(&iplate->fDirtyRect)) {
			/* The DirtyRect is global coordinate. */
			TPLPlate_GetBoundRect(self, &rect);
			switch (TPLPlate_GetClassId(self)) {
			case PLATE_CLASSID_BORDER:
			case PLATE_CLASSID_SCROLLBAR:
				if (TPLPane_GetVisibleRect(TPLPlate_GetParent(self), &rect, &rect)) {
					TPLPane_ConvertRectToGlobal(TPLPlate_GetParent(self), &rect, &rect);
					TRect_SetRect(&iplate->fDirtyRect, &rect);
				} else {
					SLIM_FLAG_OP(iplate, PLATE_FLAG_DIRTY, slim_false);
				}
				break;
			case PLATE_CLASSID_LIST:
				if (TPLList_Common_IsDropDownList(self)) {
					TRect_SetRect(&iplate->fDirtyRect, &rect);
				}
				break;
			case PLATE_CLASSID_CURSOR:
				TRect_SetRect(&iplate->fDirtyRect, &rect);
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
		}
	}
	TPLPlate_Unlocate(self);
}

slim_bool
TPLPlate_IsDirty(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_bool ret;

	iplate = TPLPlate_Locate(self);
	ret = SLIM_FLAG_CK(iplate, PLATE_FLAG_DIRTY) ? slim_true : slim_false;
	TPLPlate_Unlocate(self);

	return ret;
}

void 
TPLPlate_SetDirtyRect(TPLPlate self, TRect *in_r)
{
	iTPLPlate *iplate;
	TRect dirty;

	iplate = TPLPlate_Locate(self);
	if (in_r) {
		TRect_UnionRect(&iplate->fDirtyRect, in_r, &dirty);
		TRect_SetRect(&iplate->fDirtyRect, &dirty);
	} else {
		TRect_SetXYWH(&iplate->fDirtyRect, 0, 0, 0, 0);
	}
	TPLPlate_Unlocate(self);
}

void 
TPLPlate_GetDirtyRect(TPLPlate self, TRect *out_r)
{
	iTPLPlate *iplate;

	SLIM_ASSERT(out_r);
	iplate = TPLPlate_Locate(self);
	TRect_SetRect(out_r, &iplate->fDirtyRect);
	TPLPlate_Unlocate(self);
}

void
TPLPlate_ResetDirtyRect(TPLPlate self)
{
	/* 
	 * temprary fix.
	 * If the BoundRect is updated, the DirtyRect should be updated.
	 */
	TPLPlate_SetDirtyRect(self, slim_nil);
	TPLPlate_SetDirty(self, slim_true);
}

void
TPLPlate_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_child, slim_bool in_show)
{
	TPLClass *cls;
	TRect bound;

	TPLPlate_GetBoundRect(in_child, &bound);
	if (!TPLPlate_IsShow(in_child) || TRect_IsEmpty(&bound)) {
		return;
	}
	SLIM_ASSERT(bound.fHeight > 0 && bound.fWidth > 0);

	cls = TPLPlate_GetClass(in_child);
	cls->fInterface.fDrawProc(in_child, in_dc, self);
}

void
TPLPlate_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	cls->fInterface.fMoveToProc(self, in_x, in_y);
}

void
TPLPlate_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	cls->fInterface.fResizeProc(self, in_width, in_height);
}

static slim_bool
TPLPlate_IsDropDownList(TPLPlate self)
{
	slim_bool ret;

	ret = slim_false;
	if (TPLPlate_GetClassId(self) == PLATE_CLASSID_LIST) {
		if (TPLList_Common_IsDropDownList(self) && TPLList_Common_IsEditing(self))
			return slim_true;
	}
	return ret;
}

void
TPLPlate_GetFontMetricsInfo(TPLPlate self, TAWSFont in_font, TFontMetricsInfo *out_met)
{
	if (in_font != slim_nil) {
		PWSGetFontMetricsInfo(self, in_font, out_met);
	} else {
		slim_memset(out_met, 0, sizeof(TFontMetricsInfo));
	}
}

slim_bool
TPLPlate_GetFontCharWidthInfo(TPLPlate self, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
	if (in_font != slim_nil) {
		return PWSGetFontCharWidthInfo(self, in_font, in_charset, out_info);
	} else {
		slim_memset(out_info, 0, sizeof(TFontCharWidthInfo));
		return slim_true;
	}
}

slim_int
TPLPlate_GetCharsWidth(TPLPlate self, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	if (in_font != slim_nil) {
		return PWSGetCharsWidth(self, in_font, in_s, in_len, in_charset);
	} else {
		return 0;
	}
}

void
TPLPlate_GetSymbolMarkerMetrics(TPLPlate self, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent)
{
	if (in_font != slim_nil) {
		PWSGetSymbolMarkerMetrics(self, in_font, in_symbol, out_width, out_ascent, out_descent);
	} else {
		*out_width = 0;
		*out_ascent = 0;
		*out_descent = 0;
	}
}

void
TPLPlate_Inval(TPLPlate self)
{
	TPLPlate pane;
	TRect rect, content, bound;

	if (!TPLPlate_IsShow(self)){
		return;
	}

	if (TPLPlate_IsPane(self)){
		pane = self;
	}else if (TPLPlate_IsCompo(self)){
		pane = TPLPlate_GetParent(self);
	}else{
		pane = slim_nil;
	}

	if (pane){
		TPLPlate_GetBoundRect(self, &rect);
		if (TPLPlate_IsCompo(self) && TPLPane_IsRoot(pane)){
			if (!TPLPlate_IsDropDownList(self)){		
				TPLPlate_GetContentRect(pane, &content);
				TRect_SetRect(&bound, &rect);
				if (!TRect_IntersectRect(&content, &bound, &rect)) {
					return;
				}
			}
		}
		PWSInvalRect(pane, &rect);

		if (TPLPlate_IsDropDownList(self)) {
			/* It is necessary to consider the case of display on the other pane. */
			TPLPane_ConvertRectToGlobal(pane, &rect, &rect);
			TPLPlate_SetDirtyRect(self, &rect);
			TPLPlate_SetDirty(self, slim_true);	
		}
	}
}

void
TPLPlate_Update(TPLPlate self)
{
	TPLPlate pane;

	if (TPLPlate_IsPane(self)){
		pane = self;
	}else if (TPLPlate_IsCompo(self)){
		pane = TPLPlate_GetParent(self);
	}else{
		pane = slim_nil;
	}

	if (pane){
		PWSUpdatePane(pane);
	}
}

void
TPLPlate_SetParent(TPLPlate self, TPLPlate in_parent)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fParent = in_parent;
	TPLPlate_Unlocate(self);
}

TPLPlate
TPLPlate_GetParent(TPLPlate self)
{
	iTPLPlate *iplate;
	TPLPlate parent;

	iplate = TPLPlate_Locate(self);
	parent = iplate->fParent;
	TPLPlate_Unlocate(self);
	return parent;
}


slim_int
TPLPlate_CalcDrawType(TPLPlate self)
{
	slim_int type;
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	if (iplate->fContentColors.fBackground != SLIM_COLOR_TRANSPARENT){
		type = PWS_CONTROL_DRAWTYPE_BUILTIN;
	}else{
		type = TPLClass_GetDrawType(TPLPlate_GetClass(self));
	}
	TPLPlate_Unlocate(self);

	return type;
}

void
TPLPlate_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	cls->fInterface.fSetDisabledProc(self, in_disabled);
}

slim_bool
TPLPlate_GetDisabled(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_bool disabled;

	iplate = TPLPlate_Locate(self);
	disabled = SLIM_FLAG_CK(iplate, PLATE_FLAG_DISABLED) ? slim_true : slim_false;
	TPLPlate_Unlocate(self);
	return disabled;
}

void 
TPLPlate_SetMode(TPLPlate self, slim_int in_mode)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fMode = in_mode;
	TPLPlate_Unlocate(self);
}

slim_int
TPLPlate_GetMode(TPLPlate self)
{
	iTPLPlate *iplate;
	slim_int mode;

	iplate = TPLPlate_Locate(self);
	mode = iplate->fMode;
	TPLPlate_Unlocate(self);
	return mode;
}

slim_bool
TPLPlate_IsRTL(TPLPlate self)
{
	slim_int mode;
	slim_bool ret;

	ret = slim_false;
	mode = TPLPlate_GetMode(self);
	if (SLIM_AWS_TEXT_DIRECTION(mode) == SLIM_AWS_TEXT_DIRECTION_RTL){
		ret = slim_true;
	}
	return ret;
}

slim_bool
TPLPlate_Focus(TPLPlate self)
{
	TPLClass *cls;
	TPLPlate focused;
	slim_bool ret;

	ret = slim_false;
	if (!TPLPlate_IsFocused(self)) {
		if (TPLPlate_IsCompo(self)) {
			focused = TPL_GetFocusedTarget(TPLPlate_GetPL(self));
			if (focused) {
				if (TPLPlate_Blur(focused)) {
					TPLPlate_Inval(focused);
				}
			}
			TPL_SetFocusedTarget(TPLPlate_GetPL(self), self);
		}
		cls = TPLPlate_GetClass(self);
		ret = cls->fInterface.fFocusProc(self);
	}
	return ret;
}

slim_bool
TPLPlate_Blur(TPLPlate self)
{
	TPLClass *cls;
	slim_bool ret;

	ret = slim_false;
	if (TPLPlate_IsFocused(self)) {
		if (TPLPlate_IsCompo(self)) {
			TPL_SetFocusedTarget(TPLPlate_GetPL(self), slim_nil);
		}
		cls = TPLPlate_GetClass(self);
		ret = cls->fInterface.fBlurProc(self);
	}
	return ret;
}

slim_bool
TPLPlate_IsFocused(TPLPlate self)
{
	if (TPLPlate_IsPane(self)){
		if (TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN){
			return (TPL_GetFocusedTarget(TPLPlate_GetPL(self)) == self);
		}
		return (TPL_GetFocusedPane(TPLPlate_GetPL(self)) == self);
	}else if (TPLPlate_IsCompo(self)){
		return (TPL_GetFocusedTarget(TPLPlate_GetPL(self)) == self);
	}else{
		return slim_false;
	}
}

void
TPLPlate_EnterCompo(TPLPlate self)
{
	TPLClass *cls;
	cls = TPLPlate_GetClass(self);
	cls->fInterface.fEnterControlProc(self);
}

void
TPLPlate_LeaveCompo(TPLPlate self)
{
	TPLClass *cls;
	cls = TPLPlate_GetClass(self);
	cls->fInterface.fLeaveControlProc(self);
}

void
TPLPlate_NotifyEnterControl(TPLPlate self, slim_bool in_enter)
{
	TPLGlobal *global;
	TAWSControl control = slim_nil;

	global = TPLPlate_GetGlobal(self);

	if (in_enter){
		control = self;
	}
	if (global->fNotifyEnterControlProc){
		(global->fNotifyEnterControlProc)(TPLPlate_GetParent(self), control, global->fNotifyEnterControlArg);
	}
}

void
TPLPlate_NotifyControlUpdateFocusProc(TPLPlate self)
{
	PWS_NotifyControlUpdateFocusProc(self);
}


slim_int
TPLPlate_FastGetClassType(TPLPlate self)
{
	TPLClassId cls;
	cls = TPLPlate_GetClassId(self);
	switch (cls){
	case PLATE_CLASSID_PLATE:
	case PLATE_CLASSID_NATIVE:
		return PLATE_CLASSTYPE_UNKNOWN;
	case PLATE_CLASSID_PANE:
	case PLATE_CLASSID_SPLITTER:
		return PLATE_CLASSTYPE_PANE;
	default:
		return PLATE_CLASSTYPE_COMPO;
	}
}

/* -- compo specific (should be moved to another file: plcompo.c?) */

slim_bool
TPLPlate_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TPLClass *cls;

	/* common properties */
	TPLPlate_SetDisabled(self, in_info->fDisabled);
	TPLPlate_SetMode(self, in_info->fMode);

	cls = TPLPlate_GetClass(self);
	return cls->fInterface.fSetControlInfoProc(self, in_info);
}

void
TPLPlate_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLClass *cls;
	iTPLPlate *iplate;

	cls = TPLPlate_GetClass(self);

	/* common properties */
	iplate = TPLPlate_Locate(self);
	out_info->fAWSPane = iplate->fParent;
	out_info->fDisabled = SLIM_FLAG_CK(iplate, PLATE_FLAG_DISABLED) ? slim_true : slim_false;
	out_info->fMode = iplate->fMode;
	TPLPlate_Unlocate(self);

	cls->fInterface.fGetControlInfoProc(self, out_info);
}

slim_bool
TPLPlate_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	TPLClass *cls;
	slim_bool done;

	done = slim_false;
	cls = TPLPlate_GetClass(self);
	done = cls->fInterface.fSetControlValueProc(self, in_value);
	if (!done){
		switch (in_value->fValueType){
		case SLIM_PAGEINPUT_STYLE_SIZE:
			TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
			TPLPlate_Inval(self);
			done = slim_true;
			break;
		case SLIM_PAGEINPUT_STYLE_DISABLED:
			if (TPLPlate_GetDisabled(self) != in_value->u.fDisabled) {
				TPLPlate_SetDisabled(self, in_value->u.fDisabled);
				TPLPlate_Inval(self);
			}
			done = slim_true;
			break;
		}
	}
	return done;
}

slim_bool
TPLPlate_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	TPLClass *cls;
	slim_bool done;
	TRect rect;

	done = slim_false;
	cls = TPLPlate_GetClass(self);
	done = cls->fInterface.fGetControlValueProc(self, out_value);
	if (!done){
		switch (out_value->fValueType){
		case SLIM_PAGEINPUT_STYLE_SIZE:
			TPLPlate_GetBoundRect(self, &rect);
			out_value->u.fSize.fWidth = rect.fWidth;
			out_value->u.fSize.fHeight = rect.fHeight;
			done = slim_true;
			break;
		case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
			TPLPlate_GetBoundRect(self, &rect);
			out_value->u.fNaturalSize.fWidth = rect.fWidth;
			out_value->u.fNaturalSize.fHeight = rect.fHeight;
			done = slim_true;
			break;
		}
	}
	return done;
}

slim_int
TPLPlate_QueryUIGuidance(TPLPlate self)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	return cls->fInterface.fQueryUIGuidanceProc(self);
}

slim_int
TPLPlate_QueryCursor(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	return cls->fInterface.fQueryCursorProc(self, in_x, in_y);
}

slim_bool
TPLPlate_IsOnScrollBar(TPLPlate self, TPLPlate in_scrollbar, slim_int in_x, slim_int in_y)
{
	TRect bound, scrollbar_bound;
	slim_int x, y;

	if (!TPLPlate_IsShow(in_scrollbar)){
		return slim_false;
	}

	TPLPlate_GetBoundRect(self, &bound);
	TPLPlate_GetBoundRect(in_scrollbar, &scrollbar_bound);

	/* convert global geometry */
	x = in_x + bound.fX;
	y = in_y + bound.fY;

	if (TRect_IsPointIn(&scrollbar_bound, x, y)){
		return slim_true;
	}
	return slim_false;
}

void
TPLPlate_ConvertPositionToScrollbarLocal(TPLPlate self, TPLPlate in_scrollbar, slim_int *inout_x, slim_int *inout_y)
{
	TRect bound, scrollbar_bound;

	SLIM_ASSERT(inout_x);
	SLIM_ASSERT(inout_y);

	TPLPlate_GetBoundRect(self, &bound);
	TPLPlate_GetBoundRect(in_scrollbar, &scrollbar_bound);

	/* inout_x and inout_y is local geometry */
	*inout_x = *inout_x + bound.fX - scrollbar_bound.fX;
	*inout_y = *inout_y + bound.fY - scrollbar_bound.fY;
}

slim_bool
TPLPlate_DefaultControl_OnKeyPress(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	TAWSEventListener_OnKeyPressWithParam(&iplate->fEventListener, in_event->u.Key.fCode, 
		in_event->u.Key.fChar, in_event->u.Key.fModifier, in_event->u.Key.fParamHolderPix);
	TPLPlate_Unlock(self);
	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnKeyRelease(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	TAWSEventListener_OnKeyReleaseWithParam(&iplate->fEventListener, in_event->u.Key.fCode, 
		in_event->u.Key.fChar, in_event->u.Key.fModifier, in_event->u.Key.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnMouseDownWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
		in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnMouseUpWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
		in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnMouseMoveWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, 
		in_event->u.Mouse.fY, in_event->u.Mouse.fModifier, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnMouseDrag(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnMouseDragWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, 
		in_event->u.Mouse.fY, in_event->u.Mouse.fModifier, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnMouseWheel(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnMouseWheelWithParam(&iplate->fEventListener, in_event->u.Wheel.fX,
		in_event->u.Wheel.fY, in_event->u.Wheel.fModifier, in_event->u.Wheel.fDelta,
		in_event->u.Wheel.fDetail, in_event->u.Wheel.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnClick(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnClickWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
		in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnDblClick(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnDblClickWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
		in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_bool
TPLPlate_DefaultControl_OnContextMenu(TPLPlate self, TPLEvent *in_event)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Lock(self);
	SLIM_ASSERT(iplate->fPix);
	TAWSEventListener_OnContextMenuWithParam(&iplate->fEventListener, in_event->u.Mouse.fX, in_event->u.Mouse.fY,
		in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier, in_event->u.Mouse.fDetail, in_event->u.Mouse.fParamHolderPix);
	TPLPlate_Unlock(self);

	return slim_true;
}

slim_int
TPLPlate_DefaultControl_QueryUIGuidance(TPLPlate self)
{
	slim_int ret;

	ret = PWS_UIGUIDANCE_FLAG_NONE;
	if (!TPLPlate_GetDisabled(self)){
		ret |= PWS_UIGUIDANCE_FLAG_ENTER;
	}

	return ret;
}

static void
TPLPlate_DrawAlignedText(TPLPlate self, slim_int in_text_align, TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
	TRect content_rect;
	slim_int text_width, x;
#ifdef PLATE_CONFIG_USE_TEXTALIGN_MIDDLE
	slim_int y=0;
#endif /* PLATE_CONFIG_USE_TEXTALIGN_MIDDLE*/
	TDrawTextInfo text_info;

	TPLPlate_GetContentRect(self, &content_rect);
	text_width = TPLPlate_GetCharsWidth(TPL_GetRootPane(TPLPlate_GetPL(self)), in_info->fFont, in_s, in_len, in_info->fCharSet);
	text_width = SLIM_MIN(text_width, content_rect.fWidth);

	x = in_info->fX;
#ifdef PLATE_CONFIG_USE_TEXTALIGN_MIDDLE
	y = in_info->fY;
#endif /* PLATE_CONFIG_USE_TEXTALIGN_MIDDLE*/
	switch (in_text_align){
	case SLIM_STYLE_ENUM_RIGHT:
	case SLIM_STYLE_ENUM_X_RIGHT:
		x = (content_rect.fX + content_rect.fWidth) - (in_info->fX - content_rect.fX) - text_width;

		break;
	case SLIM_STYLE_ENUM_CENTER:
	case SLIM_STYLE_ENUM_X_CENTER:
		x = content_rect.fX + (content_rect.fWidth - text_width) / 2;
#ifdef PLATE_CONFIG_USE_TEXTALIGN_MIDDLE
		y = content_rect.fY + (content_rect.fHeight - in_info->fHeight ) / 2;
#endif /* PLATE_CONFIG_USE_TEXTALIGN_MIDDLE*/
		break;
	case SLIM_STYLE_ENUM_LEFT:
	case SLIM_STYLE_ENUM_X_LEFT:
		break;
	case SLIM_STYLE_ENUM_JUSTIFY:
		/* TODO: */
		break;
	default:
		break;
	}
	slim_memcpy(&text_info, in_info, sizeof(TDrawTextInfo));
	text_info.fX = x;
#ifdef PLATE_CONFIG_USE_TEXTALIGN_MIDDLE
	text_info.fY = y;
#endif /* PLATE_CONFIG_USE_TEXTALIGN_MIDDLE*/
	PWSDrawText(in_pane, in_dc, in_s, in_len, &text_info);
}

void
TPLPlate_DrawText(TPLPlate self, slim_int in_text_align, TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
#ifdef SLIM_CONFIG_USE_BIDI
	TString bidi_text;
	slim_int bidi_flag, mode;
	slim_char *str;

	if (TPLPlate_IsRTL(self)) {
		bidi_flag = SLIM_BIDI_FLAG_RTL;
	} else {
		bidi_flag = SLIM_BIDI_FLAG_LTR;
	}

	mode = TPLPlate_GetMode(self);
	if (SLIM_AWS_TEXT_BIDI(mode) == SLIM_AWS_TEXT_BIDI_OVERRIDE) {
		bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
	}
		
	slim_bidi_make_display_text(in_s, in_len, in_info->fCharSet, bidi_flag, &bidi_text);
	if (bidi_text) {
		str = TString_Lock(bidi_text);
		TPLPlate_DrawAlignedText(self, in_text_align, in_pane, in_dc, str, slim_strlen(str), in_info);
		TString_Unlock(bidi_text);
		TString_Delete(bidi_text);
		return;
	}
#endif
	TPLPlate_DrawAlignedText(self, in_text_align, in_pane, in_dc, in_s, in_len, in_info);
}

void
TPLPlate_ChangeScrollBarPosition(TPLPlate self, TPLPlate in_scrollbar)
{
	TRect old, rtl, bound_rect;

	TPLPlate_GetBoundRect(self, &bound_rect);
	TPLPlate_GetBoundRect(in_scrollbar, &old);

	TRect_SetRect(&rtl, &old);
	rtl.fX = bound_rect.fX + (bound_rect.fX + bound_rect.fWidth - (old.fX + old.fWidth));
	TPLPlate_SetBoundRect(in_scrollbar, &rtl);
}


void
PLPlate_InsetStyleEdges(TRect *inout_rect, slim_int *in_style_edges)
{
	inout_rect->fX += in_style_edges[SLIM_STYLE_LEFT];
	inout_rect->fY += in_style_edges[SLIM_STYLE_TOP];
	inout_rect->fWidth -= in_style_edges[SLIM_STYLE_LEFT] + in_style_edges[SLIM_STYLE_RIGHT];
	inout_rect->fHeight -= in_style_edges[SLIM_STYLE_TOP] + in_style_edges[SLIM_STYLE_BOTTOM];
}

void
TPLPlate_CalcMarginSum(TPLPlate self, slim_int *out_margin)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	out_margin[SLIM_STYLE_LEFT] = iplate->fPadding[SLIM_STYLE_LEFT] +
		iplate->fBorder[SLIM_STYLE_LEFT] + iplate->fInternalMargin[SLIM_STYLE_LEFT];
	out_margin[SLIM_STYLE_RIGHT] = iplate->fPadding[SLIM_STYLE_RIGHT] +
		iplate->fBorder[SLIM_STYLE_RIGHT] + iplate->fInternalMargin[SLIM_STYLE_RIGHT];
	out_margin[SLIM_STYLE_TOP] = iplate->fPadding[SLIM_STYLE_TOP] +
		iplate->fBorder[SLIM_STYLE_TOP] + iplate->fInternalMargin[SLIM_STYLE_TOP];
	out_margin[SLIM_STYLE_BOTTOM] = iplate->fPadding[SLIM_STYLE_BOTTOM] +
		iplate->fBorder[SLIM_STYLE_BOTTOM] + iplate->fInternalMargin[SLIM_STYLE_BOTTOM];
	TPLPlate_Unlocate(self);
}

TColor
TPLPlate_GetDrawColorForeground(TPLPlate self)
{
	TPLGlobal *global;

	global = TPLPlate_GetGlobal(self);
	return global->fDrawColorsCookie.fForeground;
}

TColor
TPLPlate_GetDrawColorBackground(TPLPlate self)
{
	TPLGlobal *global;

	global = TPLPlate_GetGlobal(self);
	return global->fDrawColorsCookie.fBackground;
}

void
TPLPlate_GetDrawBorderColors(TPLPlate self, TColor out_colors[SLIM_STYLE_EDGES])
{
	TPLGlobal *global;

	global = TPLPlate_GetGlobal(self);
	slim_memcpy(out_colors, global->fDrawColorsCookie.fBorder, sizeof(TColor) * SLIM_STYLE_EDGES);
}


TPWSDrawColors *
TPLPlate_GetDrawColors(TPLPlate self)
{
	TPLGlobal *global;

	global = TPLPlate_GetGlobal(self);
	return &global->fDrawColorsCookie;
}

slim_int
TPLPlate_GetControlType(TPLPlate self)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(self);
	return cls->fControlType;
}

TColor
TPLPlate_GetCenterColor(TPLPlate self, TPLSkin in_skin)
{
	if(in_skin && (TPLSkin_GetType(in_skin) == PLATE_SKIN_TYPE_SEPARATE)){
		return TPLSkin_GetCenterColor(in_skin);
	}else{
		return SLIM_COLOR_TRANSPARENT;
	}
}


void
TPLPlate_CalcDrawColors(TPLPlate self, slim_int in_drawtype, slim_int in_state, TPLSkin in_skin,
						void (*in_default_proc)(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status))
{
	iTPLPlate *iplate;
	TPLGlobal *global;
	TPWSControlStatus status;

	iplate = TPLPlate_Lock(self);

	status.fControlType = TPLPlate_GetControlType(self);
	status.fState = in_state;
	status.fDrawType = in_drawtype;
	status.fContentColors = &iplate->fContentColors;
	if (in_drawtype == PWS_CONTROL_DRAWTYPE_SKIN){
		status.fSkinCenterColor = TPLPlate_GetCenterColor(self, in_skin);
	}else{
		status.fSkinCenterColor = SLIM_COLOR_TRANSPARENT;
	}

	global = TPLPlate_GetGlobal(self);
	if (global->fCalcDrawColorsProc){
		(global->fCalcDrawColorsProc)(self, TPLPlate_GetDrawColors(self), &status, global->fCalcDrawColorsArg);
	}else{
		(in_default_proc)(self, TPLPlate_GetDrawColors(self), &status);
	}

	TPLPlate_Unlock(self);
}
#endif
