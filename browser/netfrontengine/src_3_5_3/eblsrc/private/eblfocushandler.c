/*
	eblutil_focushandler.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "eblfocushandler.h"

#include <slim/private/libwww.h>
#include <slim/libwww.h>
#include <slim/libnf.h>

#define NF_FOCUSHNDR_FLAG_NONE		0x00000000
#define NF_FOCUSHNDR_FLAG_UP		0x00000001
#define NF_FOCUSHNDR_FLAG_DOWN		0x00000002
#define NF_FOCUSHNDR_FLAG_LEFT		0x00000004
#define NF_FOCUSHNDR_FLAG_RIGHT		0x00000008


void
EBLUtil_FocusHandler_SetFocus(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane,
					   slim_pix in_target_pix, slim_int in_dx, slim_int in_dy)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	TPageInput_Common *page_input;
	TAWSControl control = slim_nil;
	slim_pix input_pix, element_pix;
	slim_bool flag, change;

	flag = SLIM_FLAG_NONE;
	if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_ENTER_CONTROL) &&
		in_window != slim_nil && in_pane != slim_nil && in_target_pix != slim_pix_nil) {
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
				page_input = TPageDepot_LocateItem(depot, input_pix);
				if (!(page_input->fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED)) {
					switch (page_input->fInputType) {
					case SLIM_PAGEINPUT_TEXT:
					case SLIM_PAGEINPUT_PASSWORD:
					case SLIM_PAGEINPUT_TEXTAREA:
					case SLIM_PAGEINPUT_FILE:
						flag |= SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT;
						TBrowserPane_AWSEnterControlEdit(in_pane, control);
						break;
					}
				}
				TPageDepot_UnlocateItem(depot, input_pix);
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

slim_bool
EBLUtil_FocusHandler_TargetIsFixedPosition(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TPageEventTarget *evt;
	slim_bool fixed;

	if (!in_pix)
		return slim_false;
	evt = TPageDepot_LocateItem(&in_pane->fPageDepot, in_pix);
	fixed = evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FIXED_POSITION;
	TPageDepot_UnlocateItem(&in_pane->fPageDepot, in_pix);
	return fixed;
}


slim_pix
EBLUtil_FocusHandler_NeighborTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix, slim_int in_dir)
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

	found = slim_false;
	while (pix != slim_pix_nil) {
		evt = TPageDepot_LocateItem(depot, pix);
		next_pix = evt->fNeighbor[in_dir];
		if ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt))
			found = slim_true;
		TPageDepot_UnlocateItem(depot, pix);
		if (found)
			break;
		pix = next_pix;
	}
	return pix;
}

slim_pix
EBLUtil_FocusHandler_FindDocFirstFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, TRect *in_doc, slim_int in_dir)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	TRect cur;
	slim_int dir;
	slim_pix pix = slim_pix_nil;
	slim_pix next_pix, found_pix;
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
	}

	found_pix = slim_pix_nil;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur, &evt->fBoundRect);
		next_pix = evt->fNeighbor[dir];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt);
		TPageDepot_UnlocateItem(depot, pix);
		if (ok && TRect_IntersectRect(&cur, in_doc, slim_nil)) {
			found_pix = pix;
			break;
		}
		pix = next_pix;
	}
	return found_pix;
}



slim_pix
EBLUtil_FocusHandler_FindViewFirstFocusTarget(TFocusHandler *self, TBrowserPane *in_pane,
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

	pix = EBLUtil_FocusHandler_FindDocFirstFocusTarget(self, in_pane, in_doc, in_dir);
	found_pix = slim_pix_nil;
	coverage_numer = -1;
	coverage_denom = 1;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur, &evt->fBoundRect);
		next_pix = evt->fNeighbor[dir];
		ok = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP)
			&& TPageDepot_IsFocusTargetVisible(depot, (TPageFocusTarget *)evt);
		TPageDepot_UnlocateItem(depot, pix);
		if (!ok || !TRect_IntersectRect(&cur, in_doc, &cur)) {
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

slim_bool
EBLUtil_FocusHandler_EventTargetRect(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix, TRect *out_r)
{
	TPageDepot *depot;
	TPageFocusTarget *target;
	slim_bool ok;

	if (in_target_pix == slim_pix_nil)
		return slim_false;
	depot = &in_pane->fPageDepot;
	if (!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return slim_false;

	target = TPageDepot_LocateItem(depot, in_target_pix);
	ok = TPageDepot_FocusTargetBoxRect(depot, in_target_pix, target, out_r);
	TPageDepot_UnlocateItem(depot, in_target_pix);
	return ok;
}


void
EBLUtil_FocusHandler_TargetExInfo(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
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


slim_bool
EBLUtil_FocusHandler_DetermineClearFocus(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
								  TRect *in_view, slim_int in_dir)
{
	TRect target;

	if (in_target_pix == slim_pix_nil)
		return slim_false;
	if (!EBLUtil_FocusHandler_EventTargetRect(self, in_pane, in_target_pix, &target))
		return slim_true;
	if (!(self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR))
		return slim_false;
	if (target.fY + target.fHeight <= in_view->fY || target.fY >= in_view->fY + in_view->fHeight)
		return slim_true;
	if (target.fX + target.fWidth <= in_view->fX || target.fX >= in_view->fX + in_view->fWidth)
		return slim_true;
	return slim_false;
}




slim_pix
EBLUtil_FocusHandler_FindNextFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix *inout_target_pix,
								  TRect *in_view, TRect *in_doc, slim_int in_dir,
								  slim_bool in_cyclic, slim_bool in_search, TRect *out_next_r)
{
	slim_pix pix, cand_pix;
	TRect cand, next, cur;
	slim_int taborder, dir, d, dx, dy;
	slim_int cur_left, cand_left, next_left, cur_baseline, cand_baseline, next_baseline;
	slim_bool alt, done_1st_search, ok, ok2;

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
		cand_pix = EBLUtil_FocusHandler_FindViewFirstFocusTarget(self, in_pane, in_view, in_doc, in_dir, slim_false);
		if (cand_pix != slim_pix_nil) {
			EBLUtil_FocusHandler_EventTargetRect(self, in_pane, cand_pix, &cand);
			EBLUtil_FocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
		}
	} else {
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, pix, &cur);
		EBLUtil_FocusHandler_TargetExInfo(self, in_pane, pix, &cand, &cur_left, &cur_baseline);
		cand_pix = EBLUtil_FocusHandler_NeighborTarget(self, in_pane, pix, dir);
		for (;;) {
			if (cand_pix == slim_pix_nil)
				break;
			EBLUtil_FocusHandler_EventTargetRect(self, in_pane, cand_pix, &cand);
			EBLUtil_FocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
			pix = EBLUtil_FocusHandler_NeighborTarget(self, in_pane, cand_pix, dir);
			dy = (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
				? (cand_baseline - cur_baseline) : (cand.fY - cur.fY);
			ok = slim_false;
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
				if (pix == slim_pix_nil || TRect_IntersectRect(&cand, in_doc, slim_nil))
					ok = slim_true;
				break;
			}
			if (ok &&
				(!EBLUtil_FocusHandler_TargetIsFixedPosition(self, in_pane, cand_pix) ||
				 TRect_IntersectRect(&cand, in_view, slim_nil)))
				break;
			cand_pix = pix;
		}
		if (cand_pix == slim_pix_nil && in_cyclic) {
			cand_pix = EBLUtil_FocusHandler_FindDocFirstFocusTarget(self, in_pane, in_doc, in_dir);
			if (cand_pix != slim_pix_nil) {
				EBLUtil_FocusHandler_EventTargetRect(self, in_pane, cand_pix, &cand);
				EBLUtil_FocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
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
		if (EBLUtil_FocusHandler_DetermineClearFocus(self, in_pane, *inout_target_pix, in_view, in_dir)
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
		cand_pix = EBLUtil_FocusHandler_NeighborTarget(self, in_pane, cand_pix, dir);
		if (cand_pix == slim_pix_nil)
			break;
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, cand_pix, &cand);
		EBLUtil_FocusHandler_TargetExInfo(self, in_pane, cand_pix, &cand, &cand_left, &cand_baseline);
	}

	EBLUtil_FocusHandler_EventTargetRect(self, in_pane, pix, out_next_r);
	return pix;
}




slim_bool
EBLUtil_FocusHandler_IsSelectImageMode(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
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

void
EBLUtil_FocusHandler_DeterminePaneToHandle(TFocusHandler *self, TBrowserPane *in_pane, TBrowserPane **out_focus_pane,
									TBrowserPane **out_scroll_pane, TBrowserPane **out_scroll_target_pane,
									slim_pix *out_scroll_target_pix)
{
	TBrowserPane *pane, *sel_pane, *focus_pane, *scroll_pane, *scroll_target_pane, *frame_pane;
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
	pane = focus_pane = scroll_pane = in_pane;
	scroll_target_pane = frame_pane = slim_nil;
	target_pix = frame_evt_pix = slim_pix_nil;
	for (;;) {
		if (!TBrowserPane_IsStarted(pane) || (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
			scroll_target_pane = slim_nil;
			target_pix = slim_pix_nil;
			if (pane->fParent == slim_nil || pane == sel_pane) {
				focus_pane = scroll_pane = slim_nil;
				break;
			}
			pane = focus_pane = scroll_pane = pane->fParent;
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
			if (pane->fParent == slim_nil || pane == sel_pane)
				break;
			frame_pane = pane;
			frame_evt_pix = slim_pix_nil;
			outline_pix = pane->fFramePix;
			pane = pane->fParent;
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

slim_int
EBLUtil_FocusHandler_ScrollAmountForNextTarget(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										slim_int in_view_pos, slim_int in_view_len,
										slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_adjust)
{
	slim_int i, d1, d2, db, da;
	
	db = 0;
	da = 0;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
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

slim_int
EBLUtil_FocusHandler_ScrollAmountForCurrentTarget(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										   slim_int in_view_pos, slim_int in_view_len,
										   slim_bool in_is_y, slim_bool in_is_positive)
{
	slim_int i, d1, d2, db, da;
	
	db = 0;
	da = 0;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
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


slim_bool
EBLUtil_FocusHandler_GetProfile(TFocusHandler *self, TBrowserWindow *in_window,
						 TBrowserPane **out_focus_pane, slim_pix *out_focus_cur_pix,
						 TBrowserPane **out_scroll_pane, slim_pix *out_scroll_cur_pix,
						 TBrowserPane **out_scroll_target_pane, slim_pix *out_scroll_target_pix)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	slim_pix scroll_target_pix;

	*out_focus_pane = *out_scroll_pane = *out_scroll_target_pane = slim_nil;

	EBLUtil_FocusHandler_DeterminePaneToHandle(self, TBrowserWindow_FocusedPane(in_window),
		&focus_pane, &scroll_pane, &scroll_target_pane, &scroll_target_pix);

	if (focus_pane == slim_nil || !TBrowserPane_IsStarted(focus_pane))
		return slim_false;
	if (scroll_pane == slim_nil || !TBrowserPane_IsStarted(scroll_pane))
		return slim_false;

	*out_focus_pane = focus_pane;
	if (EBLUtil_FocusHandler_IsSelectImageMode(self, in_window, focus_pane)) {
		*out_focus_cur_pix = focus_pane->fPageDepot.fSelectedImageEntry;
	} else {
		*out_focus_cur_pix = focus_pane->fFocusedEventTarget;
	}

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

slim_bool
EBLUtil_FocusHandler_CalcViewDocRect(TFocusHandler *self, TBrowserPane *in_pane,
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


slim_bool
EBLUtil_FocusHandler_EventTargetIsInView(TFocusHandler *self, TBrowserPane *in_pane,
								  slim_pix in_target_pix, slim_int in_dx, slim_int in_dy)
{
	TBrowserPane *pane, *sel_pane;
	TPageFocusTarget *focus_target;
	TPageDepot *depot;
	TPageLayout *layout;
	TRect r, vr, tr;
	slim_int left, top, total_dx, total_dy, dx, dy;
	slim_bool viewable;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	TRect_SetXYWH(&r, 0, 0, 0, 0);
#endif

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

	for (;;) {
		if (!TBrowserPane_IsStarted(pane) || (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE))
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



void
EBLUtil_FocusHandler_GetMaxIFrameRect(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_iframe_pane,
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


slim_int
EBLUtil_FocusHandler_ScrollAmountForIFrame(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
									slim_int in_view_pos, slim_int in_view_len,
									slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_search)
{
	slim_int i, db, d1, d2, d;
	
	db = 0;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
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


slim_bool
EBLUtil_FocusHandler_ScrolledViewRectX(TFocusHandler *self, TRect *in_doc, slim_int in_dx, slim_int in_dy,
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

slim_bool
EBLUtil_FocusHandler_ScrolledViewRect(TFocusHandler *self, TRect *in_doc, slim_int in_dir, TRect *inout_view)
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
		{
			dx = 0;
		}	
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
		{
			dx = 0;
		}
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
		{
			dy = 0;
		}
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
		{
			dy = 0;
		}
		break;
	}
	return EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc, dx, dy, inout_view);
}



void
EBLUtil_FocusHandler_Behavior_IFrame(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_focus_pane,
							  TBrowserPane *in_iframe_pane, slim_pix in_iframe_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_bool in_search, slim_int *out_dx, slim_int *out_dy)
{
	TRect view_r, iframe_r, dummy;
	slim_int dx, dy, max_dx, max_dy;
	slim_bool fixed, need_wrap, wrapped;

	need_wrap = wrapped = slim_false;
	if (EBLUtil_FocusHandler_EventTargetRect(self, in_scroll_pane, in_iframe_pix, &dummy)) {
		SLIM_ASSERT(in_iframe_pane != slim_nil);
		TRect_SetRect(&view_r, in_view_r);
		EBLUtil_FocusHandler_GetMaxIFrameRect(self, in_scroll_pane, in_iframe_pane, &view_r, &iframe_r);
		fixed = EBLUtil_FocusHandler_TargetIsFixedPosition(self, in_scroll_pane, in_iframe_pix);
		if (!fixed) {
			dx = dy = 0;
			switch (in_dir) {
			case SLIM_RIGHT:
				dx = EBLUtil_FocusHandler_ScrollAmountForIFrame(self, iframe_r.fX, iframe_r.fWidth,
					view_r.fX, view_r.fWidth, slim_false, slim_true, in_search);
				dy = EBLUtil_FocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_true, in_search);
				if (dy > 0)
					need_wrap = slim_true;
				dy = 0;
				break;
			case SLIM_LEFT:
				dx = EBLUtil_FocusHandler_ScrollAmountForIFrame(self, iframe_r.fX, iframe_r.fWidth,
					view_r.fX, view_r.fWidth, slim_false, slim_false, in_search);
				dy = EBLUtil_FocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_false, in_search);
				if (dy < 0)
					need_wrap = slim_true;
				dy = 0;
				break;
			case SLIM_DOWN:
				dy = EBLUtil_FocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_true, in_search);
				break;
			case SLIM_UP:
				dy = EBLUtil_FocusHandler_ScrollAmountForIFrame(self, iframe_r.fY, iframe_r.fHeight,
					view_r.fY, view_r.fHeight, slim_true, slim_false, in_search);
				break;
			default:
				break;
			}
			if (!need_wrap) {
				EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, dx, dy, &view_r);
				goto finish;
			}
		}
	}

	TRect_SetRect(&view_r, in_view_r);
	if (!EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r)) {
		switch (in_dir) {
		case SLIM_RIGHT:
			if (EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, SLIM_DOWN, &view_r)) {
				view_r.fX = 0;
				wrapped = slim_true;
			}
			break;
		case SLIM_LEFT:
			if (EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, SLIM_UP, &view_r)) {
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
	*out_dx = dx;
	*out_dy = dy;
}


TBrowserPane *
EBLUtil_RootIFrame(TBrowserWindow *self, TBrowserPane *in_pane)
{
	TBrowserPane *root_pane, *iframe_pane;

	root_pane = self->fRootPane;
	if (!in_pane)
		return root_pane;
	iframe_pane = in_pane;
	while (iframe_pane != root_pane) {
		if (iframe_pane->fPaneFlag & SLIM_PANE_IFRAMEROOT)
			break;
		iframe_pane = iframe_pane->fParent;
	}
	return iframe_pane;
}


TBrowserPane *
EBLUtil_SearchNextFrame(TBrowserWindow *self, 
					   TBrowserPane *in_pane, 
					   slim_bool in_ignore_iframe, 
					   slim_int in_dir,
					   TRect *inout_target_rect)
{
	slim_int  cx, cy, cand_d, dx, dy;
	TBrowserPane *root_pane, *start_pane, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool found;
	TRect cur_r, src_r, target_r;
	TBrowserPane *cand = slim_nil;

	cand_d = SLIM_INT_MAX;

	TPLPlate_GetContentRect((TPLPlate)in_pane->fAWSPane, &src_r);
	
	TRect_SetRect(&target_r, inout_target_rect);
	cx = target_r.fX + target_r.fWidth / 2;
	cy = target_r.fY + target_r.fHeight / 2;
	
	start_pane = (in_pane != slim_nil ? in_pane : self->fFocusedPane);
	root_pane = in_ignore_iframe ? EBLUtil_RootIFrame(self, start_pane) : TBrowserWindow_RootPane(self);
	if (start_pane == slim_nil)
		start_pane = root_pane;

	TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
	
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	found = slim_false;
	for (;;) 
	{
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT))
			{
			    TBrowserPaneTraverse_SkipDescendants(&trav); 
			} 
			else if (!(pane->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT | SLIM_PANE_FRAMESET_NEST)) &&
						pane != in_pane && !(pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) 
			{
				TPLPlate_GetContentRect((TPLPlate)pane->fAWSPane, &cur_r);
#ifdef STB_PATCHES_Bug773
			if ((cur_r.fHeight > 0) && (cur_r.fWidth > 0))
			{
#endif
				switch (in_dir) 
				{
					case SLIM_UP:
					if (cur_r.fY + cur_r.fHeight > src_r.fY) 
					{
						continue;
					}
					break;
					
					case SLIM_DOWN:
					if (cur_r.fY < src_r.fY + src_r.fHeight) 
					{
						continue;
					}
					break;
					
					case SLIM_LEFT:
					if (cur_r.fX + cur_r.fWidth > src_r.fX) 
					{
						continue;
					}
					break;
					
					case SLIM_RIGHT:
					if (cur_r.fX < src_r.fX + src_r.fWidth) 
					{
						continue;
					}
					break;
				
					default:
					SLIM_ASSERT(slim_false);
					break;
				}
								
				if (!TRect_IsEmpty(&cur_r)) 
				{
					dx = 0;
					dx = SLIM_MAX(dx, cx - (cur_r.fX + cur_r.fWidth));
					dx = SLIM_MAX(dx, cur_r.fX - cx);
					dy = 0;
					dy = SLIM_MAX(dy, cy - (cur_r.fY + cur_r.fHeight));
					dy = SLIM_MAX(dy, cur_r.fY - cy);

					if (dx + dy <= cand_d) 
					{
						cand = pane;						
						cand_d = dx + dy;
					}
				}
#ifdef STB_PATCHES_Bug773
			}
#endif
			}
		} 
	} /* end for */

	return cand;

}

slim_int
EBLUtil_FocusHandler_CalcFocusTargetDelta(TFocusHandler *self, TRect *in_r, slim_int in_left, slim_int in_baseline,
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
EBLUtil_FocusHandler_FindNearestBaselineElementLR(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_cur_target_pix, TRect *in_doc, slim_int in_baseline, slim_int in_dir)
{
	slim_int cand_left, focus_mid,lowest_delta;
	slim_pix out_pix, help_pix;
	TRect cand, cur_rect;
	slim_int baseline=0;
	lowest_delta=SLIM_INT_MAX;
	if(in_cur_target_pix!=slim_nil)
	{
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, in_cur_target_pix, &cur_rect);
		focus_mid=(cur_rect.fY+cur_rect.fHeight/2);
		out_pix=in_cur_target_pix;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE		
		if(out_pix == slim_nil)
			return in_cur_target_pix;
#endif
		for(;;)
		{
			help_pix=out_pix;
			out_pix=EBLUtil_FocusHandler_NeighborTarget(self, in_pane, out_pix, in_dir);
			EBLUtil_FocusHandler_EventTargetRect(self, in_pane, out_pix, &cand);
			EBLUtil_FocusHandler_TargetExInfo(self, in_pane, out_pix, &cand, &cand_left, &baseline);
			if((cand.fWidth<cur_rect.fWidth)&&((cand.fX>cur_rect.fX)&&(cand.fX<(cur_rect.fX+cur_rect.fWidth))))
				continue;
			
			if ((cur_rect.fX != cand.fX)  || (out_pix==slim_nil))
				break;
		}
		if(out_pix!=slim_nil)
		{
			return out_pix;
		}
		
	}
	return slim_nil;
}
slim_pix
EBLUtil_FocusHandler_FindNearestBaselineElementAB(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_cur_target_pix, TRect *in_doc, slim_int in_baseline, slim_int in_dir)
{
	slim_int cand_left, delta_help_x,delta_help_y,focus_mid, help_baseline,lowest_delta, delta_mid,i;
	slim_pix out_pix, help_pix, nearest_pix;
	TRect cand, cur_rect;
	slim_int baseline=0;
	lowest_delta=SLIM_INT_MAX;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	delta_help_x = SLIM_INT_MAX;
	delta_help_y = SLIM_INT_MAX;
	nearest_pix = slim_nil;
#endif
	if(in_cur_target_pix!=slim_nil)
	{
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, in_cur_target_pix, &cur_rect);
		focus_mid=(cur_rect.fX+cur_rect.fWidth/2);
		out_pix=in_cur_target_pix;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		if(out_pix == slim_nil)
			return in_cur_target_pix;
#endif
		for(i=0;;i++)
		{
			help_pix=out_pix;
			out_pix=EBLUtil_FocusHandler_NeighborTarget(self, in_pane, out_pix, in_dir);
			EBLUtil_FocusHandler_EventTargetRect(self, in_pane, out_pix, &cand);
			EBLUtil_FocusHandler_TargetExInfo(self, in_pane, out_pix, &cand, &cand_left, &baseline);
			if((cand.fHeight<cur_rect.fHeight)&&((cand.fY>cur_rect.fY)&&(cand.fY<(cur_rect.fY+cur_rect.fHeight)/2)))
				continue;

			if((!(((cand.fX>=cur_rect.fX) && (cand.fX<=(cur_rect.fX+cur_rect.fWidth)) && ((cand.fX+cand.fWidth)>=(cur_rect.fX+cur_rect.fWidth)))  \
				||((cand.fX>=cur_rect.fX) && (cand.fX<=(cur_rect.fX+cur_rect.fWidth)) && ((cand.fX+cand.fWidth)<=(cur_rect.fX+cur_rect.fWidth)))  \
				||((cand.fX<cur_rect.fX)  && ((cand.fX+cand.fWidth)>=cur_rect.fX)     && ((cand.fX+cand.fWidth)<=(cur_rect.fX+cur_rect.fWidth)))  \
				||((cand.fX<cur_rect.fX)  && ((cand.fX+cand.fWidth)>=(cur_rect.fX+cur_rect.fWidth)))))											  \
				&& (i<7))
				continue;			

			if(i==7)
			{		
					out_pix=EBLUtil_FocusHandler_NeighborTarget(self, in_pane, in_cur_target_pix, in_dir);
					for(;;)
					{
						out_pix=EBLUtil_FocusHandler_NeighborTarget(self, in_pane, out_pix, in_dir);
						EBLUtil_FocusHandler_EventTargetRect(self, in_pane, out_pix, &cand);
						EBLUtil_FocusHandler_TargetExInfo(self, in_pane, out_pix, &cand, &cand_left, &baseline);
						if ((cur_rect.fY != cand.fY)  || (out_pix==slim_nil))
						break;
					}
					break;
			}
			if ((cur_rect.fY != cand.fY)  || (out_pix==slim_nil))
				break;
		}
		if(out_pix!=slim_nil)
		{
			for(;;)
			{
				help_pix=out_pix;
				
				if(focus_mid < cand.fX)
				{
					/*	
								+---+
								|   |
								+---+		
						
						+---+		
						|   |	 or
						+---+

							
								+---+
								|   |
								+---+
					
					*/
					delta_help_x=SLIM_ABS(focus_mid-cand.fX);
					delta_help_y=SLIM_ABS(focus_mid-cand.fY);

				}
					if(focus_mid > cand.fX)
				{
					/*	
								+---+
								|   |
								+---+		
						
											+---+		
							      or		|   |	 
											+---+

							
								+---+
								|   |
								+---+
					
						*/
						delta_help_x=SLIM_ABS(focus_mid-(cand.fX+cand.fWidth));
						delta_help_y=SLIM_ABS(focus_mid-(cand.fY+cand.fHeight));

				}
				delta_mid=(delta_help_x+delta_help_y)/2;
				if((focus_mid <= cand.fX) && ((cur_rect.fX+cur_rect.fWidth) > cand.fX))
					nearest_pix = out_pix;
		
				if((cand.fX < cur_rect.fX) && ((cand.fX + cand.fWidth) > (cur_rect.fX+cur_rect.fWidth)))
 					nearest_pix = out_pix;
				if((focus_mid >=  cand.fX) && ((cand.fX+cand.fWidth) >= cur_rect.fX))
					nearest_pix =out_pix;

				if(lowest_delta>delta_mid)
				{
					lowest_delta=delta_mid;
					nearest_pix=out_pix;
				}


				out_pix=EBLUtil_FocusHandler_NeighborTarget(self, in_pane, out_pix, in_dir);
				EBLUtil_FocusHandler_EventTargetRect(self, in_pane, out_pix, &cand);
				EBLUtil_FocusHandler_TargetExInfo(self, in_pane, out_pix, &cand, &cand_left, &help_baseline);

				if( (baseline != help_baseline) || (out_pix==slim_nil))
					return nearest_pix;
			}
		}
		else
			return help_pix;
		
	}
	return slim_nil;
	
}
slim_pix
EBLUtil_FocusHandler_FindNearestFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_cur_target_pix, TRect *in_cur_r,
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
	if (EBLUtil_FocusHandler_DetermineClearFocus(self, in_pane, pix, in_view, in_dir))
		pix = slim_pix_nil;
	if (pix == slim_pix_nil) {
		pix = EBLUtil_FocusHandler_FindViewFirstFocusTarget(self, in_pane, in_view, in_doc, in_dir, slim_false);
		if (pix == slim_pix_nil)
			return slim_pix_nil;
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, pix, out_next_r);
		return pix;
	}

	forward = slim_true;
search_first_cand:
	EBLUtil_FocusHandler_TargetExInfo(self, in_pane, in_cur_target_pix, in_cur_r, &cur_left, &cur_baseline);
	for (;;) {
		pix = EBLUtil_FocusHandler_NeighborTarget(self, in_pane, pix, dir);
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
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, pix, &cand);
		EBLUtil_FocusHandler_TargetExInfo(self, in_pane, pix, &cand, &cand_left, &cand_baseline);
		dir_flag = EBLUtil_FocusHandler_CalcFocusTargetDelta(self, in_cur_r, cur_left, cur_baseline,
													  &cand, cand_left, cand_baseline,
													  in_view, in_doc, in_dir,
													  taborder, forward,
													  &dx, &dy, &cand_level);
		ok = slim_false;
		switch (in_dir) {
		case SLIM_UP:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_UP) &&
				cand.fX + cand.fWidth < in_view->fX + in_view->fWidth &&
				cand.fX + cand.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_DOWN:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_DOWN) &&
				cand.fX + cand.fWidth < in_view->fX + in_view->fWidth &&
			    cand.fX + cand.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_LEFT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_LEFT) &&
				cand.fY + cand.fHeight < in_view->fY + in_view->fHeight &&
			    cand.fY + cand.fHeight > in_view->fY)
				ok = slim_true;
			break;
		case SLIM_RIGHT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_RIGHT) &&
				cand.fY + cand.fHeight < in_view->fY + in_view->fHeight &&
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
		dir_flag = EBLUtil_FocusHandler_CalcFocusTargetDelta(self, in_cur_r, cur_left, cur_baseline,
													  &next, next_left, next_baseline,
													  in_view, in_doc, in_dir,
													  taborder, forward,
													  &dx, &dy, &level);

		ok = slim_false;
		switch (in_dir) {
		case SLIM_UP:
			if (dir_flag == NF_FOCUSHNDR_FLAG_UP &&
			    next.fX + next.fWidth < in_view->fX + in_view->fWidth &&
			    next.fX + next.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_DOWN:
			if (dir_flag == NF_FOCUSHNDR_FLAG_DOWN &&
			    next.fX + next.fWidth < in_view->fX + in_view->fWidth &&
			    next.fX + next.fWidth > in_view->fX)
				ok = slim_true;
			break;
		case SLIM_LEFT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_LEFT) &&
			    next.fY + next.fHeight < in_view->fY + in_view->fHeight &&
			    next.fY + next.fHeight > in_view->fY)
				ok = slim_true;
			break;
		case SLIM_RIGHT:
			if ((dir_flag & NF_FOCUSHNDR_FLAG_RIGHT) &&
			    next.fY + next.fHeight < in_view->fY + in_view->fHeight &&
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

		next_pix = EBLUtil_FocusHandler_NeighborTarget(self, in_pane, next_pix, dir);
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
			next_pix = EBLUtil_FocusHandler_NeighborTarget(self, in_pane, in_cur_target_pix, dir);
			forward = slim_false;
			if (next_pix == slim_pix_nil)
				break;
		}
		EBLUtil_FocusHandler_EventTargetRect(self, in_pane, next_pix, &next);
		EBLUtil_FocusHandler_TargetExInfo(self, in_pane, next_pix, &next, &next_left, &next_baseline);
	}

	EBLUtil_FocusHandler_EventTargetRect(self, in_pane, pix, out_next_r);
	return pix;
}

void
EBLUtil_FocusHandler_Behavior_Search(TFocusHandler *self, TBrowserPane *in_pane,
							  slim_pix in_cur_pix, slim_pix in_next_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix)
{
	slim_int y, next_y, dx, dy, taborder;
	TRect view_r, cur_r, next_r, target_r;
	slim_pix cur_pix, next_pix;
	slim_bool cyclic, key_dir, adjust_ud, wrapped, new_focus, fixed;

	taborder = self->fBrowser->fPref.fTabOrder;
	adjust_ud = wrapped = new_focus = slim_false;

	TRect_SetRect(&view_r, in_view_r);

	if (in_next_pix == slim_pix_nil) {
		cur_pix = in_cur_pix;
		if (cur_pix != slim_pix_nil) {
			EBLUtil_FocusHandler_EventTargetRect(self, in_pane, cur_pix, &cur_r);
			if (!TRect_IntersectRect(&cur_r, in_doc_r, &cur_r))
				cur_pix = slim_pix_nil;
		}
		next_pix = EBLUtil_FocusHandler_FindNearestFocusTarget(self,in_pane, cur_pix, &cur_r, &view_r, in_doc_r,in_dir,&next_r );
	} else {
		cur_pix = slim_pix_nil;
		next_pix = in_next_pix;
		if (EBLUtil_FocusHandler_EventTargetRect(self, in_pane, next_pix, &next_r)) {
			if (!TRect_IntersectRect(&next_r, in_doc_r, &next_r))
				next_pix = slim_pix_nil;
		} else {
			next_pix = slim_pix_nil;
		}
	}

	if (cur_pix != slim_pix_nil) {
		if (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
			EBLUtil_FocusHandler_TargetExInfo(self, in_pane, cur_pix, &cur_r, slim_nil, &y);
		else
			y = cur_r.fY;
	} else if (next_pix != slim_pix_nil){
		if (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
			EBLUtil_FocusHandler_TargetExInfo(self, in_pane, next_pix, &next_r, slim_nil, &y);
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
		if (EBLUtil_FocusHandler_TargetIsFixedPosition(self, in_pane, cur_pix)) {
			dx = dy = 0;
		} else {
			dx = EBLUtil_FocusHandler_ScrollAmountForCurrentTarget(self, cur_r.fX, cur_r.fWidth, view_r.fX, view_r.fWidth, slim_false, key_dir);
			dy = EBLUtil_FocusHandler_ScrollAmountForCurrentTarget(self, cur_r.fY, cur_r.fHeight, view_r.fY, view_r.fHeight, slim_true, key_dir);
		}
		switch (in_dir) {
		case SLIM_LEFT:
		case SLIM_RIGHT:
			if (in_dir == SLIM_LEFT && cur_r.fY + cur_r.fHeight  <= view_r.fY) {
				if (view_r.fX <= 0) {
					EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, in_doc_r->fWidth - view_r.fX - view_r.fWidth, 0, &view_r);
					in_dir = SLIM_UP;
				}
				EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
				goto finish;
			}
			if (in_dir == SLIM_RIGHT && view_r.fY + view_r.fHeight <= cur_r.fY) {
				if (view_r.fX + view_r.fWidth >= in_doc_r->fWidth) {
					EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, - view_r.fX, 0, &view_r);
					in_dir = SLIM_DOWN;
				}
				EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
				goto finish;
			}
			if ((in_dir == SLIM_LEFT  && view_r.fY + view_r.fHeight <= cur_r.fY) ||
				(in_dir == SLIM_RIGHT && cur_r.fY  + cur_r.fHeight  <= view_r.fY)) {
				break;
			}

			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, dx, 0, &view_r);
			if (dx != 0)
				goto finish;
			break;
		default:	/* case SLIM_UP: case SLIM_DOWN: */
			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, 0, dy, &view_r);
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
				next_pix = EBLUtil_FocusHandler_FindNearestFocusTarget(self,in_pane, cur_pix, &cur_r, &view_r, in_doc_r,in_dir,&next_r );
				new_focus = wrapped = slim_true;
				goto finish;
			}
		}
		if (in_dir == SLIM_LEFT && view_r.fX <= 0 && view_r.fY > 0) {
			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, in_doc_r->fWidth - view_r.fX - view_r.fWidth, 0, &view_r);
			in_dir = SLIM_UP;
		} else if (in_dir == SLIM_RIGHT && view_r.fX + view_r.fWidth >= in_doc_r->fWidth &&
			       view_r.fY + view_r.fHeight < in_doc_r->fHeight) {
			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, - view_r.fX, 0, &view_r);
			in_dir = SLIM_DOWN;
		}
		EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
		goto finish;
	}

	TRect_SetRect(&target_r, &next_r);
	fixed = EBLUtil_FocusHandler_TargetIsFixedPosition(self, in_pane, next_pix);

updown:
	if (fixed) {
		dx = dy = 0;
	} else {
		dx = EBLUtil_FocusHandler_ScrollAmountForNextTarget(self, target_r.fX, target_r.fWidth, view_r.fX, view_r.fWidth, slim_false, key_dir, slim_false);
		dy = EBLUtil_FocusHandler_ScrollAmountForNextTarget(self, target_r.fY, target_r.fHeight, view_r.fY, view_r.fHeight, slim_true, key_dir, adjust_ud);
	}

	if ((in_dir == SLIM_LEFT  && dy > 0) ||
	    (in_dir == SLIM_RIGHT && dy < 0)) {
		EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, dx, dy, &view_r);
		new_focus = slim_true;
		goto finish;
	}

	if (in_dir == SLIM_UP || in_dir == SLIM_DOWN) {
		if (dy != 0)
			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, 0, dy, &view_r);
		if (!wrapped || dy == 0 ||
		    (target_r.fY + target_r.fHeight > view_r.fY && view_r.fY + view_r.fHeight > target_r.fY)) {
			new_focus = slim_true;
		}
		goto finish;
	}

	if (taborder & SLIM_PREF_TABORDER_USE_BASELINE)
		EBLUtil_FocusHandler_TargetExInfo(self, in_pane, next_pix, &next_r, slim_nil, &next_y);
	else
		next_y = next_r.fY;

	if ((cur_pix == slim_pix_nil || y != next_y) &&
	   !(dy == 0 &&
	    ((in_dir == SLIM_LEFT  && dx <= 0 && target_r.fX + target_r.fWidth <= view_r.fX + view_r.fWidth) ||
	     (in_dir == SLIM_RIGHT && dx >= 0 && target_r.fX >= view_r.fX)))) {
		if ((in_dir == SLIM_LEFT  && view_r.fX > 0) ||
		    (in_dir == SLIM_RIGHT && view_r.fX + view_r.fWidth < in_doc_r->fWidth)) {
			EBLUtil_FocusHandler_ScrolledViewRect(self, in_doc_r, in_dir, &view_r);
			goto finish;
		}
		if (in_dir == SLIM_RIGHT) {
			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, - view_r.fX, 0, &view_r);
			in_dir = SLIM_DOWN;
		} else {
			EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, in_doc_r->fWidth - view_r.fX - view_r.fWidth, 0, &view_r);
			in_dir = SLIM_UP;
		}
		wrapped = adjust_ud = slim_true;
		goto updown;
	}

	if (dx != 0)
		EBLUtil_FocusHandler_ScrolledViewRectX(self, in_doc_r, dx, 0, &view_r);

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
	if (next_pix && new_focus &&
		(wrapped || TRect_IntersectRect(&view_r, &target_r, slim_nil)))
		*out_focus_pix = next_pix;
	else
		*out_focus_pix = cur_pix;
}


void
EBLUtil_FocusHandler_PaneScrollBy(TFocusHandler *self, TBrowserWindow *in_window,
						   TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy)
{
	if (self->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) {
		TBrowserWindow_ScrollPanesBy(in_window, in_pane, in_dx, in_dy);
	} else {
		TBrowserPane_ScrollBy(in_pane, in_dx, in_dy);
	}
	TBrowser_WakeUpApplication(self->fBrowser);
}

slim_bool
EBLUtil_BrowserPane_IsDescendantPane(TBrowserPane *self, TBrowserPane *in_pane)
{
	TBrowserPane *parent_in_pane = slim_nil;
	TBrowserPane *temp_pane, *temp_pane2;

	if (in_pane == slim_nil)
		return slim_false;

	temp_pane = in_pane;
	parent_in_pane = in_pane;

	while (temp_pane != slim_nil) {
		
		parent_in_pane = temp_pane;
		temp_pane2 = temp_pane->fParent;
		temp_pane = temp_pane2;	
	}
	
	return slim_false;
}

#ifdef SLIM_CONFIG_CSS_NAV
static void
EBLUtil_FocusHandler_FindNavTarget(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, slim_pix focus_cur_pix, slim_pix *out_target_pix, TBrowserPane **out_target_pane)
{
	slim_pix focus_pix = slim_pix_nil;
	
	TPageDepot *depot;
	TBrowserPane *pane, *target_pane = slim_nil;
	TPageEditor *editor;

	TPageFocusTarget *focus_target;
	TEditorItem_Element *element;

	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TStyleTuple_Object *tuple;
	slim_int dir_style;
	TFixedString target_fs = slim_nil;
	TFixedString id_fs = slim_nil;
	slim_char *s;

	SLIM_ASSERT(out_target_pane != slim_nil);
	SLIM_ASSERT(out_target_pix != slim_nil);

	*out_target_pane = slim_nil;
	*out_target_pix = slim_pix_nil;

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
		return;
	}

	if(slim_pix_nil == focus_cur_pix) {
		return;
	}

	focus_target = TPageDepot_LocateItem(depot, focus_cur_pix);
	focus_pix = focus_target->uEventTarget.fEditorElement;
	TPageDepot_UnlocateItem(depot, focus_cur_pix);

	element = TPageEditor_LocateItem(editor, focus_pix);
	if (element->fCurrentStyle.fPix) {
		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
		tuple = TElementStyleReader_FindTuple(&reader, dir_style);
		if (tuple != slim_nil && tuple->fEnum != SLIM_STYLE_ENUM_INHERIT && tuple->fEnum != SLIM_STYLE_ENUM_AUTO) {
			TStyleTuple_PointerPair* p = (TStyleTuple_PointerPair *)tuple;
			id_fs = p->fX.String;
			target_fs = p->fY.String;
		}
		TElementStyleReader_Unlocate(&reader);
	}
	TPageEditor_UnlocateItem(editor, focus_pix);


	/* find target pane */
	if (target_fs != slim_nil) {
		s = TFixedString_Locate(target_fs);
		if (slim_strcmp_nocase(s, SLIM_T("current")) == 0) {
			target_pane = pane;
		} else if (slim_strcmp_nocase(s, SLIM_T("root")) == 0) {
			target_pane = in_window->fRootPane; 
		}
		TFixedString_Unlocate(target_fs);

		if (target_pane == slim_nil) {
			target_pane = TBrowserWindow_FindNamedPane(in_window, in_window->fRootPane, target_fs);
		}
	}
	if (target_pane == slim_nil) {
		target_pane = pane;
	}
	*out_target_pane = target_pane;

	/* find target pix */
	if (id_fs != slim_nil) {
		TPageOutline *outline;
		slim_pix list_pix, info_pix, tree_pix;
		TOutlineItem_Element *ol_elem;

		outline = TBrowserPane_PageOutline(target_pane);
		list_pix = TPageOutline_FindNamedElemCSListByFS(outline, id_fs);
		if (list_pix == slim_pix_nil) {
			return;
		}

		info_pix = TPageOutline_FindGroupedElemInfo(outline, list_pix, slim_true /* case sensitive */,
				slim_pix_nil, SLIM_OLGREL_SRC_ID, SLIM_FLAG_NONE, &tree_pix);
		if (tree_pix == slim_pix_nil) {
			return;
		}

		ol_elem = TPageOutline_LocateItem(outline, tree_pix);
		if (ol_elem->fEditorElement != slim_pix_nil) {
			element = TPageEditor_LocateItem(editor, ol_elem->fEditorElement);
			*out_target_pix = element->fEventTarget;
			TPageEditor_UnlocateItem(editor, ol_elem->fEditorElement);
		}
		TPageOutline_UnlocateItem(outline, tree_pix);
	}
}
#endif /* SLIM_CONFIG_CSS_NAV */

slim_pix
EBLUtil_FocusHandler_HandleSearch(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	TBrowserPane *focus_pane, *scroll_pane, *scroll_target_pane;
	TRect view_r, doc_r, tr;
	slim_int dx, dy, max_dx, max_dy;
	slim_pix focus_cur_pix, scroll_cur_pix, scroll_target_pix, next_pix, base_pix, pend_pix;
#ifdef SLIM_CONFIG_CSS_NAV
	slim_pix nav_pix = slim_pix_nil;
	TBrowserPane *target_pane = slim_nil;
#endif /* SLIM_CONFIG_CSS_NAV */

	if (self->fType == SLIM_NF_BRFOCUS_TYPE_CUSTOM_2WAY)
	{
		if (in_dir == SLIM_DOWN)
			in_dir = SLIM_RIGHT;
		else if (in_dir == SLIM_UP)
			in_dir = SLIM_LEFT;
	}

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

	if (!EBLUtil_FocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
		&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
		if (out_pane)
			*out_pane = focus_pane;
		return slim_pix_nil;
	}
	if (out_pane)
		*out_pane = focus_pane;

#ifdef SLIM_CONFIG_CSS_NAV
	if (focus_cur_pix != slim_pix_nil) {
		EBLUtil_FocusHandler_FindNavTarget(self, in_window, in_dir, focus_cur_pix, &nav_pix, &target_pane);
		if (target_pane != slim_nil && target_pane != focus_pane && nav_pix != slim_pix_nil) {
			TBrowser_SetFocus(target_pane->fClass->fBrowser, target_pane->fBrowserWindow, target_pane, slim_pix_nil, 0, 0);

			if (!EBLUtil_FocusHandler_GetProfile(self, in_window, &focus_pane, &focus_cur_pix,
						&scroll_pane, &scroll_cur_pix, &scroll_target_pane, &scroll_target_pix)) {
				if (out_pane)
					*out_pane = focus_pane;
				return slim_pix_nil;
			}
			if (out_pane)
				*out_pane = focus_pane;
		}
	} else {
		nav_pix = slim_pix_nil;
	}
#endif /* SLIM_CONFIG_CSS_NAV */

	if (EBLUtil_FocusHandler_CalcViewDocRect(self, scroll_pane, &view_r, &doc_r) && focus_pane == scroll_pane) {
		base_pix = scroll_cur_pix;
		if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) && base_pix == slim_pix_nil)
			base_pix = focus_pane->fLastFocusedEventTarget;
#ifdef SLIM_CONFIG_CSS_NAV
		EBLUtil_FocusHandler_Behavior_Search(self, scroll_pane, base_pix, nav_pix,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#else /* SLIM_CONFIG_CSS_NAV */
		EBLUtil_FocusHandler_Behavior_Search(self, scroll_pane, base_pix, slim_pix_nil,
			in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#endif /* SLIM_CONFIG_CSS_NAV */
		if ((self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) &&
			!EBLUtil_FocusHandler_EventTargetIsInView(self, scroll_pane, next_pix, dx, dy)) {
			pend_pix = next_pix;
			next_pix = slim_pix_nil;
		} else {
			pend_pix = slim_pix_nil;
		}
		if (next_pix != scroll_cur_pix || focus_pane != TBrowserWindow_FocusedPane(in_window)) {
			EBLUtil_FocusHandler_SetFocus(self, in_window, focus_pane, next_pix, dx, dy);
		} else if (dx != 0 || dy != 0) {
			EBLUtil_FocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
		}
		else
		{
			/*Start FRAMEJUMPING: implemented by ASE */
			{			
				slim_pix next_pix_of_next_frame;
				TRect view_r_fj, doc_r_fj, next_r_fj;
				slim_int content_w, content_h;

				TBrowserPane* next_pane = slim_nil;
				TBrowserPane* prev_pane = slim_nil;
				slim_pix cur_pix = slim_pix_nil;

				slim_int type;
			
				TBrowser *browser;
			
				TFocusMoveInfo cur_info;
			
				/* Get currently data */
				TBrowser_FocusMoveInfo(self->fBrowser, in_window, &cur_info, 0, 0);

				if (!cur_info.fFocusedPane)
				{
					return slim_pix_nil;
				}

				TPLPlate_GetContentRect((TPLPlate)cur_info.fFocusedPane->fAWSPane, &tr);

				type = self->fType;

				if (type == SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY)
				{
					next_pane = EBLUtil_SearchNextFrame(in_window, 
													cur_info.fFocusedPane, 
													slim_false, 
													in_dir, 
													&tr);

						if (next_pane)
						{
							browser = TBrowserWindow_Browser(next_pane->fBrowserWindow);
				
							content_w = TPageLayout_ContentWidth(&(next_pane->fPageLayout));
							content_h = TPageLayout_ContentHeight(&(next_pane->fPageLayout));
							
							TRect_SetXYWH(&view_r_fj, next_pane->fPageLayout.fDisplayLeft, next_pane->fPageLayout.fDisplayTop, content_w , content_h);
							TRect_SetXYWH(&doc_r_fj, 0, 0, next_pane->fPageLayout.fDocumentWidth, next_pane->fPageLayout.fDocumentHeight);
				
							next_pix_of_next_frame = EBLUtil_FocusHandler_FindNextFocusTarget(self, 
									next_pane, &cur_pix, &view_r_fj, &doc_r_fj, in_dir, 
									slim_false, slim_true, &next_r_fj);

							EBLUtil_FocusHandler_SetFocus(self, in_window, next_pane, next_pix_of_next_frame,0,0);
						}				

				}

				if (type == SLIM_NF_BRFOCUS_TYPE_CUSTOM_2WAY)
				{
					
					if ((in_dir == SLIM_LEFT) || (in_dir == SLIM_UP))
					{
						prev_pane = TBrowserWindow_SearchPrevFrame(in_window,
																	cur_info.fFocusedPane, 
																	slim_false);
						if (prev_pane) 
						{
							TBrowserWindow_SetFocus(in_window, prev_pane, prev_pane->fFocusedEventTarget);	
						}	
					}
					else /* SLIM_RIGHT, SLIM_DOWN */
					{
						next_pane = TBrowserWindow_SearchNextFrame(in_window,
																	cur_info.fFocusedPane, 
																	slim_false);
						if (next_pane) 
						{		
							if (EBLUtil_BrowserPane_IsDescendantPane(next_pane, cur_info.fFocusedPane ))
							{
								TBrowserWindow_SetFocus(in_window, next_pane, next_pane->fFocusedEventTarget);	
							}

						}
					}
				}
			}
			/* end FRAMEJUMPING */

		}

		if (pend_pix != slim_pix_nil)
			focus_pane->fLastFocusedEventTarget = pend_pix;
	} else {
		if (focus_pane == scroll_pane) {
			next_pix = focus_cur_pix;	/* inhibit scrolling and moving focus in focused pane */
		} else {
			EBLUtil_FocusHandler_Behavior_IFrame(self, scroll_pane, focus_pane,
				scroll_target_pane, scroll_target_pix, in_dir, &view_r, &doc_r, slim_true, &dx, &dy);
			if (dx != 0 || dy != 0)
				EBLUtil_FocusHandler_PaneScrollBy(self, in_window, scroll_pane, dx, dy);
			TBrowserPane_ScrollAmountIntoView(scroll_pane, focus_pane, slim_nil, &max_dx, &max_dy);
			if ((in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT) && max_dy != 0) {
				next_pix = focus_cur_pix;	/* need to wrap; inhibit scrolling and moving focus in focused pane  */
			} else {
				if (EBLUtil_FocusHandler_CalcViewDocRect(self, focus_pane, &view_r, &doc_r)) {
#ifdef SLIM_CONFIG_CSS_NAV
					EBLUtil_FocusHandler_Behavior_Search(self, focus_pane, focus_cur_pix, nav_pix,
						in_dir, &view_r, &doc_r, &dx, &dy, &next_pix);
#else /* SLIM_CONFIG_CSS_NAV */
					EBLUtil_FocusHandler_Behavior_Search(self, focus_pane, focus_cur_pix, slim_pix_nil,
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
			EBLUtil_FocusHandler_SetFocus(self, in_window, focus_pane, next_pix, 0, 0);
	}
	return next_pix;
}


#ifndef STB_PATCHES_134
void 
EBLUtil_FocusHandler_Initialize(TFocusHandler *self, 
							   TBrowser *in_browser, slim_int in_handler_type)
{
	TFocusHandler_Initialize(self, in_browser);
	TFocusHandler_SetHandlerType(self, in_handler_type);
	self->fCustomFocusHandlerProc = EBLUtil_FocusHandler_HandleSearch;
}
#endif /*!STB_PATCHES_134*/

