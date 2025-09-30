/*
	slim_smart_focus.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/smfocus/smfstd.h>
#include <slim/package/libbrow/smfocus/smfvert.h>
#include <slim/package/libbrow/smfocus/smfcs.h>
/*
*     SmartFocusHandler_IsEdgeOfDocument
*     desc: Judge the current view is the edge of the document or not.
*     arg:
*          in_doc_rect --- rectangle of document
*          in_view_rect --- rectangle of current view
*          in_dir --- input key direction
*     ret: 
*          slim_true  --- the viewer rect is the edge of the document.
*          slim_false --- the viewer rect is not the edge of the document.
*/
slim_bool
SmartFocusHandler_IsEdgeOfDocument(TRect *in_doc_rect, TRect *in_view_rect, slim_int in_dir)
{
	switch(in_dir){
	case SLIM_UP:
		if (in_doc_rect->fY == in_view_rect->fY)
			return slim_true;
		return slim_false;
	case SLIM_DOWN:
		/* Ugh! if the contents is not set size, sometimes the document is bigger than in_view_rect */
		if (in_doc_rect->fY + in_doc_rect->fHeight <= in_view_rect->fY + in_view_rect->fHeight)
			return slim_true;
		return slim_false;
	case SLIM_RIGHT:
		if (in_doc_rect->fX + in_doc_rect->fWidth <= in_view_rect->fX + in_view_rect->fWidth)
			return slim_true;
		return slim_false;
	case SLIM_LEFT:
		if (in_doc_rect->fX == in_view_rect->fX)
			return slim_true;
		return slim_false;
	default:
		return slim_false;
	}
}


slim_int
SmartFocusHandler_XAdjustScrollAmount(TFocusHandler *in_handler, TBrowserPane *in_pane)
{
	TPageLayout *layout;
	slim_int adjust_size, unit;

	layout = &in_pane->fPageLayout;
	adjust_size = TFocusHandler_XAdjustScrollAmount(in_handler, &unit);
	switch (unit) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		adjust_size = TPageLayout_ContentWidth(layout) * adjust_size / 100;
		break;
	}
	return adjust_size;
}


slim_int
SmartFocusHandler_YAdjustScrollAmount(TFocusHandler *in_handler, TBrowserPane *in_pane)
{
	TPageLayout *layout;
	slim_int adjust_size, unit;

	layout = &in_pane->fPageLayout;
	adjust_size = TFocusHandler_YAdjustScrollAmount(in_handler, &unit);
	switch (unit) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		adjust_size = TPageLayout_ContentHeight(layout) * adjust_size / 100;
		break;
	}
	return adjust_size;
}


/* Try to scroll within the current target (without focus movement).
 * @return: Amount of scroll, or 0 if focus target should move.
 */
slim_int
SmartFocusHandler_ScrollAmountForCurrentTarget(TFocusHandler *in_handler,
		TRect *in_target_rect, TRect *in_view_rect, slim_int in_dir)
{
	slim_int i, d, da, db, scroll_amount;
	slim_int target_pos, target_len, view_pos, view_len;

	/* convert in 1-dimension */
	switch (in_dir) {
	case SLIM_UP:
		i = SLIM_NF_BRFOCUS_COORDINATE_Y;
		target_pos = -(in_target_rect->fY + in_target_rect->fHeight);
		target_len = in_target_rect->fHeight;
		view_pos = -(in_view_rect->fY + in_view_rect->fHeight);
		view_len = in_view_rect->fHeight;
		break;
	case SLIM_DOWN:
		i = SLIM_NF_BRFOCUS_COORDINATE_Y;
		target_pos = in_target_rect->fY;
		target_len = in_target_rect->fHeight;
		view_pos = in_view_rect->fY;
		view_len = in_view_rect->fHeight;
		break;
	case SLIM_LEFT:
		i = SLIM_NF_BRFOCUS_COORDINATE_X;
		target_pos = -(in_target_rect->fX + in_target_rect->fWidth);
		target_len = in_target_rect->fWidth;
		view_pos = -(in_view_rect->fX + in_view_rect->fWidth);
		view_len = in_view_rect->fWidth;
		break;
	case SLIM_RIGHT:
		i = SLIM_NF_BRFOCUS_COORDINATE_X;
		target_pos = in_target_rect->fX;
		target_len = in_target_rect->fWidth;
		view_pos = in_view_rect->fX;
		view_len = in_view_rect->fWidth;
		break;
	default:
		SLIM_ASSERT(slim_false);
		i = target_pos = target_len = view_pos = view_len = 0;
	}

	switch (in_handler->fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = in_handler->fBasicScrollAmount[i];
		if(db > view_len) {
			db = view_len;	/* in_view_len * 100/100 */
		}
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		db = view_len * in_handler->fBasicScrollAmount[i] / 100;
		break;
	default:
		SLIM_ASSERT(slim_false);
		db = 0;
	}
	switch (in_handler->fAdjustScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		da = in_handler->fAdjustScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		da = view_len * in_handler->fAdjustScrollAmount[i] / 100;
		break;
	default:
		SLIM_ASSERT(slim_false);
		da = 0;
	}

	if (target_pos + target_len <= view_pos + view_len) {
		return 0;
	}

	d = view_pos + view_len + db - target_pos;
	if (d <= 0 || d >= da) {
		scroll_amount = db;
	} else {
		scroll_amount = db + da - d;
	}

	if (in_dir == SLIM_UP || in_dir == SLIM_LEFT) {
		return -scroll_amount;
	} else {
		return scroll_amount;
	}
}


/*
*  name: SmartFocusHandler_IsInIFrame
*
*  desc: check whether in_pane is inside iframe or not.
*  arg : in_handler --- pointer to TFocusHandler.
*        in_window  --- current TBrowserWindow.
*  ret : slim_true  --- inside of  iframe
*        slim_false --- outside of iframe
*/
slim_bool
SmartFocusHandler_IsInIFrame(TFocusHandler *in_handler, TBrowserWindow *in_window)
{
	if(TBrowser_WindowSearchParentFrame(in_handler->fBrowser, in_window, TBrowserWindow_FocusedPane(in_window))){
		return slim_true;
	}
	return slim_false;
}

/*
*  name: SmartFocusHandler_IsIFrame
*
*  desc: check whether item is iframe or not.
*  arg : in_handler --- pointer to TFocusHandler.
*        in_pane    --- browserpane which has in_pix.
*        in_pix     --- item which you want to check
*  ret : slim_true  --- in_pix is iframe
*        slim_false --- in_pix is not iframe
*/

slim_bool
SmartFocusHandler_IsIFrame(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_pix in_pix)
{

	TPageElementInfo page_info;
	slim_int focused_type;

	if (in_pix == slim_pix_nil || !in_pane )
		return slim_false;

	if (TBrowser_PanePageElementInfoByEventTarget(in_handler->fBrowser, in_pane, in_pix, &page_info)){
		focused_type = TPageElementInfo_Type(&page_info);
		TPageElementInfo_Tidy(&page_info);
		if (focused_type == SLIM_PAGEELEMINFO_TYPE_IFRAME ){
			return slim_true;
		}
	}

	return slim_false;
}

/*
*  name: SmartFocusHandler_GetIFramePaneFromPix
*
*  desc: check whether FocusHandler should search inside iframe or not.
*  arg : in_handler --- pointer to TFocusHandler.
*        in_window  --- currnt TBrowserWindow.
*        in_pane    --- current TBrowserPane which has iframe.
*        in_pix     --- pix of iframe.
*  ret : pointer to TBrowserPane of iframe.
*        slim_nil   ---
*/

TBrowserPane *
SmartFocusHandler_GetIFramePaneFromPix(TFocusHandler *in_handler, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix)
{
	TBrowserPane *pane = slim_nil;
	TPageElementInfo	page_info;
	slim_int focused_type;
	
	if (TBrowser_PanePageElementInfoByEventTarget(in_handler->fBrowser, in_pane, in_pix, &page_info)){
		focused_type = TPageElementInfo_Type(&page_info);
		if (focused_type == SLIM_PAGEELEMINFO_TYPE_IFRAME ){
			pane = TPageElementInfo_IFramePane(&page_info);
		}
		TPageElementInfo_Tidy(&page_info);
	}

	return pane;
}

/*
*  name: SmartFocusHandler_GetIFramePixInParentPane
*
*  desc: Get Iframe's pix in parent pane. Notice that returned pix is valid only in parent frame.
*  arg : in_handler --- pointer to TFocusHandler.
*        in_pane    --- currently focused pane
*  ret : pix of iframe in parent frame.
*/

slim_pix
SmartFocusHandler_GetIFramePixInParentPane(TFocusHandler *in_handler, TBrowserPane *in_pane)
{
	TBrowserWindow *window;
	TBrowserPane *parent_pane;
	TPageDepot *depot;
	TPageEventTarget *evt;
	TRect cur_rect, doc_rect, view_rect;
	slim_pix pix, next_pix;
	slim_bool ok;

	if (!in_pane) {
		return slim_pix_nil;
	}

	window = TBrowserPane_BrowserWindow(in_pane);
	parent_pane = TBrowser_WindowSearchParentFrame(in_handler->fBrowser, window, in_pane);
	if (!parent_pane) {
		return slim_pix_nil;
	}

	pix = TBrowserPane_FocusedTarget(parent_pane);

	if (SmartFocusHandler_GetIFramePaneFromPix(in_handler, window, parent_pane, pix) == in_pane) {
		/* normal case */
		return pix;
	}

	/* abnormal case */
	SmartFocusHandler_GetCurPaneViewableRect(in_handler, parent_pane, &view_rect, &doc_rect);
	depot = TBrowserPane_PageDepot(parent_pane);

	pix = depot->fHeadTabbableEventTarget;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur_rect, &evt->fBoundRect);
		next_pix = evt->fNeighbor[SLIM_EVT_NEXT];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt);
		TPageDepot_UnlocateItem(depot, pix);
		if (SmartFocusHandler_GetIFramePaneFromPix(in_handler, window, parent_pane, pix) == in_pane) {
			if (ok && TRect_IntersectRect(&cur_rect, &doc_rect, slim_nil)) {
				return pix;
			} else {
				break;
			}
		}
		pix = next_pix;
	}
	return slim_pix_nil;
}

/* this function is copied from nf_browser_focus.c TFocusHandler_FindDocFirstFocusTarget */

slim_pix
SmartFocusHandler_FindDocFirstFocusTarget(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *in_doc_rect, slim_int in_pos)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	TRect cur_rect;
	slim_int dir;
	slim_pix pix, next_pix, found_pix;
	slim_bool alt, ok;

	pix = slim_pix_nil;

	if (in_pane == slim_nil)
		return slim_pix_nil;

	depot = TBrowserPane_PageDepot(in_pane);

	alt = (in_handler->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) &&
		  (in_handler->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST);
	if (in_pos == SLIM_SMART_FOCUS_TARGET_LEFT || in_pos == SLIM_SMART_FOCUS_TARGET_TOP)
		dir = alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
	else
		dir = alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
	switch (dir) {
	case SLIM_EVT_NEXT:
		pix = depot->fHeadTabbableEventTarget;
		break;
	case SLIM_EVT_PREV:
		pix = depot->fTailTabbableEventTarget;
		break;
	case SLIM_EVT_NEXT_ALT:
		pix = depot->fAltHeadTabbableEventTarget;
		break;
	case SLIM_EVT_PREV_ALT:
		pix = depot->fAltTailTabbableEventTarget;
		break;
	}

	found_pix = slim_pix_nil;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur_rect, &evt->fBoundRect);
		next_pix = evt->fNeighbor[dir];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt);
		TPageDepot_UnlocateItem(depot, pix);
		if (ok && TRect_IntersectRect(&cur_rect, in_doc_rect, slim_nil)) {
			found_pix = pix;
			break;
		}
		pix = next_pix;
	}
	return found_pix;
}

/*
 * Find the focus target which is the nearest to in_dir border
 */
slim_pix
SmartFocusHandler_FindViewFirstFocusTarget(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *in_prev_tar_rect, slim_int in_pos)
{
	TRect cur_rect, new_cur_rect, view_rect, doc_rect, prev_rect;
	TPageDepot *depot;
	slim_pix pix, found_pix1, found_pix2, next_pix;
	TPageEventTarget *evt;
	slim_int dir, coord1, coord2, overlap_len, cand_overlap_len1, cand_overlap_len2;
	slim_int adjust_size_x, adjust_size_y;
	slim_bool alt, ok, need_adjust;

	if (in_pane == slim_nil)
		return slim_pix_nil;

	SmartFocusHandler_GetCurPaneViewableRect(in_handler, in_pane, &view_rect, &doc_rect);

	adjust_size_x = SmartFocusHandler_XAdjustScrollAmount(in_handler, in_pane);
	adjust_size_y = SmartFocusHandler_YAdjustScrollAmount(in_handler, in_pane);

	if (in_prev_tar_rect) {
		TRect_SetRect(&prev_rect, in_prev_tar_rect);
	} else {
		TRect_SetRect(&prev_rect, &view_rect);
	}

	depot = TBrowserPane_PageDepot(in_pane);

	alt = (in_handler->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) &&
		  (in_handler->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST);
	if (in_pos == SLIM_SMART_FOCUS_TARGET_LEFT || in_pos == SLIM_SMART_FOCUS_TARGET_TOP)
		dir = alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
	else
		dir = alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;

	pix = SmartFocusHandler_FindDocFirstFocusTarget(in_handler, in_pane, &doc_rect, in_pos);
	switch (in_pos) {
	case SLIM_SMART_FOCUS_TARGET_BOTTOM:
		coord1 = coord2 = view_rect.fY;
		break;
	case SLIM_SMART_FOCUS_TARGET_TOP:
		coord1 = coord2 = view_rect.fY + view_rect.fHeight;
		break;
	case SLIM_SMART_FOCUS_TARGET_RIGHT:
		coord1 = coord2 = view_rect.fX;
		break;
	case SLIM_SMART_FOCUS_TARGET_LEFT:
		coord1 = coord2 = view_rect.fX + view_rect.fWidth;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}
	found_pix1 = found_pix2 = slim_pix_nil;
	cand_overlap_len1 = cand_overlap_len2 = SLIM_INT_MIN;
	while (pix != slim_pix_nil) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur_rect, &evt->fBoundRect);
		next_pix = evt->fNeighbor[dir];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt);
		TPageDepot_UnlocateItem(depot, pix);
		if (!ok || !TRect_IntersectRect(&cur_rect, &view_rect, &new_cur_rect)) {
			pix = next_pix;
			continue;
		}

		if (!TRect_IsEqual(&cur_rect, &new_cur_rect) && (new_cur_rect.fWidth < adjust_size_x || new_cur_rect.fHeight < adjust_size_y)) {
			need_adjust = slim_true;
		} else {
			need_adjust = slim_false;
		}

		switch (in_pos) {
		case SLIM_SMART_FOCUS_TARGET_BOTTOM:
			overlap_len = SLIM_MIN(new_cur_rect.fX + new_cur_rect.fWidth, prev_rect.fX + prev_rect.fWidth) - SLIM_MAX(new_cur_rect.fX, prev_rect.fX);
			if (need_adjust) {
				if (new_cur_rect.fY + new_cur_rect.fHeight > coord2 || (new_cur_rect.fY + new_cur_rect.fHeight == coord2 && overlap_len > cand_overlap_len2)) {
					found_pix2 = pix;
					coord2 = new_cur_rect.fY + new_cur_rect.fHeight;
					cand_overlap_len2 = overlap_len;
				}
			} else {
				if (new_cur_rect.fY + new_cur_rect.fHeight > coord1 || (new_cur_rect.fY + new_cur_rect.fHeight == coord1 && overlap_len > cand_overlap_len1)) {
					found_pix1 = pix;
					coord1 = new_cur_rect.fY + new_cur_rect.fHeight;
					cand_overlap_len1 = overlap_len;
				}
			}
			break;
		case SLIM_SMART_FOCUS_TARGET_TOP:
			overlap_len = SLIM_MIN(new_cur_rect.fX + new_cur_rect.fWidth, prev_rect.fX + prev_rect.fWidth) - SLIM_MAX(new_cur_rect.fX, prev_rect.fX);
			if (need_adjust) {
				if (new_cur_rect.fY < coord2 || (new_cur_rect.fY == coord2 && overlap_len > cand_overlap_len2)) {
					found_pix2 = pix;
					coord2 = new_cur_rect.fY;
					cand_overlap_len2 = overlap_len;
				}
			} else {
				if (new_cur_rect.fY < coord1 || (new_cur_rect.fY == coord1 && overlap_len > cand_overlap_len1)) {
					found_pix1 = pix;
					coord1 = new_cur_rect.fY;
					cand_overlap_len1 = overlap_len;
				}
			}
			break;
		case SLIM_SMART_FOCUS_TARGET_RIGHT:
			overlap_len = SLIM_MIN(new_cur_rect.fY + new_cur_rect.fHeight, prev_rect.fY + prev_rect.fHeight) - SLIM_MAX(new_cur_rect.fY, prev_rect.fY);
			if (need_adjust) {
				if (new_cur_rect.fX + new_cur_rect.fWidth > coord2 || (new_cur_rect.fX + new_cur_rect.fWidth == coord2 && overlap_len > cand_overlap_len2)) {
					found_pix2 = pix;
					coord2 = new_cur_rect.fX + new_cur_rect.fWidth;
					cand_overlap_len2 = overlap_len;
				}
			} else {
				if (new_cur_rect.fX + new_cur_rect.fWidth > coord1 || (new_cur_rect.fX + new_cur_rect.fWidth == coord1 && overlap_len > cand_overlap_len1)) {
					found_pix1 = pix;
					coord1 = new_cur_rect.fX + new_cur_rect.fWidth;
					cand_overlap_len1 = overlap_len;
				}
			}
			break;
		case SLIM_SMART_FOCUS_TARGET_LEFT:
			overlap_len = SLIM_MIN(new_cur_rect.fY + new_cur_rect.fHeight, prev_rect.fY + prev_rect.fHeight) - SLIM_MAX(new_cur_rect.fY, prev_rect.fY);
			if (need_adjust) {
				if (new_cur_rect.fX  < coord2 || (new_cur_rect.fX == coord2 && overlap_len > cand_overlap_len2)) {
					found_pix2 = pix;
					coord2 = new_cur_rect.fX;
					cand_overlap_len2 = overlap_len;
				}
			} else {
				if (new_cur_rect.fX  < coord1 || (new_cur_rect.fX == coord1 && overlap_len > cand_overlap_len1)) {
					found_pix1 = pix;
					coord1 = new_cur_rect.fX;
					cand_overlap_len1 = overlap_len;
				}
			}
			break;
		}
		pix = next_pix;
	}

	return (found_pix1 == slim_pix_nil) ? found_pix2 : found_pix1;
}


/* this function is copied from nf_browser_focus.c TBrowserPane_TransCoordToParentPane */
slim_bool
SmartFocusHandler_TransCoordToParentPane(TBrowserPane *in_pane, TRect *inout_rect)
{
	slim_int dx, dy;

	SLIM_ASSERT(in_pane);

	if ( !TBrowserPane_AWSGetPanePosition(in_pane, in_pane->fParent, SLIM_FLAG_NONE, &dx, &dy)){
		return slim_false;
	}

	TRect_Offset(inout_rect, dx, dy);
	return slim_true;
}

static slim_bool
SmartFocusHandler_CalcViewDocRect(TFocusHandler *in_handler, TBrowserPane *in_pane,
							  TRect *out_view_rect, TRect *out_doc_rect)
{
	TPageLayout *layout;
	TRect rect;
	slim_int w, h;
	slim_bool is_in_view = slim_true;

	layout = &in_pane->fPageLayout;
	TPageLayout_ContentRect(layout, &rect);

	/* calc document size */
	w = SLIM_MAX(rect.fWidth, layout->fDocumentWidth);
	h = SLIM_MAX(rect.fHeight, layout->fDocumentHeight);
	TRect_SetXYWH(out_doc_rect, 0, 0, w, h);

	/* calc viewport size */
	if (in_handler->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) {
		is_in_view = TBrowserPane_WindowViewRect(in_pane, out_view_rect);
	} else {
		TRect_SetRect(out_view_rect, &rect);
		is_in_view = slim_true;
	}
	TRect_Offset(out_view_rect, layout->fDisplayLeft, layout->fDisplayTop);

	if ((in_handler->fFlag & SLIM_NF_BRFOCUS_FLAG_NO_HSCROLL)
		&& out_doc_rect->fWidth > out_view_rect->fWidth) {
		out_doc_rect->fWidth = out_view_rect->fWidth;
	}
	return is_in_view;
}

void
SmartFocusHandler_GetCurPaneViewableRect(TFocusHandler *in_handler, TBrowserPane *in_pane,
							  TRect *out_view_rect, TRect *out_doc_rect)
{
	TRect doc_rect;
	if (!SmartFocusHandler_CalcViewDocRect(in_handler, in_pane, out_view_rect, &doc_rect)) {
		out_view_rect->fWidth = 0;
		out_view_rect->fHeight = 0;
	}
	if (out_doc_rect) {
		TRect_SetRect(out_doc_rect, &doc_rect);
	}
}


/* 
 * Set focus automatically.
 * This function substitutes for buggy TPageDepot_AutoSetFocus.
 *
 * in_view: Actually viewed rect of current pane. This can be got by SmartFocusHandler_GetCurPaneViewableRect.
 * in_pos: SLIM_UP puts the focus to last viewalbe target in pane.
 *         SLIM_DOWN puts to first viewable target.
 */
void
SmartFocusHandler_AutoSetFocus(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *in_rect, slim_int in_pos)
{
	TBrowserWindow *window;
	slim_pix pix;

	window = TBrowserPane_BrowserWindow(in_pane);

	pix = SmartFocusHandler_FindViewFirstFocusTarget(in_handler, in_pane, in_rect, in_pos);
	TBrowser_SetFocus(in_handler->fBrowser, window, in_pane, pix, 0, 0);
}

/*
 * name: SmartFocusHandler_RecursiveSetFocus
 *
 * desc: Set focus to every pane from currently focusing pane to root pane.
 * arg : in_handler --- pointer to TFocusHandler.
 *       in_pane    --- pane which includes in_pix
 *       in_pix     --- pix of target to set focus
 */
void
SmartFocusHandler_RecursiveSetFocus(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_pix in_pix)
{
	TBrowserWindow *window;
	TBrowserPane *root_pane, *temp_pane;
	slim_pix iframe_pix;

	if (!in_pane) {
		return;
	}

	window = TBrowserPane_BrowserWindow(in_pane);
	root_pane = TBrowserWindow_RootPane(window);

	temp_pane = in_pane;

	while (temp_pane != root_pane) {
		iframe_pix = SmartFocusHandler_GetIFramePixInParentPane(in_handler, temp_pane);
		temp_pane = TBrowser_WindowSearchParentFrame(in_handler->fBrowser, window, temp_pane);
		if (!temp_pane) {
			break;
		}
		TBrowser_SetFocus(in_handler->fBrowser, window, temp_pane, iframe_pix, 0, 0);
	}

	TBrowser_SetFocus(in_handler->fBrowser, window, in_pane, in_pix, 0, 0);
}

/* 
 * Return whether the target is viewalbe or not.
 * This function substitutes for buggy TFocusMoveInfo_IsFocusedTargetViewable.
 */
slim_bool
SmartFocusHandler_IsFocusedTargetViewable(TFocusHandler *in_handler, TFocusMoveInfo *in_cur_info)
{
	TBrowserPane *pane;
	TRect cur_rect, view_rect;

	if (TFocusMoveInfo_FocusedTarget(in_cur_info) == slim_pix_nil) {
		return slim_false;
	}

	pane = TFocusMoveInfo_FocusedPane(in_cur_info);

	TRect_SetRect(&cur_rect, TFocusMoveInfo_FocusedTargetRect(in_cur_info));
	SmartFocusHandler_GetCurPaneViewableRect(in_handler, pane, &view_rect, slim_nil);

	if (TRect_IntersectRect(&cur_rect, &view_rect, slim_nil)){
		return slim_true;
	} else {
		return slim_false;
	}
}

slim_int
SmartFocusHandler_NeedAdjustScroll(TFocusHandler *in_handler, TBrowserWindow *in_window, TFocusMoveInfo *in_info, slim_int in_dir)
{
	TBrowserPane *pane;
	TRect view_rect, tar_rect, rect;
	slim_int adjust_size;
	
	if (!in_info) {
		return 0;
	}

	pane = TFocusMoveInfo_FocusedPane(in_info);
	TRect_SetRect(&tar_rect, TFocusMoveInfo_FocusedTargetRect(in_info));
	SmartFocusHandler_GetCurPaneViewableRect(in_handler, pane, &view_rect, slim_nil);

	adjust_size = SmartFocusHandler_YAdjustScrollAmount(in_handler, pane);

	if (!TRect_IntersectRect(&view_rect, &tar_rect, &rect))
		return 0; 

	if (rect.fHeight > adjust_size )
		return 0;

	if (tar_rect.fHeight == rect.fHeight)
		return 0;

	switch (in_dir) {
	case SLIM_UP:
		if (tar_rect.fY == rect.fY) {
			/*
			 *     +--------+
			 *     |        |
			 *     |        | <--- parent pane
			 *     |  +--+  |
			 *     +--+--+--+
			 *        |  |  <----- tar_rect
			 *        +--+
			 */
			return -rect.fHeight;
		} else if (tar_rect.fY + tar_rect.fHeight == rect.fY + rect.fHeight) {
			/*
			 *        +--+
			 *     +--+--+--+
			 *     |  +--+  |
			 *     |        |
			 *     |        |
			 *     +--------+
			 */
			return -SLIM_MIN((tar_rect.fHeight - rect.fHeight), adjust_size);
		} else {
			return 0;
		}
	case SLIM_DOWN:
		if (tar_rect.fY == rect.fY) {
			/*    +--------+
			*     |        |
			*     |        |
			*     |  +--+  |
			*     +--+--+--+
			*        +--+
			*/
			return SLIM_MIN((tar_rect.fHeight - rect.fHeight), adjust_size);
		} else if (tar_rect.fY + tar_rect.fHeight == rect.fY + rect.fHeight) {
			/*
			 *        +--+
			 *     +--+--+--+
			 *     |  +--+  |
			 *     |        |
			 *     |        |
			 *     +--------+
			 */
			return rect.fHeight;
		} else {
			return 0;
		}
	case SLIM_LEFT:
	case SLIM_RIGHT:
		if (tar_rect.fY == rect.fY) {
			/*   +--------+
			*    |        |
			*    |        |
			*  +---+      |
			*  |   |------+
			*  +---+
			*/
			return SLIM_MIN((tar_rect.fHeight - rect.fHeight), adjust_size);
		} else if (tar_rect.fY + tar_rect.fHeight == rect.fY + rect.fHeight) {
			/*  +---+
			*   |   |------+
			*   +---+      |
			*     |        |
			*     |        |
			*     +--------+
			*/
			return -SLIM_MIN((tar_rect.fHeight - rect.fHeight), adjust_size);
		} else {
			return 0;
		}
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}


slim_bool
SmartFocusHandler_ScrolledViewRectX(TRect *in_doc, slim_int in_dx, slim_int in_dy, TRect *inout_view)
{
	slim_int x, y, d;

	SLIM_ASSERT(in_doc->fX == 0 && in_doc->fY == 0);

	x = inout_view->fX;
	y = inout_view->fY;

	inout_view->fX += in_dx;

	d = inout_view->fX + inout_view->fWidth  - in_doc->fWidth;
	if (d > 0)
		inout_view->fX -= d;
	if (inout_view->fX < 0)
		inout_view->fX = 0;

	inout_view->fY += in_dy;
	d = inout_view->fY + inout_view->fHeight - in_doc->fHeight;
	if (d > 0)
		inout_view->fY -= d;
	if (inout_view->fY < 0)
		inout_view->fY = 0;

	return (inout_view->fX != x || inout_view->fY != y);
}


/* Move viewport (i.e scroll) according with specified parameter.
 * @param:
 *   in_dir: Direction.
 *   inout_view_rect: Location of Viewport.
 */
slim_bool
SmartStandardFocusHandler_ScrolledViewRect(TFocusHandler *in_handler,
		TRect *in_doc_rect, slim_int in_dir, TRect *inout_view_rect)
{
	slim_int dx = 0, dy = 0;
	slim_int scroll_amount;

	switch (in_dir) {
	case SLIM_LEFT:
		switch (in_handler->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_X]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			scroll_amount = in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X];
			if (inout_view_rect->fWidth < scroll_amount) {
				dx = -inout_view_rect->fWidth;
			} else {
				dx = -scroll_amount;
			}
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dx = -inout_view_rect->fWidth * in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X] / 100;
			break;
		}
		dy = 0;
		break;
	case SLIM_RIGHT:
		switch (in_handler->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_X]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			scroll_amount = in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X];
			if (inout_view_rect->fWidth < scroll_amount) {
				dx = inout_view_rect->fWidth;
			} else {
				dx = scroll_amount;
			}
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dx = inout_view_rect->fWidth * in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X] / 100;
			break;
		}
		dy = 0;
		break;
	case SLIM_UP:
		dx = 0;
		switch (in_handler->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			scroll_amount = in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y];
			if (inout_view_rect->fHeight < scroll_amount) {
				dy = -inout_view_rect->fHeight;
			} else {
				dy = -scroll_amount;
			}
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dy = -inout_view_rect->fHeight * in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y] / 100;
			break;
		}
		break;
	case SLIM_DOWN:
		dx = 0;
		switch (in_handler->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			scroll_amount = in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y];
			if (inout_view_rect->fHeight < scroll_amount) {
				dy = inout_view_rect->fHeight;
			} else {
				dy = scroll_amount;	
			}
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dy = inout_view_rect->fHeight * in_handler->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y] / 100;
			break;
		}
		break;
	}
	return SmartFocusHandler_ScrolledViewRectX(in_doc_rect, dx, dy, inout_view_rect);
}


/* for Select Image Mode */
slim_pix
SmartFocusHandler_JumpToNext_Image(TFocusHandler *in_handler, TBrowserWindow *in_window, slim_int in_dir, 
									TRect *out_view_rect,TRect *out_cur_view_rect, TBrowserPane **out_new_pane)
{
	TFocusMoveInfo cur_info, next_info;
	slim_pix next_pix;
	slim_bool cyclic;

	next_pix = slim_pix_nil;

	TBrowser_FocusMoveInfo(in_handler->fBrowser, in_window, &cur_info, 0, 0);

	if (!cur_info.fFocusedPane)
	{
		return next_pix;
	}

	SmartFocusHandler_GetCurPaneViewableRect(in_handler, TBrowserWindow_FocusedPane(in_window), out_view_rect, slim_nil);

	cyclic = (in_handler->fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC) ? slim_true : slim_false;

	next_pix = SmartFocusHandler_FindNextValidImage(in_handler, in_window, &cur_info, in_dir, cyclic, &next_info);
	*out_new_pane   = next_info.fFocusedPane;

	if (next_pix != slim_pix_nil) {
		*out_cur_view_rect = next_info.fFocusedTargetRect;
	} else {
		*out_cur_view_rect = cur_info.fFocusedTargetRect;
	}

	if( ( next_info.fFocusedTargetRect.fX == cur_info.fFocusedTargetRect.fX )&&
		( next_info.fFocusedTargetRect.fY == cur_info.fFocusedTargetRect.fY ) )
	{
		/* same position */
		next_pix = slim_pix_nil;
	}
	return next_pix;
}

slim_pix
SmartFocusHandler_FindNextValidImage(TFocusHandler *in_handler, TBrowserWindow *in_window,
								 TFocusMoveInfo *in_cur_info,
								 slim_int in_dir, slim_bool in_cyclic,
								 TFocusMoveInfo *out_next_info)
{
	TPageDepot *depot;
	slim_pix pix;

	depot = &in_cur_info->fFocusedPane->fPageDepot;
	switch (in_dir) {
	case SLIM_LEFT:
	case SLIM_UP:
		pix = in_cur_info->fEventTarget[SLIM_EVT_PREV];
		if (!pix && (in_cyclic || !in_cur_info->fFocusedEventTarget))
			pix = TPageDepot_LastChild(depot, depot->fImageEntryList);
			while (pix != slim_pix_nil) {
				if (SmartFocusHandler_CheckValidImage(in_handler, depot, pix))
					break;
				pix = TPageDepot_PrevItem(depot, pix);
			}
		break;
	default:	/* case SLIM_RIGHT: case SLIM_DOWN: */
		pix = in_cur_info->fEventTarget[SLIM_EVT_NEXT];
		if (!pix && (in_cyclic || !in_cur_info->fFocusedEventTarget))
			pix = TPageDepot_FirstChild(depot, depot->fImageEntryList);
			while (pix != slim_pix_nil) {
				if (SmartFocusHandler_CheckValidImage(in_handler, depot, pix))
					break;
				pix = TPageDepot_NextItem(depot, pix);
			}
		break;
	}
	TBrowser_FocusMoveInfoByTarget(in_handler->fBrowser, in_window, out_next_info, pix, 0, 0);
	return out_next_info->fFocusedEventTarget;
}


slim_bool
SmartFocusHandler_CheckValidImage(TFocusHandler *in_handler, TPageDepot *in_depot, slim_pix in_pix)
{
	TPageFocusTarget *target;
	TPageEmbed *page_embed;
	TRect rect;
	slim_bool valid = slim_false;

	target = TPageDepot_LockItem(in_depot, in_pix);
	if (TPageDepot_FocusTargetBoxRect(in_depot, in_pix, target, &rect)) {
		switch (target->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
			if (target->uImageEntry.fPageImage)
				valid = TPageDepot_IsValidImage(in_depot,
					TPageDepot_ParentItem(in_depot, target->uImageEntry.fPageImage));
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
			if (target->uNPStreamEntry.fPageEmbed) {
				page_embed = TPageDepot_LockItem(in_depot, target->uNPStreamEntry.fPageEmbed);
				if (page_embed->fNPStreamInclusionPix) {
					valid = TPageDepot_IsValidImage(in_depot, page_embed->fNPStreamInclusionPix);
				}
				TPageDepot_UnlockItem(in_depot, target->uNPStreamEntry.fPageEmbed);
			}
			break;
		default:
			break;
		}
	}
	TPageDepot_UnlockItem(in_depot, in_pix);
	return valid;
}

/* caliculate X-coord and baseline of (the first element of) event target */
void
SmartFocusHandler_TargetExInfo(TFocusHandler *in_handler, TFocusMoveInfo *in_info,
							  slim_int *out_left, slim_int *out_baseline)
{
	TPageDepot *depot;
	TPageEventTarget *evt;

	if (!in_info->fFocusedPane || in_info->fFocusedEventTarget == slim_pix_nil) {
		if (out_left)
			*out_left = SLIM_INT_MAX;
		if (out_baseline)
			*out_baseline = SLIM_INT_MAX;
		return;
	}
	depot = &in_info->fFocusedPane->fPageDepot;
	evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, in_info->fFocusedEventTarget);
	if (out_left)
		*out_left = evt->fLeft;
	if (out_baseline)
		*out_baseline = evt->fBaseline;
	TPageDepot_UnlocateItem(depot, in_info->fFocusedEventTarget);
}

slim_int
SmartFocusHandler_PaneIsScrollableByKey(TBrowserPane *in_pane, slim_int in_dir)
{
	TPageLayout *layout;
	TRect viewport_rect;
	slim_int ch_ret;
	TBrowserWindow *bw;
	slim_bool is_fitintopane;

	ch_ret = slim_false;

	layout = &in_pane->fPageLayout;

	TRect_SetXYWH(&viewport_rect, 
				  layout->fDisplayLeft, layout->fDisplayTop,
				  TPageLayout_ContentWidth(layout),
				  TPageLayout_ContentHeight(layout));

	bw = TBrowserPane_BrowserWindow(in_pane);
	is_fitintopane = TBrowserWindow_FitIntoPane(bw);

	switch(in_dir){
		case SLIM_UP:
			if (viewport_rect.fY > 0) {
				ch_ret = slim_true;
			}
			break;
		case SLIM_LEFT:
			if (viewport_rect.fX > 0) {
				ch_ret = slim_true;
			}

			if (is_fitintopane && (viewport_rect.fY > 0)) {
				ch_ret = slim_true;
			}
			break;
		case SLIM_RIGHT:
			if (viewport_rect.fX + viewport_rect.fWidth < layout->fDocumentWidth) {
				ch_ret = slim_true;
			}

			if (is_fitintopane && (viewport_rect.fY + viewport_rect.fHeight < layout->fDocumentHeight)) {
				ch_ret = slim_true;
			}
			break;
		case SLIM_DOWN:
			if (viewport_rect.fY + viewport_rect.fHeight < layout->fDocumentHeight) {
				ch_ret = slim_true;
			}
			break;
		default:
			break;
	}
	return ch_ret;
}

/*
*  name: SmartFocusHandler_GetDisplayListDirection
*
*  desc: get the direction of the list which is sorted based on the display position
*  arg : in_handler --- pointer to TFocusHandler.
*        in_dir     --- input direction of list. SLIM_EVT_NEXT or SLIM_EVT_PREV
*        out_dir    --- output direction of the list. SLIM_EVT_NEXT or SLIM_EVT_PREV or SLIM_EVT_NEXT_ALT or SLIM_EVT_PREV_ALT
*  ret : slim_true  --- if there exists display postion list.
*        slim_false --- if there exists no display position list.
*/

slim_bool
SmartFocusHandler_GetDisplayListDirection(TFocusHandler *in_handler, slim_int in_dir, slim_int *out_dir)
{
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	*out_dir = in_dir;
#else
	slim_bool alt_list = slim_false;
	
	if (in_handler->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST) {
		if (in_handler->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE) {
			alt_list = slim_true;
		} else {
			alt_list = slim_false;
		}
	} else {
		if (in_handler->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE) {
			return slim_false;
		} else {
			alt_list = slim_false;
		}
	}
	
	if (in_dir == SLIM_EVT_NEXT) {
		*out_dir = alt_list ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
	} else {
		*out_dir = alt_list ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
	}
#endif
	return slim_true;
}
TSmartVerticalFocusHandler * 
TSmartFocusHandler_VerticalFocusHandler(TSmartFocusHandler *self)
{
	return &self->fVerticalFocusHandler;
}

TSmartStandardFocusHandler * 
TSmartFocusHandler_StandardFocusHandler(TSmartFocusHandler *self)
{
	return &self->fStandardFocusHandler;
}

void 
TSmartFocusHandler_InitHistory(TSmartFocusHandler *self)
{
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;

	vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
	standard_handler = TSmartFocusHandler_StandardFocusHandler(self);

	TSmartStandardFocusHandler_InitHistory(standard_handler);
	TSmartVerticalFocusHandler_InitHistory(vertical_handler);
}

slim_bool
TSmartFocusHandler_SearchNext_4WayGuidance(TFocusHandler *in_handler, TBrowserWindow *in_window, slim_int in_dir)
{
	TSmartFocusHandler *self;
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;
	slim_bool ret;

	self = (TSmartFocusHandler*)in_handler;
	ret = slim_false;

	switch (TSmartFocusHandler_GetFocusHandlerType(self)){
	case SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL:
		vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
		ret = TSmartVerticalFocusHandler_SearchNext_4WayGuidance((TFocusHandler *)vertical_handler, in_window, in_dir);
		break;
	case SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD:
		standard_handler = TSmartFocusHandler_StandardFocusHandler(self);
		ret = TSmartStandardFocusHandler_SearchNext_4WayGuidance((TFocusHandler *)standard_handler, in_window, in_dir);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;

}

static slim_pix
TSmartFocusHandler_SearchNext_4Way(TFocusHandler *in_handler, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TSmartFocusHandler *self;
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;
	slim_pix pix;
	slim_int dx, dy, dx_unit, dy_unit;

	pix = slim_pix_nil;
	dx = TFocusHandler_XBasicScrollAmount(in_handler, &dx_unit);
	dy = TFocusHandler_YBasicScrollAmount(in_handler, &dy_unit);
	self = (TSmartFocusHandler*)in_handler;

	switch (TSmartFocusHandler_GetFocusHandlerType(self)){
	case SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL:
		vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
		TFocusHandler_SetXBasicScrollAmount((TFocusHandler *)vertical_handler, dx, dx_unit);
		TFocusHandler_SetYBasicScrollAmount((TFocusHandler *)vertical_handler, dy, dy_unit);
		pix = TSmartVerticalFocusHandler_SearchNext_4Way((TFocusHandler *)vertical_handler, in_window, in_dir, out_pane);
		break;
	case SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD:
		standard_handler = TSmartFocusHandler_StandardFocusHandler(self);
		TFocusHandler_SetXBasicScrollAmount((TFocusHandler *)standard_handler, dx, dx_unit);
		TFocusHandler_SetYBasicScrollAmount((TFocusHandler *)standard_handler, dy, dy_unit);
		pix = TSmartStandardFocusHandler_SearchNext_4Way((TFocusHandler *)standard_handler, in_window, in_dir, out_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return pix;
}

void
TSmartFocusHandler_SetCyclic(TSmartFocusHandler *self, slim_bool in_set)
{
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;

	vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
	standard_handler = TSmartFocusHandler_StandardFocusHandler(self);

	TSmartVerticalFocusHandler_SetCyclic(vertical_handler, in_set);
	TSmartStandardFocusHandler_SetCyclic(standard_handler, in_set);
}

slim_bool 
TSmartFocusHandler_EnterIFrame(TSmartFocusHandler *self, TBrowserWindow *in_window)
{
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;
	slim_bool ret;

	ret  = slim_false;

	switch (TSmartFocusHandler_GetFocusHandlerType(self)){
	case SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL:
		vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
		ret = TSmartVerticalFocusHandler_EnterIFrame(vertical_handler, in_window);
		break;
	case SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD:
		standard_handler = TSmartFocusHandler_StandardFocusHandler(self);
		ret = TSmartStandardFocusHandler_EnterIFrame(standard_handler, in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

slim_bool
SmartFocusHandler_ScrollPanesBy_PageUpDown(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir)
{
	TSmartFocusHandler *self;
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;
	slim_int dy, dy_unit;
	slim_bool result;

	self = (TSmartFocusHandler*)in_handler;

	dy = TFocusHandler_YBasicScrollAmount(in_handler, &dy_unit);

	switch (TSmartFocusHandler_GetFocusHandlerType(self)){
	case SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL:
		vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
		TFocusHandler_SetYBasicScrollAmount((TFocusHandler *)vertical_handler, dy, dy_unit);
		result = TSmartVerticalFocusHandler_ScrollPanesBy_PageUpDown(vertical_handler, in_pane, in_dir);
		break;
	case SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD:
		standard_handler = TSmartFocusHandler_StandardFocusHandler(self);
		TFocusHandler_SetYBasicScrollAmount((TFocusHandler *)standard_handler, dy, dy_unit);
		result = TSmartStandardFocusHandler_ScrollPanesBy_PageUpDown(standard_handler, in_pane, in_dir);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = slim_false;
	}
	return result;
}

slim_bool
SmartFocusHandler_ScrollPanesBy_PageLeftRight(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir)
{
	TSmartFocusHandler *self;
	TSmartStandardFocusHandler *standard_handler;
	slim_int dx, dx_unit;
	slim_bool result;

	self = (TSmartFocusHandler*)in_handler;

	dx = TFocusHandler_XBasicScrollAmount(in_handler, &dx_unit);

	switch (TSmartFocusHandler_GetFocusHandlerType(self)){
	case SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD:
		standard_handler = TSmartFocusHandler_StandardFocusHandler(self);
		TFocusHandler_SetXBasicScrollAmount((TFocusHandler *)standard_handler, dx, dx_unit);
		result = TSmartStandardFocusHandler_ScrollPanesBy_PageLeftRight(standard_handler, in_pane, in_dir);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = slim_false;
	}
	return result;
}

slim_bool
SmartFocusHandler_ScrollPanesBy_HomeEnd(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir)
{
	TSmartFocusHandler *self;
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;

	self = (TSmartFocusHandler*)in_handler;

	switch (TSmartFocusHandler_GetFocusHandlerType(self)){
	case SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL:
		vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
		return TSmartVerticalFocusHandler_ScrollPanesBy_HomeEnd(vertical_handler, in_pane, in_dir);
	case SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD:
		standard_handler = TSmartFocusHandler_StandardFocusHandler(self);
		return TSmartStandardFocusHandler_ScrollPanesBy_HomeEnd(standard_handler, in_pane, in_dir);
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

void
TSmartFocusHandler_Initialize(TSmartFocusHandler *self, TBrowser *in_browser)
{
	TSmartVerticalFocusHandler *vertical_handler;
	TSmartStandardFocusHandler *standard_handler;
	
	TFocusHandler_Initialize(&self->fBase, in_browser);
	TFocusHandler_SetHandlerType(&self->fBase, SLIM_NF_BRFOCUS_TYPE_CUSTOM);
	TFocusHandler_SetWindowView(&self->fBase, slim_true);
	self->fBase.fCustomFocusHandlerProc = TSmartFocusHandler_SearchNext_4Way;
	self->fType = SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD;

	vertical_handler = TSmartFocusHandler_VerticalFocusHandler(self);
	standard_handler = TSmartFocusHandler_StandardFocusHandler(self);

	TSmartStandardFocusHandler_Initialize(standard_handler, in_browser);
	TSmartStandardFocusHandler_SetAutoClear(standard_handler, slim_true);
	TSmartStandardFocusHandler_SetNoHScroll(standard_handler, slim_false);
	TSmartStandardFocusHandler_SetYAdjustScrollAmount(standard_handler, 16, SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);

	TSmartVerticalFocusHandler_Initialize(vertical_handler, in_browser);
	TSmartVerticalFocusHandler_SetAutoClear(vertical_handler, slim_true);
	TSmartVerticalFocusHandler_SetNoHScroll(vertical_handler, slim_true);
	TSmartVerticalFocusHandler_SetYAdjustScrollAmount(vertical_handler, 16, SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);

}

void 
TSmartFocusHandler_Finalize(TSmartFocusHandler *self)
{
	TSmartStandardFocusHandler_Finalize(TSmartFocusHandler_StandardFocusHandler(self));
	TSmartVerticalFocusHandler_Finalize(TSmartFocusHandler_VerticalFocusHandler(self));
	TFocusHandler_Finalize(&self->fBase);
}

TBrowserPane *
SmartFocusHandler_BiggestPaneInView(TBrowserWindow *in_window)
{
	TBrowserPane *root, *pane, *biggest_pane, *target_pane;
	TBrowserPaneTraverse trav;
	TRect biggest_rect, pane_rect, min_rect;
	slim_int min_area, biggest_area;
	slim_int dir;

	if (!in_window) {
		return slim_nil;
	}
	root = biggest_pane = TBrowserWindow_RootPane(in_window);
	if (!root) {
		return slim_nil;
	}

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_NextX(&trav, &target_pane, &dir, slim_true); /* skip root pane */
	TRect_SetXYWH(&biggest_rect, 0, 0, 0, 0);
	biggest_area = 1;
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			break;
		}
		TBrowserPaneTraverse_NextX(&trav, &target_pane, &dir, slim_true);
		if (dir == SLIM_DOWN) {
			pane = target_pane;
			TPageLayout_ContentRect(&pane->fPageLayout, &min_rect);
			while (pane != root) {
				TBrowserPane_TransCoordToParentPane(pane, &min_rect);
				pane = pane->fParent;
				TPageLayout_ContentRect(&pane->fPageLayout, &pane_rect);
				TRect_IntersectRect(&min_rect, &pane_rect, &min_rect);
			}
			min_area = 0;
			if( min_rect.fWidth != 0 && min_rect.fHeight != 0) {
				min_area = min_rect.fWidth * min_rect.fHeight;
			}
			if (min_area >= biggest_area) {
				biggest_pane = target_pane;
				TRect_SetRect(&biggest_rect, &min_rect);
				biggest_area = biggest_rect.fWidth * biggest_rect.fHeight;
			} else {
				TBrowserPaneTraverse_SkipDescendants(&trav);
			}
		}
	}
	return biggest_pane;
}


void
SmartFocusHandler_GetPaneRect(TBrowserPane *in_pane, TRect *out_rect)
{
	TRect_SetXYWH(out_rect, 0, 0, 0, 0);
	if (TBrowserPane_AWSGetPanePosition(in_pane, slim_nil, SLIM_AWS_PANEPOS_TARGET_FRAMERECT, &out_rect->fX, &out_rect->fY)) {
		TBrowserPane_AWSGetPanePosition(in_pane, in_pane, SLIM_AWS_PANEPOS_TARGET_RIGHT | SLIM_AWS_PANEPOS_TARGET_BOTTOM, &out_rect->fWidth, &out_rect->fHeight);
	}
}


TBrowserPane *
SmartFocusHandler_FindNextFrame(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir, TRect *inout_view_rect, TRect *inout_tar_rect, slim_bool in_is_inside)
{
	TBrowserPane *cur, *cand, *root;
	TRect cur_rect, cand_rect, src_rect, tar_rect;
	slim_int cx, cy, cand_d, dx, dy;
	TBrowserPaneTraverse trav;
	slim_int dir;

	SmartFocusHandler_GetPaneRect(in_pane, &src_rect);
	TRect_SetRect(&tar_rect, inout_tar_rect);
	if (in_is_inside) {
		TRect_Offset(&tar_rect, src_rect.fX, src_rect.fY);
	} else {
		TRect_Offset(&tar_rect, src_rect.fX - inout_view_rect->fX, src_rect.fY - inout_view_rect->fY);
	}
	cx = tar_rect.fX + tar_rect.fWidth / 2;
	cy = tar_rect.fY + tar_rect.fHeight / 2;

	root = in_pane;
	while (root->fParent != slim_nil && (root->fPaneFlag & SLIM_PANE_IFRAMEROOT) == 0) {
		root = root->fParent;
	}

	cand = slim_nil;
	cand_d = SLIM_INT_MAX;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &cur, &dir);
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		TBrowserPaneTraverse_Next(&trav, &cur, &dir);
		if (dir == SLIM_DOWN) {
			if (cur->fPaneFlag & SLIM_PANE_IFRAMEROOT || cur->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
				TBrowserPaneTraverse_SkipDescendants(&trav);
			} else if (!(cur->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT | SLIM_PANE_FRAMESET_NEST)) &&
					cur != in_pane && !(cur->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				SmartFocusHandler_GetPaneRect(cur, &cur_rect);
				if (in_is_inside) {
					if (!TRect_IntersectRect(&cur_rect, &src_rect, slim_nil)) {
						continue;
					}
				} else {
					switch (in_dir) {
					case SLIM_UP:
						if (cur_rect.fY + cur_rect.fHeight > src_rect.fY) {
							continue;
						}
						break;
					case SLIM_DOWN:
						if (cur_rect.fY < src_rect.fY + src_rect.fHeight) {
							continue;
						}
						break;
					case SLIM_LEFT:
						if (cur_rect.fX + cur_rect.fWidth > src_rect.fX) {
							continue;
						}
						break;
					case SLIM_RIGHT:
						if (cur_rect.fX < src_rect.fX + src_rect.fWidth) {
							continue;
						}
						break;
					default:
						SLIM_ASSERT(slim_false);
						break;
					}
				}
				if (!TRect_IsEmpty(&cur_rect)) {
					dx = SLIM_MAX(0, cx - (cur_rect.fX + cur_rect.fWidth));
					dx = SLIM_MAX(dx, cur_rect.fX - cx);

					dy = SLIM_MAX(0, cy - (cur_rect.fY + cur_rect.fHeight));
					dy = SLIM_MAX(dy, cur_rect.fY - cy);

					if (dx + dy < cand_d) {
						cand = cur;
						cand_d = dx + dy;
					}
				}
			}
		}
	}

	if (cand != slim_nil) {
		SmartFocusHandler_GetPaneRect(cand, &cand_rect);
		TRect_Offset(&tar_rect, -cand_rect.fX, -cand_rect.fY);
		TRect_SetRect(inout_tar_rect, &tar_rect);
		switch (in_dir) {
		case SLIM_UP:
			dx = 0;
			dy = -SLIM_MIN(src_rect.fY - cand_rect.fY, inout_view_rect->fHeight);
			break;
		case SLIM_DOWN:
			dx = 0;
			dy = SLIM_MIN((cand_rect.fY + cand_rect.fHeight) - (src_rect.fY + src_rect.fHeight), inout_view_rect->fHeight);
			break;
		case SLIM_LEFT:
			dx = -SLIM_MIN(src_rect.fX - cand_rect.fX, inout_view_rect->fWidth);
			dy = 0;
			break;
		case SLIM_RIGHT:
			dx = SLIM_MIN((cand_rect.fX + cand_rect.fWidth) - (src_rect.fX + src_rect.fWidth), inout_view_rect->fWidth);
			dy = 0;
			break;
		default:
			SLIM_ASSERT(slim_false);
			dx = dy = 0;
		}
		TRect_Offset(inout_view_rect, dx, dy);
	}
	return cand;
}
