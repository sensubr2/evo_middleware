/*
	nf_browser_focus.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/libnf.h>

static slim_pix
TBrowser_WindowMoveFocus_Default(TBrowser *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TFocusMoveInfo info;
	slim_int dir, dx, dy;
	slim_pix cur_pix, next_pix;

	if (in_window == slim_nil) {
		if (out_pane)
			*out_pane = slim_nil;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = in_window->fFocusedPane;
	if (in_window->fFocusedPane == slim_nil)
		return slim_pix_nil;

	switch (in_dir) {
	case SLIM_LEFT:  dir = SLIM_EVT_PREV; dx = -30; dy =   0; break;
	case SLIM_RIGHT: dir = SLIM_EVT_NEXT; dx =  30; dy =   0; break;
	case SLIM_UP:    dir = SLIM_EVT_PREV; dx =   0; dy = -30; break;
	case SLIM_DOWN:
	default:         dir = SLIM_EVT_NEXT; dx =   0; dy =  30; break;
	}
	TBrowser_FocusMoveInfo(self, in_window, &info, 0, 0);
	cur_pix = TFocusMoveInfo_FocusedTarget(&info);
	if (cur_pix && !TFocusMoveInfo_IsFocusedTargetViewable(&info)){
		TBrowser_SetFocus(self, in_window, in_window->fFocusedPane, slim_pix_nil, 0, 0);
		TBrowser_FocusMoveInfo(self, in_window, &info, 0, 0);
		cur_pix = slim_pix_nil;
	}
	next_pix = TFocusMoveInfo_FocusTarget(&info, dir);
	if (TFocusMoveInfo_IsTargetViewable(&info, dir)){
		TBrowser_SetFocus(self, in_window, in_window->fFocusedPane, next_pix, 0, 0);
		return next_pix;
	}
	TBrowser_FocusMoveInfo(self, in_window, &info, dx, dy);
	if (TFocusMoveInfo_IsTargetViewable(&info, dir)) {
		TBrowser_SetFocus(self, in_window, in_window->fFocusedPane, next_pix, dx, dy);
		return next_pix;
	} else if (next_pix && !TFocusMoveInfo_IsTargetViewable(&info, dir)) {
		TBrowser_SetFocus(self, in_window, in_window->fFocusedPane, slim_pix_nil, dx, dy);
		return slim_pix_nil;
	} else {
		TBrowser_PaneScrollBy(self, in_window->fFocusedPane, dx, dy);
		return cur_pix;
	}
}

static slim_bool
TFocusHandler_IsSelectImageMode(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	TBrowserPane *pane;

	if (in_pane)
		pane = in_pane;
	else
		pane = TBrowserWindow_FocusedPane(in_window);
	if (!pane)
		return slim_false;
	return TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(pane));
}

static void
TFocusHandler_DeterminePaneToHandle(TFocusHandler *self, TBrowserPane *in_pane, TBrowserPane **out_focus_pane,
									TBrowserPane **out_scroll_pane, TBrowserPane **out_scroll_target_pane,
									slim_pix *out_scroll_target_pix)
{
	TBrowserPane *pane, *next_pane, *sel_pane, *focus_pane, *scroll_pane, *scroll_target_pane, *frame_pane;
	TPageOutline *outline;
	TPageEditor *editor;
	TOutlineItem_Element *item;
	TEditorItem_Element *elem;
	slim_pix target_pix, outline_pix, frame_evt_pix;
	slim_int dx, dy;

	*out_focus_pane = *out_scroll_pane = *out_scroll_target_pane = slim_nil;
	*out_scroll_target_pix = slim_pix_nil;
	if (in_pane == slim_nil)
		return;
	if (!(self->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW)) {
		*out_focus_pane = *out_scroll_pane = in_pane;
		return;
	}

	sel_pane = TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(in_pane));
	next_pane = in_pane;
	while (next_pane != slim_nil && (next_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST) != SLIM_FLAG_NONE) {
		if (next_pane == sel_pane)
			next_pane = slim_nil;
		else
			next_pane = next_pane->fParent;
	}
	if (next_pane == slim_nil)
		return;
	pane = focus_pane = scroll_pane = next_pane;
	scroll_target_pane = frame_pane = slim_nil;
	target_pix = frame_evt_pix = slim_pix_nil;
	for (;;) {
		if (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
			scroll_target_pane = slim_nil;
			target_pix = slim_pix_nil;
			next_pane = pane;
			do {
				if (next_pane == sel_pane)
					next_pane = slim_nil;
				else
					next_pane = next_pane->fParent;
			} while (next_pane != slim_nil && (next_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST) != SLIM_FLAG_NONE);
			if (next_pane == slim_nil) {
				focus_pane = scroll_pane = slim_nil;
				break;
			}
			pane = focus_pane = scroll_pane = next_pane;
		} else {
			TBrowserPane_ScrollAmountIntoView(pane, scroll_pane, slim_nil, &dx, &dy);
			if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_FORWARD_NOSCROLL) {
				if (dy > 0 || (dy == 0 && dx > 0))
					dx = dy = 0;
			}
			if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_BACKWARD_NOSCROLL) {
				if (dy < 0 || (dy == 0 && dx < 0))
					dx = dy = 0;
			}
			if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL) {
				if (dy < 0)
					dy = 0;
			}
			if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL) {
				if (dx > 0)
					dx = 0;
			}
			if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL) {
				if (dy > 0)
					dy = 0;
			}
			if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL) {
				if (dx < 0)
					dx = 0;
			}
			if (dx != 0 || dy != 0) {
				scroll_pane = pane;
				scroll_target_pane = frame_pane;
				target_pix = frame_evt_pix;
			}
			next_pane = pane;
			do {
				if (next_pane == sel_pane)
					next_pane = slim_nil;
				else
					next_pane = next_pane->fParent;
			} while (next_pane != slim_nil && (next_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST) != SLIM_FLAG_NONE);
			if (next_pane == slim_nil)
				break;
			frame_pane = pane;
			frame_evt_pix = slim_pix_nil;
			outline_pix = pane->fFramePix;
			pane = next_pane;
			if (TBrowserPane_IsStarted(pane) && outline_pix != slim_pix_nil) {
				outline = TBrowserPane_PageOutline(pane);
				editor = TBrowserPane_PageEditor(pane);
				if (outline != slim_nil && outline_pix != slim_pix_nil) {
					item = TPageOutline_LocateItem(outline, outline_pix);
					if (TOutlineItem_IsElement(item) && item->fEditorElement != slim_pix_nil) {
						elem = TPageEditor_LocateItem(editor, item->fEditorElement);
						frame_evt_pix = elem->fEventTarget;
						TPageEditor_UnlocateItem(editor, item->fEditorElement);
					}
					TPageOutline_UnlocateItem(outline, outline_pix);
				}
			}
		}
	}

	*out_focus_pane = focus_pane;
	*out_scroll_pane = scroll_pane;
	*out_scroll_target_pane = scroll_target_pane;
	*out_scroll_target_pix = target_pix;
}

static slim_bool
TFocusHandler_CalcViewDocRect(TFocusHandler *self, TBrowserPane *in_pane,
							  TRect *out_view_r, TRect *out_doc_r)
{
	TPageLayout *layout;
	TRect r;
	slim_int w, h;
	slim_bool is_in_view = slim_true;

	layout = &in_pane->fPageLayout;
	TPageLayout_ContentRect(layout, &r);

	/* calc document size */
	w = SLIM_MAX(r.fWidth, layout->fDocumentWidth);
	h = SLIM_MAX(r.fHeight, layout->fDocumentHeight);
	TRect_SetXYWH(out_doc_r, 0, 0, w, h);

	/* calc viewport size */
	if (self->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) {
		is_in_view = TBrowserPane_WindowViewRect(in_pane, out_view_r);
	} else {
		TRect_SetRect(out_view_r, &r);
		is_in_view = slim_true;
	}
	TRect_Offset(out_view_r, layout->fDisplayLeft, layout->fDisplayTop);

	if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_NO_HSCROLL)
		&& out_doc_r->fWidth > out_view_r->fWidth) {
		out_doc_r->fWidth = out_view_r->fWidth;
	}
	return is_in_view;
}

static slim_bool
TFocusHandler_GetProfile(TFocusHandler *self, TBrowserWindow *in_window,
						 TBrowserPane **out_focus_pane, slim_pix *out_focus_cur_pix,
						 TBrowserPane **out_scroll_pane, slim_pix *out_scroll_cur_pix,
						 TBrowserPane **out_scroll_target_pane, slim_pix *out_scroll_target_pix)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	slim_pix scroll_target_pix;

	*out_focus_pane = *out_scroll_pane = *out_scroll_target_pane = slim_nil;

	TFocusHandler_DeterminePaneToHandle(self, TBrowserWindow_FocusedPane(in_window),
		&focus_pane, &scroll_pane, &scroll_target_pane, &scroll_target_pix);

	if (focus_pane == slim_nil || !TBrowserPane_IsStarted(focus_pane))
		return slim_false;
	if (scroll_pane == slim_nil || !TBrowserPane_IsStarted(scroll_pane))
		return slim_false;

	*out_focus_pane = focus_pane;
	if (TFocusHandler_IsSelectImageMode(self, in_window, focus_pane)) {
		*out_focus_cur_pix = focus_pane->fPageDepot.fSelectedImageEntry;
	} else {
		*out_focus_cur_pix = focus_pane->fFocusedEventTarget;
	}

	TPageDepot_SyncEventTargetRect(&focus_pane->fPageDepot);
	if (focus_pane == scroll_pane) {
		*out_scroll_pane = focus_pane;
		*out_scroll_cur_pix = *out_focus_cur_pix;
		*out_scroll_target_pane = slim_nil;
		*out_scroll_target_pix = slim_pix_nil;
	} else {
		*out_scroll_pane = scroll_pane;
		*out_scroll_cur_pix = scroll_pane->fFocusedEventTarget;
		*out_scroll_target_pane = scroll_target_pane;
		*out_scroll_target_pix = scroll_target_pix;
	}

	return slim_true;
}

static slim_bool
TFocusHandler_EventTargetIsInView(TFocusHandler *self, TBrowserPane *in_pane,
								  slim_pix in_target_pix, slim_int in_dx, slim_int in_dy)
{
	TBrowserPane *pane, *sel_pane;
	TPageFocusTarget *focus_target;
	TPageDepot *depot;
	TPageLayout *layout;
	TRect r, vr, tr;
	slim_int left, top, total_dx, total_dy, dx, dy;
	slim_bool viewable;

	if (in_target_pix == slim_pix_nil)
		return slim_false;

	depot = TBrowserPane_PageDepot(in_pane);
	focus_target = TPageDepot_LocateItem(depot, in_target_pix);
	viewable = TPageDepot_IsFocusTargetViewable(depot, in_target_pix, focus_target, in_dx, in_dy, &tr);
	TPageDepot_UnlocateItem(depot, in_target_pix);
	if (!viewable)
		return slim_false;
	if (!(self->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW))
		return slim_true;

	sel_pane = TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(in_pane));
	pane = in_pane;
	total_dx = in_dx;
	total_dy = in_dy;
	TRect_SetXYWH(&r, 0, 0, 0, 0);

	for (;;) {
		if (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)
			return slim_false;
		layout = &pane->fPageLayout;
		TPageLayout_ContentRect(layout, &vr);
		if (pane == in_pane) {
			TRect_SetRect(&r, &vr);
			dx = total_dx;
			dy = total_dy;
		} else {
			if (total_dx > 0) {
				dx = (r.fX + r.fWidth) - (vr.fX + vr.fWidth);
				dx = SLIM_MIN(SLIM_MAX(dx, 0), total_dx);
			} else if (total_dx < 0) {
				dx = r.fX - vr.fX;
				dx = SLIM_MAX(SLIM_MIN(dx, 0), total_dx);
			} else {
				dx = 0;
			}
			if (total_dy > 0) {
				dy = (r.fY + r.fHeight) - (vr.fY + vr.fHeight);
				dy = SLIM_MIN(SLIM_MAX(dy, 0), total_dy);
			} else if (total_dy < 0) {
				dy = r.fY - vr.fY;
				dy = SLIM_MAX(SLIM_MIN(dy, 0), total_dy);
			} else {
				dy = 0;
			}
		}
		if (!TBrowserPane_IsFrameSet(pane)) {
			TPageLayout_CalcScrolledPosition(layout, dx, dy, &left, &top);
			dx = left - layout->fDisplayLeft;
			dy = top - layout->fDisplayTop;
			total_dx -= dx;
			total_dy -= dy;
			if (pane == in_pane) {
				TRect_Offset(&tr, -left, -top);
			} else {
				TRect_Offset(&r, -dx, -dy);
				TRect_Offset(&tr, -dx, -dy);
			}
		}
		if (!TRect_IntersectRect(&tr, &vr, &tr))
			return slim_false;
		if (pane->fParent == slim_nil || pane == sel_pane)
			return slim_true;
		if (!TBrowserPane_TransCoordToParentPane(pane, &r))
			return slim_true;
		if (!TBrowserPane_TransCoordToParentPane(pane, &tr))
			return slim_true;
		pane = pane->fParent;
	}
	return slim_true;
}

static slim_bool
TFocusHandler_TargetIsFixedPosition(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TPageFocusTarget *target;
	slim_bool fixed;

	if (in_pix == slim_pix_nil)
		return slim_false;
	target = TPageDepot_LocateItem(&in_pane->fPageDepot, in_pix);
	if (target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET) {
		fixed = (((TPageEventTarget *)target)->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FIXED_POSITION);
	} else {
		fixed = slim_false; /* Ugh!: position:fixed ImageEntry/NPStreamEntry  */
	}
	TPageDepot_UnlocateItem(&in_pane->fPageDepot, in_pix);
	return fixed;
}

static slim_bool
TFocusHandler_ClipRectWithDocSize(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
								  TRect *in_doc_r, TRect *in_target_r, TRect *out_r)
{
	TRect topleft_view_r;

	if (TFocusHandler_TargetIsFixedPosition(self, in_pane, in_target_pix)) {
		TPageLayout_ContentRect(&in_pane->fPageLayout, &topleft_view_r);
		return TRect_IntersectRect(in_target_r, &topleft_view_r, out_r);
	} else {
		return TRect_IntersectRect(in_target_r, in_doc_r, out_r);
	}
}

static slim_bool
TFocusHandler_EventTargetRect(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
							  TRect *in_doc_r, TRect *out_r)
{
	TPageDepot *depot;
	slim_bool ok;

	if (in_target_pix == slim_pix_nil)
		return slim_false;
	depot = &in_pane->fPageDepot;
	if (!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return slim_false;

	ok = TPageDepot_FocusTargetPixBoxRect(depot, in_target_pix, out_r) &&
		TFocusHandler_ClipRectWithDocSize(self, in_pane, in_target_pix, in_doc_r, out_r, out_r);
	return ok;
}

static slim_pix
TFocusHandler_NeighborTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
							 TRect *in_doc, slim_int in_dir)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	slim_pix pix, next_pix;
	slim_bool found;

	if (in_target_pix == slim_pix_nil)
		return slim_pix_nil;
	depot = &in_pane->fPageDepot;
	if (!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return slim_pix_nil;

	evt = TPageDepot_LocateItem(depot, in_target_pix);
	pix = evt->fNeighbor[in_dir];
	TPageDepot_UnlocateItem(depot, in_target_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	while (pix != slim_pix_nil) {
		evt = TPageDepot_LocateItem(depot, pix);
		next_pix = evt->fNeighbor[in_dir];
		found = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt)
			&& TFocusHandler_ClipRectWithDocSize(self, in_pane, pix, in_doc, &evt->fBoundRect, slim_nil);
		TPageDepot_UnlocateItem(depot, pix);
		if (found)
			break;
		pix = next_pix;
	}
	return pix;
}

static void
TFocusHandler_TargetExInfo(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
						   TRect *in_target_r, slim_int *out_left, slim_int *out_baseline)
{
	TPageDepot *depot;
	TPageEventTarget *evt;

	if (in_pane == slim_nil || in_target_pix == slim_pix_nil) {
		if (out_left)
			*out_left = SLIM_INT_MAX;
		if (out_baseline)
			*out_baseline = SLIM_INT_MAX;
		return;
	}
	depot = &in_pane->fPageDepot;
	evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, in_target_pix);
	if (out_left) {
		if (evt->fLeft < in_target_r->fX)
			*out_left = in_target_r->fX;
		else if (evt->fLeft > in_target_r->fX + in_target_r->fWidth)
			*out_left = in_target_r->fX + in_target_r->fWidth;
		else
			*out_left = evt->fLeft;
	}
	if (out_baseline) {
		if (evt->fBaseline < in_target_r->fY)
			*out_baseline = in_target_r->fY;
		else if (evt->fBaseline > in_target_r->fY + in_target_r->fHeight)
			*out_baseline = in_target_r->fY + in_target_r->fHeight;
		else
			*out_baseline = evt->fBaseline;
	}
	TPageDepot_UnlocateItem(depot, in_target_pix);
}

static slim_bool
TFocusHandler_DetermineClearFocus(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
								  TRect *in_view, TRect *in_doc, slim_int in_dir)
{
	TRect target;

	if (in_target_pix == slim_pix_nil)
		return slim_false;
	if (!TFocusHandler_EventTargetRect(self, in_pane, in_target_pix, in_doc, &target))
		return slim_true;
	if (!(self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR))
		return slim_false;
	if (target.fY + target.fHeight <= in_view->fY || target.fY >= in_view->fY + in_view->fHeight)
		return slim_true;
	if (target.fX + target.fWidth <= in_view->fX || target.fX >= in_view->fX + in_view->fWidth)
		return slim_true;
	return slim_false;
}

static slim_pix
TFocusHandler_FindDocFirstFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, TRect *in_doc, slim_int in_dir)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	slim_int dir;
	slim_pix pix, next_pix, found_pix;
	slim_bool alt, ok;

	if (in_pane == slim_nil)
		return slim_pix_nil;
	depot = TBrowserPane_PageDepot(in_pane);

	alt = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) &&
		  (self->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST);
	if (in_dir == SLIM_RIGHT || in_dir == SLIM_DOWN)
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
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
#endif
	}

	found_pix = slim_pix_nil;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		next_pix = evt->fNeighbor[dir];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt)
			&& TFocusHandler_ClipRectWithDocSize(self, in_pane, pix, in_doc, &evt->fBoundRect, slim_nil);
		TPageDepot_UnlocateItem(depot, pix);
		if (ok) {
			found_pix = pix;
			break;
		}
		pix = next_pix;
	}
	return found_pix;
}

static slim_pix
TFocusHandler_FindViewFirstFocusTarget(TFocusHandler *self, TBrowserPane *in_pane,
									   TRect *in_view, TRect *in_doc,
									   slim_int in_dir, slim_bool in_only_view)
{
	TRect cur;
	TPageDepot *depot;
	slim_pix pix, found_pix, cand_pix, next_pix;
	TPageEventTarget *evt;
	slim_int dir, coverage_numer, coverage_denom;
	slim_int cand_w, cand_h, viewable_w, viewable_h, numer, denom;
	slim_bool alt, ok;

	if (in_pane == slim_nil)
		return slim_pix_nil;
	depot = TBrowserPane_PageDepot(in_pane);

	alt = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) &&
		  (self->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST);
	if (in_dir == SLIM_RIGHT || in_dir == SLIM_DOWN)
		dir = alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
	else
		dir = alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
	pix = TFocusHandler_FindDocFirstFocusTarget(self, in_pane, in_doc, in_dir);
	found_pix = slim_pix_nil;
	coverage_numer = -1;
	coverage_denom = 1;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur, &evt->fBoundRect);
		next_pix = evt->fNeighbor[dir];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt)
			&& TFocusHandler_ClipRectWithDocSize(self, in_pane, pix, in_doc, &cur, &cur);
		TPageDepot_UnlocateItem(depot, pix);
		if (!ok) {
			pix = next_pix;
			continue;
		}

		cand_pix = slim_pix_nil;
		switch (in_dir) {
		case SLIM_LEFT:
			if (cur.fY < in_view->fY ||
			   (cur.fY < in_view->fY + in_view->fHeight && cur.fX + cur.fWidth <= in_view->fX + in_view->fWidth))
				cand_pix = pix;
			break;
		case SLIM_RIGHT:
			if (cur.fY >= in_view->fY + in_view->fHeight ||
			   (cur.fY >= in_view->fY && cur.fX >= in_view->fX))
				cand_pix = pix;
			break;
		case SLIM_UP:
			if (cur.fY < in_view->fY + in_view->fHeight &&
			    cur.fX < in_view->fX + in_view->fWidth &&
			    cur.fX + cur.fWidth > in_view->fX)
				cand_pix = pix;
			break;
		case SLIM_DOWN:
			if (cur.fY + cur.fHeight > in_view->fY &&
			    cur.fX < in_view->fX + in_view->fWidth &&
			    cur.fX + cur.fWidth > in_view->fX)
				cand_pix = pix;
			break;
		}
		if (cand_pix) {
			/* search the target with the most extensive coverage */
			viewable_w = SLIM_MIN(cur.fX + cur.fWidth, in_view->fX + in_view->fWidth) - SLIM_MAX(cur.fX, in_view->fX);
			viewable_h = SLIM_MIN(cur.fY + cur.fHeight, in_view->fY + in_view->fHeight) - SLIM_MAX(cur.fY, in_view->fY);
			cand_w = cur.fWidth;
			cand_h = cur.fHeight;
			if (viewable_h <= 0) {
				viewable_h = 0;
				cand_h = 1;
			} else if (viewable_h == cand_h ||
				(cur.fY + cur.fHeight >= in_view->fY + in_view->fHeight && cur.fY <= in_view->fY)) {
				viewable_h = 1;
				cand_h = 1;
			}
			if (viewable_w <= 0) {
				viewable_w = 0;
				cand_w = 1;
			} else if (viewable_w == cand_w ||
				(cur.fX + cur.fWidth >= in_view->fX + in_view->fWidth && cur.fX <= in_view->fX)) {
				viewable_w = 1;
				cand_w = 1;
			}
			numer = viewable_w * viewable_h;
			denom = cand_w * cand_h;
			if (numer * coverage_denom > denom * coverage_numer) {
				found_pix = cand_pix;
				coverage_numer = numer;
				coverage_denom = denom;
				if (coverage_numer == coverage_denom)
					break;
			}
		}
		pix = next_pix;
	}
	if (coverage_numer <= 0 && in_only_view)
		return slim_pix_nil;
	return found_pix;
}

static slim_pix
TFocusHandler_FindNextFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix *inout_target_pix,
								  TRect *in_view, TRect *in_doc, slim_int in_dir,
								  slim_bool in_cyclic, slim_bool in_search, TRect *out_next_r)
{
	slim_pix pix, cand_pix;
	TRect cand, next, cur;
	slim_int taborder, dir, d, dx, dy;
	slim_int cur_left, cand_left, next_left, cur_baseline, cand_baseline, next_baseline;
	slim_bool alt, done_1st_search, ok, ok2;

	SLIM_UNINITIALIZE(TRect_SetXYWH(&cand, 0, 0, 0, 0));
	SLIM_INT_UNINITIALIZE(cand_baseline);
	SLIM_INT_UNINITIALIZE(cand_left);

	taborder = self->fBrowser->fPref.fTabOrder;

	alt = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) &&
		  (taborder & SLIM_PREF_TABORDER_USE_DUAL_LIST);
	switch (in_dir) {
	case SLIM_LEFT:
	case SLIM_UP:
		dir = alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
		break;
	default:	/* case SLIM_RIGHT: case SLIM_DOWN: */
		dir = alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
		break;
	}

	done_1st_search = slim_false;
	pix = *inout_target_pix;

	if (pix == slim_pix_nil) {
find_first:
		if (in_search)
			*inout_target_pix = slim_pix_nil;
		TRect_SetRect(&cur, in_view);
		cur_left = in_view->fX;
		cur_baseline = in_view->fY;
		if (dir == SLIM_EVT_PREV_ALT || dir == SLIM_EVT_PREV)
			cur_baseline += in_view->fHeight;
		cand_pix = TFocusHandler_FindViewFirstFocusTarget(self, in_pane, in_view, in_doc, in_dir, slim_false);
		if (cand_pix != slim_pix_nil) {
			TFocusHandler_EventTargetRect(self, in_pane, cand_pix, in_doc, &cand);
			TFocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
		}
	} else {
		TFocusHandler_EventTargetRect(self, in_pane, pix, in_doc, &cur);
		TFocusHandler_TargetExInfo(self, in_pane, pix, &cur, &cur_left, &cur_baseline);
		cand_pix = TFocusHandler_NeighborTarget(self, in_pane, pix, in_doc, dir);
		for (;;) {
			if (cand_pix == slim_pix_nil)
				break;
			pix = TFocusHandler_NeighborTarget(self, in_pane, cand_pix, in_doc, dir);
			ok = slim_false;
			if (TFocusHandler_EventTargetRect(self, in_pane, cand_pix, in_doc, &cand)) {
				TFocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
				dy = (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
					? (cand_baseline - cur_baseline) : (cand.fY - cur.fY);
				switch (in_dir) {
				case SLIM_UP:
					if (dy < 0 &&
						cand.fX < in_view->fX + in_view->fWidth &&
						cand.fX + cand.fWidth > in_view->fX)
						ok = slim_true;
					break;
				case SLIM_DOWN:
					if (dy > 0 &&
						cand.fX < in_view->fX + in_view->fWidth &&
						cand.fX + cand.fWidth > in_view->fX)
						ok = slim_true;
					break;
				default:	/* case SLIM_LEFT: case SLIM_RIGHT: */
					ok = slim_true;
					break;
				}
			}
			if (ok)
				break;
			cand_pix = pix;
		}
		if (cand_pix == slim_pix_nil && in_cyclic) {
			cand_pix = TFocusHandler_FindDocFirstFocusTarget(self, in_pane, in_doc, in_dir);
			if (cand_pix != slim_pix_nil) {
				TFocusHandler_EventTargetRect(self, in_pane, cand_pix, in_doc, &cand);
				TFocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
				TRect_SetRect(&cur, in_view);
				if (in_dir == SLIM_UP) {
					cur.fY = cur_baseline = cur.fY + cur.fHeight;
					cur.fHeight = 0;
				} else if (in_dir == SLIM_DOWN) {
					cur.fY = cur.fHeight = cur_baseline = 0;
				}
			}
		}
	}

	if (!done_1st_search) {
		done_1st_search = slim_true;
		if (TFocusHandler_DetermineClearFocus(self, in_pane, *inout_target_pix, in_view, in_doc, in_dir)
			&& (cand_pix == slim_pix_nil || !TRect_IntersectRect(&cand, in_view, slim_nil))) {
			/* AutoClear; cur:backward/forward -> target:backward/forward/none */
			if (!in_search)
				goto find_first;
			switch (in_dir) {
			case SLIM_UP:
			case SLIM_LEFT:
				if (cur.fY + cur.fHeight <= in_view->fY)
					goto find_first;
				if (cand_pix != slim_pix_nil && cur.fY >= in_view->fY + in_view->fHeight) {
					if (cand.fY >= in_view->fY + in_view->fHeight)
						goto find_first;
					if (cand.fY >= in_view->fY && cand.fX >= in_view->fX + in_view->fWidth)
						goto find_first;
				}
				break;
			default:
				if (cur.fY >= in_view->fY + in_view->fHeight)
					goto find_first;
				if (cand_pix != slim_pix_nil && cur.fY + cur.fHeight <= in_view->fY) {
					if (cand.fY + cand.fHeight <= in_view->fY)
						goto find_first;
					if (cand.fY + cand.fHeight <= in_view->fY + in_view->fHeight &&
						cand.fX + cand.fWidth <= in_view->fX)
						goto find_first;
				}
				break;
			}
		}
	}

	if (cand_pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_dir != SLIM_UP && in_dir != SLIM_DOWN) {
		TRect_SetRect(out_next_r, &cand);
		return cand_pix;
	}

	pix = cand_pix;
	next = cand;
	next_left = cand_left;
	next_baseline = cand_baseline;
	dx = SLIM_INT_MAX;
	ok = (next_left < cur.fX + cur.fWidth && next.fX + next.fWidth > cur_left);
	for (;;) {
		dy = (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
			? (cand_baseline - next_baseline) : (cand.fY - next.fY);
		if ((in_dir == SLIM_UP   && dy < 0) ||
		    (in_dir == SLIM_DOWN && dy > 0)) {
			if (ok)
				break;
		}
		dy = (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
			? (cand_baseline - cur_baseline) : (cand.fY - cur.fY);
		if (SLIM_ABS(dy) > dx)
			break;	/* searched enough targets */
		if (cand.fX < in_view->fX + in_view->fWidth &&
		    cand.fX + cand.fWidth > in_view->fX) {
			ok2 = (cand_left < cur.fX + cur.fWidth && cand.fX + cand.fWidth > cur_left);
			if (cand.fX != cand_left || cur.fX != cur_left)
				d = SLIM_ABS(cand_left - cur_left);
			else
				d = SLIM_ABS(cand.fX - cur.fX + (cand.fWidth - cur.fWidth) / 2);
			if (!ok2 && cand.fY < cur.fY + cur.fHeight && cand.fY + cand.fHeight > cur.fY)
				d *= 3;		/* Ugh!: heuristic value */
			d += SLIM_ABS(cand_baseline - cur_baseline);
			if ( (!ok && ok2) ||
			    (( ok == ok2) && (d < dx || (d == dx && SLIM_ABS(cand_left - cur_left) < SLIM_ABS(next_left - cur_left))))) {
				dx = d;
				next = cand;
				next_left = cand_left;
				next_baseline = cand_baseline;
				pix = cand_pix;
				ok = ok2;
			}
		}
		cand_pix = TFocusHandler_NeighborTarget(self, in_pane, cand_pix, in_doc, dir);
		if (cand_pix == slim_pix_nil)
			break;
		TFocusHandler_EventTargetRect(self, in_pane, cand_pix, in_doc, &cand);
		TFocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
	}

	TFocusHandler_EventTargetRect(self, in_pane, pix, in_doc, out_next_r);
	return pix;
}

#define NF_FOCUSHNDR_FLAG_NONE		0x00000000
#define NF_FOCUSHNDR_FLAG_UP		0x00000001
#define NF_FOCUSHNDR_FLAG_DOWN		0x00000002
#define NF_FOCUSHNDR_FLAG_LEFT		0x00000004
#define NF_FOCUSHNDR_FLAG_RIGHT		0x00000008

static slim_int
TFocusHandler_CalcFocusTargetDelta(TFocusHandler *self, TRect *in_r, slim_int in_left, slim_int in_baseline,
								   TRect *in_target_r, slim_int in_target_left, slim_int in_target_baseline,
								   TRect *in_view_r, TRect *in_doc_r, slim_int in_dir,
								   slim_bool in_taborder, slim_bool in_forward,
								   slim_int *out_dx, slim_int *out_dy, slim_int *out_level)
{
	TRect r, target_r, tmp_r, tmp_rr;
	slim_int dir_flag, dl, dr, du, dd, dx, dy, min_dx, min_dy;
	slim_bool contain_x, contain_y, divide_x, divide_y;

	if (in_left != in_r->fX || in_target_left != in_target_r->fX) {
		TRect_SetXYWH(&r, in_left, in_r->fY, in_r->fX + in_r->fWidth - in_left, in_baseline - in_r->fY);
		TRect_SetXYWH(&target_r, in_target_left, in_target_r->fY, in_target_r->fX + in_target_r->fWidth - in_target_left, in_target_baseline - in_target_r->fY);
	} else {
		TRect_SetRect(&r, in_r);
		TRect_SetRect(&target_r, in_target_r);
	}

	if (TRect_IntersectRect(&r, in_view_r, &tmp_r) &&
		TRect_IntersectRect(&target_r, in_view_r, &tmp_rr)) {
		TRect_SetRect(&r, &tmp_r);
		TRect_SetRect(&target_r, &tmp_rr);
	}

	dir_flag = NF_FOCUSHNDR_FLAG_NONE;
	dl = target_r.fX - r.fX;
	dr = dl + target_r.fWidth - r.fWidth;
	du = target_r.fY - r.fY;
	dd = du + target_r.fHeight - r.fHeight;
	dx = dl + dr;
	dy = du + dd;
	if (!TRect_IntersectRect(&r, &target_r, &tmp_r)) {
		if (r.fX < target_r.fX + target_r.fWidth && r.fX + r.fWidth > target_r.fX) {
			/*
				+--+
				+--+

				+--+
				+--+
			*/
			*out_level = SLIM_ABS(dx);
			*out_dx = 0;
			if (r.fY > target_r.fY) {
				*out_dy = (target_r.fY + target_r.fHeight) - r.fY;
				dir_flag |= NF_FOCUSHNDR_FLAG_UP;
			} else {
				*out_dy = target_r.fY - (r.fY + r.fHeight);
				dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
			}
		} else if (r.fY < target_r.fY + target_r.fHeight && r.fY + r.fHeight > target_r.fY) {
			/*
				+--+ +--+
				+--+ +--+
			*/
			*out_level = SLIM_ABS(dy);
			*out_dy = 0;
			if (r.fX > target_r.fX) {
				*out_dx = (target_r.fX + target_r.fWidth) - r.fX;
				dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
			} else {
				*out_dx = target_r.fX - (r.fX + r.fWidth);
				dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
			}
		} else {
			/*
				+--+
				+--+
				     +--+
				     +--+
			*/
			*out_level = SLIM_INT_MAX;
			if (r.fX > target_r.fX) {
				*out_dx = (target_r.fX + target_r.fWidth) - r.fX;
			} else {
				*out_dx = target_r.fX - (r.fX + r.fWidth);
			}
			if (r.fY > target_r.fY) {
				*out_dy = (target_r.fY + target_r.fHeight) - r.fY;
			} else {
				*out_dy = target_r.fY - (r.fY + r.fHeight);
			}
			if (*out_dx == 0 && *out_dy == 0) {
				/*
					+--+
					+--+--+
					   +--+
				*/
				if (dy > 0)
					dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
				else
					dir_flag |= NF_FOCUSHNDR_FLAG_UP;
			} else {
				if (SLIM_ABS(*out_dx) >= SLIM_ABS(*out_dy)) {
					if (*out_dx > 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
					else if (*out_dx < 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
				}
				if (SLIM_ABS(*out_dx) <= SLIM_ABS(*out_dy)) {
					if (*out_dy > 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
					else if (*out_dy < 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_UP;
				}
			}
		}
	} else {
		*out_dx = dx;
		*out_dy = dy;
		switch (in_dir) {
		case SLIM_LEFT:
		case SLIM_RIGHT:
			*out_level = -(SLIM_ABS(dy) + 1 /* set negative value (avoid 0) to level */);
			break;
		default:
			*out_level = -(SLIM_ABS(dx) + 1 /* set negative value (avoid 0) to level */);
			break;
		}
		if (dx == 0 || dy == 0) {
			/*
				  +--+    +-----+
				+-+--+-+  | +-+ |
				+-+--+-+  | +-+ |
				  +--+    +-----+
			*/
			if (dx == 0) {
				if (dy == 0) {
					/* same barycenter -> order of event target list */
					if (in_forward) {
						dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
						dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
					}
				} else if (dy > 0) {
					dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
				} else {
					dir_flag |= NF_FOCUSHNDR_FLAG_UP;
				}
			} else {
				if (dx > 0) {
					dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
				} else {
					dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
				}
			}
		} else {
			contain_x = contain_y = slim_false;
			min_dx = SLIM_MIN(SLIM_ABS(dl), SLIM_ABS(dr));
			min_dy = SLIM_MIN(SLIM_ABS(du), SLIM_ABS(dd));
			if ((dl >= 0 || dr >= 0) && (dl <= 0 || dr <= 0))
				contain_x = slim_true;
			if ((du >= 0 || dd >= 0) && (du <= 0 || dd <= 0))
				contain_y = slim_true;
			if (contain_x && contain_y) {
				/*
					   +--+    +------+
					+--+--+-+  |  +-+ |
					|  |  | |  |  | | |
					+--+--+-+  |  +-+ |
					   +--+    +------+
				*/
				if (min_dx <= min_dy) {
					if (dx > 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
					else
						dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
				}
				if (min_dx >= min_dy) {
					if (dy > 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
					else
						dir_flag |= NF_FOCUSHNDR_FLAG_UP;
				}
			} else if (contain_x || contain_y) {
				if (contain_x) {
					/*
						+----+
						|+--+|
						++--++
						 +--+
					*/
					if (dy > 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
					else
						dir_flag |= NF_FOCUSHNDR_FLAG_UP;
				} else {
					/*
						+---+
						| +-+-+
						| +-+-+
						+---+
					*/
					if (dx > 0)
						dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
					else
						dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
				}
			} else {
				if (min_dx > tmp_r.fWidth) {
					min_dx = tmp_r.fWidth;
					divide_x = slim_true;
				} else {
					divide_x = slim_false;
				}
				if (min_dy > tmp_r.fHeight) {
					min_dy = tmp_r.fHeight;
					divide_y = slim_true;
				} else {
					divide_y = slim_false;
				}
				if (min_dx <= min_dy) {
					if (divide_x) {
						/*
							+----+   
							|    |   
							|  +-+--+
							|  | |  |
							+--+-+  |
							   |    |
							   +----+
						*/
						if (dx > 0) {
							dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
						} else {
							dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
						}
					} else {
						/*
							+----+  
							|    |
							| +--+-+
							| |  | |
							+-+--+ |
							  |    |
							  +----+
						*/
						if (dy > 0) {
							dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
						} else {
							dir_flag |= NF_FOCUSHNDR_FLAG_UP;
						}
					}
				}
				if (min_dx >= min_dy) {
					if (divide_y) {
						/*
							+-----+  
							|     |
							|  +--+--+
							+--+--+  |
							   |     |
							   +-----+
						*/
						if (dy > 0) {
							dir_flag |= NF_FOCUSHNDR_FLAG_DOWN;
						} else {
							dir_flag |= NF_FOCUSHNDR_FLAG_UP;
						}
					} else {
						/*
							+-----+  
							|  +--+--+
							|  |  |  |
							+--+--+  |
							   +-----+
						*/
						if (dx > 0) {
							dir_flag |= NF_FOCUSHNDR_FLAG_RIGHT;
						} else {
							dir_flag |= NF_FOCUSHNDR_FLAG_LEFT;
						}
					}
				}
			}
		}
	}
	return dir_flag;
}

slim_pix
TFocusHandler_FindNearestFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_cur_target_pix, TRect *in_cur_r,
									 TRect *in_view, TRect *in_doc, slim_int in_dir, TRect *out_next_r)
{
	slim_pix pix, next_pix;
	TRect cand, next;
	slim_int taborder, dir, delta, dx, dy, level, cand_level, dir_flag, d;
	slim_int cur_left, cand_left, next_left, cur_baseline, cand_baseline, next_baseline;
	slim_bool alt, ok, enough, forward, update;

	SLIM_UNINITIALIZE(TRect_SetXYWH(&cand, 0, 0, 0, 0));
	SLIM_INT_UNINITIALIZE(cand_baseline);
	SLIM_INT_UNINITIALIZE(cand_left);
	SLIM_INT_UNINITIALIZE(cand_level);
	SLIM_INT_UNINITIALIZE(dx);
	SLIM_INT_UNINITIALIZE(dy);

	taborder = self->fBrowser->fPref.fTabOrder;

	alt = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) &&
		  (self->fBrowser->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST);
	switch (in_dir) {
	case SLIM_LEFT:
	case SLIM_UP:
		dir = alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
		break;
	default:	/* case SLIM_RIGHT: case SLIM_DOWN: */
		dir = alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
		break;
	}

	pix = in_cur_target_pix;
	if (TFocusHandler_DetermineClearFocus(self, in_pane, pix, in_view, in_doc, in_dir))
		pix = slim_pix_nil;
	if (pix == slim_pix_nil) {
		pix = TFocusHandler_FindViewFirstFocusTarget(self, in_pane, in_view, in_doc, in_dir, slim_false);
		if (pix == slim_pix_nil)
			return slim_pix_nil;
		TFocusHandler_EventTargetRect(self, in_pane, pix, in_doc, out_next_r);
		return pix;
	}

	forward = slim_true;
search_first_cand:
	TFocusHandler_TargetExInfo(self, in_pane, in_cur_target_pix, in_cur_r, &cur_left, &cur_baseline);
	for (;;) {
		pix = TFocusHandler_NeighborTarget(self, in_pane, pix, in_doc, dir);
		if (pix == slim_pix_nil) {
			if (!forward)
				break;
			if (in_dir == SLIM_LEFT || in_dir == SLIM_UP) {
				if (dir == SLIM_EVT_PREV)
					dir = SLIM_EVT_NEXT;
				else if (in_dir == SLIM_EVT_PREV_ALT)
					dir = SLIM_EVT_NEXT_ALT;
				else
					break;
			} else if (in_dir == SLIM_RIGHT || in_dir == SLIM_DOWN) {
				if (dir == SLIM_EVT_NEXT)
					dir = SLIM_EVT_PREV;
				else if (in_dir == SLIM_EVT_NEXT_ALT)
					dir = SLIM_EVT_PREV_ALT;
				else
					break;
			}
			pix = in_cur_target_pix;
			forward = slim_false;
			goto search_first_cand;
		}
		TFocusHandler_EventTargetRect(self, in_pane, pix, in_doc, &cand);
		TFocusHandler_TargetExInfo(self, in_pane, pix, &cand, &cand_left, &cand_baseline);
		dir_flag = TFocusHandler_CalcFocusTargetDelta(self, in_cur_r, cur_left, cur_baseline,
													  &cand, cand_left, cand_baseline,
													  in_view, in_doc, in_dir,
													  taborder, forward,
													  &dx, &dy, &cand_level);
		ok = slim_false;
		switch (in_dir) {
		case SLIM_UP:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_UP) &&
				cand.fX < in_view->fX + in_view->fWidth &&
				cand.fX + cand.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_DOWN:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_DOWN) &&
				cand.fX < in_view->fX + in_view->fWidth &&
			    cand.fX + cand.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_LEFT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_LEFT) &&
				cand.fY < in_view->fY + in_view->fHeight &&
			    cand.fY + cand.fHeight > in_view->fY)
				ok = slim_true;
			break;
		case SLIM_RIGHT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_RIGHT) &&
				cand.fY < in_view->fY + in_view->fHeight &&
			    cand.fY + cand.fHeight > in_view->fY)
				ok = slim_true;
			break;
		}
		if (ok)
			break;
	}
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	delta = SLIM_ABS(dx) + SLIM_ABS(dy);
	next_pix = pix;
	next = cand;
	next_left = cand_left;
	next_baseline = cand_baseline;
	for (;;) {
		dir_flag = TFocusHandler_CalcFocusTargetDelta(self, in_cur_r, cur_left, cur_baseline,
													  &next, next_left, next_baseline,
													  in_view, in_doc, in_dir,
													  taborder, forward,
													  &dx, &dy, &level);

		ok = slim_false;
		switch (in_dir) {
		case SLIM_UP:
			if (dir_flag == NF_FOCUSHNDR_FLAG_UP &&
			    next.fX < in_view->fX + in_view->fWidth &&
			    next.fX + next.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_DOWN:
			if (dir_flag == NF_FOCUSHNDR_FLAG_DOWN &&
			    next.fX < in_view->fX + in_view->fWidth &&
			    next.fX + next.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_LEFT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_LEFT) &&
			    next.fY < in_view->fY + in_view->fHeight &&
			    next.fY + next.fHeight > in_view->fY)
				ok = slim_true;
			break;
		case SLIM_RIGHT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_RIGHT) &&
			    next.fY < in_view->fY + in_view->fHeight &&
			    next.fY + next.fHeight > in_view->fY)
				ok = slim_true;
			break;
		}
		if (ok) {
			update = slim_false;
			d = SLIM_ABS(dx) + SLIM_ABS(dy);
			if (cand_level >= 0 && level < 0) {
				update = slim_true;
			} else if (cand_level < 0 && level >= 0) {
				update = slim_false;
			} else if (cand_level == level) {
				if (delta > d)
					update = slim_true;
				else
					update = slim_false;
			} else if (cand_level < SLIM_INT_MAX && level < SLIM_INT_MAX) {
				if (delta > d)
					update = slim_true;
				else if (delta == d && cand_level > level)
					update = slim_true;
				else
					update = slim_false;
			} else if (level < SLIM_INT_MAX) {
				if (delta >= d) {
					update = slim_true;
				} else {
					update = slim_false;
					switch (in_dir) {
					case SLIM_UP:
						if (next.fY + next.fHeight > cand.fY)
							update = slim_true;
						break;
					case SLIM_DOWN:
						if (next.fY  < cand.fY + cand.fHeight)
							update = slim_true;
						break;
					case SLIM_LEFT:
						if (next.fX + next.fWidth > cand.fX)
							update = slim_true;
						break;
					case SLIM_RIGHT:
						if (next.fX  < cand.fX + cand.fWidth)
							update = slim_true;
						break;
					}
				}
			} else {
				if (delta <= d) {
					update = slim_false;
				} else {
					update = slim_true;
					switch (in_dir) {
					case SLIM_UP:
						if (cand.fY + cand.fHeight >= next.fY)
							update = slim_false;
						break;
					case SLIM_DOWN:
						if (cand.fY <= next.fY + next.fHeight)
							update = slim_false;
						break;
					case SLIM_LEFT:
						if (cand.fX + cand.fWidth >= next.fX)
							update = slim_false;
						break;
					case SLIM_RIGHT:
						if (cand.fX <= next.fX + next.fWidth)
							update = slim_false;
						break;
					}
				}
			}
			if (update) {
				cand = next;
				cand_level = level;
				delta = d;
				pix = next_pix;
			}
		}

		next_pix = TFocusHandler_NeighborTarget(self, in_pane, next_pix, in_doc, dir);
		if (next_pix == slim_pix_nil) {
			enough = slim_true;
		} else {
			enough = slim_false;
			switch (dir) {
			case SLIM_EVT_PREV:
			case SLIM_EVT_PREV_ALT:
				if (dy < 0 && -dy > delta)
					enough = slim_true;
				break;
			case SLIM_EVT_NEXT:
			case SLIM_EVT_NEXT_ALT:
				if (dy > 0 && dy > delta)
					enough = slim_true;
				break;
			}
		}
		if (enough) {
			if (in_dir == SLIM_UP || in_dir == SLIM_DOWN)
				break;
			if (in_dir == SLIM_LEFT) {
				if (dir == SLIM_EVT_PREV)
					dir = SLIM_EVT_NEXT;
				else if (in_dir == SLIM_EVT_PREV_ALT)
					dir = SLIM_EVT_NEXT_ALT;
				else
					break;
			} else if (in_dir == SLIM_RIGHT) {
				if (dir == SLIM_EVT_NEXT)
					dir = SLIM_EVT_PREV;
				else if (in_dir == SLIM_EVT_NEXT_ALT)
					dir = SLIM_EVT_PREV_ALT;
				else
					break;
			}
			next_pix = TFocusHandler_NeighborTarget(self, in_pane, in_cur_target_pix, in_doc, dir);
			forward = slim_false;
			if (next_pix == slim_pix_nil)
				break;
		}
		TFocusHandler_EventTargetRect(self, in_pane, next_pix, in_doc, &next);
		TFocusHandler_TargetExInfo(self, in_pane, next_pix, &next, &next_left, &next_baseline);
	}

	TFocusHandler_EventTargetRect(self, in_pane, pix, in_doc, out_next_r);
	return pix;
}

static slim_bool
TFocusHandler_ScrolledViewRectX(TFocusHandler *self, TRect *in_doc, slim_int in_dx, slim_int in_dy,
								TRect *inout_view)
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

static slim_bool
TFocusHandler_ScrolledViewRect(TFocusHandler *self, TRect *in_doc, slim_int in_dir, TRect *inout_view)
{
	slim_int dx = 0, dy = 0;

	switch (in_dir) {
	case SLIM_LEFT:
		switch (self->fBasicScrollUnit[0]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			dx = -self->fBasicScrollAmount[0];
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dx = -inout_view->fWidth * self->fBasicScrollAmount[0] / 100;
			break;
		}
		if (dx >= 0)
			dx = -1;
		dy = 0;
		break;
	case SLIM_RIGHT:
		switch (self->fBasicScrollUnit[0]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			dx = self->fBasicScrollAmount[0];
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dx = inout_view->fWidth * self->fBasicScrollAmount[0] / 100;
			break;
		}
		if (dx <= 0)
			dx = 1;
		dy = 0;
		break;
	case SLIM_UP:
		dx = 0;
		switch (self->fBasicScrollUnit[1]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			dy = -self->fBasicScrollAmount[1];
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dy = -inout_view->fHeight * self->fBasicScrollAmount[1] / 100;
			break;
		}
		if (dy >= 0)
			dy = -1;
		break;
	case SLIM_DOWN:
		dx = 0;
		switch (self->fBasicScrollUnit[1]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			dy = self->fBasicScrollAmount[1];
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dy = inout_view->fHeight * self->fBasicScrollAmount[1] / 100;
			break;
		}
		if (dy <= 0)
			dy = 1;
		break;
	}
	return TFocusHandler_ScrolledViewRectX(self, in_doc, dx, dy, inout_view);
}

static slim_int
TFocusHandler_ScrollAmountForNextTarget(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										slim_int in_view_pos, slim_int in_view_len,
										slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_adjust)
{
	slim_int i, d1, d2, db, da;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
	da = db = 0;
	switch (self->fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = self->fBasicScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		db = in_view_len * self->fBasicScrollAmount[i] / 100;
		break;
	}
	switch (self->fAdjustScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		da = db + self->fAdjustScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		da = db + in_view_len * self->fAdjustScrollAmount[i] / 100;
		break;
	}

	if (in_view_pos <= in_target_pos &&
	    in_target_pos + in_target_len <= in_view_pos + in_view_len)
		return 0;

	if (in_target_pos + in_target_len <= in_view_pos) {
		if (in_is_positive) {
			return d1;
		} else {
			if (in_target_pos + in_target_len + db > in_view_pos)
				return SLIM_MAX(d2, -da);
			else
				return (-db);
		}
	} else if(in_view_pos + in_view_len <= in_target_pos) {
		if (in_is_positive) {
			if (in_view_pos + in_view_len + db > in_target_pos)
				return SLIM_MIN(d1, da);
			else
				return db;
		} else {
			return d2;
		}
	}

	if (in_target_pos <= in_view_pos &&
	    in_view_pos + in_view_len <= in_target_pos + in_target_len)
		return 0;

	if (in_target_len <= in_view_len) {
		if (in_target_pos < in_view_pos) {
			if (in_is_positive || in_adjust)
				return d1;
			else
				return (SLIM_MAX(d2, -da));
		} else {
			if (in_is_positive && !in_adjust)
				return (SLIM_MIN(d1, da));
			else
				return d2;
		}
	}

	if (in_adjust)
		return 0;
	else if (in_target_pos < in_view_pos)
		return SLIM_MAX(d2, -da);
	else
		return SLIM_MIN(d1, da);
}

static slim_int
TFocusHandler_ScrollAmountForCurrentTarget(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										   slim_int in_view_pos, slim_int in_view_len,
										   slim_bool in_is_y, slim_bool in_is_positive)
{
	slim_int i, d1, d2, db, da;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
	da = db = 0;

	switch (self->fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = self->fBasicScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		db = in_view_len * self->fBasicScrollAmount[i] / 100;
		break;
	}
	switch (self->fAdjustScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		da = db + self->fAdjustScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		da = db + in_view_len * self->fAdjustScrollAmount[i] / 100;
		break;
	}

	if (in_view_pos <= in_target_pos &&
	    in_target_pos + in_target_len <= in_view_pos + in_view_len)
		return 0;

	if (in_target_pos + in_target_len <= in_view_pos) {
		if (in_is_positive) {
			return 0;
		} else {
			if (in_target_pos + in_target_len + db > in_view_pos)
				return (SLIM_MAX(d2, -da));
			else
				return (-db);
		}
	} else if (in_view_pos + in_view_len <= in_target_pos) {
		if (in_is_positive) {
			if (in_view_pos + in_view_len + db > in_target_pos)
				return (SLIM_MIN(d1, da));
			else
				return db;
		} else {
			return 0;
		}
	}

	if (in_target_pos <= in_view_pos &&
	    in_view_pos + in_view_len <= in_target_pos + in_target_len) {
		if (in_is_positive) {
			if (in_view_pos + in_view_len == in_target_pos + in_target_len)
				return 0;
			else
				return db;
		} else {
			if (in_target_pos == in_view_pos)
				return 0;
			else
				return (-db);
		}
	}

	if (in_target_len <= in_view_len) {
		if (in_target_pos < in_view_pos) {
			if (in_is_positive)
				return 0;
			else
				return (SLIM_MAX(d2, -da));
		} else {
			if (in_is_positive)
				return (SLIM_MIN(d1, da));
			else
				return 0;
		}
	}

	if (!in_is_positive && in_target_pos < in_view_pos)
		return SLIM_MAX(d2, -da);
	else if (in_is_positive && in_target_pos > in_view_pos)
		return SLIM_MIN(d1, da);
	else
		return 0;
}

static slim_int
TFocusHandler_ScrollAmountForIFrame(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
									slim_int in_view_pos, slim_int in_view_len,
									slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_search)
{
	slim_int i, db, d1, d2, d;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
	db = 0;
	switch (self->fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = self->fBasicScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		db = in_view_len * self->fBasicScrollAmount[i] / 100;
		break;
	}

	if (d1 > 0 && d2 > 0) {
		if (!in_is_positive)
			return 0;
		if (in_search) {
			d = SLIM_MIN(d1, d2);	/* search */
		} else {
			d = SLIM_MAX(d1, d2);	/* scroll */
		}
		return SLIM_MIN(d, db);
	} else if (d1 < 0 && d2 < 0) {
		if (in_is_positive)
			return 0;
		if (in_search) {
			d = SLIM_MAX(d1, d2);	/* search */
		} else {
			d = SLIM_MIN(d1, d2);	/* scroll */
		}
		return SLIM_MAX(d, -db);
	} else {
		return 0;
	}
}

static void
TFocusHandler_GetMaxIFrameRect(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_iframe_pane,
							   TRect *in_view_r, TRect *out_iframe_r)
{
	TRect cr;
	slim_int vw, vh;
	slim_bool ok;

	vw = TPageLayout_ContentWidth(&in_iframe_pane->fPageLayout);
	vh = TPageLayout_ContentHeight(&in_iframe_pane->fPageLayout);
	if (!TBrowserPane_NonClientAreaRect(in_iframe_pane, &cr)) {
		TRect_SetXYWH(&cr, 0, 0, vw, vh);
	}
	if (cr.fWidth <= in_view_r->fWidth) {
		out_iframe_r->fX = cr.fX;
		out_iframe_r->fWidth = cr.fWidth;
	} else {
		out_iframe_r->fX = 0;
		out_iframe_r->fWidth = vw;
	}
	if (cr.fHeight <= in_view_r->fHeight) {
		out_iframe_r->fY = cr.fY;
		out_iframe_r->fHeight = cr.fHeight;
	} else {
		out_iframe_r->fY = 0;
		out_iframe_r->fHeight = vh;
	}

	ok = TBrowserPane_TransCoordToParentPane(in_iframe_pane, out_iframe_r);
	SLIM_ASSERT(ok);
	out_iframe_r->fX += in_scroll_pane->fPageLayout.fDisplayLeft;
	out_iframe_r->fY += in_scroll_pane->fPageLayout.fDisplayTop;
}

static void
TFocusHandler_SetFocus(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane,
					   slim_pix in_target_pix, slim_int in_dx, slim_int in_dy)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	TPageInput_Common *page_input;
	TAWSControl control = slim_nil;
	slim_pix input_pix, element_pix;
	slim_bool flag, change;

	if ((in_pane == slim_nil) || (in_window == slim_nil)) {
		return;
	}

	flag = SLIM_FLAG_NONE;
	if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_ENTER_CONTROL) && in_target_pix != slim_pix_nil) {
		depot = TBrowserPane_PageDepot(in_pane);
		evt = TPageDepot_LocateItem(depot, in_target_pix);
		if (evt->fCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET)
			element_pix = evt->fEditorElement;
		else
			element_pix = slim_pix_nil;
		TPageDepot_UnlocateItem(depot, in_target_pix);

		if (element_pix != slim_pix_nil) {
			control = TPageEditor_ElementAWSControl(TBrowserPane_PageEditor(in_pane), element_pix, &input_pix);
			if (input_pix != slim_pix_nil && control != slim_nil) {
				page_input = TPageDepot_LockItem(depot, input_pix);
				if (!(page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED)) {
					switch (page_input->fControlType) {
					case SLIM_PAGEINPUT_TEXT:
					case SLIM_PAGEINPUT_PASSWORD:
					case SLIM_PAGEINPUT_TEXTAREA:
					case SLIM_PAGEINPUT_FILE:
					case SLIM_PAGEINPUT_NUMBER:
					case SLIM_PAGEINPUT_DATETIME:
					case SLIM_PAGEINPUT_DATE:
					case SLIM_PAGEINPUT_MONTH:
					case SLIM_PAGEINPUT_WEEK:
					case SLIM_PAGEINPUT_TIME:
					case SLIM_PAGEINPUT_DATETIME_LOCAL:
						flag |= SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT;
						TBrowserPane_AWSEnterControlEdit(in_pane, control);
						break;
					}
				}
				TPageDepot_UnlockItem(depot, input_pix);
			}
		}
	}

	if (self->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW)
		flag |= SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL;
	if (self->fStateFlag & SLIM_NF_BRFOCUS_STATEFLAG_JUMP)
		flag |= SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN;
	change = TBrowserWindow_SetFocusX(in_window, in_pane, in_target_pix, in_dx, in_dy, flag);
	if ((flag & SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT) && !change)
		TBrowserPane_AWSEnterControlEdit(in_pane, control);
	TBrowser_WakeUpApplication(self->fBrowser);
}

static void
TFocusHandler_PaneScrollBy(TFocusHandler *self, TBrowserWindow *in_window,
						   TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy)
{
	if (self->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) {
		TBrowserWindow_ScrollPanesBy(in_window, in_pane, in_dx, in_dy);
	} else {
		TBrowserPane_ScrollBy(in_pane, in_dx, in_dy);
	}
	TBrowser_WakeUpApplication(self->fBrowser);
}

static slim_bool
TFocusHandler_CheckValidImage(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_pix,
							  TRect *in_doc_r, TRect *out_r)
{
	TPageDepot *depot;
	TPageFocusTarget *target;
	TPageEmbed *page_embed;
	slim_bool valid = slim_false;

	depot = &in_pane->fPageDepot;
	target = TPageDepot_LockItem(depot, in_pix);
	switch (target->uCommon.fType) {
	case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
		if (target->uImageEntry.fPageImage)
			valid = TPageDepot_IsValidImage(depot,
				TPageDepot_ParentItem(depot, target->uImageEntry.fPageImage));
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
		if (target->uNPStreamEntry.fPageEmbed) {
			page_embed = TPageDepot_LockItem(depot, target->uNPStreamEntry.fPageEmbed);
			if (page_embed->fNPStreamInclusionPix) {
				valid = TPageDepot_IsValidImage(depot, page_embed->fNPStreamInclusionPix);
			}
			TPageDepot_UnlockItem(depot, target->uNPStreamEntry.fPageEmbed);
		}
		break;
	default:
		break;
	}
	TPageDepot_UnlockItem(depot, in_pix);
	if (!valid)
		return slim_false;
	if (!TFocusHandler_EventTargetRect(self, in_pane, in_pix, in_doc_r, out_r))
		return slim_false;
	return slim_true;
}

static slim_pix
TFocusHandler_FindNextValidImage(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_entry_pix,
								 slim_int in_dir, TRect *in_doc_r, slim_bool in_cyclic, TRect *out_r)
{
	TPageDepot *depot;
	slim_pix pix, first_pix;

	if (in_pane == slim_nil)
		return slim_pix_nil;

	depot = &in_pane->fPageDepot;
	first_pix = in_entry_pix;
search_again:
	switch (in_dir) {
	case SLIM_LEFT:
	case SLIM_UP:
		if (first_pix) {
			pix = TPageDepot_PrevItem(depot, first_pix);
		} else {
			pix = TPageDepot_LastChild(depot, depot->fImageEntryList);
		}
		while (pix) {
			if (TFocusHandler_CheckValidImage(self, in_pane, pix, in_doc_r, out_r))
				break;
			pix = TPageDepot_PrevItem(depot, pix);
			if (pix == in_entry_pix)
				pix = slim_pix_nil;
		}
		break;
	default:	/* case SLIM_RIGHT: case SLIM_DOWN: */
		if (first_pix) {
			pix = TPageDepot_NextItem(depot, first_pix);
		} else {
			pix = TPageDepot_FirstChild(depot, depot->fImageEntryList);
		}
		while (pix) {
			if (TFocusHandler_CheckValidImage(self, in_pane, pix, in_doc_r, out_r))
				break;
			pix = TPageDepot_NextItem(depot, pix);
			if (pix == in_entry_pix)
				pix = slim_pix_nil;
		}
		break;
	}
	if (in_cyclic && pix == slim_pix_nil && first_pix != slim_pix_nil) {
		first_pix = slim_pix_nil;
		goto search_again;
	}
	return pix;
}

static void
TFocusHandler_Behavior_Jump(TFocusHandler *self, TBrowserPane *in_pane,
							slim_pix in_cur_pix, slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix)
{
	TRect cur_r, target_r;
	slim_pix cur_pix, next_pix;
	slim_bool cyclic;

	cyclic = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC) ? slim_true : slim_false;
	cur_pix = in_cur_pix;

	if (TFocusHandler_DetermineClearFocus(self, in_pane, cur_pix, in_view_r, in_doc_r, in_dir))
		cur_pix = slim_pix_nil;
	if (cur_pix != slim_pix_nil)
		TFocusHandler_EventTargetRect(self, in_pane, cur_pix, in_doc_r, &cur_r);

	if (TFocusHandler_IsSelectImageMode(self, TBrowserPane_BrowserWindow(in_pane), in_pane)) {
		next_pix = TFocusHandler_FindNextValidImage(self, in_pane, cur_pix, in_dir, in_doc_r, cyclic, &target_r);
	} else {
		next_pix = TFocusHandler_FindNextFocusTarget(self, in_pane, &cur_pix,
			in_view_r, in_doc_r, in_dir, cyclic, slim_false, &target_r);
	}
	if (next_pix != slim_pix_nil) {
		*out_focus_pix = next_pix;
	} else if (cur_pix != slim_pix_nil) {
		*out_focus_pix = cur_pix;
		TRect_SetRect(&target_r, &cur_r);
	} else {
		*out_focus_pix = slim_pix_nil;
		*out_dx = *out_dy = 0;
		return;
	}

	TFocusHandler_EventTargetRect(self, in_pane, *out_focus_pix, in_doc_r, &target_r);

	/* Ugh!: position:fixed */
	if (target_r.fWidth >= in_view_r->fWidth || target_r.fX < in_view_r->fX) {
		*out_dx = target_r.fX - in_view_r->fX;
	} else if (target_r.fX + target_r.fWidth > in_view_r->fX + in_view_r->fWidth) {
		*out_dx = (target_r.fX + target_r.fWidth) - (in_view_r->fX + in_view_r->fWidth);
	} else {
		*out_dx = 0;
	}
	if (target_r.fHeight >= in_view_r->fHeight || target_r.fY < in_view_r->fY) {
		*out_dy = target_r.fY - in_view_r->fY;
	} else if (target_r.fY + target_r.fHeight > in_view_r->fY + in_view_r->fHeight) {
		*out_dy = (target_r.fY + target_r.fHeight) - (in_view_r->fY + in_view_r->fHeight);
	} else {
		*out_dy = 0;
	}
}

static void
TFocusHandler_Behavior_Search(TFocusHandler *self, TBrowserPane *in_pane,
							  slim_pix in_cur_pix, slim_pix in_next_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix)
{
	slim_int y, next_y, dx, dy, taborder;
	TRect view_r, cur_r, next_r, target_r;
	slim_pix cur_pix, next_pix;
	slim_bool cyclic, key_dir, adjust_ud, wrapped, new_focus, ok;
	TRect r, rr;
	TAWSDrawContext dc;

	SLIM_UNINITIALIZE(TRect_SetXYWH(&cur_r, 0, 0, 0, 0));
	
	taborder = self->fBrowser->fPref.fTabOrder;
	adjust_ud = wrapped = new_focus = slim_false;

	TRect_SetRect(&view_r, in_view_r);
	if (in_next_pix == slim_pix_nil) {
		cur_pix = in_cur_pix;
		if (cur_pix != slim_pix_nil) {
			if (!TFocusHandler_EventTargetRect(self, in_pane, cur_pix, in_doc_r, &cur_r))
				cur_pix = slim_pix_nil;
		}
		next_pix = TFocusHandler_FindNextFocusTarget(self, in_pane, &cur_pix,
			&view_r, in_doc_r, in_dir, slim_false, slim_true, &next_r);
	} else {
		cur_pix = slim_pix_nil;
		next_pix = in_next_pix;
		if (!TFocusHandler_EventTargetRect(self, in_pane, next_pix, in_doc_r, &next_r)) {
			next_pix = slim_pix_nil;
		}
	}

	if (cur_pix != slim_pix_nil) {
		if (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
			TFocusHandler_TargetExInfo(self, in_pane, cur_pix, &cur_r, slim_nil, &y);
		else
			y = cur_r.fY;
	} else if (next_pix != slim_pix_nil){
		if (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
			TFocusHandler_TargetExInfo(self, in_pane, next_pix, &next_r, slim_nil, &y);
		else
			y = next_r.fY;
	} else {
		y = SLIM_INT_MAX;
	}

	switch (in_dir) {
	case SLIM_UP:
	case SLIM_LEFT:
		key_dir = slim_false;
		break;
	default:	/* case SLIM_DOWN: case SLIM_RIGHT: */
		key_dir = slim_true;
		break;
	}

	if (cur_pix != slim_pix_nil) {
		if (TFocusHandler_TargetIsFixedPosition(self, in_pane, cur_pix)) {
			dx = dy = 0;
		} else {
			dx = TFocusHandler_ScrollAmountForCurrentTarget(self, cur_r.fX, cur_r.fWidth, view_r.fX, view_r.fWidth, slim_false, key_dir);
			dy = TFocusHandler_ScrollAmountForCurrentTarget(self, cur_r.fY, cur_r.fHeight, view_r.fY, view_r.fHeight, slim_true, key_dir);
		}
		switch (in_dir) {
		case SLIM_LEFT:
		case SLIM_RIGHT:
			if (in_dir == SLIM_LEFT && cur_r.fY + cur_r.fHeight  <= view_r.fY) {
				if (view_r.fX <= 0) {
					TFocusHandler_ScrolledViewRectX(self, in_doc_r, in_doc_r->fWidth - view_r.fX - view_r.fWidth, 0, &view_r);
					in_dir = SLIM_UP;
				}
				TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
				goto finish;
			}
			if (in_dir == SLIM_RIGHT && view_r.fY + view_r.fHeight <= cur_r.fY) {
				if (view_r.fX + view_r.fWidth >= in_doc_r->fWidth) {
					TFocusHandler_ScrolledViewRectX(self, in_doc_r, - view_r.fX, 0, &view_r);
					in_dir = SLIM_DOWN;
				}
				TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
				goto finish;
			}
			if (in_dir == SLIM_LEFT  && view_r.fY + view_r.fHeight <= cur_r.fY ||
				in_dir == SLIM_RIGHT && cur_r.fY  + cur_r.fHeight  <= view_r.fY) {
				break;
			}

			TFocusHandler_ScrolledViewRectX(self, in_doc_r, dx, 0, &view_r);
			if (dx != 0)
				goto finish;
			break;
		default:	/* case SLIM_UP: case SLIM_DOWN: */
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, 0, dy, &view_r);
			if (dy != 0)
				goto finish;
			break;
		}
	}

	if (next_pix == slim_pix_nil) {
		cyclic = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC) ? slim_true : slim_false;
		if (cyclic) {
			switch (in_dir) {
			case SLIM_UP:
				if (view_r.fY <= 0)
					view_r.fY = SLIM_MAX(in_doc_r->fHeight - view_r.fHeight, 0);
				else
					cyclic = slim_false;
				break;
			case SLIM_DOWN:
				if (view_r.fY + view_r.fHeight >= in_doc_r->fHeight)
					view_r.fY = 0;
				else
					cyclic = slim_false;
				break;
			case SLIM_LEFT:
				if (view_r.fX <= 0 && view_r.fY <= 0) {
					view_r.fX = SLIM_MAX(in_doc_r->fWidth - view_r.fWidth, 0);
					view_r.fY = SLIM_MAX(in_doc_r->fHeight - view_r.fHeight, 0);
				} else {
					cyclic = slim_false;
				}
				break;
			case SLIM_RIGHT:
				if (view_r.fX + view_r.fWidth >= in_doc_r->fWidth &&
					view_r.fY + view_r.fHeight >= in_doc_r->fHeight) {
					view_r.fX = view_r.fY = 0;
				} else {
					cyclic = slim_false;
				}
				break;
			}
			if (cyclic) {
				next_pix = TFocusHandler_FindNextFocusTarget(self, in_pane, &cur_pix, &view_r, in_doc_r, in_dir, slim_true, slim_false, &target_r);
				new_focus = wrapped = slim_true;
				goto finish;
			}
		}
		if (in_dir == SLIM_LEFT && view_r.fX <= 0 && view_r.fY > 0) {
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, in_doc_r->fWidth - view_r.fX - view_r.fWidth, 0, &view_r);
			in_dir = SLIM_UP;
		} else if (in_dir == SLIM_RIGHT && view_r.fX + view_r.fWidth >= in_doc_r->fWidth &&
			       view_r.fY + view_r.fHeight < in_doc_r->fHeight) {
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, - view_r.fX, 0, &view_r);
			in_dir = SLIM_DOWN;
		}
		TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
		goto finish;
	}

	TRect_SetRect(&target_r, &next_r);

updown:
	dx = TFocusHandler_ScrollAmountForNextTarget(self, target_r.fX, target_r.fWidth, view_r.fX, view_r.fWidth, slim_false, key_dir, slim_false);
	dy = TFocusHandler_ScrollAmountForNextTarget(self, target_r.fY, target_r.fHeight, view_r.fY, view_r.fHeight, slim_true, key_dir, adjust_ud);

	if ((in_dir == SLIM_LEFT  && dy > 0) ||
	    (in_dir == SLIM_RIGHT && dy < 0)) {
		TFocusHandler_ScrolledViewRectX(self, in_doc_r, dx, dy, &view_r);
		new_focus = slim_true;
		goto finish;
	}

	if (in_dir == SLIM_UP || in_dir == SLIM_DOWN) {
		if (dy != 0)
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, 0, dy, &view_r);
		if (!wrapped || dy == 0 ||
		    (target_r.fY + target_r.fHeight > view_r.fY && view_r.fY + view_r.fHeight > target_r.fY)) {
			new_focus = slim_true;
		}
		goto finish;
	}

	if (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
		TFocusHandler_TargetExInfo(self, in_pane, next_pix, &next_r, slim_nil, &next_y);
	else
		next_y = next_r.fY;

	if ((cur_pix == slim_pix_nil || y != next_y) &&
	   !(dy == 0 &&
	    ((in_dir == SLIM_LEFT  && dx <= 0 && target_r.fX + target_r.fWidth <= view_r.fX + view_r.fWidth) ||
	     (in_dir == SLIM_RIGHT && dx >= 0 && target_r.fX >= view_r.fX)))) {
		if ((in_dir == SLIM_LEFT  && view_r.fX > 0) ||
		    (in_dir == SLIM_RIGHT && view_r.fX + view_r.fWidth < in_doc_r->fWidth)) {
			TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
			if (cur_pix == slim_pix_nil)
				new_focus = slim_true;
#endif
			goto finish;
		}
		if (in_dir == SLIM_RIGHT) {
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, - view_r.fX, 0, &view_r);
			in_dir = SLIM_DOWN;
		} else {
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, in_doc_r->fWidth - view_r.fX - view_r.fWidth, 0, &view_r);
			in_dir = SLIM_UP;
		}
		wrapped = adjust_ud = slim_true;
		goto updown;
	}

	if (dx != 0)
		TFocusHandler_ScrolledViewRectX(self, in_doc_r, dx, 0, &view_r);

	if (target_r.fX + target_r.fWidth > view_r.fX &&
	    view_r.fX + view_r.fWidth > target_r.fX) {
		if (target_r.fY + target_r.fHeight <= view_r.fY)
			in_dir = SLIM_UP;
		else if (view_r.fY + view_r.fHeight <= target_r.fY)
			in_dir = SLIM_DOWN;
		else if (in_dir == SLIM_LEFT && target_r.fY < view_r.fY)
			in_dir = SLIM_UP;
		else if (in_dir == SLIM_RIGHT && target_r.fY + target_r.fHeight > view_r.fY + view_r.fHeight)
			in_dir = SLIM_DOWN;
		if (in_dir == SLIM_UP || in_dir == SLIM_DOWN) {
			adjust_ud = slim_true;
			goto updown;
		}
	}

	new_focus = slim_true;
	goto finish;

finish:
	*out_dx = view_r.fX - in_view_r->fX;
	*out_dy = view_r.fY - in_view_r->fY;

	if (TBrowserPane_ColumnRendering(in_pane)) {
		if ((*out_dx > 0 && in_dir == SLIM_RIGHT || *out_dx < 0 && in_dir == SLIM_LEFT || *out_dx == 0) &&
			(*out_dy > 0 && in_dir == SLIM_DOWN || *out_dy < 0 && in_dir == SLIM_UP || *out_dy == 0)) {
			ok = TBrowserPane_GetStickNaviScrollAmount(in_pane, in_view_r->fX, out_dx, in_view_r->fY, out_dy, &r);
		} else {
			ok = slim_false;
		}
		if (ok && self->fFlag & SLIM_NF_BRFOCUS_FLAG_DRAW_COLUMN_RECT) {
			TRect_Offset(&r, -in_view_r->fX, -in_view_r->fY);
			TPageLayout_ContentRect(&in_pane->fPageLayout, &rr);
			TBrowserPane_AWSInvalRect(in_pane, &rr);
			dc = TBrowserPane_AWSGetDrawContext(in_pane, &rr);
			if (dc) {
				TBrowserPane_AWSFillRect(in_pane, dc, &r, SLIM_COLOR_RED);
				TBrowserPane_AWSReleaseDrawContext(in_pane, dc);
			}
		}
	}

	if (next_pix && new_focus &&
		(wrapped || TRect_IntersectRect(&view_r, &target_r, slim_nil)))
		*out_focus_pix = next_pix;
	else
		*out_focus_pix = cur_pix;
}

static void
TFocusHandler_Behavior_SearchDesktop(TFocusHandler *self, TBrowserPane *in_pane,
									 slim_pix in_cur_pix, slim_pix in_next_pix,
									 slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
									 slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix)
{
	TRect view_r, cur_r, next_r;
	slim_pix cur_pix, next_pix;
	slim_int dx, dy;
	slim_bool viewable;

	if (!TFocusHandler_EventTargetIsInView(self, in_pane, in_cur_pix, 0, 0)) {
		cur_pix = slim_pix_nil;
	} else if (TFocusHandler_EventTargetRect(self, in_pane, in_cur_pix, in_doc_r, &cur_r)) {
		cur_pix = in_cur_pix;
	} else {
		cur_pix = slim_pix_nil;
	}

	if (in_next_pix != slim_pix_nil) {
		if (TFocusHandler_EventTargetRect(self, in_pane, in_next_pix, in_doc_r, &next_r))
			next_pix = in_next_pix;
		else
			next_pix = slim_pix_nil;
	} else {
		next_pix = TFocusHandler_FindNearestFocusTarget(self, in_pane,
			cur_pix, &cur_r, in_view_r, in_doc_r, in_dir, &next_r);
	}
	if (next_pix != slim_pix_nil) {
		TRect_SetRect(&view_r, in_view_r);
		dx = dy = 0;
		switch (in_dir) {
		case SLIM_RIGHT:
		case SLIM_LEFT:
			dx = TFocusHandler_ScrollAmountForNextTarget(self, next_r.fX, next_r.fWidth,
				view_r.fX, view_r.fWidth, slim_false, in_dir == SLIM_RIGHT, slim_false);
			if ((in_dir == SLIM_LEFT && dx > 0) || (in_dir == SLIM_RIGHT && dx < 0))
				dx = 0;
			break;
		case SLIM_DOWN:
		case SLIM_UP:
			dy = TFocusHandler_ScrollAmountForNextTarget(self, next_r.fY, next_r.fHeight,
				view_r.fY, view_r.fHeight, slim_true, in_dir == SLIM_DOWN, slim_false);
			if ((in_dir == SLIM_UP && dy > 0) || (in_dir == SLIM_DOWN && dy < 0))
				dy = 0;
			break;
		default:
			break;
		}
		TFocusHandler_ScrolledViewRectX(self, in_doc_r, dx, dy, &view_r);

		viewable = TRect_IntersectRect(&view_r, &next_r, slim_nil);
		if (viewable) {
			*out_dx = view_r.fX - in_view_r->fX;
			*out_dy = view_r.fY - in_view_r->fY;
			*out_focus_pix = next_pix;
			return;
		}
	}

	TRect_SetRect(&view_r, in_view_r);
	TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
	*out_dx = view_r.fX - in_view_r->fX;
	*out_dy = view_r.fY - in_view_r->fY;

	if (cur_pix == slim_pix_nil) {
		*out_focus_pix = slim_pix_nil;
	} else {
		viewable = TRect_IntersectRect(&view_r, &cur_r, slim_nil);
		if (viewable) {
			*out_focus_pix = in_cur_pix;
		} else {
			*out_focus_pix = slim_pix_nil;
		}
	}
}

static void
TFocusHandler_Behavior_Scroll(TFocusHandler *self, TBrowserPane *in_pane,
							  slim_pix in_cur_pix, slim_pix in_next_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix)
{
	TRect view_r;
	slim_pix pix;
	slim_bool cyclic;

	pix = in_cur_pix;
	TRect_SetRect(&view_r, in_view_r);
	cyclic = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC);

	if (!TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r)) {
		switch (in_dir) {
		case SLIM_RIGHT:
			if (TFocusHandler_ScrolledViewRect(self, in_doc_r, SLIM_DOWN, &view_r)) {
				view_r.fX = 0;
			} else if (cyclic) {
				view_r.fX = view_r.fY = 0;
			}
			break;
		case SLIM_LEFT:
			if (TFocusHandler_ScrolledViewRect(self, in_doc_r, SLIM_UP, &view_r)) {
				view_r.fX = SLIM_MAX(in_doc_r->fWidth - in_view_r->fWidth, 0);
			} else if (cyclic) {
				view_r.fX = SLIM_MAX(in_doc_r->fWidth - in_view_r->fWidth, 0);
				view_r.fY = SLIM_MAX(in_doc_r->fHeight - in_view_r->fHeight, 0);
			}
			break;
		case SLIM_DOWN:
			if (cyclic) {
				view_r.fY = 0;
			} else {
				pix = slim_pix_nil;
				in_dir = SLIM_UP;
			}
			break;
		case SLIM_UP:
			if (cyclic) {
				view_r.fY = SLIM_MAX(in_doc_r->fHeight - in_view_r->fHeight, 0);
			} else {
				pix = slim_pix_nil;
				in_dir = SLIM_DOWN;
			}
			break;
		}
	}

	*out_dx = view_r.fX - in_view_r->fX;
	*out_dy = view_r.fY - in_view_r->fY;
	if (TFocusHandler_EventTargetIsInView(self, in_pane, in_next_pix, *out_dx, *out_dy)) {
		*out_focus_pix = in_next_pix;
	} else if (TFocusHandler_EventTargetIsInView(self, in_pane, pix, *out_dx, *out_dy)) {
		*out_focus_pix = pix;
	} else {
		if (in_next_pix != slim_pix_nil) {
			pix = slim_pix_nil;
		} else {
			pix = TFocusHandler_FindViewFirstFocusTarget(self, in_pane, &view_r, in_doc_r, in_dir, slim_true);
		}
		if (pix != slim_pix_nil) {
			*out_focus_pix = pix;
		} else if (self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) {
			*out_focus_pix = slim_pix_nil;
		} else {
			*out_focus_pix = in_cur_pix;
		}
	}
}

static void
TFocusHandler_Behavior_ScrollDesktop(TFocusHandler *self, TBrowserPane *in_pane,
									 slim_pix in_cur_pix, slim_pix in_next_pix,
									 slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
									 slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix)
{
	TRect view_r;
	slim_pix pix;
	slim_bool cyclic;

	pix = in_cur_pix;
	TRect_SetRect(&view_r, in_view_r);
	cyclic = (self->fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC);

	if (!TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r)) {
		switch (in_dir) {
		case SLIM_RIGHT:
			if (cyclic) {
				view_r.fX = 0;
			} else {
				pix = slim_pix_nil;
				in_dir = SLIM_LEFT;
			}
			break;
		case SLIM_LEFT:
			if (cyclic) {
				view_r.fX = SLIM_MAX(in_doc_r->fWidth - in_view_r->fWidth, 0);
			} else {
				pix = slim_pix_nil;
				in_dir = SLIM_RIGHT;
			}
			break;
		case SLIM_DOWN:
			if (cyclic) {
				view_r.fY = 0;
			} else {
				pix = slim_pix_nil;
				in_dir = SLIM_UP;
			}
			break;
		case SLIM_UP:
			if (cyclic) {
				view_r.fY = SLIM_MAX(in_doc_r->fHeight - in_view_r->fHeight, 0);
			} else {
				pix = slim_pix_nil;
				in_dir = SLIM_DOWN;
			}
			break;
		}
	}

	*out_dx = view_r.fX - in_view_r->fX;
	*out_dy = view_r.fY - in_view_r->fY;
	if (TFocusHandler_EventTargetIsInView(self, in_pane, in_next_pix, *out_dx, *out_dy)) {
		*out_focus_pix = in_next_pix;
	} else if (TFocusHandler_EventTargetIsInView(self, in_pane, pix, *out_dx, *out_dy)) {
		*out_focus_pix = pix;
	} else {
		if (in_next_pix != slim_pix_nil) {
			pix = slim_pix_nil;
		} else {
			pix = TFocusHandler_FindViewFirstFocusTarget(self, in_pane, &view_r, in_doc_r, in_dir, slim_true);
		}
		if (pix != slim_pix_nil) {
			*out_focus_pix = pix;
		} else if (self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) {
			*out_focus_pix = slim_pix_nil;
		} else {
			*out_focus_pix = in_cur_pix;
		}
	}
}

static void
TFocusHandler_Behavior_IFrame(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_focus_pane,
							  TBrowserPane *in_iframe_pane, slim_pix in_iframe_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_bool in_search, slim_int *out_dx, slim_int *out_dy)
{
	TRect view_r, iframe_r, dummy;
	slim_int dx, dy, max_dx, max_dy;
	slim_bool fixed, need_wrap, wrapped, ok;
	TRect r, rr;
	TAWSDrawContext dc;	

	need_wrap = wrapped = slim_false;
	if (TFocusHandler_EventTargetRect(self, in_scroll_pane, in_iframe_pix, in_doc_r, &dummy)) {
		SLIM_ASSERT(in_iframe_pane != slim_nil);
		TRect_SetRect(&view_r, in_view_r);
		TFocusHandler_GetMaxIFrameRect(self, in_scroll_pane, in_iframe_pane, &view_r, &iframe_r);
		fixed = TFocusHandler_TargetIsFixedPosition(self, in_scroll_pane, in_iframe_pix);
		if (!fixed) {
			dx = dy = 0;
			switch (in_dir) {
			case SLIM_RIGHT:
				dx = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fX, iframe_r.fWidth,
					view_r.fX, view_r.fWidth, slim_false, slim_true, in_search);
				dy = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_true, in_search);
				if (dy > 0)
					need_wrap = slim_true;
				dy = 0;
				break;
			case SLIM_LEFT:
				dx = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fX, iframe_r.fWidth,
					view_r.fX, view_r.fWidth, slim_false, slim_false, in_search);
				dy = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_false, in_search);
				if (dy < 0)
					need_wrap = slim_true;
				dy = 0;
				break;
			case SLIM_DOWN:
				dy = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_true, in_search);
				break;
			case SLIM_UP:
				dy = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_false, in_search);
				break;
			default:
				break;
			}
			if (!need_wrap) {
				TFocusHandler_ScrolledViewRectX(self, in_doc_r, dx, dy, &view_r);
				goto finish;
			}
		}
	}

	TRect_SetRect(&view_r, in_view_r);
	if (!TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r)) {
		switch (in_dir) {
		case SLIM_RIGHT:
			if (TFocusHandler_ScrolledViewRect(self, in_doc_r, SLIM_DOWN, &view_r)) {
				view_r.fX = 0;
				wrapped = slim_true;
			}
			break;
		case SLIM_LEFT:
			if (TFocusHandler_ScrolledViewRect(self, in_doc_r, SLIM_UP, &view_r)) {
				view_r.fX = SLIM_MAX(in_doc_r->fWidth - in_view_r->fWidth, 0);
				wrapped = slim_true;
			}
			break;
		default:
			break;
		}
	}

finish:
	dx = view_r.fX - in_view_r->fX;
	dy = view_r.fY - in_view_r->fY;
	if (dx != 0 || dy != 0) {
		TBrowserPane_ScrollAmountIntoView(in_scroll_pane, in_focus_pane, slim_nil, &max_dx, &max_dy);
		if (max_dy == 0) {
			dy = 0;
		} else if (max_dy > 0) {
			dy = SLIM_MAX(0, SLIM_MIN(max_dy, dy));
		} else if (max_dy < 0) {
			dy = SLIM_MIN(0, SLIM_MAX(max_dy, dy));
		}
		if (wrapped && dy == 0) {
			dx = 0;
		} else if (need_wrap) {
			/* use dx as is */
		} else if (max_dx == 0) {
			dx = 0;
		} else if (max_dx > 0) {
			dx = SLIM_MAX(0, SLIM_MIN(max_dx, dx));
		} else if (max_dx < 0) {
			dx = SLIM_MIN(0, SLIM_MAX(max_dx, dx));
		}
	}

	if (TBrowserPane_ColumnRendering(in_scroll_pane)) {
		if ((*out_dx > 0 && in_dir == SLIM_RIGHT || *out_dx < 0 && in_dir == SLIM_LEFT || *out_dx == 0) &&
			(*out_dy > 0 && in_dir == SLIM_DOWN || *out_dy < 0 && in_dir == SLIM_UP || *out_dy == 0)) {
			ok = TBrowserPane_GetStickNaviScrollAmount(in_scroll_pane, in_view_r->fX, &dx, in_view_r->fY, &dy, slim_nil);
		} else {
			ok = slim_false;
		}
		if (ok && self->fFlag & SLIM_NF_BRFOCUS_FLAG_DRAW_COLUMN_RECT) {
			TRect_Offset(&r, -in_view_r->fX, -in_view_r->fY);
			TPageLayout_ContentRect(&in_scroll_pane->fPageLayout, &rr);
			TBrowserPane_AWSInvalRect(in_scroll_pane, &rr);
			dc = TBrowserPane_AWSGetDrawContext(in_scroll_pane, &rr);
			if (dc) {
				TBrowserPane_AWSFillRect(in_scroll_pane, dc, &r, SLIM_COLOR_RED);
				TBrowserPane_AWSReleaseDrawContext(in_scroll_pane, dc);
			}
		}
	}

	*out_dx = dx;
	*out_dy = dy;
}

static void
TFocusHandler_Behavior_IFrameDesktop(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_focus_pane,
									 TBrowserPane *in_iframe_pane, slim_pix in_iframe_pix,
									 slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
									 slim_bool in_search, slim_int *out_dx, slim_int *out_dy)
{
	TRect view_r, iframe_r, dummy;
	slim_int dx, dy, max_dx, max_dy;
	slim_bool fixed;

	if (TFocusHandler_EventTargetRect(self, in_scroll_pane, in_iframe_pix, in_doc_r, &dummy)) {
		SLIM_ASSERT(in_iframe_pane != slim_nil);
		TRect_SetRect(&view_r, in_view_r);
		TFocusHandler_GetMaxIFrameRect(self, in_scroll_pane, in_iframe_pane, &view_r, &iframe_r);
		fixed = TFocusHandler_TargetIsFixedPosition(self, in_scroll_pane, in_iframe_pix);
		if (!fixed) {
			dx = dy = 0;
			switch (in_dir) {
			case SLIM_RIGHT:
			case SLIM_LEFT:
				dx = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fX, iframe_r.fWidth,
					view_r.fX, view_r.fWidth, slim_false, in_dir == SLIM_RIGHT, in_search);
				break;
			case SLIM_DOWN:
			case SLIM_UP:
				dy = TFocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, in_dir == SLIM_DOWN, in_search);
				break;
			default:
				break;
			}
			TFocusHandler_ScrolledViewRectX(self, in_doc_r, dx, dy, &view_r);
			goto finish;
		}
	}

	TRect_SetRect(&view_r, in_view_r);
	TFocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);

finish:
	dx = view_r.fX - in_view_r->fX;
	dy = view_r.fY - in_view_r->fY;
	if (dx != 0 || dy != 0) {
		TBrowserPane_ScrollAmountIntoView(in_scroll_pane, in_focus_pane, slim_nil, &max_dx, &max_dy);
		if (max_dy == 0) {
			dy = 0;
		} else if (max_dy > 0) {
			dy = SLIM_MAX(0, SLIM_MIN(max_dy, dy));
		} else if (max_dy < 0) {
			dy = SLIM_MIN(0, SLIM_MAX(max_dy, dy));
		}
		if (max_dx == 0) {
			dx = 0;
		} else if (max_dx > 0) {
			dx = SLIM_MAX(0, SLIM_MIN(max_dx, dx));
		} else if (max_dx < 0) {
			dx = SLIM_MIN(0, SLIM_MAX(max_dx, dx));
		}
	}
	*out_dx = dx;
	*out_dy = dy;
}


static slim_pix
TFocusHandler_HandleJump(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	TRect view_r, doc_r;
	slim_int dx, dy;
	slim_pix focus_cur_pix, scroll_cur_pix, scroll_target_pix, next_pix;

	self->fStateFlag = SLIM_NF_BRFOCUS_STATEFLAG_JUMP;

	if (!TFocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
		&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
		if (out_pane)
			*out_pane = focus_pane;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = focus_pane;

	TFocusHandler_CalcViewDocRect(self, focus_pane, &view_r, &doc_r);
	TFocusHandler_Behavior_Jump(self, focus_pane, focus_cur_pix,
		in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);

	TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
	return next_pix;
}

#ifdef SLIM_CONFIG_CSS_NAV
static TBrowserPane *
TFocusHandler_HandleNavAttributePane(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, slim_pix focus_cur_pix)
{
	slim_pix focus_pix = slim_pix_nil;
	
	TPageDepot *depot;
	TBrowserPane *pane, *target_pane;
	TPageEditor *editor;

	TPageFocusTarget *focus_target;
	TEditorItem_Element *element;

	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TStyleTuple_Object *tuple;
	slim_int dir_style;

	slim_split_ss ss_target;

	SLIM_SPLIT_SS_SET(ss_target, slim_nil, 0);

	pane = in_window->fFocusedPane; 
	depot = TBrowserPane_PageDepot(pane);
	editor = TBrowserPane_PageEditor(pane);
	style_class = TPageEditor_ElementStyleClass(editor);

	switch (in_dir) {
	case SLIM_DOWN:
		dir_style = SLIM_STYLE_NAME_NAV_DOWN;
		break;
	case SLIM_UP:
		dir_style = SLIM_STYLE_NAME_NAV_UP;
		break;
	case SLIM_LEFT:
		dir_style = SLIM_STYLE_NAME_NAV_LEFT;
		break;
	case SLIM_RIGHT:
		dir_style = SLIM_STYLE_NAME_NAV_RIGHT;
		break;
	default:
		return slim_nil;
		break;
	}

	if(focus_cur_pix){
		focus_target = TPageDepot_LocateItem(depot, focus_cur_pix);
		focus_pix = focus_target->uEventTarget.fEditorElement;
		TPageDepot_UnlocateItem(depot, focus_cur_pix);

		element = TPageEditor_LocateItem(editor, focus_pix);
		if (element->fCurrentStyle.fPix) {
			TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
			tuple = TElementStyleReader_FindTuple(&reader, dir_style);
			if (tuple != slim_nil && tuple->fEnum != SLIM_STYLE_ENUM_INHERIT && tuple->fEnum != SLIM_STYLE_ENUM_AUTO) {
				TStyleTuple_PointerPair* p = (TStyleTuple_PointerPair *)tuple;
				if (p->fY.String) {
					slim_char *s = TFixedString_Locate(p->fY.String);
					if (s) {
						SLIM_SPLIT_SS_SET(ss_target, s, slim_strlen(s));
					}
					TFixedString_Unlocate(p->fY.String);
				}
			}
			TElementStyleReader_Unlocate(&reader);
		}
		TPageEditor_UnlocateItem(editor, focus_pix);
	}

	if (ss_target.len == 0) {
		return slim_nil;
	}

	/* find target pane */
	if (slim_strncmp_nocase(ss_target.s, SLIM_T("current"), ss_target.len) == 0) {
		target_pane = pane;
	} else if (slim_strncmp_nocase(ss_target.s, SLIM_T("root"), ss_target.len) == 0) {
		target_pane = in_window->fRootPane; 
	} else {
		TFixedString name;
		name = FixedString_NewCS(ss_target.s);

		target_pane = in_window->fRootPane; 

		target_pane = TBrowserWindow_FindNamedPane(TBrowserPane_BrowserWindow(target_pane), target_pane, name);

		TFixedString_Delete(name);
	}

	return target_pane;
}

static slim_pix
TFocusHandler_HandleNavAttribute(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane * in_pane, slim_int in_dir, slim_pix focus_cur_pix)
{
	slim_pix out_pix = slim_pix_nil, focus_pix = slim_pix_nil;
	
	TPageOutline *outline;
	TPageDepot *depot;
	TBrowserPane *pane;
	TPageEditor *editor;

	TPageFocusTarget *focus_target;
	TEditorItem_Element *element;
	TOutlineItem_Element *ol_elem;

	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TStyleTuple_Object *tuple;
	slim_int dir_style;

	slim_pix tree_pix = slim_pix_nil, list_pix, info_pix;
	slim_split_ss ss;

	SLIM_SPLIT_SS_SET(ss, slim_nil, 0);

	outline = TBrowserPane_PageOutline((in_window)->fFocusedPane);
	pane = in_window->fFocusedPane; 
	depot = TBrowserPane_PageDepot(pane);
	editor = TBrowserPane_PageEditor(pane);
	style_class = TPageEditor_ElementStyleClass(editor);

	switch (in_dir) {
	case SLIM_DOWN:
		dir_style = SLIM_STYLE_NAME_NAV_DOWN;
		break;
	case SLIM_UP:
		dir_style = SLIM_STYLE_NAME_NAV_UP;
		break;
	case SLIM_LEFT:
		dir_style = SLIM_STYLE_NAME_NAV_LEFT;
		break;
	case SLIM_RIGHT:
		dir_style = SLIM_STYLE_NAME_NAV_RIGHT;
		break;
	default:
		return slim_pix_nil;
		break;
	}

	if(focus_cur_pix){
		focus_target = TPageDepot_LocateItem(depot, focus_cur_pix);
		focus_pix = focus_target->uEventTarget.fEditorElement;
		TPageDepot_UnlocateItem(depot, focus_cur_pix);

		element = TPageEditor_LocateItem(editor, focus_pix);
		if (element->fCurrentStyle.fPix) {
			TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
			tuple = TElementStyleReader_FindTuple(&reader, dir_style);
			if (tuple != slim_nil && tuple->fEnum != SLIM_STYLE_ENUM_INHERIT && tuple->fEnum != SLIM_STYLE_ENUM_AUTO) {
				TStyleTuple_PointerPair* p = (TStyleTuple_PointerPair *)tuple;
				if (p->fX.String) {
					slim_char *s = TFixedString_Locate(p->fX.String);
					if (s) {
						SLIM_SPLIT_SS_SET(ss, s, slim_strlen(s));
					}
					TFixedString_Unlocate(p->fX.String);
				}
			}
			TElementStyleReader_Unlocate(&reader);
		}
		TPageEditor_UnlocateItem(editor, focus_pix);
	}

	if (ss.len == 0) {
		return slim_pix_nil;
	}

	outline = TBrowserPane_PageOutline(in_pane);
	pane = in_pane; 
	depot = TBrowserPane_PageDepot(in_pane);
	editor = TBrowserPane_PageEditor(in_pane);

	list_pix = TPageOutline_FindNamedElemCSListBySS(outline, &ss);
	if (list_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	info_pix = slim_pix_nil;
	info_pix = TPageOutline_FindGroupedElemInfo(outline, list_pix, slim_true /* case sensitive */,
		info_pix, SLIM_OLGREL_SRC_ID, SLIM_FLAG_NONE, &tree_pix);
	if (tree_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	ol_elem = TPageOutline_LocateItem(outline, tree_pix);
	if (ol_elem->fEditorElement != slim_pix_nil) {
		element = TPageEditor_LocateItem(editor, ol_elem->fEditorElement);
		out_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, ol_elem->fEditorElement);
	}
	TPageOutline_UnlocateItem(outline, tree_pix);

	return out_pix;
}
#endif /* SLIM_CONFIG_CSS_NAV */

static slim_pix
TFocusHandler_HandleSearch(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	TRect view_r, doc_r;
	slim_int dx, dy, max_dx, max_dy;
	slim_pix focus_cur_pix, scroll_cur_pix, scroll_target_pix, next_pix, base_pix, pend_pix;
#ifdef SLIM_CONFIG_CSS_NAV
	slim_pix nav_pix = slim_pix_nil;
	TBrowserPane *target_pane = slim_nil;
#endif /* SLIM_CONFIG_CSS_NAV */

	switch (in_dir) {
	case SLIM_DOWN:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL    |
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_UP:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL  |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_LEFT:
		self->fStateFlag = SLIM_NF_BRFOCUS_STATEFLAG_FORWARD_NOSCROLL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_RIGHT:
		self->fStateFlag = SLIM_NF_BRFOCUS_STATEFLAG_BACKWARD_NOSCROLL;
		break;
	}

	if (!TFocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
		&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
		if (out_pane)
			*out_pane = focus_pane;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = focus_pane;

#ifdef SLIM_CONFIG_CSS_NAV
	if (focus_cur_pix) {
		target_pane = TFocusHandler_HandleNavAttributePane(self, in_window, in_dir, focus_cur_pix);
		if (target_pane && target_pane != focus_pane) {
			nav_pix = TFocusHandler_HandleNavAttribute(self, in_window, target_pane, in_dir, focus_cur_pix);
			if (nav_pix) {
				TBrowser_SetFocus(target_pane->fClass->fBrowser, target_pane->fBrowserWindow, target_pane, slim_pix_nil, 0, 0);

				if (!TFocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
					&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
					if (out_pane)
						*out_pane = focus_pane;
					return slim_pix_nil;
				}
				if (out_pane)
					*out_pane = focus_pane;
			}
		} else {
			nav_pix = TFocusHandler_HandleNavAttribute(self, in_window, focus_pane, in_dir, focus_cur_pix);
		}
	} else {
		nav_pix = slim_pix_nil;
	}
#endif /* SLIM_CONFIG_CSS_NAV */

	if (TFocusHandler_CalcViewDocRect(self, scroll_pane, &view_r, &doc_r) && focus_pane == scroll_pane) {
		base_pix = scroll_cur_pix;
		if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) && base_pix == slim_pix_nil)
			base_pix = focus_pane->fLastFocusedEventTarget;
#ifdef SLIM_CONFIG_CSS_NAV
		TFocusHandler_Behavior_Search(self, scroll_pane, base_pix, nav_pix,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#else /* SLIM_CONFIG_CSS_NAV */
		TFocusHandler_Behavior_Search(self, scroll_pane, base_pix, slim_pix_nil,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#endif /* SLIM_CONFIG_CSS_NAV */
		if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) &&
			!TFocusHandler_EventTargetIsInView(self, scroll_pane, next_pix, dx, dy)) {
			pend_pix = next_pix;
			next_pix = slim_pix_nil;
		} else {
			pend_pix = slim_pix_nil;
		}
		if (next_pix != scroll_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window)) {
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, dx, dy);
		} else if (dx != 0 || dy != 0) {
			TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
		}
		if (pend_pix != slim_pix_nil)
			focus_pane->fLastFocusedEventTarget = pend_pix;
	} else {
		if (focus_pane == scroll_pane) {
			next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
		} else {
			TFocusHandler_Behavior_IFrame(self, scroll_pane, focus_pane,
				scroll_target_pane, scroll_target_pix, in_dir, &view_r, &doc_r, slim_true, &dx, &dy);
			if (dx != 0 || dy != 0)
				TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
			TBrowserPane_ScrollAmountIntoView(scroll_pane, focus_pane, slim_nil, &max_dx, &max_dy);
			if ((in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT) && max_dy != 0) {
				next_pix = focus_cur_pix;	/* need to wrap; inhibit scrolling and moving focus in focused pane  */
			} else {
				if (TFocusHandler_CalcViewDocRect(self, focus_pane, &view_r, &doc_r)) {
#ifdef SLIM_CONFIG_CSS_NAV
					TFocusHandler_Behavior_Search(self, focus_pane, focus_cur_pix, nav_pix,
						in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#else /* SLIM_CONFIG_CSS_NAV */
					TFocusHandler_Behavior_Search(self, focus_pane, focus_cur_pix, slim_pix_nil,
						in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#endif /* SLIM_CONFIG_CSS_NAV */
					if (dx != 0 || dy != 0)
						next_pix = focus_cur_pix;	/* inhibit scrolling in focused pane */
				} else {
					next_pix = focus_cur_pix;	/* inhibit scrolling in focused pane */
				}
			}
		}
		if (next_pix != focus_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window))
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
	}

	if (TBrowserPane_ColumnRendering(focus_pane)) {
		/*
		 * When the next focus item is out of screen and will come in
		 * with next scroll, scroll amount adjusting sometimes causes
		 * a problem that focus disappears even if current focus item
		 * exists in screen because of short of scroll amount.
		 * To avoid this, check focus item after scroll. 
		 */
		TFocusMoveInfo cur_info, prev_info;

		TBrowser_FocusMoveInfo(self->fBrowser, in_window, &cur_info, 0, 0);
		TBrowser_FocusMoveInfoByTarget(self->fBrowser, in_window, &prev_info, focus_cur_pix, 0, 0);
		if (!TFocusMoveInfo_IsFocusedTargetViewable(&cur_info) &&
			TFocusMoveInfo_IsFocusedTargetViewable(&prev_info)) {
			next_pix = focus_cur_pix;
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
		}
	}

	return next_pix;
}

static slim_pix
TFocusHandler_HandleSearchDesktop(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	TRect view_r, doc_r;
	slim_int dx, dy;
	slim_pix focus_cur_pix, scroll_cur_pix, scroll_target_pix, next_pix;

	switch (in_dir) {
	case SLIM_DOWN:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL    |
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_UP:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL  |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_LEFT:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL    |
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_RIGHT:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL   |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	}

	if (!TFocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
		&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
		if (out_pane)
			*out_pane = focus_pane;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = focus_pane;

	if (TFocusHandler_CalcViewDocRect(self, scroll_pane, &view_r, &doc_r) && focus_pane == scroll_pane) {
		TFocusHandler_Behavior_SearchDesktop(self, scroll_pane, scroll_cur_pix, slim_pix_nil,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
		if (next_pix != scroll_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window)) {
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, dx, dy);
		} else if (dx != 0 || dy != 0) {
			TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
		}
	} else {
		if (focus_pane == scroll_pane) {
			next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
		} else {
			TFocusHandler_Behavior_IFrameDesktop(self, scroll_pane, focus_pane,
				scroll_target_pane, scroll_target_pix, in_dir, &view_r, &doc_r, slim_true, &dx, &dy);
			if (dx != 0 || dy != 0)
				TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
			if (TFocusHandler_CalcViewDocRect(self, focus_pane, &view_r, &doc_r)) {
				TFocusHandler_Behavior_SearchDesktop(self, focus_pane, focus_cur_pix, slim_pix_nil,
					in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
				if (dx != 0 || dy != 0)
					next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
			} else {
				next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
			}
		}
		if (next_pix != focus_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window))
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
	}
	return next_pix;
}

static slim_pix
TFocusHandler_HandleScroll(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	TRect view_r, doc_r;
	slim_int dx, dy, max_dx, max_dy;
	slim_pix focus_cur_pix, scroll_cur_pix, scroll_target_pix, next_pix;

	switch (in_dir) {
	case SLIM_DOWN:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL    |
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_UP:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL  |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_LEFT:
		self->fStateFlag = SLIM_NF_BRFOCUS_STATEFLAG_FORWARD_NOSCROLL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_RIGHT:
		self->fStateFlag = SLIM_NF_BRFOCUS_STATEFLAG_BACKWARD_NOSCROLL;
		break;
	}

	if (!TFocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
		&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
		if (out_pane)
			*out_pane = focus_pane;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = focus_pane;

	if (TFocusHandler_CalcViewDocRect(self, scroll_pane, &view_r, &doc_r) && focus_pane == scroll_pane) {
		TFocusHandler_Behavior_Scroll(self, scroll_pane, scroll_cur_pix, slim_pix_nil,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
		if (next_pix != scroll_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window)) {
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, dx, dy);
		} else if (dx != 0 || dy != 0) {
			TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
		}
	} else {
		if (focus_pane == scroll_pane) {
			next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
		} else {
			TFocusHandler_Behavior_IFrame(self, scroll_pane, focus_pane,
				scroll_target_pane, scroll_target_pix, in_dir, &view_r, &doc_r, slim_false, &dx, &dy);
			if (dx != 0 || dy != 0)
				TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
			if (focus_cur_pix != slim_pix_nil) {
				next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
			} else {
				TBrowserPane_ScrollAmountIntoView(scroll_pane, focus_pane, slim_nil, &max_dx, &max_dy);
				if (max_dx != 0 || max_dy != 0) {
					next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
				} else if (TFocusHandler_CalcViewDocRect(self, focus_pane, &view_r, &doc_r)) {
					next_pix = TFocusHandler_FindViewFirstFocusTarget(self, focus_pane, &view_r, &doc_r, in_dir, slim_true);
				} else {
					next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
				}
			}
		}
		if (next_pix != focus_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window))
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
	}
	return next_pix;
}

static slim_pix
TFocusHandler_HandleScrollDesktop(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	TRect view_r, doc_r;
	slim_int dx, dy;
	slim_pix focus_cur_pix, scroll_cur_pix, scroll_target_pix, next_pix;

	switch (in_dir) {
	case SLIM_DOWN:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL    |
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_UP:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL  |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	case SLIM_LEFT:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL    |
			SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_RIGHT:
		self->fStateFlag =
			SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL   |
			SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL |
			SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL;
		break;
	}

	if (!TFocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
		&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
		if (out_pane)
			*out_pane = focus_pane;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = focus_pane;

	if (TFocusHandler_CalcViewDocRect(self, scroll_pane, &view_r, &doc_r) && focus_pane == scroll_pane) {
		TFocusHandler_Behavior_ScrollDesktop(self, scroll_pane, scroll_cur_pix, slim_pix_nil,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
		if (next_pix != scroll_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window)) {
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, dx, dy);
		} else if (dx != 0 || dy != 0) {
			TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
		}
	} else {
		if (focus_pane == scroll_pane) {
			next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
		} else {
			TFocusHandler_Behavior_IFrameDesktop(self, scroll_pane, focus_pane,
				scroll_target_pane, scroll_target_pix, in_dir, &view_r, &doc_r, slim_false, &dx, &dy);
			if (dx != 0 || dy != 0)
				TFocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
			if (focus_cur_pix != slim_pix_nil) {
				next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
			} else if (TFocusHandler_CalcViewDocRect(self, focus_pane, &view_r, &doc_r)) {
				next_pix = TFocusHandler_FindViewFirstFocusTarget(self, focus_pane, &view_r, &doc_r, in_dir, slim_true);
			} else {
				next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
			}
		}
		if (next_pix != focus_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window))
			TFocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
	}
	return next_pix;
}

/* API */

SLIM_API void
TFocusHandler_Initialize(TFocusHandler *self, TBrowser *in_browser)
{
	self->fBrowser = in_browser;
	self->fCustomFocusHandlerProc = slim_nil;
	self->fType = SLIM_NF_BRFOCUS_TYPE_SEARCH_4WAY;
	self->fFlag = SLIM_FLAG_NONE;
	self->fStateFlag = SLIM_FLAG_NONE;
	self->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X] = 50;
	self->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y] = 50;
	self->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_X] = SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT;
	self->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y] = SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT;
	self->fAdjustScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X] = 0;
	self->fAdjustScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y] = 0;
	self->fAdjustScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_X] = SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL;
	self->fAdjustScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y] = SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL;
}

SLIM_API void
TFocusHandler_Finalize(TFocusHandler *self)
{
	;
}

SLIM_API void
TFocusHandler_SetBasicScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int in_value, slim_int in_unit)
{
	self->fBasicScrollAmount[in_coord] = in_value;
	self->fBasicScrollUnit[in_coord] = in_unit;
}

SLIM_API slim_int
TFocusHandler_BasicScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int *out_unit)
{
	if (out_unit)
		*out_unit = self->fBasicScrollUnit[in_coord];
	return self->fBasicScrollAmount[in_coord];
}


SLIM_API void
TFocusHandler_SetAdjustScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int in_value, slim_int in_unit)
{
	self->fAdjustScrollAmount[in_coord] = in_value;
	self->fAdjustScrollUnit[in_coord] = in_unit;
}

SLIM_API slim_int
TFocusHandler_AdjustScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int *out_unit)
{
	if (out_unit)
		*out_unit = self->fAdjustScrollUnit[in_coord];
	return self->fAdjustScrollAmount[in_coord];
}

SLIM_API slim_pix
TBrowser_WindowMoveFocus(TBrowser *self, TBrowserWindow *in_window, TFocusHandler *in_handler,
						 slim_int in_dir, TBrowserPane **out_pane)
{
	slim_int type;
	slim_pix pix;

	if (out_pane)
		*out_pane = slim_nil;
	if (!in_window)
		return slim_pix_nil;
	if (!in_handler)
		return TBrowser_WindowMoveFocus_Default(self, in_window, in_dir, out_pane);	/* default action */
	SLIM_ASSERT(self == in_handler->fBrowser);

	type = in_handler->fType;
	if (TFocusHandler_IsSelectImageMode(in_handler, in_window, slim_nil) && type < SLIM_NF_BRFOCUS_TYPES) {
		type = SLIM_NF_BRFOCUS_TYPE_JUMP;	/* Ugh!: */
	}
	switch (type) {
	case SLIM_NF_BRFOCUS_TYPE_JUMP:
		pix = TFocusHandler_HandleJump(in_handler, in_window, in_dir, out_pane);
		break;
	case SLIM_NF_BRFOCUS_TYPE_SCROLL:
		pix = TFocusHandler_HandleScroll(in_handler, in_window, in_dir, out_pane);
		break;
	case SLIM_NF_BRFOCUS_TYPE_SCROLL_DESKTOP:
		pix = TFocusHandler_HandleScrollDesktop(in_handler, in_window, in_dir, out_pane);
		break;
	case SLIM_NF_BRFOCUS_TYPE_SEARCH_2WAY:
		if (in_dir == SLIM_DOWN)
			in_dir = SLIM_RIGHT;
		else if (in_dir == SLIM_UP)
			in_dir = SLIM_LEFT;
		/* fall through */
	case SLIM_NF_BRFOCUS_TYPE_SEARCH_4WAY:
		pix = TFocusHandler_HandleSearch(in_handler, in_window, in_dir, out_pane);
		break;
	case SLIM_NF_BRFOCUS_TYPE_SEARCH_DESKTOP:
		pix = TFocusHandler_HandleSearchDesktop(in_handler, in_window, in_dir, out_pane);
		break;
	default:
		if (type >= SLIM_NF_BRFOCUS_TYPE_CUSTOM && in_handler->fCustomFocusHandlerProc) {
			pix = (*in_handler->fCustomFocusHandlerProc)(in_handler, in_window, in_dir, out_pane);
		} else if (TBrowserWindow_FocusedPane(in_window)) {
			if (out_pane)
				*out_pane = TBrowserWindow_FocusedPane(in_window);
			pix = TBrowserWindow_FocusedTarget(in_window);
		} else {
			pix = slim_pix_nil;
		}
		break;
	}

	in_handler->fStateFlag = SLIM_FLAG_NONE;
	return pix;
}
