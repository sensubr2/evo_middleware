/*
	sup_focus_handler.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>
#include <slim/libnf.h>
/* Use Sup Handler */
#include <sdk/sup/focushdl.h>
#include <sdk/sup/panescrl.h>

/* #define SLIM_CONFIG_USE_FOCUS_DELTA_Y */
/* Use Sup Handler */
/* for SearchNext_4Way_GetMoveType */
enum{
	SUP_MOVE_FRAME,
	SUP_MOVE_FOCUS,
	SUP_MOVE_SCROL,
	SUP_MOVE_IMAGE
};

#define TFocusMoveInfo_Right(info) ((info)->fFocusedTargetRect.fX + (info)->fFocusedTargetRect.fWidth)
#define TFocusMoveInfo_Top(info) ((info)->fFocusedTargetRect.fY)

/* internal functions */
static slim_int
TSupFocusHandler_CalcCoverage_Right(
	TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc, slim_int in_n);
static slim_int
TSupFocusHandler_CalcCoverage_Left(
	TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc, slim_int in_n);

/* caliculate X-coord and baseline of (the first element of) event target */
static void
TSupFocusHandler_TargetExInfo(TSupFocusHandler *self, TFocusMoveInfo *in_info,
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
		*out_left = evt->fBoundRect.fX;
	if (out_baseline)
		*out_baseline = evt->fBaseline;
	TPageDepot_UnlocateItem(depot, in_info->fFocusedEventTarget);
}

static slim_pix
TSupFocusHandler_FindFirstFocusTarget(TSupFocusHandler *self, 
									  TFocusMoveInfo *in_info,
									  TRect *in_view, slim_int in_dir)
{
	TRect cur, target;
	TPageDepot *depot;
	slim_pix pix, found_pix;
	TPageEventTarget *evt;
	slim_bool ok;

	if (!in_info->fFocusedPane)
		return slim_pix_nil;
	depot = &in_info->fFocusedPane->fPageDepot;
	pix = depot->fHeadTabbableEventTarget;
	found_pix = slim_pix_nil;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		TRect_SetRect(&cur, &evt->fBoundRect);
		ok = (evt->fEventTargetFlag &
		      (SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP | SLIM_PAGEEVENT_TARGET_DISABLED))
		     == SLIM_PAGEEVENT_TARGET_TABSTOP;
		TPageDepot_UnlocateItem(depot, pix);
		if (!ok) {
			pix = TPageDepot_NextItem(depot, pix);
			continue;
		}

		switch (in_dir) {
		case SLIM_LEFT:
			if (cur.fY < in_view->fY ||
			   (cur.fY < in_view->fY + in_view->fHeight && cur.fX < in_view->fX)) {
				found_pix = pix;
				TRect_SetRect(&target, &cur);
			}
			break;
		case SLIM_RIGHT:
			if (cur.fY >= in_view->fY + in_view->fHeight ||
			   (cur.fY >= in_view->fY && cur.fX > in_view->fX)) {
				found_pix = pix;
				TRect_SetRect(&target, &cur);
			}
			break;
		case SLIM_UP:
			if (cur.fY < in_view->fY &&
			    cur.fX < in_view->fX + in_view->fWidth &&
			    cur.fX + cur.fWidth > in_view->fX) {
				found_pix = pix;
				TRect_SetRect(&target, &cur);
			}
			break;
		case SLIM_DOWN:
			if (cur.fY >= in_view->fY + in_view->fHeight &&
			    cur.fX < in_view->fX + in_view->fWidth &&
			    cur.fX + cur.fWidth > in_view->fX) {
				found_pix = pix;
				TRect_SetRect(&target, &cur);
			}
			break;
		}
		if (found_pix != slim_pix_nil &&
		    (in_dir == SLIM_RIGHT || in_dir == SLIM_DOWN))
			break;
		pix = TPageDepot_NextItem(depot, pix);	/* Ugh!: */
	}
	return found_pix;
}

/* Move viewport (i.e. scroll) according with arguments.
 * @param:
 *  in_doc: Area of document (i.e. canvas)
 *  in_dx, in_dy: amount to move.
 *  inout_view: location of viewport.
 */
static void
TSupFocusHandler_ScrolledViewRectX(TSupFocusHandler *self, TRect *in_doc, slim_int in_dx, slim_int in_dy,
								TRect *inout_view)
{
	slim_int d;

	inout_view->fX += in_dx;
	inout_view->fY += in_dy;

	SLIM_ASSERT(in_doc->fX == 0 && in_doc->fY == 0);

	d = inout_view->fX + inout_view->fWidth  - in_doc->fWidth;
	if (d > 0)
		inout_view->fX -= d;
	d = inout_view->fY + inout_view->fHeight - in_doc->fHeight;
	if (d > 0)
		inout_view->fY -= d;
	if (inout_view->fX < 0)
		inout_view->fX = 0;
	if (inout_view->fY < 0)
		inout_view->fY = 0;
}

/* Move viewport (i.e scroll) according with specified parameter.
 * @param:
 *   in_dir: Direction.
 *   inout_view: Location of Viewport.
 */
static void
TSupFocusHandler_ScrolledViewRect(TSupFocusHandler *self, TRect *in_doc, slim_int in_dir, TRect *inout_view)
{
	slim_int dx, dy;
	slim_int scroll_amount;
	dx = dy = 0;

	switch (in_dir) {
	case SLIM_LEFT:
		switch (self->fBase.fBasicScrollUnit[0]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			dx = -self->fBase.fBasicScrollAmount[0];
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dx = -inout_view->fWidth * self->fBase.fBasicScrollAmount[0] / 100;
			break;
		}
		dy = 0;
		break;
	case SLIM_RIGHT:
		switch (self->fBase.fBasicScrollUnit[0]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			dx = self->fBase.fBasicScrollAmount[0];
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dx = inout_view->fWidth * self->fBase.fBasicScrollAmount[0] / 100;
			break;
		}
		dy = 0;
		break;
	case SLIM_UP:
		dx = 0;
		switch (self->fBase.fBasicScrollUnit[1]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			/* Use Sup Handler */
			scroll_amount = self->fBase.fBasicScrollAmount[1];
			if( inout_view->fHeight < scroll_amount ){
				dy = -inout_view->fHeight; /* inout_view->fHeight * 100/100 */
			}else{
				dy = -scroll_amount;
			}
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dy = -inout_view->fHeight * self->fBase.fBasicScrollAmount[1] / 100;
			break;
		}
		break;
	case SLIM_DOWN:
		dx = 0;
		switch (self->fBase.fBasicScrollUnit[1]) {
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
			/* Use Sup Handler */
			scroll_amount = self->fBase.fBasicScrollAmount[1];
			if( inout_view->fHeight < scroll_amount ){
				dy = inout_view->fHeight; /* inout_view->fHeight * 100/100 */
			}else{
				dy = scroll_amount;	
			}
			break;
		case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
			dy = inout_view->fHeight * self->fBase.fBasicScrollAmount[1] / 100;
			break;
		}
		break;
	}
	TSupFocusHandler_ScrolledViewRectX(self, in_doc, dx, dy, inout_view);
}

/* Caliculate amount of scroll to show specified event target.
 * Just caliculate, don't scroll.
 * @param:
 *  in_target_pos, in_target_len:  position and size of target
 *  in_view_pos, in_view_len: position and size of viewport.
 *  in_is_y: slim_true iff move accross.
 *  in_is_positive: slim_true iff increasing direction (down or right).
 *  in_adjust: just adjustment.
 */
static slim_int
TSupFocusHandler_ScrollAmountForNextTarget(TSupFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										slim_int in_view_pos, slim_int in_view_len,
										slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_adjust)
{
	slim_int i, d1, d2, db, da;

	db = da = 0;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);

	switch (self->fBase.fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = self->fBase.fBasicScrollAmount[i];
		/* Use Sup Handler */
		if( (in_is_y) && ( db > in_view_len) )
		{
			db = in_view_len;	/* in_view_len * 100/100 */
		}
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		db = in_view_len * self->fBase.fBasicScrollAmount[i] / 100;
		break;
	}

	switch (self->fBase.fAdjustScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		da = db + self->fBase.fAdjustScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		da = db + in_view_len * self->fBase.fAdjustScrollAmount[i] / 100;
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
		return d2;
	else
		return d1;
}

/* Try to scroll within the current target (without focus movement).
 * @return: Amount of scroll, or 0 if focus target should move.
 */
static slim_int
TSupFocusHandler_ScrollAmountForCurrentTarget(TSupFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										   slim_int in_view_pos, slim_int in_view_len,
										   slim_bool in_is_y, slim_bool in_is_positive)
{
	slim_int i, d1, d2, db, da;

	db = da = 0;

	i = in_is_y ? 1 : 0;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);
	switch (self->fBase.fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = self->fBase.fBasicScrollAmount[i];
		/* Use Sup Handler */
		if( (in_is_y) && ( db > in_view_len) )
		{
			db = in_view_len;	/* in_view_len * 100/100 */
		}
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		db = in_view_len * self->fBase.fBasicScrollAmount[i] / 100;
		break;
	}
	switch (self->fBase.fAdjustScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		da = db + self->fBase.fAdjustScrollAmount[i];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		da = db + in_view_len * self->fBase.fAdjustScrollAmount[i] / 100;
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
		return d2;
	else if (in_is_positive && in_target_pos > in_view_pos)
		return d1;
	else
		return 0;
}

slim_pix
TSupFocusHandler_FindLUFocusTarget(TSupFocusHandler *self, 
								TFocusMoveInfo *in_info,
								TRect *in_view)
{
	TPageDepot *depot;
	slim_pix pix, next;
	TPageEventTarget *evt;
	slim_bool ok;

	depot = &in_info->fFocusedPane->fPageDepot;
	pix = depot->fHeadTabbableEventTarget;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		ok = (evt->fEventTargetFlag &
			  (SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP | SLIM_PAGEEVENT_TARGET_DISABLED))
			== SLIM_PAGEEVENT_TARGET_TABSTOP;
		ok = ok && TRect_IntersectRect(&evt->fBoundRect, in_view, slim_nil);
		next = evt->fNeighbor[SLIM_RIGHT];
		TPageDepot_UnlocateItem(depot, pix);
		if (ok) {
			return pix;
		}
		pix = next;
	}
	return slim_pix_nil;
}

/* Looking for a focus target horizontally.
 * @return: event target pix of slim_pix_nil if not found.
 */
static slim_pix
TSupFocusHandler_FindNextFocusTarget_LR(
    TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc,
	slim_int in_dir, TFocusMoveInfo *out_next_info)
{
	TFocusMoveInfo *info;
	slim_pix next_pix, cur_pix;
	TRect cand, cur;
	slim_int d, dx, dy;
	slim_int cur_left, cand_left, next_left, cur_baseline, cand_baseline, next_baseline;
	slim_int next_d;
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
	slim_int prio, next_prio;
#endif

	SLIM_ASSERT(in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT);
	/* doesn't assert (in_cur_info != out_next_info) */

	info = out_next_info;
	*info = *in_cur_info;

	cur_pix = in_cur_info->fFocusedEventTarget;
	if (cur_pix == slim_pix_nil) {
		cur = *in_view;
	} else {
		TRect_SetRect(&cur, &in_cur_info->fFocusedTargetRect);
	}
	TSupFocusHandler_TargetExInfo(self, in_cur_info, &cur_left, &cur_baseline);
	next_pix = TSupFocusHandler_FindLUFocusTarget(self, info, in_view);
	if (next_pix == slim_pix_nil)
		return slim_pix_nil;
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, next_pix, 0, 0);
	TRect_SetRect(&cand, &info->fFocusedTargetRect);

	TSupFocusHandler_TargetExInfo(self, info, &cand_left, &cand_baseline);
	/* cand_left .. X coord of the first elements of event target
	 *  (in DocTree order).
	 * cand.fX ... X coord of the leftmost element of event target
	 */
	/* info, cand* are loop variables.
	 * pix, next* denote most suitable target.
	 * next_d denots "distance" between current and *next* target.
	 */
	next_left = 0;
	next_baseline = SLIM_INT_MIN;
	next_d = SLIM_INT_MAX;
	next_pix = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
	next_prio = 1;
#endif
	while (slim_true) {
		if (cand.fY < in_view->fY + in_view->fHeight &&
		    cand.fY + cand.fHeight > in_view->fY &&
			info->fFocusedEventTarget != cur_pix &&
			((in_dir == SLIM_LEFT && cand_left <= cur_left) ||
			 (in_dir == SLIM_RIGHT && cand_left >= cur_left))) {

			if (in_dir == SLIM_LEFT) {
				dx = cur_left - (cand.fX + cand.fWidth);
			} else {
				dx = cand_left - (cur.fX + cur.fWidth);
			}
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
			dy = SLIM_INT_MIN;
			dy = SLIM_MAX(dy, cand.fY - cur_baseline);
			dy = SLIM_MAX(dy, cur.fY - cand_baseline);

			d = SLIM_ABS(dx) + SLIM_MAX(dy, 0) * 5; /* Ugh! Heuristic */
			if (dy >= 0) d += in_view->fWidth; /* Heuristic! */

			if (dy <= dx) {
				prio = 3;
			} else {
				if (in_dir == SLIM_LEFT) {
					prio = (cur.fY > cand.fY) ? 2 : 0;
				} else {
					prio = (cur.fY < cand.fY) ? 2 : 0;
				}
			}

			if (prio > next_prio || prio == next_prio && 
#else
			dy = 0;
			dy = SLIM_MAX(dy, cand.fY - (cur.fY + cur.fHeight));
			dy = SLIM_MAX(dy, cur.fY - (cand.fY + cand.fHeight));

			d = SLIM_ABS(dx) + dy * 5; /* Ugh! Heuristic */
			if (dy > 0) d += 30; /* Heuristic! */

			if (dy <= dx && 
#endif
				(d < next_d || 
				 (d == next_d && 
				  SLIM_ABS(cand_baseline - cur_baseline) < SLIM_ABS(next_baseline - cur_baseline)))) {
				next_d = d;
				next_left = cand_left;
				next_baseline = cand_baseline;
				next_pix = info->fFocusedEventTarget;
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
				next_prio = prio;
#endif
			}
		}
		if (!info->fEventTarget[SLIM_RIGHT])
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, info->fEventTarget[SLIM_RIGHT], 0, 0);
		TRect_SetRect(&cand, &info->fFocusedTargetRect);
		TSupFocusHandler_TargetExInfo(self, info, &cand_left, &cand_baseline);
	}
	if (next_pix) {
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, next_pix, 0, 0);
	}
	return next_pix;
}

/* Calculate the coverage width of vertical searching 
 * @param:
 *   in_n: how precise (narrow). if 0, returns width of viewport.
 */
static slim_int
TSupFocusHandler_CalcCoverage_Right(
	TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc, slim_int in_n)
{
	TFocusMoveInfo info, prev_info, back_info;
	slim_pix pix, prev_pix, back_pix;
	slim_int left;

	info = *in_cur_info;
	pix = in_cur_info->fFocusedEventTarget;
	
	while (in_n > 0) {
		prev_info = info;
		prev_pix = pix;

		pix = TSupFocusHandler_FindNextFocusTarget_LR
			(self, in_window, &prev_info, in_view, in_doc, SLIM_RIGHT, &info);
		if (pix == slim_pix_nil) break;

		TSupFocusHandler_TargetExInfo(self, &info, &left, slim_nil);
		if (left >= in_view->fX + in_view->fWidth) break;

		back_pix = TSupFocusHandler_FindNextFocusTarget_LR(self, in_window, &info, in_view, in_doc, SLIM_LEFT, &back_info);
		if (back_pix == prev_pix) {
			return ((left + TFocusMoveInfo_Right(&prev_info)) / 2);
		} else {
			left = TSupFocusHandler_CalcCoverage_Left(self, in_window,
												   &info, in_view, in_doc, 1);
			if (left >= TFocusMoveInfo_Right(in_cur_info)) {
				return left;
			}
		}
		in_n--;
	}
	return in_view->fX + in_view->fWidth;
}

/* Calculate the coverage width of vertical searching 
 * @param:
 *   in_n: how precise (narrow). if 0, returns width of viewport.
 */
static slim_int
TSupFocusHandler_CalcCoverage_Left(
	TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc, slim_int in_n)
{
	TFocusMoveInfo info, prev_info, back_info;
	slim_int left;
	slim_pix pix, prev_pix, back_pix;

	info = *in_cur_info;
	pix = in_cur_info->fFocusedEventTarget;
	
	while (in_n > 0) {
		prev_info = info;
		prev_pix = pix;

		pix = TSupFocusHandler_FindNextFocusTarget_LR
			(self, in_window, &prev_info, in_view, in_doc, SLIM_LEFT, &info);
		if (pix == slim_pix_nil) break;
		if (TFocusMoveInfo_Right(&info) < in_view->fX) break;

		back_pix = TSupFocusHandler_FindNextFocusTarget_LR(self, in_window, &info, in_view, in_doc, SLIM_RIGHT, &back_info);
		if (back_pix == prev_pix) {
			TSupFocusHandler_TargetExInfo(self, &prev_info, &left, slim_nil);
			return ((left + TFocusMoveInfo_Right(&info)) / 2);
		} else {
			slim_int right;
			right = TSupFocusHandler_CalcCoverage_Right(self, in_window,
													 &info, in_view, in_doc, 1);
			TSupFocusHandler_TargetExInfo(self, in_cur_info, &left, slim_nil);
			if (right < left) {
				return right;
			}
		}
		in_n--;
	}
	return in_view->fX;
}

/* Look for next event target vertically. */
static slim_pix
TSupFocusHandler_FindNextFocusTarget_UpDn(
	TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc,
	slim_int in_dir, TFocusMoveInfo *out_next_info)
{
	TFocusMoveInfo info;
	slim_pix pix, next_pix, fallback_pix;
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
	slim_int dy, next_dy, fallback_dy;
	slim_int dx, next_dx;
	slim_int cur_left, cur_baseline, left, top, next_baseline, baseline;
#else
	slim_int d, next_d, fallback_d;
	slim_int cur_left, left, top, next_baseline, baseline;
#endif
	slim_int right_border, left_border;
	slim_int scroll_amount = 0;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);
	SLIM_ASSERT(in_cur_info != out_next_info);
	
	if (in_cur_info->fFocusedEventTarget == slim_pix_nil) return slim_pix_nil;

	switch (self->fBase.fBasicScrollUnit[1]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		/* Use Sup Handler */
		scroll_amount = self->fBase.fBasicScrollAmount[1];
		if( in_view->fHeight < scroll_amount){
			scroll_amount = in_view->fHeight;/* in_view->fHeight * 100/100; */
		}
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		scroll_amount = in_view->fHeight * self->fBase.fBasicScrollAmount[1] / 100;
		break;
	}

#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
	TSupFocusHandler_TargetExInfo(self, in_cur_info, &cur_left, &cur_baseline);

	right_border = in_view->fX + in_view->fWidth;
	left_border = in_view->fX;
#else
	TSupFocusHandler_TargetExInfo(self, in_cur_info, &cur_left, slim_nil);

	right_border = TSupFocusHandler_CalcCoverage_Right
		(self, in_window, in_cur_info, in_view, in_doc, 3);
	left_border = TSupFocusHandler_CalcCoverage_Left
		(self, in_window, in_cur_info, in_view, in_doc, 3);
#endif

	/* pix, info: loop variables:
	 * next*: infomations of most feasible event target.
	 */
	info = *in_cur_info;
	fallback_pix = next_pix = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
	fallback_dy = next_dy = next_dx = SLIM_INT_MAX;
#else
	fallback_d = next_d = SLIM_INT_MAX;
#endif

	while (slim_true) {
		pix = info.fEventTarget[(in_dir == SLIM_UP) ? SLIM_LEFT : SLIM_RIGHT];
		if (pix == slim_pix_nil) break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &info, pix, 0, 0);
		top = TFocusMoveInfo_Top(&info);
		if (top == TFocusMoveInfo_Top(in_cur_info)) {
			continue;
		}

#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
		TSupFocusHandler_TargetExInfo(self, &info, &left, &baseline);
#else
		if (next_pix &&
			(in_dir == SLIM_DOWN ? 
			 top > TFocusMoveInfo_Top(out_next_info) :
			 top < TFocusMoveInfo_Top(out_next_info))) {
			break;
		}
#endif
		/* break if info is out of viewport + scroll margin) */
		if (in_dir == SLIM_DOWN) {
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
			if (top >= in_view->fY + in_view->fHeight + scroll_amount ||
				baseline <= in_view->fY) 
				continue;
#else
			if (top >= in_view->fY + in_view->fHeight + scroll_amount) 
				break;
#endif
		} else { 
			SLIM_ASSERT(in_dir == SLIM_UP);
			if (info.fFocusedTargetRect.fY + info.fFocusedTargetRect.fWidth <
				in_view->fY - scroll_amount)
				break;
		}
		
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
		if (in_dir == SLIM_UP) {
			dy = TFocusMoveInfo_Top(in_cur_info) - baseline;
		} else {
			dy = top - cur_baseline;
		}

		if (cur_left >= TFocusMoveInfo_Right(&info)) {
			/*
			 *                   +-------------+
			 *                   | in_cur_info |
			 *                   +-------------+
			 *
			 *          |<- dx ->|
			 *
			 *   +------+
			 *   | info |
			 *   +------+
			 */
			dx = cur_left - TFocusMoveInfo_Right(&info);
		} else if (left >= TFocusMoveInfo_Right(in_cur_info)) {
			/*
			 *   +-------------+
			 *   | in_cur_info |
			 *   +-------------+
			 *
			 *                 |<- dx ->|
			 *
			 *                          +------+
			 *                          | info |
			 *                          +------+
			 */
			dx = left - TFocusMoveInfo_Right(in_cur_info);
		} else {
			/*
			 *      +-------------+
			 *      | in_cur_info |
			 *      +-------------+
			 *
			 *      |<- dx ->|
			 *
			 *  +------------+
			 *  |    info    |
			 *  +------------+
			 *  dx is negative value because in_cur_info and info are horizontally overlapped.
			 */
			dx = SLIM_MAX(cur_left, left) - SLIM_MIN(TFocusMoveInfo_Right(in_cur_info), TFocusMoveInfo_Right(&info));
		}

		if (dx > 0 && dy < 0)
			continue; /* Heuristic. (dx > 0) means that "info" isn't intersected by "in_cur_info". */
		if (left < right_border && TFocusMoveInfo_Right(&info) > left_border &&
			(next_dy > dy || (next_dy == dy && next_dx > dx))) {
			next_dy = dy;
			next_dx = dx;
#else
		TSupFocusHandler_TargetExInfo(self, &info, &left, &baseline);
		d = (left + TFocusMoveInfo_Right(&info)) -
			(cur_left + TFocusMoveInfo_Right(in_cur_info));
		d = SLIM_ABS(d);
		if (left < right_border && TFocusMoveInfo_Right(&info) > left_border &&
			next_d > d) {
			next_d = d;
#endif
			next_pix = pix;
			next_baseline = baseline;
			*out_next_info = info;
		}
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
		if (next_pix == slim_pix_nil && fallback_dy > dy &&
#else
		if (next_pix == slim_pix_nil && fallback_d > d &&
#endif
			left < in_view->fX + in_view->fWidth && 
			TFocusMoveInfo_Right(&info) > in_view->fX) {
			fallback_pix = pix;
#ifdef SLIM_CONFIG_USE_FOCUS_DELTA_Y
			fallback_dy = dy;
#else
			fallback_d = d;
#endif
			*out_next_info = info;
		}
	}
	if (next_pix == slim_pix_nil) return fallback_pix;

	return next_pix;
}

/* Look for next event target vertically. 
 * Simple, but maybe you can't reach some focus targets.
 * Compatible with DTV-Advanced Edition */
static slim_pix
TSupFocusHandler_FindNextFocusTarget_UpDn_Simple(
		TSupFocusHandler *self, TBrowserWindow *in_window,
		TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc,
		 slim_int in_dir, TFocusMoveInfo *out_next_info)
{
	TFocusMoveInfo *info;
	slim_pix pix;
	TRect cand, next, cur;
	slim_int dir, d, dx, dy;
	slim_int cur_left, cand_left, next_left, cur_baseline, cand_baseline, next_baseline;
	slim_bool ok, ok2;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);

	cur_left = cand_left = next_left = cur_baseline = cand_baseline = next_baseline = 0;
	info = out_next_info;
	pix = in_cur_info->fFocusedEventTarget;
	TRect_SetRect(&cur, (pix != slim_pix_nil)
		? &in_cur_info->fFocusedTargetRect : in_view);
	dx = SLIM_INT_MAX;
	*out_next_info = *in_cur_info;

	dir = SLIM_RIGHT;
	if (in_dir == SLIM_UP) {
		dir = SLIM_LEFT;
	}

	if (pix == slim_pix_nil) {
		cur_left = in_view->fX;
		cur_baseline = in_view->fY;
		if (dir == SLIM_LEFT) {
			cur_baseline += in_view->fHeight;
		}
		pix = info->fEventTarget[dir];
		if (pix == slim_pix_nil)
			pix = TSupFocusHandler_FindFirstFocusTarget(self, info, in_view, in_dir);
		if (pix == slim_pix_nil)
			return slim_pix_nil;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, pix, 0, 0);
		TRect_SetRect(&cand, &info->fFocusedTargetRect);
		TSupFocusHandler_TargetExInfo(self, info, &cand_left, &cand_baseline);
	} else {
		while ((pix = info->fEventTarget[dir]) != slim_pix_nil) {
			TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, info->fEventTarget[dir], 0, 0);
			TRect_SetRect(&cand, &info->fFocusedTargetRect);
			TSupFocusHandler_TargetExInfo(self, in_cur_info, &cur_left, &cur_baseline);
			TSupFocusHandler_TargetExInfo(self, info, &cand_left, &cand_baseline);
			dy = cand.fY - cur.fY;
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
			default:
				SLIM_ASSERT(slim_false);
			}
			if (ok)
				break;
		}
		if (pix == slim_pix_nil)
			return slim_pix_nil;
	} 

	next = cand;
	next_left = cand_left;
	next_baseline = cand_baseline;
	ok = (next_left < cur.fX + cur.fWidth && next.fX + next.fWidth > cur_left);
	while (slim_true) {
		dy = cand.fY - next.fY;
		if ((in_dir == SLIM_UP   && dy < 0) ||
		    (in_dir == SLIM_DOWN && dy > 0)) {
			if (ok)
				break;
		}
		dy =cand.fY - cur.fY;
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
				pix = info->fFocusedEventTarget;
				ok = ok2;
			}
		}
		if (!info->fEventTarget[dir])
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, info->fEventTarget[dir], 0, 0);
		TRect_SetRect(&cand, &info->fFocusedTargetRect);
		TSupFocusHandler_TargetExInfo(self, info, &cand_left, &cand_baseline);
	}

	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, info, pix, 0, 0);
	return pix;
}

/* Look for next focus target.
 * @param:
 *  in_cur_info: current FocusTarget info.
 *  out_next_info: next focus target info.
 * @return:
 *  pix of next focus target or
 *  slim_pix_nil if no suitable target 
 */
static slim_pix
TSupFocusHandler_FindNextFocusTarget(
	TSupFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view, TRect *in_doc,
	slim_int in_dir, TFocusMoveInfo *out_next_info)
{
	if (in_dir == SLIM_UP || in_dir == SLIM_DOWN) {
		if (self->fBase.fType == SLIM_NF_BRFOCUS_TYPE_SUP) {
			return TSupFocusHandler_FindNextFocusTarget_UpDn(self, in_window,
						in_cur_info, in_view, in_doc, in_dir, out_next_info);
			/*
			return TSupFocusHandler_FindNextFocusTarget_UpDn_Simple(self, in_window,
															in_cur_info, in_view, in_doc,
															in_dir, out_next_info);
			*/
		} else {
		return TSupFocusHandler_FindNextFocusTarget_UpDn(self, in_window,
															in_cur_info, in_view, in_doc,
															in_dir, out_next_info);
		}
	}
	SLIM_ASSERT(in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT);
	return TSupFocusHandler_FindNextFocusTarget_LR(self, in_window,
													  in_cur_info, in_view, in_doc,
													  in_dir, out_next_info);
}

/* Find next frame to focus 
 * @param:
 *  in_window: current window.
 *  in_pane:  current pane.
 *  *inout_target_rect: current target rect, based on pane.
 *    when new pane is found, this is conveted into new pane's coordinate.
 * @return:
 *    if new pane is found, return it. othewise return slim_nil.
 */
static TBrowserPane *
TSupFocusHandler_FindNextFrame(TSupFocusHandler *self,
							   TBrowserWindow *in_window,
							   TBrowserPane *in_pane,
							   slim_int in_dir,
							   TRect *inout_target_rect)
{
	TBrowserPane *cur, *cand, *root;
	TRect cur_r, cand_r, src_r, target_r;
	slim_int cx, cy, cand_d, dx, dy;
	TBrowserPaneTraverse trav;
	slim_int dir;

	(*self->fGetPaneRectProc)(in_pane->fAWSPane, &src_r);
	TRect_SetRect(&target_r, inout_target_rect);
	TRect_Offset(&target_r, src_r.fX, src_r.fY);
	cx = target_r.fX + target_r.fWidth / 2;
	cy = target_r.fY + target_r.fHeight / 2;

	root = in_pane;
	while (root->fParent != slim_nil && (root->fPaneFlag & SLIM_PANE_IFRAMEROOT) == 0) {
		root = root->fParent;
	}

	cand = slim_nil; cand_d = SLIM_INT_MAX;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &cur, &dir);
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		TBrowserPaneTraverse_Next(&trav, &cur, &dir);
		if (dir == SLIM_DOWN) {
			if (cur->fPaneFlag & SLIM_PANE_IFRAMEROOT || cur->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
				TBrowserPaneTraverse_SkipDescendants(&trav);
			} else if (!(cur->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT | SLIM_PANE_FRAMESET_NEST)) &&
						cur != in_pane && !(cur->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				(*self->fGetPaneRectProc)(cur->fAWSPane, &cur_r);
				switch (in_dir) {
				case SLIM_UP:
					if (cur_r.fY + cur_r.fHeight > src_r.fY) {
						continue;
					}
					break;
				case SLIM_DOWN:
					if (cur_r.fY < src_r.fY + src_r.fHeight) {
						continue;
					}
					break;
				case SLIM_LEFT:
					if (cur_r.fX + cur_r.fWidth > src_r.fX) {
						continue;
					}
					break;
				case SLIM_RIGHT:
					if (cur_r.fX < src_r.fX + src_r.fWidth) {
						continue;
					}
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				if (!TRect_IsEmpty(&cur_r)) {
					dx = 0;
					dx = SLIM_MAX(dx, cx - (cur_r.fX + cur_r.fWidth));
					dx = SLIM_MAX(dx, cur_r.fX - cx);
					dy = 0;
					dy = SLIM_MAX(dy, cy - (cur_r.fY + cur_r.fHeight));
					dy = SLIM_MAX(dy, cur_r.fY - cy);
					if (dx + dy < cand_d) {
						cand = cur; cand_d = dx + dy;
					}
				}
			}
		}
	}

	if (cand != slim_nil) {
		(*self->fGetPaneRectProc)(cand->fAWSPane, &cand_r);
		TRect_Offset(&target_r, -cand_r.fX, -cand_r.fY);
		TRect_SetRect(inout_target_rect, &target_r);
	}
	return cand;
}

/* Look for next event target in given pane.
 * in_pane:  frame from which new focus target will be found.
 * in_target_rect: current target rect transrated into `in_pane''s 
 *                 coordinate.
 * in_dir: direction
 */
static slim_pix
TSupFocusHandler_FindNextFocusTargetOnPane(TSupFocusHandler *self, 
										   TBrowserPane *in_pane,
										   TRect *in_target_rect,
										   slim_int in_dir)
{
	return in_pane->fFocusedEventTarget;
}

static slim_pix
TSupFocusHandler_FindNextFocusValidImage(TSupFocusHandler *self, TPageDepot *in_depot,
								 slim_int in_dir)
{
	slim_pix pix, found_pix = slim_pix_nil;
	TPageFocusTarget *target;
	TPageEmbed *page_embed;
	slim_bool valid;

	if(in_dir == SLIM_EVT_PREV){
		pix = TPageDepot_LastChild(in_depot, in_depot->fImageEntryList);
	}else{
		pix = TPageDepot_FirstChild(in_depot, in_depot->fImageEntryList);
	}

	while(pix){
		target = TPageDepot_LockItem(in_depot, pix);
		valid =  slim_false;
		switch (target->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
			if (target->uImageEntry.fPageImage) {
				valid = TPageDepot_IsValidImage(in_depot,
					TPageDepot_ParentItem(in_depot, target->uImageEntry.fPageImage));
			}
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
		TPageDepot_UnlockItem(in_depot, pix);
		if (valid) {
			found_pix = pix;
			break;
		}
		if(in_dir == SLIM_EVT_PREV)
			pix = TPageDepot_PrevItem(in_depot, pix);
		else
			pix = TPageDepot_NextItem(in_depot, pix);
	}
	return found_pix;
}

/* Use Sup Handler */
static slim_pix
TSupFocusHandler_FindNextValidImage(TSupFocusHandler *self, TBrowserWindow *in_window,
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
			pix = TSupFocusHandler_FindNextFocusValidImage(self, depot, SLIM_EVT_PREV);
		break;
	default:	/* case SLIM_RIGHT: case SLIM_DOWN: */
		pix = in_cur_info->fEventTarget[SLIM_EVT_NEXT];
		if (!pix && (in_cyclic || !in_cur_info->fFocusedEventTarget))
			pix = TSupFocusHandler_FindNextFocusValidImage(self, depot, SLIM_EVT_NEXT);
		break;
	}
	if(!pix){
		return pix;
	}
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, out_next_info, pix, 0, 0);
	return out_next_info->fFocusedEventTarget;
}


/* Use Sup Handler */
/* for Select Image Mode */
static slim_pix
TSupFocusHandler_JumpToNext_Image(TSupFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir, 
									TRect *out_view_r,TRect *out_cur_view_r, TBrowserPane **out_new_pane)
{
	TFocusMoveInfo cur_info, next_info;
	slim_pix next_pix;
	slim_bool cyclic;
	TPageLayout *layout;

	next_pix = slim_pix_nil;

	TBrowser_FocusMoveInfo(in_self->fBase.fBrowser, in_window, &cur_info, 0, 0);

	if (!cur_info.fFocusedPane)
	{
		return next_pix;
	}

	layout = &cur_info.fFocusedPane->fPageLayout;
	TRect_SetXYWH(out_view_r, layout->fDisplayLeft, layout->fDisplayTop,
		TPageLayout_ContentWidth(layout), TPageLayout_ContentHeight(layout));

	cyclic = (in_self->fBase.fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC) ? slim_true : slim_false;

	next_pix = TSupFocusHandler_FindNextValidImage(in_self, in_window, &cur_info, in_dir, cyclic, &next_info);
	*out_new_pane   = next_info.fFocusedPane;

	if (next_pix != slim_pix_nil) {
		*out_cur_view_r = next_info.fFocusedTargetRect;
	} else {
		*out_cur_view_r = cur_info.fFocusedTargetRect;
	}

	if( ( next_info.fFocusedTargetRect.fX == cur_info.fFocusedTargetRect.fX )&&
		( next_info.fFocusedTargetRect.fY == cur_info.fFocusedTargetRect.fY ) )
	{
		/* same position */
		next_pix = slim_pix_nil;
	}
	return next_pix;
}


/* Use Sup Handler */
static slim_int
TSupFocusHandler_SearchNext_4Way_GetMoveType(TFocusHandler *in_self,TBrowserWindow * in_window, slim_int in_dir,
											TRect * out_view_r,TRect * out_cur_view_r, TBrowserPane **out_new_pane, 
											slim_pix *out_next_pix)
{
	slim_int  dx, dy;
	TFocusMoveInfo cur_info, next_info;
	TRect cur_r,doc_r,target_r; 
	TPageLayout *layout;
	slim_bool key_dir, new_focus;
	slim_bool vertical, go_ahead; 
	TSupFocusHandler *self = (TSupFocusHandler*)in_self;

	new_focus = slim_false;

	vertical = (in_dir == SLIM_UP   || in_dir == SLIM_DOWN);
	key_dir  = (in_dir == SLIM_DOWN || in_dir == SLIM_RIGHT);

	/* Check Select Image Mode */
	if (in_window->fFocusedPane == slim_nil){
		return SLIM_E_GENERIC;
	}

	if (TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_window->fFocusedPane))){
		*out_next_pix = TSupFocusHandler_JumpToNext_Image(self, in_window, in_dir, 
												out_view_r, out_cur_view_r, out_new_pane);
		return SUP_MOVE_IMAGE;
	}

	/* Get currently data */
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);

	if (!cur_info.fFocusedPane)
	{
		return SLIM_E_GENERIC;
	}

	layout = &cur_info.fFocusedPane->fPageLayout;
	TRect_SetXYWH(out_cur_view_r, layout->fDisplayLeft, layout->fDisplayTop, TPageLayout_ContentWidth(layout), TPageLayout_ContentHeight(layout));
	TRect_SetXYWH(&doc_r, 0, 0, layout->fDocumentWidth, layout->fDocumentHeight);
    *out_view_r = *out_cur_view_r;

	/* Try to scroll whitin current focus target */
	if (cur_info.fFocusedEventTarget) {
		cur_r = cur_info.fFocusedTargetRect;
		TRect_IntersectRect(&cur_r, &doc_r, &cur_r);
		dx = TSupFocusHandler_ScrollAmountForCurrentTarget(self, cur_r.fX, cur_r.fWidth, out_view_r->fX, out_view_r->fWidth, slim_false, key_dir);
		dy = TSupFocusHandler_ScrollAmountForCurrentTarget(self, cur_r.fY, cur_r.fHeight, out_view_r->fY, out_view_r->fHeight, slim_true, key_dir);
		
		if (vertical && dy != 0) {
			TSupFocusHandler_ScrolledViewRectX(self, &doc_r, 0, dy, out_view_r);
			goto finish;
		} else if (!vertical && dx != 0) {
			TSupFocusHandler_ScrolledViewRectX(self, &doc_r, dx, 0, out_view_r);
			goto finish;
		}
	}

	/* Try to find next focus target, which can be out of viewport. */
	*out_next_pix = TSupFocusHandler_FindNextFocusTarget(self, in_window, &cur_info, out_view_r, &doc_r, in_dir, &next_info);

	if (!TRect_IntersectRect(&next_info.fFocusedTargetRect, &doc_r, slim_nil)){
		/* in abnormal case (such as imagemap area outside image), 
		 * there are event target outside canvas... */
		*out_next_pix = slim_pix_nil;
	}

	if (*out_next_pix == slim_pix_nil) {
		/* if not found, scroll or activate other frame. */
		TSupFocusHandler_ScrolledViewRect(self, &doc_r, in_dir, out_view_r);
		if (TRect_IsEqual(out_view_r, out_cur_view_r)) {
			if (self->fGetPaneRectProc) {
				TRect r;

				if (cur_info.fFocusedEventTarget) {
					r = cur_info.fFocusedTargetRect;
					TRect_IntersectRect(&r, out_view_r, &r);
				} else {
					TRect_SetXYWH(&r, out_view_r->fX, out_view_r->fY, 1, 1);
				}
				TRect_Offset(&r, -out_view_r->fX, -out_view_r->fY);

				/* check FrameIn mode or not. FrameIn : slim_true */
				if(TBrowserWindow_SelectedPane(in_window) == slim_false){
					/* check other frame */
					*out_new_pane = (TBrowserPane * )TSupFocusHandler_FindNextFrame(self, in_window, 
															  in_window->fFocusedPane,
															  in_dir, &r);
					if (*out_new_pane) {
						layout = &(*out_new_pane)->fPageLayout;
						TRect_Offset(&r, -layout->fDisplayLeft, -layout->fDisplayTop);
						*out_next_pix = TSupFocusHandler_FindNextFocusTargetOnPane(self, *out_new_pane, &r, in_dir);
						return SUP_MOVE_FRAME;
					}
				}
			}
		}
	} else {
		TRect_SetRect(&target_r, &next_info.fFocusedTargetRect);

		dx = TSupFocusHandler_ScrollAmountForNextTarget(self, 
				target_r.fX, target_r.fWidth, out_view_r->fX, out_view_r->fWidth,
				slim_false, key_dir, slim_false);
		dy = TSupFocusHandler_ScrollAmountForNextTarget(self, 
				target_r.fY, target_r.fHeight, out_view_r->fY, out_view_r->fHeight,
				slim_true, key_dir, slim_false);

		/* check  SUP_MOVE_FOCUS or SUP_MOVE_SCROL */
		if (vertical) {
			/* SLIM_DOWN or  SLIM_UP */
			if (dy != 0)
				TSupFocusHandler_ScrolledViewRectX(self, &doc_r, 0, dy, out_view_r);
			if (target_r.fY + target_r.fHeight > out_view_r->fY &&
				out_view_r->fY + out_view_r->fHeight > target_r.fY) {
				new_focus = slim_true;
			}
		} else {
			if (dx != 0)
				TSupFocusHandler_ScrolledViewRectX(self, &doc_r, dx, 0, out_view_r);
			if (target_r.fX + target_r.fWidth > out_view_r->fX &&
				out_view_r->fX + out_view_r->fWidth > target_r.fX) {
				new_focus = slim_true;
			}
		}
	}
finish:

    switch (in_dir) {
    case SLIM_DOWN:
        go_ahead = (out_view_r->fY >= out_cur_view_r->fY);  break;
    case SLIM_UP:
        go_ahead = (out_view_r->fY <= out_cur_view_r->fY);  break;
    default:
        go_ahead = slim_true;  break;
    }

	if (*out_next_pix != slim_pix_nil && new_focus && go_ahead &&
		(TRect_IntersectRect(out_view_r, &target_r, slim_nil))) {
		*out_new_pane = next_info.fFocusedPane;
		return SUP_MOVE_FOCUS;
	} else {
		if (! go_ahead) {
			out_view_r = out_cur_view_r;
			TSupFocusHandler_ScrolledViewRect(self, &doc_r, in_dir, out_view_r);
		}
		*out_new_pane = cur_info.fFocusedPane;
		return SUP_MOVE_SCROL;
	}

}

static slim_pix
TSupFocusHandler_SearchNext_4Way(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	slim_int  dx, dy;
	TRect view_r,cur_view_r; 
	slim_pix next_pix;
	TBrowserPane *new_pane;
	TFocusMoveInfo cur_info;

	TSupFocusHandler *self = (TSupFocusHandler*)in_self;
	slim_int ch_ret;

	new_pane = slim_nil;
	next_pix = slim_pix_nil;

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
	if (!cur_info.fFocusedPane)
	{
		return next_pix;
	}

	ch_ret = TSupFocusHandler_SearchNext_4Way_GetMoveType(in_self,in_window,in_dir,
										&view_r, &cur_view_r, &new_pane, &next_pix);
	
	if (out_pane) {
		*out_pane = new_pane;
	}

	if(new_pane == slim_nil){
		return next_pix;		
	}

	switch(ch_ret){
    case SUP_MOVE_FRAME:
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		break;
    case SUP_MOVE_FOCUS:
		dx = view_r.fX - cur_view_r.fX;
		dy = view_r.fY - cur_view_r.fY;
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, dx, dy);
		break;
    case SUP_MOVE_SCROL:
		TBrowser_PaneScrollTo(self->fBase.fBrowser, new_pane, view_r.fX, view_r.fY);
		if (cur_info.fFocusedPane->fFocusedEventTarget == slim_pix_nil) {
			TPageDepot_AutoSetFocus(&cur_info.fFocusedPane->fPageDepot);
		}
		break;
    case SUP_MOVE_IMAGE:
		if (next_pix){
			TBrowser_SetFocus(in_self->fBrowser, in_window, new_pane, next_pix, 0, 0);
		}

		if (cur_view_r.fWidth >= view_r.fWidth || cur_view_r.fX < view_r.fX){
			dx = cur_view_r.fX - view_r.fX;
		}else if (cur_view_r.fX + cur_view_r.fWidth > view_r.fX + view_r.fWidth){
			dx = (cur_view_r.fX + cur_view_r.fWidth) - (view_r.fX + view_r.fWidth);
		}else{
			dx = 0;
		}

		if (cur_view_r.fHeight >= view_r.fHeight || cur_view_r.fY < view_r.fY){
			dy = cur_view_r.fY - view_r.fY;
		}else if (cur_view_r.fY + cur_view_r.fHeight > view_r.fY + view_r.fHeight){
			dy = (cur_view_r.fY + cur_view_r.fHeight) - (view_r.fY + view_r.fHeight);
		}else{
			dy = 0;
		}

		TBrowser_PaneScrollBy(self->fBase.fBrowser, cur_info.fFocusedPane, dx, dy);
		break;
	default:
        break;
	}
	
	return next_pix;
}

/* Use Sup Handler */
slim_bool
TSupFocusHandler_SearchNext_4WayGuaidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir)
{
	TRect view_r,cur_view_r; 
	slim_pix next_pix;
	TBrowserPane *new_pane;
	slim_int ch_ret;
	slim_int guaid_ret;
	TSupFocusHandler *self = (TSupFocusHandler*)in_self;

	/* Get Move Type */
	ch_ret = TSupFocusHandler_SearchNext_4Way_GetMoveType(in_self,in_window,in_dir,
										&view_r, &cur_view_r, &new_pane, &next_pix);

	/* Check Key guaidance */
	guaid_ret = slim_false;

	if(new_pane == slim_nil){
		return guaid_ret;		
	}

	switch(ch_ret){
    case SUP_MOVE_FRAME:
    case SUP_MOVE_FOCUS:
		guaid_ret = slim_true;
		break;
	case SUP_MOVE_SCROL:
		/* scroll check : TBrowser_Sup_PaneIsScrollable */
		guaid_ret = TBrowser_Sup_PaneIsScrollableByKey(in_self->fBrowser, new_pane, in_dir);
		break;
	case SUP_MOVE_IMAGE:
		/* check Next target */
		if( next_pix != slim_pix_nil)
		{
			guaid_ret = slim_true;
		}
	default:
        break;
	}
	
	return guaid_ret;
}

/* API */

void
TSupFocusHandler_Initialize(TSupFocusHandler *self, TBrowser *in_browser)
{
	TFocusHandler_Initialize(&self->fBase, in_browser);
	TFocusHandler_SetHandlerType(&self->fBase, SLIM_NF_BRFOCUS_TYPE_CUSTOM);
	self->fBase.fCustomFocusHandlerProc = TSupFocusHandler_SearchNext_4Way;
	self->fGetPaneRectProc = slim_nil;
	/* TODO: cache */
}

/* Use Sup Handler */
void
TSupFocusHandler_Finalize(TSupFocusHandler *self)
{
	TFocusHandler_Finalize((TFocusHandler *)self);
	self->fBase.fCustomFocusHandlerProc = slim_nil;
	self->fGetPaneRectProc = slim_nil;
	/* TODO: cache */
}

