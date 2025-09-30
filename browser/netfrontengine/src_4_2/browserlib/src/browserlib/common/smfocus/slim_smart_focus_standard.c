/*
	slim_smart_focus_standard.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/smfocus/smfstd.h>
#include <slim/package/libbrow/smfocus/smfvert.h>
#include <slim/package/libbrow/smfocus/smfcs.h>

enum {
	SLIM_SMART_FOCUS_STD_PART_FIRST,
	SLIM_SMART_FOCUS_STD_PART_SECOND,
	SLIM_SMART_FOCUS_STD_PARTS
};

enum{
	SLIM_SMART_FOCUS_STD_PRIORITY_NONE    = 0,
	SLIM_SMART_FOCUS_STD_PRIORITY_XXX_LOW = 1,
	SLIM_SMART_FOCUS_STD_PRIORITY_XX_LOW  = 2,
	SLIM_SMART_FOCUS_STD_PRIORITY_X_LOW   = 3,
	SLIM_SMART_FOCUS_STD_PRIORITY_LOW     = 4,
	SLIM_SMART_FOCUS_STD_PRIORITY_MIDDLE  = 5,
	SLIM_SMART_FOCUS_STD_PRIORITY_HIGH    = 6,
	SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH  = 7,
	SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH = 8,
	SLIM_SMART_FOCUS_STD_PRIORITY_LEVELS
};

#define TSmartStandardFocusHandler_SearchNext_4Way_GetMoveType_ByGuidance(self, in_window, in_dir, out_view_rect, out_cur_view_rect, out_new_pane, out_next_pix) TSmartStandardFocusHandler_SearchNext_4Way_GetMoveTypeX((self), (in_window), (in_dir), (out_view_rect), (out_cur_view_rect), (out_new_pane), (out_next_pix), slim_true)
#define TSmartStandardFocusHandler_SearchNext_4Way_GetMoveType(self, in_window, in_dir, out_view_rect, out_cur_view_rect, out_new_pane, out_next_pix) TSmartStandardFocusHandler_SearchNext_4Way_GetMoveTypeX((self), (in_window), (in_dir), (out_view_rect), (out_cur_view_rect), (out_new_pane), (out_next_pix), slim_false)


/* This function returns SMART_FOCUS_TARGET_ position for AutoSetFocus or similar function. */
static slim_int
SmartStandardFocusHandler_GetTargetPositionFromDirection(slim_int in_dir)
{
	switch (in_dir) {
	case SLIM_UP:
		return SLIM_SMART_FOCUS_TARGET_BOTTOM;
	case SLIM_DOWN:
		return SLIM_SMART_FOCUS_TARGET_TOP;
	case SLIM_LEFT:
		return SLIM_SMART_FOCUS_TARGET_RIGHT;
	case SLIM_RIGHT:
		return SLIM_SMART_FOCUS_TARGET_LEFT;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SMART_FOCUS_TARGET_BOTTOM;
	}
}


static slim_bool
TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(TSmartStandardFocusHandler *self, TBrowserPane *in_pane)
{
	TRect view_rect, doc_rect;

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, &doc_rect);
	if (view_rect.fY - doc_rect.fY < (doc_rect.fY + doc_rect.fHeight) - (view_rect.fY + view_rect.fHeight)) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static slim_bool
TSmartStandardFocusHandler_IsQualifiedByDirection_LR(
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_search_rect,
	TFocusMoveInfo *in_cur_info, TFocusMoveInfo *in_cand_info,
	slim_int in_target_border, slim_int in_list_dir,
	slim_int in_start_x, slim_int in_end_x, slim_int in_start_y, slim_int in_end_y)
{
	TFocusMoveInfo target_info;
	TRect tar_rect;
	slim_pix cur_pix, cand_pix, target_pix;
	slim_int target_top, target_bottom, target_left, target_right, target_ex_left;
	slim_int target_point_x, target_point_y;
	slim_int right_border, left_border;
	slim_int list_dir;

	if (!SmartFocusHandler_GetDisplayListDirection(&self->fBase, in_list_dir, &list_dir)) {
		list_dir = in_list_dir;
	}

	right_border = SLIM_MAX(in_start_x, in_end_x);
	left_border = SLIM_MIN(in_start_x, in_end_x);

	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	cand_pix = TFocusMoveInfo_FocusedTarget(in_cand_info);

	target_pix = TFocusMoveInfo_FocusTarget(in_cur_info, list_dir);
	if (target_pix == slim_pix_nil) {
		return slim_true;
	}
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &target_info, target_pix, 0, 0);


	for (;;) {
		target_top = TFocusMoveInfo_Top(&target_info);
		target_bottom = TFocusMoveInfo_Bottom(&target_info);
		target_left = TFocusMoveInfo_Left(&target_info);
		target_right = TFocusMoveInfo_Right(&target_info);
		target_point_y = (in_target_border == SLIM_SMART_FOCUS_BORDER_TOP) ? target_top : target_bottom;
		TRect_SetXYXY(&tar_rect, target_left, target_top, target_right, target_bottom);
		TSmartStandardFocusHandler_TargetExInfo(self, &target_info, &target_ex_left, slim_nil);

		if ((in_list_dir == SLIM_EVT_PREV && target_bottom < in_search_rect->fY) ||
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
			(in_list_dir == SLIM_EVT_NEXT_ALT && target_top > in_search_rect->fY + in_search_rect->fHeight)) {
#else
			(in_list_dir == SLIM_EVT_NEXT && target_top > in_search_rect->fY + in_search_rect->fHeight)) {
#endif
			break;
		}

		if (target_right >= left_border &&
			target_left <= right_border &&
			target_point_y >= in_start_y &&
			target_point_y <= in_end_y &&
			target_left == target_ex_left &&
			target_pix != cur_pix &&
			target_pix != cand_pix &&
			TRect_IntersectRect(&tar_rect, in_search_rect, slim_nil)) {

			target_point_x = in_start_x * (in_end_y - in_start_y) + (target_point_y - in_start_y) * (in_end_x - in_start_x);

			/*
			 * target_point_x = in_start_x + (target_point_y - in_start_y) * (in_end_x - in_start_x) / (in_end_y - in_start_y);
			 *
			 *                     (start_x, start_y)
			 *                          +
			 *             target      /
			 *   +---------------------------+
			 *   |                   /       |
			 *   |                  /        |
			 *   |                 /         |
			 *   +----------------+----------+
			 *                   /^
			 *                  / |
			 *  (end_x, end_y) +  |
			 *                    |
			 *                  (target_point_x, target_point_y)
			 *
			 *  Return slim_false if target is intersected by the line (start_x,start_y)-(end_x,end_y).
			 */

			if ((target_point_x > target_left * (in_end_y - in_start_y) &&
				 target_point_x < target_right * (in_end_y - in_start_y))) {
				return slim_false;
			}
		}

		target_pix = TFocusMoveInfo_FocusTarget(&target_info, list_dir);
		if (target_pix == slim_pix_nil)
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &target_info, target_pix, 0, 0);
	}

	return slim_true;
}

/* Cand target is qualified if the path from cur to cand isn't intersected by other objects. */
static slim_bool
TSmartStandardFocusHandler_IsQualified_LR(TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_search_rect, slim_int in_dir,
							 TFocusMoveInfo *in_cur_info, TFocusMoveInfo *in_cand_info,
							 TRect *in_cur_rect, TRect *in_cand_rect, slim_int in_priority)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;
	slim_int start_x, start_y, end_x, end_y;
	slim_int target_border;
	slim_bool ret;

	cur_top = in_cur_rect->fY;
	cur_bottom = cur_top + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = cur_left + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = cand_top + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = cand_left + in_cand_rect->fWidth;

	if (in_priority != SLIM_SMART_FOCUS_STD_PRIORITY_HIGH && in_priority != SLIM_SMART_FOCUS_STD_PRIORITY_LOW) {
		return slim_true;
	}

	if (cur_bottom < cand_top) {
		start_y = cur_bottom;
		end_y = cand_top;
		if (in_dir == SLIM_LEFT) {
			start_x = cur_left;
			end_x = cand_right;
		} else {
			start_x =cur_right;
			end_x = cand_left;
		}
		target_border = SLIM_SMART_FOCUS_BORDER_TOP;
	} else {
		start_y = cand_bottom;
		end_y = cur_top;
		if (in_dir == SLIM_LEFT) {
			start_x = cand_right;
			end_x = cur_left;
		} else {
			start_x = cand_left;
			end_x = cur_right;
		}
		target_border = SLIM_SMART_FOCUS_BORDER_BOTTOM;
	}

#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	if (TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(self, TBrowserWindow_FocusedPane(in_window))) {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_LR(self, in_window,
				in_search_rect, in_cur_info, in_cand_info, target_border,
				SLIM_EVT_PREV_ALT, start_x, end_x, start_y, end_y);
		if (ret) {
			ret = TSmartStandardFocusHandler_IsQualifiedByDirection_LR(self, in_window,
					in_search_rect, in_cur_info, in_cand_info, target_border,
					SLIM_EVT_NEXT_ALT, start_x, end_x, start_y, end_y);
		}
	} else {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_LR(self, in_window,
				in_search_rect, in_cur_info, in_cand_info, target_border,
				SLIM_EVT_PREV, start_x, end_x, start_y, end_y);
		if (ret) {
			ret = TSmartStandardFocusHandler_IsQualifiedByDirection_LR(self, in_window,
					in_search_rect, in_cur_info, in_cand_info, target_border,
					SLIM_EVT_NEXT, start_x, end_x, start_y, end_y);
		}
	}
#else
	ret = TSmartStandardFocusHandler_IsQualifiedByDirection_LR(self, in_window, in_search_rect, in_cur_info, in_cand_info,
							target_border, SLIM_EVT_PREV, start_x, end_x, start_y, end_y);
	if (ret) {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_LR(self, in_window, in_search_rect, in_cur_info, in_cand_info,
								target_border, SLIM_EVT_NEXT, start_x, end_x, start_y, end_y);
	}
#endif

	return ret;
}


static slim_bool
TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_search_rect,
	TFocusMoveInfo *in_cur_info, TFocusMoveInfo *in_cand_info,
	slim_int in_target_border, slim_int in_list_dir, slim_int in_overlap_x,
	slim_int in_start_x, slim_int in_end_x, slim_int in_start_y, slim_int in_end_y)
{
	TFocusMoveInfo target_info;
	TRect tar_rect;
	slim_pix cur_pix, cand_pix, target_pix;
	slim_int target_top, target_bottom, target_left, target_right, target_ex_left;
	slim_int target_point_x, target_point_y;
	slim_int top_border, bottom_border;
	slim_int list_dir;

	if (!SmartFocusHandler_GetDisplayListDirection(&self->fBase, in_list_dir, &list_dir)) {
		list_dir = in_list_dir;
	}

	top_border = SLIM_MIN(in_start_y, in_end_y);
	bottom_border = SLIM_MAX(in_start_y, in_end_y);

	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	cand_pix = TFocusMoveInfo_FocusedTarget(in_cand_info);

	target_pix = TFocusMoveInfo_FocusTarget(in_cur_info, list_dir);
	if (target_pix == slim_pix_nil) {
		return slim_true;
	}
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &target_info, target_pix, 0, 0);

	for (;;) {
		target_top = TFocusMoveInfo_Top(&target_info);
		target_bottom = TFocusMoveInfo_Bottom(&target_info);
		target_left = TFocusMoveInfo_Left(&target_info);
		target_right = TFocusMoveInfo_Right(&target_info);
		target_point_x = (in_target_border == SLIM_SMART_FOCUS_BORDER_LEFT) ? target_left : target_right;
		TRect_SetXYXY(&tar_rect, target_left, target_top, target_right, target_bottom);
		TSmartStandardFocusHandler_TargetExInfo(self, &target_info, &target_ex_left, slim_nil);

		if ((in_list_dir == SLIM_EVT_PREV && target_bottom < in_search_rect->fY) ||
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
			(in_list_dir == SLIM_EVT_NEXT_ALT && target_top > in_search_rect->fY + in_search_rect->fHeight)) {
#else
			(in_list_dir == SLIM_EVT_NEXT && target_top > in_search_rect->fY + in_search_rect->fHeight)) {
#endif
			break;
		}

		if (target_left == target_ex_left &&
			target_pix != cur_pix &&
			target_pix != cand_pix &&
			TRect_IntersectRect(&tar_rect, in_search_rect, slim_nil)) {

			if (in_overlap_x >= 0) {
				target_point_y = (in_target_border == SLIM_SMART_FOCUS_BORDER_TOP) ? target_top : target_bottom;

				if (target_point_y > top_border &&
					target_point_y < bottom_border &&
					target_left < in_end_x &&
					target_right > in_start_x &&
					TRect_IntersectRect(&tar_rect, in_search_rect, slim_nil)) {
					/*
					 *      +------+
					 *      | cand |
					 *      +------+ <- top_border
					 *    +--------+
					 *    | target |
					 *    +--------+ <- target_point_y
					 *   +-----+ <----- bottom_border
					 *   | cur |
					 *   +-----+
					 */
					return slim_false;
				}
			} else {
				if (target_bottom >= top_border &&
					target_top <= bottom_border &&
					target_point_x >= in_start_x &&
					target_point_x <= in_end_x) {

					target_point_y = in_start_y * (in_end_x - in_start_x) + (target_point_x - in_start_x) * (in_end_y - in_start_y);

					/*
					 * target_point_y = start_y + (target_point_x - start_x) * (end_y - start_y) / (end_x - start_x);
					 *
					 *                                  (end_x, end_y)
					 *                                        +
					 *                           target      /
					 *                          +------+    /
					 *                          |      |   /
					 *                          |      |  /
					 *                          |      | /
					 *                          |      |/
					 *                          |      |
					 *                          |     /|
					 *                          |    / |
					 *                          |   /  |
					 *                          |  /   |
					 *                          | /    |
					 *                          |/     |
					 *  (target_point_x,    --> +      |
					 *      target_point_y)    /|      |
					 *                        / |      |
					 *                       /  |      |
					 *                      /   +------+
					 *                     /
					 *                    /
					 *                   +
					 *            (start_x, start_y)
					 *
					 *
					 *  Return slim_false if target is intersected by the line (start_x,start_y)-(end_x,end_y).
					 */

					if ((target_point_y > target_top * (in_end_x - in_start_x) &&
						 target_point_y < target_bottom * (in_end_x - in_start_x))) {
						return slim_false;
					}
				}
			}
		}

		target_pix = TFocusMoveInfo_FocusTarget(&target_info, list_dir);
		if (target_pix == slim_pix_nil)
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &target_info, target_pix, 0, 0);
	}

	return slim_true;
}


static slim_bool
TSmartStandardFocusHandler_IsQualified_UpDown(TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_search_rect, slim_int in_dir,
							 TFocusMoveInfo *in_cur_info, TFocusMoveInfo *in_cand_info,
							 TRect *in_cur_rect, TRect *in_cand_rect)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;
	slim_int start_x, start_y, end_x, end_y;
	slim_int target_border;
	slim_int overlap_x, overlap_y;
	slim_bool ret;

	start_x = end_x = start_y = end_y = 0;
	target_border = SLIM_SMART_FOCUS_BORDER_NONE;

	cur_top = in_cur_rect->fY;
	cur_bottom = cur_top + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = cur_left + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = cand_top + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = cand_left + in_cand_rect->fWidth;

	overlap_x = SLIM_MIN(cur_right, cand_right) - SLIM_MAX(cur_left, cand_left);
	overlap_y = SLIM_MIN(cur_bottom, cand_bottom) - SLIM_MAX(cur_top, cand_top);

	if (overlap_x >= 0) {
		return slim_true;
	}

	if (cur_right < cand_left) {
		start_x =cur_right;
		end_x = cand_left;
		if (in_dir == SLIM_UP) {
			start_y = (overlap_y > 0) ? cur_bottom : cur_top;
			end_y = cand_bottom;
		} else {
			start_y = (overlap_y > 0) ? cur_top : cur_bottom;
			end_y = cand_top;
		}
		target_border = SLIM_SMART_FOCUS_BORDER_LEFT;
	} else {
		start_x = cand_right;
		end_x = cur_left;
		if (in_dir == SLIM_UP) {
			start_y = cand_bottom;
			end_y = (overlap_y > 0) ? cur_bottom : cur_top;
		} else {
			start_y = cand_top;
			end_y = (overlap_y > 0) ? cur_top : cur_bottom;
		}
		target_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
	}

#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	if (TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(self, TBrowserWindow_FocusedPane(in_window))) {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
				in_search_rect, in_cur_info, in_cand_info, target_border,
				SLIM_EVT_PREV_ALT, overlap_x, start_x, end_x, start_y, end_y);
		if (ret) {
			ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
					in_search_rect, in_cur_info, in_cand_info, target_border,
					SLIM_EVT_NEXT_ALT, overlap_x, start_x, end_x, start_y, end_y);
		}
	} else {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
				in_search_rect, in_cur_info, in_cand_info, target_border,
				SLIM_EVT_PREV, overlap_x, start_x, end_x, start_y, end_y);
		if (ret) {
			ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
					in_search_rect, in_cur_info, in_cand_info, target_border,
					SLIM_EVT_NEXT, overlap_x, start_x, end_x, start_y, end_y);
		}
	}
#else
	ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window, in_search_rect, in_cur_info, in_cand_info,
							target_border, SLIM_EVT_PREV, overlap_x, start_x, end_x, start_y, end_y);
	if (ret) {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window, in_search_rect, in_cur_info, in_cand_info,
								target_border, SLIM_EVT_NEXT, overlap_x, start_x, end_x, start_y, end_y);
	}
#endif

	return ret;
}


static slim_bool
TSmartStandardFocusHandler_IsQualified_UpDown2(TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_search_rect, slim_int in_dir,
							 TFocusMoveInfo *in_cur_info, TFocusMoveInfo *in_cand_info,
							 TRect *in_cur_rect, TRect *in_cand_rect)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;
	slim_int start_x, start_y, end_x, end_y;
	slim_int target_border;
	slim_int overlap_x;
	slim_bool ret;

	start_x = end_x = start_y = end_y = 0;
	target_border = SLIM_SMART_FOCUS_BORDER_NONE;

	cur_top = in_cur_rect->fY;
	cur_bottom = cur_top + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = cur_left + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = cand_top + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = cand_left + in_cand_rect->fWidth;

	overlap_x = SLIM_MIN(cur_right, cand_right) - SLIM_MAX(cur_left, cand_left);

	if (overlap_x >= 0) {
		start_x = SLIM_MAX(cur_left, cand_left);
		end_x = SLIM_MIN(cur_right, cand_right);
		if (in_dir == SLIM_UP) {
			start_y = cand_bottom;
			end_y = cur_top;
			target_border = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		} else {
			start_y = cur_bottom;
			end_y = cand_top;
			target_border = SLIM_SMART_FOCUS_BORDER_TOP;
		}
	} else {
		if (cur_right < cand_left) {
			start_x =cur_right;
			end_x = cand_left;
			if (in_dir == SLIM_UP) {
				start_y = cur_top;
				end_y = cand_bottom;
			} else {
				start_y = cur_bottom;
				end_y = cand_top;
			}
			target_border = SLIM_SMART_FOCUS_BORDER_LEFT;
		} else {
			start_x = cand_right;
			end_x = cur_left;
			if (in_dir == SLIM_UP) {
				start_y = cand_bottom;
				end_y = cur_top;
			} else {
				start_y = cand_top;
				end_y = cur_bottom;
			}
			target_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
		}
	}

#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	if (TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(self, TBrowserWindow_FocusedPane(in_window))) {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
				in_search_rect, in_cur_info, in_cand_info, target_border,
				SLIM_EVT_PREV_ALT, overlap_x, start_x, end_x, start_y, end_y);
		if (ret) {
			ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
					in_search_rect, in_cur_info, in_cand_info, target_border,
					SLIM_EVT_NEXT_ALT, overlap_x, start_x, end_x, start_y, end_y);
		}
	} else {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
				in_search_rect, in_cur_info, in_cand_info, target_border,
				SLIM_EVT_PREV, overlap_x, start_x, end_x, start_y, end_y);
		if (ret) {
			ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window,
					in_search_rect, in_cur_info, in_cand_info, target_border,
					SLIM_EVT_NEXT, overlap_x, start_x, end_x, start_y, end_y);
		}
	}
#else
	ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window, in_search_rect, in_cur_info, in_cand_info,
							target_border, SLIM_EVT_PREV, overlap_x, start_x, end_x, start_y, end_y);
	if (ret) {
		ret = TSmartStandardFocusHandler_IsQualifiedByDirection_UpDown(self, in_window, in_search_rect, in_cur_info, in_cand_info,
								target_border, SLIM_EVT_NEXT, overlap_x, start_x, end_x, start_y, end_y);
	}
#endif

	return ret;
}

/* Calculate the priority of two focus target.
 * Return slim_true when first element is superior to sencond.
 */
static slim_bool
SmartStandardFocusHandler_IsSuperior(slim_int in_priority1, slim_int in_dist1, slim_int in_overlap_len1,
									slim_int in_priority2, slim_int in_dist2, slim_int in_overlap_len2)
{
	if (in_priority1 > in_priority2) {
		return slim_false;
	} else if (in_priority1 < in_priority2) {
		return slim_true;
	}

	SLIM_ASSERT(in_priority1 == in_priority2);
	if (in_dist1 < in_dist2) {
		return slim_false;
	} else if (in_dist1 > in_dist2) {
		return slim_true;
	}

	SLIM_ASSERT(in_dist1 == in_dist2);
	if (in_overlap_len1 >= in_overlap_len2) {
		return slim_false;
	} else {
		return slim_true;
	}
}

static slim_bool
SmartStandardFocusHandler_IsSuperior2(slim_int in_priority1, slim_int in_dist1, slim_int in_overlap_len1,
									slim_int in_priority2, slim_int in_dist2, slim_int in_overlap_len2)
{
	if (in_priority1 > in_priority2) {
		return slim_false;
	} else if (in_priority1 < in_priority2) {
		return slim_true;
	}

	SLIM_ASSERT(in_priority1 == in_priority2);
	if (in_overlap_len1 > in_overlap_len2) {
		return slim_false;
	} else if (in_overlap_len1 < in_overlap_len2) {
		return slim_true;
	}

	SLIM_ASSERT(in_overlap_len1 == in_overlap_len2);
	if (in_dist1 <= in_dist2) {
		return slim_false;
	} else {
		return slim_true;
	}
}


/* Calculate amount of scroll to show specified event target.
 * Just calculate, don't scroll.
 * @param:
 *  in_target_pos, in_target_len:  position and size of target
 *  in_view_pos, in_view_len: position and size of viewport.
 *  in_is_y: slim_true iff move accross.
 *  in_is_positive: slim_true iff increasing direction (down or right).
 *  in_adjust: just adjustment.
 */
static slim_int
TSmartStandardFocusHandler_ScrollAmountForNextTarget(TSmartStandardFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										slim_int in_view_pos, slim_int in_view_len,
										slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_adjust)
{
	slim_int i, d1, d2, db = 0, da = 0;

	i = in_is_y ? SLIM_NF_BRFOCUS_COORDINATE_Y : SLIM_NF_BRFOCUS_COORDINATE_X;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);

	switch (self->fBase.fBasicScrollUnit[i]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		db = self->fBase.fBasicScrollAmount[i];		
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


slim_pix
TSmartStandardFocusHandler_FindLUFocusTarget(TSmartStandardFocusHandler *self, 
								TFocusMoveInfo *in_info,
								TRect *in_view_rect)
{
	TPageDepot *depot;
	slim_pix pix, next;
	TPageEventTarget *evt;
	slim_bool ok;

	depot = TBrowserPane_PageDepot(TFocusMoveInfo_FocusedPane(in_info));
	pix = depot->fHeadTabbableEventTarget;
	while (pix) {
		evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
		ok = (evt->fEventTargetFlag &
			  (SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP))
			== SLIM_PAGEEVENT_TARGET_TABSTOP;
		ok = ok && TRect_IntersectRect(&evt->fBoundRect, in_view_rect, slim_nil);
		next = evt->fNeighbor[SLIM_RIGHT];
		TPageDepot_UnlocateItem(depot, pix);
		if (ok) {
			return pix;
		}
		pix = next;
	}
	return slim_pix_nil;
}

static void
TSmartStandardFocusHandler_CalcPosition_LR(
	TSmartStandardFocusHandler *self, slim_int in_dir, TRect *in_cur_rect, TRect *in_cand_rect,
	slim_int *out_priority, slim_int *out_focused_border)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;
	slim_int overlap_x, overlap_y;
	slim_int cur_focused_border = self->fCurFocusedBorder;

	*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_NONE;
	*out_focused_border = SLIM_SMART_FOCUS_BORDER_NONE;

	cur_top = in_cur_rect->fY;
	cur_bottom = in_cur_rect->fY + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = in_cur_rect->fX + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = in_cand_rect->fY + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = in_cand_rect->fX + in_cand_rect->fWidth;

	/* overlap_* is just distance between cur and cand if negative value. */
	overlap_x = SLIM_MIN(cur_right, cand_right) - SLIM_MAX(cur_left, cand_left);
	overlap_y = SLIM_MIN(cur_bottom, cand_bottom) - SLIM_MAX(cur_top, cand_top);

	if (in_dir == SLIM_LEFT) {
		if (cur_focused_border == SLIM_SMART_FOCUS_BORDER_LEFT && cur_left <= cand_left) {
			return;
		}

		if (cand_right <= cur_left) {
			if (overlap_y > 0) {
				/*
				 *            +-----+
				 *  +------+  |     |
				 *  | cand |  | cur |
				 *  +------+  |     |
				 *            +-----+
				 */
				*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH;
			} else {
				if (2 * overlap_x < overlap_y) {
					/*
					 *                +-----+
					 *                | cur |
					 *                +-----+
					 *               /
					 *              /
					 *  +------+   /
					 *  | cand |  /
					 *  +------+ /
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_HIGH;
				} else {
					/*
					 *          +-----+
					 *          | cur |
					 *          +-----+
					 *         /
					 *        /
					 *  +------+
					 *  | cand |
					 *  +------+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_LOW;
				}
			}
		} else if (cand_right < cur_right) {
			if (overlap_y > 0) {
				if (cur_left < cand_left && cur_top < cand_top && cand_bottom < cur_bottom) {
					/*
					 *  +----------+
					 *  |   cur    |
					 *  | +------+ |
					 *  | | cand | |
					 *  | +------+ |
					 *  +----------+
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_LEFT) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_X_LOW;
					}
				} else {
					/*
					 *      +-----+
					 *      | cur |
					 *  +------+  |
					 *  | cand |--+
					 *  +------+
					 *
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_LEFT || cand_left < cur_left) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH;
					}
				}
			}
		} else if (cand_left <= cur_left) {
			if (overlap_y > 0) {
				/*
				 *     +-----+           +---------+
				 *     | cur |           |  cand   |
				 *  +--+-----+--+        | +-----+ |
				 *  |   cand    |   or   | | cur | |
				 *  +--+-----+--+        | +-----+ |
				 *     |     |           |         |
				 *     +-----+           +---------+
				 */
				*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_MIDDLE;
			}
		}


		if (cand_right <= cur_left) {
			/*
			 *           +-----+
			 *  +------+ |     |
			 *  | cand | | cur |
			 *  +------+ |     |
			 *           +-----+
			 */
			*out_focused_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
		} else if (cand_left <= cur_left) {
			if (cand_right < cur_right) {
				/*
				 *         +-----+           +-----+
				 *  +------+     |        +--+---+ |
				 *  | cand | cur |   or   | cand | |
				 *  +------+     |        +--+---+ |
				 *         +-----+           | cur |
				 *                           +-----+
				 */
				if (cur_focused_border == SLIM_SMART_FOCUS_BORDER_LEFT) {
					*out_focused_border = SLIM_SMART_FOCUS_BORDER_LEFT;
				} else {
					*out_focused_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
				}
			} else {
				/*
				 *     +-----+          +------+
				 *  +--+-----+        +-+------+-+
				 *  |  cand  |   or   |   cand   |
				 *  +--+-----+        +-+------+-+
				 *     | cur |          | cur  |
				 *     +-----+          +------+
				 */
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_LEFT;
			}
		} else if (cand_right < cur_right) {
			/*
			 *  +---------+        +----------+
			 *  +------+  |        | +------+ |
			 *  | cand |  |   or   | | cand | |
			 *  +------+  |        | +------+ |
			 *  |   cur   |        |   cur    |
			 *  +---------+        +----------+
			 */
			if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_LEFT) {
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
			}
		}

	} else {
		SLIM_ASSERT(in_dir == SLIM_RIGHT);
		if (cur_focused_border == SLIM_SMART_FOCUS_BORDER_RIGHT && cand_right <= cur_right) {
			return;
		}

		if (cur_right <= cand_left) {
			if (overlap_y > 0) {
				/*
				 *  +-----+
				 *  |     | +------+
				 *  | cur | | cand |
				 *  |     | +------+
				 *  +-----+
				 */
				*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH;
			} else {
				if (2 * overlap_x < overlap_y) {
					/*
					 *             / +------+
					 *            /  | cand |
					 *           /   +------+
					 *          /
					 *         /
					 *  +-----+
					 *  | cur |
					 *  +-----+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_HIGH;
				} else {
					/*
					 *          +------+
					 *          | cand |
					 *          +------+
					 *          /
					 *         /
					 *  +-----+
					 *  | cur |
					 *  +-----+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_LOW;
				}
			}
		} else if (cur_left < cand_left) {
			if (overlap_y > 0) {
				if (cand_right < cur_right && cur_top < cand_top && cand_bottom < cur_bottom) {
					/*
					 *  +----------+
					 *  |   cur    |
					 *  | +------+ |
					 *  | | cand | |
					 *  | +------+ |
					 *  +----------+
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_RIGHT) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_X_LOW;
					}
				} else {
					/*
					 *  +-----+
					 *  | cur |
					 *  |  +------+
					 *  +--| cand |
					 *     +------+
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_RIGHT || cur_right < cand_right) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH;
					}
				}
			}
		} else if (cur_right <= cand_right) {
			if (overlap_y > 0) {
				/*
				 *     +-----+           +---------+
				 *     | cur |           |  cand   |
				 *  +--+-----+--+        | +-----+ |
				 *  |   cand    |   or   | | cur | |
				 *  +--+-----+--+        | +-----+ |
				 *     |     |           |         |
				 *     +-----+           +---------+
				 */
				*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_MIDDLE;
			}
		}


		if (cur_right <= cand_left) {
			/*
			 *  +-----+
			 *  |     | +------+
			 *  | cur | | cand |
			 *  |     | +------+
			 *  +-----+
			 */
			*out_focused_border = SLIM_SMART_FOCUS_BORDER_LEFT;
		} else if (cur_right <= cand_right) {
			if (cur_left < cand_left) {
				/*
				 *  +-----+               +-----+
				 *  |     +------+        | +---+--+
				 *  | cur | cand |   or   | | cand |
				 *  |     +------+        | +---+--+
				 *  +-----+               | cur |
				 *                        +-----+
				 */
				if (cur_focused_border == SLIM_SMART_FOCUS_BORDER_RIGHT) {
					*out_focused_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
				} else {
					*out_focused_border = SLIM_SMART_FOCUS_BORDER_LEFT;
				}
			} else {
				/*
				 *  +-----+             +------+
				 *  +-----+--+        +-+------+-+
				 *  |  cand  |   or   |   cand   |
				 *  +-----+--+        +-+------+-+
				 *  | cur |             |  cur |
				 *  +-----+             +------+
				 */
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_RIGHT;
			}
		} else if (cur_left < cand_left) {
			/*
			 *  +---------+        +----------+
			 *  |  +------+        | +------+ |
			 *  |  | cand |   or   | | cand | |
			 *  |  +------+        | +------+ |
			 *  |   cur   |        |    cur   |
			 *  +---------+        +----------+
			 */
			if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_RIGHT) {
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_LEFT;
			}
		}
	}
}

static void
SmartStandardFocusHandler_CalcDistance_LR(
	slim_int in_dir, TRect *in_cur_rect, TRect *in_cand_rect,
	slim_int in_priority, slim_int *out_d, slim_int *out_overlap_len)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;
	slim_int overlap_x, overlap_y;

	*out_d = SLIM_INT_MAX;
	*out_overlap_len = SLIM_INT_MIN;

	cur_top = in_cur_rect->fY;
	cur_bottom = in_cur_rect->fY + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = in_cur_rect->fX + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = in_cand_rect->fY + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = in_cand_rect->fX + in_cand_rect->fWidth;

	/* overlap_* is just distance between cur and cand if negative value. */
	overlap_x = SLIM_MIN(cur_right, cand_right) - SLIM_MAX(cur_left, cand_left);
	overlap_y = SLIM_MIN(cur_bottom, cand_bottom) - SLIM_MAX(cur_top, cand_top);

	*out_overlap_len = overlap_y;

	switch (in_priority) {
	case SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH:
	case SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH:
	case SLIM_SMART_FOCUS_STD_PRIORITY_X_LOW:
		if (in_dir == SLIM_LEFT) {
			*out_d = cur_right - cand_right;
		} else {
			*out_d = cand_left - cur_left;
		}
		break;
	case SLIM_SMART_FOCUS_STD_PRIORITY_HIGH:
	case SLIM_SMART_FOCUS_STD_PRIORITY_LOW:
		if (in_dir == SLIM_LEFT) {
			*out_d = -overlap_x - 5 * overlap_y;
		} else {
			*out_d = -overlap_x - 5 * overlap_y;
		}
		break;
	case SLIM_SMART_FOCUS_STD_PRIORITY_MIDDLE:
		if (in_dir == SLIM_LEFT) {
			*out_d = cur_right - cand_left;
		} else {
			*out_d = cand_right - cur_left;
		}
		break;
	}
}


static void
TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_view_rect, TRect *in_search_rect,
	TFocusMoveInfo *in_cur_info, TRect *in_cur_rect, slim_int in_dir, slim_int in_list_dir,
	slim_int *inout_priority, slim_int *inout_d, slim_int *inout_overlap_len, slim_int *inout_focused_border,
	slim_pix *out_pix, slim_int *out_focus_part, slim_bool in_guidance)
{
	TFocusMoveInfo cand_info;
	TRect cand_rect;
	slim_pix cur_pix, cand_pix;
	slim_int cand_top, cand_bottom, cand_left, cand_right, cand_ex_bottom, cand_ex_left;
	slim_int priority, d, overlap_len;
	slim_int focused_border;
	slim_int j;
	slim_bool cand_is_wordwrap;
	slim_int list_dir;

	if (!SmartFocusHandler_GetDisplayListDirection(&self->fBase, in_list_dir, &list_dir)) {
		list_dir = in_list_dir;
	}
	
	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	cand_pix = TFocusMoveInfo_FocusTarget(in_cur_info, list_dir);
	if (cand_pix == slim_pix_nil) {
		return;
	}

	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, cand_pix, 0, 0);


	for (;;) {
		cand_top = TFocusMoveInfo_Top(&cand_info);
		cand_bottom = TFocusMoveInfo_Bottom(&cand_info);
		cand_left = TFocusMoveInfo_Left(&cand_info);
		cand_right = TFocusMoveInfo_Right(&cand_info);
		TSmartStandardFocusHandler_TargetExInfo(self, &cand_info, &cand_ex_left, &cand_ex_bottom);

		if (cand_left != cand_ex_left) {
			cand_is_wordwrap = slim_true;
		} else {
			cand_is_wordwrap = slim_false;
		}

		for (j = 1; j <= 2; j++) {
			if (cand_is_wordwrap) {
				if (j == 1) {
					/* First part of wrapped cand-element */
					TRect_SetXYXY(&cand_rect, cand_ex_left, cand_top, cand_right, cand_ex_bottom);
				} else {
					/* Second part of wrapped cand-element */
					TRect_SetXYXY(&cand_rect, cand_left, cand_bottom - (cand_ex_bottom - cand_top), cand_left + 1, cand_bottom);
				}
			} else {
				/* Normal element */
				TRect_SetXYXY(&cand_rect, cand_left, cand_top, cand_right, cand_bottom);
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
				if ((in_list_dir == SLIM_EVT_PREV && cand_rect.fY + cand_rect.fHeight < in_search_rect->fY) ||
					(in_list_dir == SLIM_EVT_NEXT_ALT && cand_rect.fY > in_search_rect->fY + in_search_rect->fHeight)) {
					break;
				}
#endif
			}

			if (TRect_IntersectRect(&cand_rect, in_search_rect, slim_nil) && cand_pix != cur_pix) {

				TSmartStandardFocusHandler_CalcPosition_LR(self, in_dir, in_cur_rect, &cand_rect, &priority, &focused_border);
				if ((priority == SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH || priority == SLIM_SMART_FOCUS_STD_PRIORITY_MIDDLE) && cand_pix == self->fPrevTarget) {
					priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_LOW;
				}

				if (priority >= *inout_priority) {
					SmartStandardFocusHandler_CalcDistance_LR(in_dir, in_cur_rect, &cand_rect, priority, &d, &overlap_len);

					if (SmartStandardFocusHandler_IsSuperior(*inout_priority, *inout_d, *inout_overlap_len, priority, d, overlap_len) &&
						TSmartStandardFocusHandler_IsQualified_LR(self, in_window, in_search_rect, in_dir, in_cur_info, &cand_info, in_cur_rect, &cand_rect, priority)) {
						*inout_priority = priority;
						*inout_d = d;
						*inout_overlap_len = overlap_len;
						*inout_focused_border = focused_border;
						*out_pix = cand_pix;
						*out_focus_part = (cand_is_wordwrap && j == 2) ? SLIM_SMART_FOCUS_STD_PART_SECOND : SLIM_SMART_FOCUS_STD_PART_FIRST;

						if (in_guidance) {
							return;
						}
					}
				}
			}

			if (!cand_is_wordwrap) { /* Break if not wordwrap */
				break;
			}
		}
	
		cand_pix = TFocusMoveInfo_FocusTarget(&cand_info, list_dir);
		if (cand_pix == slim_pix_nil)
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, cand_pix, 0, 0);
	}
}


static slim_pix
TSmartStandardFocusHandler_FindNextFocusTarget_LR(
    TSmartStandardFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view_rect, TRect *in_doc_rect, slim_int in_dir,
	TFocusMoveInfo *out_next_info, slim_bool in_guidance)
{
	TBrowserPane *parent_pane, *cur_pane;
	TRect cur_rect, cur_first_rect, cur_second_rect, search_rect;
	slim_pix cur_pix, next_pix;
	slim_int next_priority;
	slim_int next_d;
	slim_int next_overlap_len;
	slim_int next_focus_part;
	slim_int next_focused_border;
	slim_int cur_top, cur_bottom ,cur_left, cur_right, cur_ex_bottom, cur_ex_left;
	slim_int next_top, next_bottom ,next_left, next_right, next_ex_bottom, next_ex_left;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	slim_bool cur_is_wordwrap, is_upper_part;
#else
	slim_bool cur_is_wordwrap;
#endif
#else
	slim_bool cur_is_wordwrap, is_upper_part;
#endif
	slim_int i;
	slim_int scroll_amount;
	slim_int cur_focused_part = self->fCurFocusedPart;

	SLIM_ASSERT(in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT);

	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	if (cur_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	cur_pane = TFocusMoveInfo_FocusedPane(in_cur_info);
	parent_pane = cur_pane->fParent;

	cur_top = TFocusMoveInfo_Top(in_cur_info);
	cur_bottom = TFocusMoveInfo_Bottom(in_cur_info);
	cur_left = TFocusMoveInfo_Left(in_cur_info);
	cur_right = TFocusMoveInfo_Right(in_cur_info);
	TSmartStandardFocusHandler_TargetExInfo(self, in_cur_info, &cur_ex_left, &cur_ex_bottom);

	scroll_amount = 0;
	switch (self->fBase.fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_X]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		scroll_amount = self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X];
		if(in_view_rect->fWidth < scroll_amount){
			scroll_amount = in_view_rect->fWidth;/* in_view->fWidth * 100/100; */
		}
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		scroll_amount = in_view_rect->fWidth * self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X] / 100;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	if (in_dir == SLIM_LEFT) {
		TRect_SetXYXY(&search_rect, in_view_rect->fX - scroll_amount, in_view_rect->fY,
			SLIM_MIN(cur_right, in_view_rect->fX + in_view_rect->fWidth), in_view_rect->fY + in_view_rect->fHeight);
	} else {
		TRect_SetXYXY(&search_rect, SLIM_MAX(cur_left, in_view_rect->fX), in_view_rect->fY,
			in_view_rect->fX + in_view_rect->fWidth + scroll_amount, in_view_rect->fY + in_view_rect->fHeight);
	}

	if (cur_left != cur_ex_left) { /* cur is wordwrapped elem */
		cur_is_wordwrap = slim_true;
	} else {
		cur_is_wordwrap = slim_false;
	}

	/* cur_first_rect doesn't mean the first part of wrapped element.
	 * cur_first_rect is the first part of element to compare.
	 */
	if (cur_is_wordwrap) {
		if (cur_focused_part == SLIM_SMART_FOCUS_STD_PART_FIRST) {
			/* Now first part of cur has a focus. */
			TRect_SetXYXY(&cur_first_rect, cur_ex_left, cur_top, cur_right, cur_ex_bottom);
			TRect_SetXYXY(&cur_second_rect, cur_left, cur_bottom - (cur_ex_bottom - cur_top), cur_left + 1, cur_bottom);
		} else {
			TRect_SetXYXY(&cur_second_rect, cur_ex_left, cur_top, cur_right, cur_ex_bottom);
			TRect_SetXYXY(&cur_first_rect, cur_left, cur_bottom - (cur_ex_bottom - cur_top), cur_left + 1, cur_bottom);
		}
	}

	next_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XXX_LOW;
	next_d = SLIM_INT_MAX;
	next_overlap_len = SLIM_INT_MIN;
	next_pix = slim_pix_nil;
	next_focus_part = SLIM_SMART_FOCUS_STD_PART_FIRST;
	next_focused_border = SLIM_SMART_FOCUS_BORDER_NONE;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	is_upper_part = TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(self, cur_pane);
#else
	TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(self, cur_pane);
#endif
#else
	is_upper_part = TSmartStandardFocusHandler_IsViewInUpperPartOfDoc(self, cur_pane);
#endif

	for (i = 1; i <= 2; i++) {
		if (cur_is_wordwrap) {
			if (i == 1) {
				TRect_SetRect(&cur_rect, &cur_first_rect);
			} else {
				TRect_SetRect(&cur_rect, &cur_second_rect);
			}
			if (!TRect_IntersectRect(&cur_rect, &search_rect, slim_nil)) {
				continue;
			}
		} else {
			TRect_SetXYXY(&cur_rect, cur_left, cur_top, cur_right, cur_bottom);
		}

#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
		if (is_upper_part) {
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(self,
				in_window, in_view_rect, &search_rect, in_cur_info, &cur_rect, in_dir,
				SLIM_EVT_PREV_ALT, &next_priority, &next_d, &next_overlap_len,
				&next_focused_border, &next_pix, &next_focus_part, in_guidance);
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(self,
				in_window, in_view_rect, &search_rect, in_cur_info, &cur_rect, in_dir,
				SLIM_EVT_NEXT_ALT, &next_priority, &next_d, &next_overlap_len,
				&next_focused_border, &next_pix, &next_focus_part, in_guidance);
		} else {
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(self,
				in_window, in_view_rect, &search_rect, in_cur_info, &cur_rect, in_dir,
				SLIM_EVT_PREV, &next_priority, &next_d, &next_overlap_len,
				&next_focused_border, &next_pix, &next_focus_part, in_guidance);
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(self,
				in_window, in_view_rect, &search_rect, in_cur_info, &cur_rect, in_dir,
				SLIM_EVT_NEXT, &next_priority, &next_d, &next_overlap_len,
				&next_focused_border, &next_pix, &next_focus_part, in_guidance);
		}
#else
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(self, in_window, in_view_rect, &search_rect, in_cur_info, &cur_rect, in_dir,
				SLIM_EVT_PREV, &next_priority, &next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, in_guidance);
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection_LR(self, in_window, in_view_rect, &search_rect, in_cur_info, &cur_rect, in_dir,
				SLIM_EVT_NEXT, &next_priority, &next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, in_guidance);
#endif

		if (!cur_is_wordwrap) {
			break;
		}

		if (!SmartFocusHandler_IsEdgeOfDocument(in_doc_rect, in_view_rect, in_dir)) {
			break;
		}

		if (TSmartStandardFocusHandler_IsInIFrame(self, in_window)) {
			break;
		}

		if (parent_pane && TBrowserPane_IsFrameSet(parent_pane)) {
			break;
		}
	}


	if (next_pix != slim_pix_nil) {
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, out_next_info, next_pix, 0, 0);
		next_top = TFocusMoveInfo_Top(out_next_info);
		next_bottom = TFocusMoveInfo_Bottom(out_next_info);
		next_left = TFocusMoveInfo_Left(out_next_info);
		next_right = TFocusMoveInfo_Right(out_next_info);
		TSmartStandardFocusHandler_TargetExInfo(self, out_next_info, &next_ex_left, &next_ex_bottom);
		if (next_left != next_ex_left) {
			/* out_next_info is wordwrapped. */
			if (next_focus_part == SLIM_SMART_FOCUS_STD_PART_FIRST) {
				TRect_SetXYXY(TFocusMoveInfo_FocusedTargetRect(out_next_info), next_ex_left, next_top, next_right, next_ex_bottom);
			} else {
				TRect_SetXYXY(TFocusMoveInfo_FocusedTargetRect(out_next_info), next_left, next_bottom - (next_ex_bottom - next_top), next_left + 1, next_bottom);
			}
		} else {
			TRect_SetXYXY(TFocusMoveInfo_FocusedTargetRect(out_next_info), next_left, next_top, next_right, next_bottom);
		}
		if (!in_guidance) {
			self->fCurFocusedPart = next_focus_part;
			self->fCurFocusedBorder = next_focused_border;
			self->fPrevTarget = cur_pix;
		}
	}

	return next_pix;
}

static void
TSmartStandardFocusHandler_CalcPosition_UpDown(
	TSmartStandardFocusHandler *self, slim_int in_dir, TRect *in_cur_rect, TRect *in_cand_rect,
	slim_int *out_priority, slim_int *out_focused_border)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;
	slim_int overlap_x;
	slim_int cur_focused_border = self->fCurFocusedBorder;

	*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_NONE;
	*out_focused_border = SLIM_SMART_FOCUS_BORDER_NONE;

	cur_top = in_cur_rect->fY;
	cur_bottom = in_cur_rect->fY + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = in_cur_rect->fX + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = in_cand_rect->fY + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = in_cand_rect->fX + in_cand_rect->fWidth;

	/* overlap_* is just distance between cur and cand if negative value. */
	overlap_x = SLIM_MIN(cur_right, cand_right) - SLIM_MAX(cur_left, cand_left);

	if (in_dir == SLIM_UP) {
		if (cand_bottom <= cur_top) {
			/*
			 *   +------+
			 *   | cand |           +------+
			 *   +------+           | cand |
			 *  +--------+   or   +-+------+-+
			 *  |  cur   |        |   cur    |
			 *  +--------+        +----------+
			 */
			*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH;
		} else if (cand_bottom < cur_bottom) {
			if (overlap_x > 0) {
				if (cand_top < cur_top) {
					/*
					 *     +------+
					 *  +--| cand |
					 *  |  +------+
					 *  |  cur  |
					 *  +-------+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH;
				} else {
					/*
					 *  +-+------+-+        +----------+
					 *  | | cand | |        | +------+ |
					 *  | +------+ |   or   | | cand | |
					 *  |   cur    |        | +------+ |
					 *  +----------+        |   cur    |
					 *                      +----------+
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_TOP) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH;
					}
				}
			} else {
				if (cand_top < cur_top) {
					/*
					 *          +------+
					 *  +-----+ | cand |
					 *  | cur | |      |
					 *  |     | +------+
					 *  +-----+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_LOW;
				} else {
					/*
					 *  +-----+
					 *  |     | +------+
					 *  | cur | | cand |
					 *  |     | +------+
					 *  +-----+
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_TOP) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_LOW;
					}
				}
			}
		}

		if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_TOP) {
			*out_focused_border = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		} else {
			if (cand_bottom <= cur_top) {
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			} else if (cand_top < cur_top) {
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_TOP;
			}
		}
	} else {
		SLIM_ASSERT(in_dir == SLIM_DOWN);
		if (cur_bottom <= cand_top) {
			/*
			 *  +--------+        +----------+
			 *  |  cur   |        |   cur    |
			 *  +--------+   or   +-+------+-+
			 *   +------+           | cand |
			 *   | cand |           +------+
			 *   +------+
			 */
			*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH;
		} else if (cur_top < cand_top) {
			if (overlap_x > 0) {
				if (cur_bottom < cand_bottom) {
					/*
					 *  +-------+
					 *  |  cur  |
					 *  |  +------+
					 *  +--| cand |
					 *     +------+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH;
				} else {
					/*
					 *                      +----------+
					 *  +----------+        |   cur    |
					 *  |   cur    |        | +------+ |
					 *  | +------+ |   or   | | cand | |
					 *  | | cand | |        | +------+ |
					 *  +-+------+-+        +----------+
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_BOTTOM) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH;
					}
				}
			} else {
				if (cur_bottom < cand_bottom) {
					/*
					 *  +-----+
					 *  |     |  +------+
					 *  | cur |  |      |
					 *  +-----+  | cand |
					 *           +------+
					 */
					*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_LOW;
				} else {
					/*
					 *  +-----+
					 *  |     |  +------+
					 *  | cur |  | cand |
					 *  |     |  +------+
					 *  +-----+  
					 */
					if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_BOTTOM) {
						*out_priority = SLIM_SMART_FOCUS_STD_PRIORITY_LOW;
					}
				}
			}
		}
		
		if (cur_focused_border != SLIM_SMART_FOCUS_BORDER_BOTTOM) {
			*out_focused_border = SLIM_SMART_FOCUS_BORDER_TOP;
		} else {
			if (cur_bottom <= cand_top) {
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_TOP;
			} else if (cur_bottom < cand_bottom) {
				*out_focused_border = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			}
		}
	}
}

static void
SmartStandardFocusHandler_CalcDistance_UpDown(
	slim_int in_dir, TRect *in_cur_rect, TRect *in_cand_rect,
	slim_int in_priority, slim_int *out_d, slim_int *out_overlap_len)
{
	slim_int cur_top, cur_bottom, cur_left, cur_right;
	slim_int cand_top, cand_bottom, cand_left, cand_right;

	*out_d = SLIM_INT_MAX;
	*out_overlap_len = SLIM_INT_MIN;

	cur_top = in_cur_rect->fY;
	cur_bottom = in_cur_rect->fY + in_cur_rect->fHeight;
	cur_left = in_cur_rect->fX;
	cur_right = in_cur_rect->fX + in_cur_rect->fWidth;
	cand_top = in_cand_rect->fY;
	cand_bottom = in_cand_rect->fY + in_cand_rect->fHeight;
	cand_left = in_cand_rect->fX;
	cand_right = in_cand_rect->fX + in_cand_rect->fWidth;

	/* *out_overlap_len is just distance between cur and cand if negative value. */
	*out_overlap_len = SLIM_MIN(cur_right, cand_right) - SLIM_MAX(cur_left, cand_left);

	switch (in_priority) {
	case SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH:
	case SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH:
	case SLIM_SMART_FOCUS_STD_PRIORITY_LOW:
		if (in_dir == SLIM_UP) {
			*out_d = cur_bottom - cand_bottom;
		} else {
			*out_d = cand_top - cur_top;
		}
		break;
	}
}

static void
TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_view_rect, TRect *in_search_rect,
	TFocusMoveInfo *in_cur_info, TRect *in_cur_rect, slim_int in_dir, slim_int in_list_dir,
	slim_int *inout_priority, slim_int *inout_d, slim_int *inout_overlap_len, slim_int *inout_focused_border,
	slim_pix *out_pix, slim_int *out_focus_part, slim_bool in_guidance,
	TRect *out_cand_rect, slim_int in_scroll_amount)
{
	TFocusMoveInfo cand_info;
	TRect cand_rect;
	slim_pix cur_pix, cand_pix;
	slim_int cand_top, cand_bottom, cand_left, cand_right, cand_ex_bottom, cand_ex_left;
	slim_int priority, d, overlap_len;
	slim_int focused_border;
	slim_int j;
	slim_bool cand_is_wordwrap;
	slim_int list_dir;


	if (!SmartFocusHandler_GetDisplayListDirection(&self->fBase, in_list_dir, &list_dir)) {
		list_dir = in_list_dir;
	}

	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	cand_pix = TFocusMoveInfo_FocusTarget(in_cur_info, list_dir);
	if (cand_pix == slim_pix_nil) {
		return;
	}

	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, cand_pix, 0, 0);


	for (;;) {
		cand_top = TFocusMoveInfo_Top(&cand_info);
		cand_bottom = TFocusMoveInfo_Bottom(&cand_info);
		cand_left = TFocusMoveInfo_Left(&cand_info);
		cand_right = TFocusMoveInfo_Right(&cand_info);
		TSmartStandardFocusHandler_TargetExInfo(self, &cand_info, &cand_ex_left, &cand_ex_bottom);

		if (cand_left != cand_ex_left) {
			cand_is_wordwrap = slim_true;
		} else {
			cand_is_wordwrap = slim_false;
		}

		for (j = 1; j <= 2; j++) {
			if (cand_is_wordwrap) {
				if (j == 1) {
					/* First part of wrapped cand-element */
					TRect_SetXYXY(&cand_rect, cand_ex_left, cand_top, cand_right, cand_ex_bottom);
				} else {
					/* Second part of wrapped cand-element */
					TRect_SetXYXY(&cand_rect, cand_left, cand_bottom - (cand_ex_bottom - cand_top), cand_left + 1, cand_bottom);
				}
			} else {
				/* Normal element */
				TRect_SetXYXY(&cand_rect, cand_left, cand_top, cand_right, cand_bottom);
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
				if (in_dir == SLIM_UP) {
					if (cand_rect.fY + cand_rect.fHeight > in_cur_rect->fY + in_cur_rect->fHeight ||
						cand_rect.fY + cand_rect.fHeight < in_search_rect->fY) {
						break;
					}
				} else {
					if (cand_rect.fY > in_search_rect->fY + in_search_rect->fHeight ||
						cand_rect.fY < in_cur_rect->fY) {
						break;
					}
				}
#endif
			}

			if (TRect_IntersectRect(&cand_rect, in_search_rect, slim_nil) && cand_pix != cur_pix) {

				TSmartStandardFocusHandler_CalcPosition_UpDown(self, in_dir, in_cur_rect, &cand_rect, &priority, &focused_border);
				if (priority == SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH && cand_pix == self->fPrevTarget) {
					priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_LOW;
				}

				if (priority >= *inout_priority) {
					SmartStandardFocusHandler_CalcDistance_UpDown(in_dir, in_cur_rect, &cand_rect, priority, &d, &overlap_len);

					if (SmartStandardFocusHandler_IsSuperior(*inout_priority, *inout_d, *inout_overlap_len, priority, d, overlap_len) &&
						TSmartStandardFocusHandler_IsQualified_UpDown(self, in_window, in_search_rect, in_dir, in_cur_info, &cand_info, in_cur_rect, &cand_rect)) {
						*inout_priority = priority;
						*inout_d = d;
						*inout_overlap_len = overlap_len;
						*inout_focused_border = focused_border;
						*out_pix = cand_pix;
						*out_focus_part = (cand_is_wordwrap && j == 2) ? SLIM_SMART_FOCUS_STD_PART_SECOND : SLIM_SMART_FOCUS_STD_PART_FIRST;
						TRect_SetRect(out_cand_rect, &cand_rect);

						if (in_guidance) {
							return;
						}
					}
				}
			}

			if (!cand_is_wordwrap) { /* Break if not wordwrap */
				break;
			}
		}

		cand_pix = TFocusMoveInfo_FocusTarget(&cand_info, list_dir);
		if (cand_pix == slim_pix_nil)
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, cand_pix, 0, 0);
	}
}

static void
TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TRect *in_view_rect, TRect *in_search_rect,
	TFocusMoveInfo *in_cur_info, TRect *in_cur_rect, slim_int in_dir, slim_int in_list_dir,
	slim_int *inout_priority, slim_int *inout_d, slim_int *inout_overlap_len, slim_int *inout_focused_border,
	slim_pix *out_pix, slim_int *out_focus_part, slim_int in_scroll_amount)
{
	TFocusMoveInfo cand_info;
	TRect cand_rect;
	slim_pix cur_pix, cand_pix;
	slim_int cand_top, cand_bottom, cand_left, cand_right, cand_ex_bottom, cand_ex_left;
	slim_int priority, d, overlap_len;
	slim_int focused_border;
	slim_int j;
	slim_bool cand_is_wordwrap;
	slim_int list_dir;

	if (!SmartFocusHandler_GetDisplayListDirection(&self->fBase, in_list_dir, &list_dir)) {
		list_dir = in_list_dir;
	}

	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	cand_pix = TFocusMoveInfo_FocusTarget(in_cur_info, list_dir);
	if (cand_pix == slim_pix_nil) {
		return;
	}

	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, cand_pix, 0, 0);


	for (;;) {
		cand_top = TFocusMoveInfo_Top(&cand_info);
		cand_bottom = TFocusMoveInfo_Bottom(&cand_info);
		cand_left = TFocusMoveInfo_Left(&cand_info);
		cand_right = TFocusMoveInfo_Right(&cand_info);
		TSmartStandardFocusHandler_TargetExInfo(self, &cand_info, &cand_ex_left, &cand_ex_bottom);

		if (cand_left != cand_ex_left) {
			cand_is_wordwrap = slim_true;
		} else {
			cand_is_wordwrap = slim_false;
		}

		for (j = 1; j <= 2; j++) {
			if (cand_is_wordwrap) {
				if (j == 1) {
					/* First part of wrapped cand-element */
					TRect_SetXYXY(&cand_rect, cand_ex_left, cand_top, cand_right, cand_ex_bottom);
				} else {
					/* Second part of wrapped cand-element */
					TRect_SetXYXY(&cand_rect, cand_left, cand_bottom - (cand_ex_bottom - cand_top), cand_left + 1, cand_bottom);
				}
			} else {
				/* Normal element */
				TRect_SetXYXY(&cand_rect, cand_left, cand_top, cand_right, cand_bottom);
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
				if (in_dir == SLIM_UP) {
					if (cand_rect.fY + cand_rect.fHeight > in_cur_rect->fY + in_cur_rect->fHeight ||
						cand_rect.fY + cand_rect.fHeight < in_search_rect->fY) {
						break;
					}
				} else {
					if (cand_rect.fY > in_search_rect->fY + in_search_rect->fHeight ||
						cand_rect.fY < in_cur_rect->fY) {
						break;
					}
				}
#endif
			}

			if (TRect_IntersectRect(&cand_rect, in_search_rect, slim_nil) && cand_pix != cur_pix) {

				TSmartStandardFocusHandler_CalcPosition_UpDown(self, in_dir, in_cur_rect, &cand_rect, &priority, &focused_border);
				if (priority == SLIM_SMART_FOCUS_STD_PRIORITY_XX_HIGH && cand_pix == self->fPrevTarget) {
					priority = SLIM_SMART_FOCUS_STD_PRIORITY_XX_LOW;
				}

				if (priority == SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH) { /* Only SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH is needed. */
					SmartStandardFocusHandler_CalcDistance_UpDown(in_dir, in_cur_rect, &cand_rect, priority, &d, &overlap_len);

					if (SmartStandardFocusHandler_IsSuperior2(*inout_priority, *inout_d, *inout_overlap_len, priority, d, overlap_len) &&
						TSmartStandardFocusHandler_IsQualified_UpDown2(self, in_window, in_search_rect, in_dir, in_cur_info, &cand_info, in_cur_rect, &cand_rect)) {
						*inout_priority = priority;
						*inout_d = d;
						*inout_overlap_len = overlap_len;
						*inout_focused_border = focused_border;
						*out_pix = cand_pix;
						*out_focus_part = (cand_is_wordwrap && j == 2) ? SLIM_SMART_FOCUS_STD_PART_SECOND : SLIM_SMART_FOCUS_STD_PART_FIRST;
					}
				}
			}

			if (!cand_is_wordwrap) { /* Break if not wordwrap */
				break;
			}
		}

		cand_pix = TFocusMoveInfo_FocusTarget(&cand_info, list_dir);
		if (cand_pix == slim_pix_nil)
			break;
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, cand_pix, 0, 0);
	}
}

/* Look for next event target vertically. */
static slim_pix
TSmartStandardFocusHandler_FindNextFocusTarget_UpDown (
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view_rect, TRect *in_doc_rect, slim_int in_dir,
	TFocusMoveInfo *out_next_info, slim_bool in_guidance)
{
	TFocusMoveInfo cand_info;
	TRect cur_rect, next_cand_rect, search_rect, search_rect2;
	slim_pix cur_pix, next_pix;
	slim_int next_priority;
	slim_int next_d;
	slim_int next_overlap_len;
	slim_int next_focus_part;
	slim_int next_focused_border;
	slim_int cur_top, cur_bottom, cur_left, cur_right, cur_ex_bottom, cur_ex_left;
	slim_int next_top, next_bottom, next_left, next_right, next_ex_bottom, next_ex_left;
	slim_int scroll_amount;
	slim_bool cur_is_wordwrap;
	slim_int cur_focused_part = self->fCurFocusedPart;


	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);
	SLIM_ASSERT(in_cur_info != out_next_info);
	
	cur_pix = TFocusMoveInfo_FocusedTarget(in_cur_info);
	if (cur_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	cur_top = TFocusMoveInfo_Top(in_cur_info);
	cur_bottom = TFocusMoveInfo_Bottom(in_cur_info);
	cur_left = TFocusMoveInfo_Left(in_cur_info);
	cur_right = TFocusMoveInfo_Right(in_cur_info);
	TSmartStandardFocusHandler_TargetExInfo(self, in_cur_info, &cur_ex_left, &cur_ex_bottom);

	scroll_amount = 0;
	switch (self->fBase.fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		scroll_amount = self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y];
		if( in_view_rect->fHeight < scroll_amount){
			scroll_amount = in_view_rect->fHeight;/* in_view_rect->fHeight * 100/100; */
		}
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		scroll_amount = in_view_rect->fHeight * self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y] / 100;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	if (in_dir == SLIM_UP) {
		TRect_SetXYXY(&search_rect, in_view_rect->fX, in_view_rect->fY - scroll_amount,
						in_view_rect->fX + in_view_rect->fWidth, SLIM_MIN(cur_bottom, in_view_rect->fY + in_view_rect->fHeight));
	} else {
		TRect_SetXYXY(&search_rect, in_view_rect->fX, SLIM_MAX(cur_top, in_view_rect->fY),
						in_view_rect->fX + in_view_rect->fWidth, in_view_rect->fY + in_view_rect->fHeight + scroll_amount);
	}
	
	if (cur_left != cur_ex_left) {
		/* cur is wordwrapped element */
		cur_is_wordwrap = slim_true;
	} else {
		cur_is_wordwrap = slim_false;
	}


	if (cur_is_wordwrap) {
		if (cur_focused_part == SLIM_SMART_FOCUS_STD_PART_FIRST) {
			/* First part of cur has a focus. */
			TRect_SetXYXY(&cur_rect, cur_ex_left, cur_top, cur_right, cur_ex_bottom);
		} else {
			TRect_SetXYXY(&cur_rect, cur_left, cur_bottom - (cur_ex_bottom - cur_top), cur_left + 1, cur_bottom);
		}
	} else {
		TRect_SetXYXY(&cur_rect, cur_left, cur_top, cur_right, cur_bottom);
	}

	next_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XXX_LOW;
	next_d = SLIM_INT_MAX;
	next_overlap_len = SLIM_INT_MIN;
	next_pix = slim_pix_nil;
	next_focus_part = SLIM_SMART_FOCUS_STD_PART_FIRST;
	next_focused_border = SLIM_SMART_FOCUS_BORDER_NONE;
	TRect_SetRect(&next_cand_rect, &cur_rect);


	/* First try */
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
	if (in_dir == SLIM_UP) {
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(self, in_window, in_view_rect, &search_rect,
			in_cur_info, &cur_rect, in_dir, SLIM_EVT_PREV, &next_priority, &next_d, &next_overlap_len,
			&next_focused_border, &next_pix, &next_focus_part, in_guidance, &next_cand_rect, scroll_amount);
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(self, in_window, in_view_rect, &search_rect,
			in_cur_info, &cur_rect, in_dir, SLIM_EVT_NEXT, &next_priority, &next_d, &next_overlap_len,
			&next_focused_border, &next_pix, &next_focus_part, in_guidance, &next_cand_rect, scroll_amount);
	} else {
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(self, in_window, in_view_rect, &search_rect,
			in_cur_info, &cur_rect, in_dir, SLIM_EVT_PREV_ALT, &next_priority, &next_d, &next_overlap_len,
			&next_focused_border, &next_pix, &next_focus_part, in_guidance, &next_cand_rect, scroll_amount);
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(self, in_window, in_view_rect, &search_rect,
			in_cur_info, &cur_rect, in_dir, SLIM_EVT_NEXT_ALT, &next_priority, &next_d, &next_overlap_len,
			&next_focused_border, &next_pix, &next_focus_part, in_guidance, &next_cand_rect, scroll_amount);
	}
#else
	TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(self, in_window, in_view_rect, &search_rect,
			in_cur_info, &cur_rect, in_dir, SLIM_EVT_PREV, &next_priority, &next_d, &next_overlap_len,
			&next_focused_border, &next_pix, &next_focus_part, in_guidance, &next_cand_rect, scroll_amount);
	TSmartStandardFocusHandler_FindNextFocusTargetByDirection_UpDown(self, in_window, in_view_rect, &search_rect,
			in_cur_info, &cur_rect, in_dir, SLIM_EVT_NEXT, &next_priority, &next_d, &next_overlap_len,
			&next_focused_border, &next_pix, &next_focus_part, in_guidance, &next_cand_rect, scroll_amount);
#endif



	/* Second try */
	if (next_priority == SLIM_SMART_FOCUS_STD_PRIORITY_X_HIGH) {
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &cand_info, next_pix, 0, 0);
		/*
		 *  ------------ +----------+ ------------
		 *               |          |
		 *  search_rect  | next_pix |  search_rect
		 *               |          |
		 *  ------------ +----------+ ------------
		 */
		TRect_SetXYWH(&search_rect2, in_view_rect->fX, next_cand_rect.fY, in_view_rect->fWidth, next_cand_rect.fHeight);
		TRect_IntersectRect(&search_rect, &search_rect2, &search_rect);
		SLIM_ASSERT(TRect_IsEmpty(&search_rect) == slim_false);

		next_priority = SLIM_SMART_FOCUS_STD_PRIORITY_XXX_LOW;
		next_d = SLIM_INT_MAX;
		next_overlap_len = SLIM_INT_MIN;
		next_pix = slim_pix_nil;
		next_focus_part = SLIM_SMART_FOCUS_STD_PART_FIRST;


#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
		if (in_dir == SLIM_UP) {
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(self, in_window, in_view_rect,
				&search_rect, in_cur_info, &cur_rect, in_dir, SLIM_EVT_PREV, &next_priority,
				&next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, scroll_amount);
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(self, in_window, in_view_rect,
				&search_rect, in_cur_info, &cur_rect, in_dir, SLIM_EVT_NEXT, &next_priority,
				&next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, scroll_amount);
		} else {
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(self, in_window, in_view_rect,
				&search_rect, in_cur_info, &cur_rect, in_dir, SLIM_EVT_PREV_ALT, &next_priority,
				&next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, scroll_amount);
			TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(self, in_window, in_view_rect,
				&search_rect, in_cur_info, &cur_rect, in_dir, SLIM_EVT_NEXT_ALT, &next_priority,
				&next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, scroll_amount);
		}
#else
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(self, in_window, in_view_rect,
				&search_rect, in_cur_info, &cur_rect, in_dir, SLIM_EVT_PREV, &next_priority,
				&next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, scroll_amount);
		TSmartStandardFocusHandler_FindNextFocusTargetByDirection2_UpDown(self, in_window, in_view_rect,
				&search_rect, in_cur_info, &cur_rect, in_dir, SLIM_EVT_NEXT, &next_priority,
				&next_d, &next_overlap_len, &next_focused_border, &next_pix, &next_focus_part, scroll_amount);
#endif
	}

	if (next_pix != slim_pix_nil) {
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, out_next_info, next_pix, 0, 0);
		next_top = TFocusMoveInfo_Top(out_next_info);
		next_bottom = TFocusMoveInfo_Bottom(out_next_info);
		next_left = TFocusMoveInfo_Left(out_next_info);
		next_right = TFocusMoveInfo_Right(out_next_info);
		TSmartStandardFocusHandler_TargetExInfo(self, out_next_info, &next_ex_left, &next_ex_bottom);
		if (next_left != next_ex_left) {
			/* out_next_info is wordwrapped. */
			if (next_focus_part == SLIM_SMART_FOCUS_STD_PART_FIRST) {
				TRect_SetXYXY(TFocusMoveInfo_FocusedTargetRect(out_next_info), next_ex_left, next_top, next_right, next_ex_bottom);
			} else {
				TRect_SetXYXY(TFocusMoveInfo_FocusedTargetRect(out_next_info), next_left, next_bottom - (next_ex_bottom - next_top), next_left + 1, next_bottom);
			}
		} else {
			TRect_SetXYXY(TFocusMoveInfo_FocusedTargetRect(out_next_info), next_left, next_top, next_right, next_bottom);
		}
		if (!in_guidance) {
			self->fCurFocusedPart = next_focus_part;
			self->fCurFocusedBorder = next_focused_border;
			self->fPrevTarget = cur_pix;
		}
	}

	return next_pix;
}

static slim_pix
TSmartStandardFocusHandler_FindNextFocusTarget(
	TSmartStandardFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view_rect, TRect *in_doc_rect,
	slim_int in_dir, TFocusMoveInfo *out_next_info, slim_bool in_guidance)
{
	TFocusMoveInfo cur_info;
	slim_pix pix;

	TBrowser_FocusMoveInfoByLastFocusedTarget(self->fBase.fBrowser, in_window, &cur_info, 0, 0);

	if (in_dir == SLIM_UP || in_dir == SLIM_DOWN) {
		pix = TSmartStandardFocusHandler_FindNextFocusTarget_UpDown(self, in_window,
				&cur_info, in_view_rect, in_doc_rect, in_dir, out_next_info, in_guidance);
	} else {
		pix = TSmartStandardFocusHandler_FindNextFocusTarget_LR(self, in_window,
					&cur_info, in_view_rect, in_doc_rect, in_dir, out_next_info, in_guidance);
	}
	return pix;
}


/*
*  name: TSmartStandardFocusHandler_CanSearchInsideIFrame
*
*  desc: check whether FocusHandler should search inside iframe or not.
*  arg : self       --- pointer to TSmartStandardFocusHandler.
*        in_dir     --- the key direction which user presses
*  ret : slim_true  --- FocusHandler search inside of frame.
*        slim_false --- FocusHandler serch outside of frame.
*/
static slim_bool
TSmartStandardFocusHandler_CanSearchInsideIFrame(TSmartStandardFocusHandler *self, slim_int in_dir)
{
	slim_int border; 

	border = self->fCurFocusedBorder;

	switch(in_dir){
	case SLIM_DOWN:
		if (border == SLIM_SMART_FOCUS_BORDER_TOP || border == SLIM_SMART_FOCUS_BORDER_NONE) {
			return slim_true;
		}
		break;
	case SLIM_UP:
		if (border == SLIM_SMART_FOCUS_BORDER_BOTTOM || border == SLIM_SMART_FOCUS_BORDER_NONE) {
			return slim_true;
		}
		break;
	case SLIM_RIGHT:
		if (border == SLIM_SMART_FOCUS_BORDER_LEFT || border == SLIM_SMART_FOCUS_BORDER_NONE) {
			return slim_true;
		}
		break;
	case SLIM_LEFT:
		if (border == SLIM_SMART_FOCUS_BORDER_RIGHT || border == SLIM_SMART_FOCUS_BORDER_NONE) {
			return slim_true;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_false;
}


/*
*  name: TSmartStandardFocusHandler_CanScroll
*
*  desc: check whether focused iframe can scroll without decrease of viewable area of iframe.
*  arg : self       --- pointer to TSmartStandardFocusHandler.
*        in_window  --- pointer to TBrowserWindow.
*        in_info    --- pointer to TFocusMoveInfo that is currently focused iframe.
*        in_dir     --- input key direction.
*  ret : slim_true  --- iframe can scroll.
*        slim_false --- iframe cannot scroll.
*/
static slim_bool
TSmartStandardFocusHandler_CanScroll(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, TFocusMoveInfo *in_info, slim_int in_dir)
{
	TRect view_rect, iframe_rect;
	slim_int scroll_amount, dist;

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);
	TRect_SetRect(&iframe_rect, TFocusMoveInfo_FocusedTargetRect(in_info));
	if (!TRect_IntersectRect(&iframe_rect, &view_rect, slim_nil)) {
		return slim_true;
	}

	scroll_amount = SmartFocusHandler_ScrollAmountForCurrentTarget(&self->fBase, &iframe_rect, &view_rect, in_dir);
	switch (in_dir) {
	case SLIM_UP:
		dist = (view_rect.fY + view_rect.fHeight) - (iframe_rect.fY + iframe_rect.fHeight);
		/*
		 *     +----+
		 *     |    | <-- iframe_rect
		 *  +--+----+--+
		 *  |  |    |  |  <-- view_rect
		 *  |  |    |  |
		 *  |  +----+  |  ---
		 *  |          |   | dist
		 *  +----------+  ---
		 */
		if (iframe_rect.fY < view_rect.fY && dist >= -scroll_amount) {
			return slim_true;
		} else {
			return slim_false;
		}
	case SLIM_DOWN:
		dist = iframe_rect.fY - view_rect.fY;
		/*
		 *  +----------+  ---
		 *  |          |   | dist
		 *  |  +----+  |  ---
		 *  |  |    |  |
		 *  |  |    |  |  <-- view_rect
		 *  +--+----+--+
		 *     |    | <-- iframe_rect
		 *     +----+
		 */
		if (iframe_rect.fY + iframe_rect.fHeight > view_rect.fY + view_rect.fHeight && dist >= scroll_amount) {
			return slim_true;
		} else {
			return slim_false;
		}
	case SLIM_LEFT:
		dist = (view_rect.fX + view_rect.fWidth) - (iframe_rect.fX + iframe_rect.fWidth);
		/*
		 *     +----------+
		 *     |          |
		 *  +--+-----+    |
		 *  |  |     |    |
		 *  +--+-----+    |
		 *     |          |
		 *     +----------+
		 *
		 *           |----|
		 *            dist
		 */
		if (iframe_rect.fX < view_rect.fX && dist >= -scroll_amount) {
			return slim_true;
		} else {
			return slim_false;
		}
	case SLIM_RIGHT:
		dist = iframe_rect.fX - view_rect.fX;
		/*
		 *  +----------+
		 *  |          |
		 *  |    +-----+--+
		 *  |    |     |  |
		 *  |    +-----+--+
		 *  |          |
		 *  +----------+
		 *
		 *  |----|
		 *   dist
		 */
		if (iframe_rect.fX + iframe_rect.fWidth > view_rect.fX + view_rect.fWidth && dist >= scroll_amount) {
			return slim_true;
		} else {
			return slim_false;
		}
	default:
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
}


/*
*  name: TSmartStandardFocusHandler_FindTargetInIFrame
*
*  desc: find first target when you enter the iframe.
*  arg : self        --- pointer to TSmartStandardFocusHandler.
*        in_window   --- currnt TBrowserWindow.
*        in_cur_pane --- current TBrowserPane which has iframe.
*        in_cur_pix  --- pix of iframe.
*        **out_pane  --- pointer to iframe pane.
*        in_dir      ---  the key direction which user presses
*  ret : pix of the item ofiframe depend on each direction key.
*/
static slim_pix
TSmartStandardFocusHandler_FindTargetInIFrame(TSmartStandardFocusHandler *self, TBrowserWindow *in_window,
		TBrowserPane *in_cur_pane, slim_pix in_cur_pix, TBrowserPane **out_pane, slim_int in_dir)
{
	TBrowserPane *pane;
	slim_pix pix;
	slim_int pos;

	SLIM_ASSERT(in_window);
	SLIM_ASSERT(in_cur_pane);
	SLIM_ASSERT(in_cur_pix != slim_pix_nil);

	pix = slim_pix_nil;

	pane = SmartFocusHandler_GetIFramePaneFromPix(&self->fBase, in_window, in_cur_pane, in_cur_pix);
	if (!pane) {
		return slim_pix_nil;
	}

	pos = SmartStandardFocusHandler_GetTargetPositionFromDirection(in_dir);
	pix = TSmartStandardFocusHandler_FindViewFirstFocusTarget(self, pane, slim_nil, pos);

	*out_pane = pane;

	return pix;
}


static slim_int
TSmartStandardFocusHandler_SearchNext_4Way_GetMoveTypeX(TSmartStandardFocusHandler *self,TBrowserWindow *in_window,
											slim_int in_dir, TRect *out_view_rect, TRect *out_cur_view_rect,
											TBrowserPane **out_new_pane, slim_pix *out_next_pix, slim_bool in_guidance)
{
	TBrowserPane *cur_pane;
	slim_int  dx, dy, scroll_amount;
	slim_int top, bottom, left, right, ex_left, ex_bottom;
	TFocusMoveInfo cur_info, next_info;
	TRect cur_rect, doc_rect, tar_rect;
	slim_pix cur_pix;
	slim_bool key_dir, new_focus;
	slim_bool vertical, go_ahead;

	new_focus = slim_false;

	vertical = (in_dir == SLIM_UP   || in_dir == SLIM_DOWN);
	key_dir  = (in_dir == SLIM_DOWN || in_dir == SLIM_RIGHT);

	cur_pane = TBrowserWindow_FocusedPane(in_window);
	if (!cur_pane){
		return SLIM_SMART_FOCUS_MOVE_NONE;
	}

	/* Check Select Image Mode */
	if (TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(cur_pane))){
		*out_next_pix = TSmartStandardFocusHandler_JumpToNext_Image(self, in_window, in_dir, 
												out_view_rect, out_cur_view_rect, out_new_pane);
		return SLIM_SMART_FOCUS_MOVE_IMAGE;
	}

	/* Get currently data */
	/* This may be TBrowser_FocusMoveInfoByLastFocusedTarget() */
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &next_info, 0, 0);
	cur_pix = TFocusMoveInfo_FocusedTarget(&cur_info);

	left = TFocusMoveInfo_Left(&cur_info);
	TSmartStandardFocusHandler_TargetExInfo(self, &cur_info, &ex_left, &ex_bottom);
	if (left != ex_left) {
		/* cur_info is wordwrap */
		top = TFocusMoveInfo_Top(&cur_info);
		bottom = TFocusMoveInfo_Bottom(&cur_info);
		right = TFocusMoveInfo_Right(&cur_info);

		if (self->fCurFocusedPart == SLIM_SMART_FOCUS_STD_PART_FIRST) {
			cur_info.fFocusedTargetRect.fX = ex_left;
			cur_info.fFocusedTargetRect.fWidth = right - ex_left;
			cur_info.fFocusedTargetRect.fY = top;
			cur_info.fFocusedTargetRect.fHeight = ex_bottom - top;
		} else {
			cur_info.fFocusedTargetRect.fX = left;
			cur_info.fFocusedTargetRect.fWidth = 1;
			cur_info.fFocusedTargetRect.fY = bottom - (ex_bottom - top);
			cur_info.fFocusedTargetRect.fHeight = ex_bottom - top;
		}
	}

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, cur_pane, out_cur_view_rect, &doc_rect);
	*out_view_rect = *out_cur_view_rect;

	if (TSmartStandardFocusHandler_IsIFrame(self, cur_pane, cur_pix) &&
			TSmartStandardFocusHandler_CanSearchInsideIFrame(self, in_dir) &&
			!TSmartStandardFocusHandler_CanScroll(self, cur_pane, &cur_info, in_dir) &&
			!in_guidance) {
		*out_next_pix = TSmartStandardFocusHandler_FindTargetInIFrame(self, in_window, cur_pane, cur_pix, out_new_pane, in_dir);
		if (*out_new_pane && TBrowserPane_IsFrameSet(*out_new_pane)) {
			TBrowserPane *temp_new_pane;
			TRect new_cur_rect;

			TRect_SetRect(&cur_rect, TFocusMoveInfo_FocusedTargetRect(&cur_info));
			TRect_IntersectRect(&cur_rect, out_view_rect, &new_cur_rect);
			switch (in_dir) {
			case SLIM_UP:
				TRect_SetXYWH(&cur_rect, new_cur_rect.fX - cur_rect.fX, new_cur_rect.fY + new_cur_rect.fHeight - cur_rect.fY, new_cur_rect.fWidth, 1);
				break;
			case SLIM_DOWN:
				TRect_SetXYWH(&cur_rect, new_cur_rect.fX - cur_rect.fX, new_cur_rect.fY - cur_rect.fY - 1, new_cur_rect.fWidth, 1);
				break;
			case SLIM_LEFT:
				TRect_SetXYWH(&cur_rect, new_cur_rect.fX + new_cur_rect.fWidth - cur_rect.fX, new_cur_rect.fY - cur_rect.fY, 1, new_cur_rect.fHeight);
				break;
			case SLIM_RIGHT:
				TRect_SetXYWH(&cur_rect, new_cur_rect.fX - cur_rect.fX - 1, new_cur_rect.fY - cur_rect.fY, 1, new_cur_rect.fHeight);
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
			temp_new_pane = SmartFocusHandler_FindNextFrame(&self->fBase, *out_new_pane, in_dir, out_view_rect, &cur_rect, slim_true);
			if (temp_new_pane) {
				*out_new_pane = temp_new_pane;
				*out_next_pix = TBrowserPane_FocusedTarget(temp_new_pane);
				*out_view_rect = *out_cur_view_rect; /* enter into child frame without scrolling */
				return SLIM_SMART_FOCUS_MOVE_FRAME;
			}
		}
		return SLIM_SMART_FOCUS_MOVE_CHILD_FRAME;

	}

	/* Try to scroll whitin current focus target */
	if (cur_pix != slim_pix_nil) {
		TRect_SetRect(&cur_rect, TFocusMoveInfo_FocusedTargetRect(&cur_info));
		TRect_IntersectRect(&cur_rect, &doc_rect, &cur_rect);

		scroll_amount = SmartFocusHandler_ScrollAmountForCurrentTarget(&self->fBase, &cur_rect, out_view_rect, in_dir);
		
		if (scroll_amount != 0) {
			if (vertical) {
				SmartFocusHandler_ScrolledViewRectX(&doc_rect, 0, scroll_amount, out_view_rect);
			} else {
				SmartFocusHandler_ScrolledViewRectX(&doc_rect, scroll_amount, 0, out_view_rect);
			}
			*out_new_pane = cur_pane;
			*out_next_pix = slim_pix_nil;
			return SLIM_SMART_FOCUS_MOVE_SCROLL;
		}
	}

	/* Try to find next focus target. It can be out of viewport. */
	*out_next_pix = TSmartStandardFocusHandler_FindNextFocusTarget(self, in_window, &cur_info, out_view_rect, &doc_rect, in_dir, &next_info, in_guidance);

	if (!TRect_IntersectRect(TFocusMoveInfo_FocusedTargetRect(&next_info), &doc_rect, slim_nil)){
		/* in abnormal case (such as imagemap area outside image), 
		 * there are event targets outside canvas... */
		*out_next_pix = slim_pix_nil;
	}

	if (*out_next_pix == slim_pix_nil) {
		/* if next target does not exitst, 
		   scroll at first, then AutoSetFocus */
		TSmartStandardFocusHandler_ScrolledViewRect(self, &doc_rect, in_dir, out_view_rect);
	} else {
		TRect_SetRect(&tar_rect, &next_info.fFocusedTargetRect);

		dx = TSmartStandardFocusHandler_ScrollAmountForNextTarget(self, 
				tar_rect.fX, tar_rect.fWidth, out_view_rect->fX, out_view_rect->fWidth,
				slim_false, key_dir, slim_false);
		dy = TSmartStandardFocusHandler_ScrollAmountForNextTarget(self, 
				tar_rect.fY, tar_rect.fHeight, out_view_rect->fY, out_view_rect->fHeight,
				slim_true, key_dir, slim_false);

		/* check  SLIM_SMART_FOCUS_MOVE_FOCUS or SLIM_SMART_FOCUS_MOVE_SCROLL */
		if (vertical) {
			/* SLIM_DOWN or  SLIM_UP */
			if (dy != 0)
				SmartFocusHandler_ScrolledViewRectX(&doc_rect, 0, dy, out_view_rect);
			if (tar_rect.fY + tar_rect.fHeight > out_view_rect->fY &&
				out_view_rect->fY + out_view_rect->fHeight > tar_rect.fY) {
				new_focus = slim_true;
			}
		} else {
			if (dx != 0)
				SmartFocusHandler_ScrolledViewRectX(&doc_rect, dx, 0, out_view_rect);
			if (tar_rect.fX + tar_rect.fWidth > out_view_rect->fX &&
				out_view_rect->fX + out_view_rect->fWidth > tar_rect.fX) {
				new_focus = slim_true;
			}
		}
	}

	switch (in_dir) {
	case SLIM_DOWN:
		go_ahead = (out_view_rect->fY >= out_cur_view_rect->fY);
		break;
	case SLIM_UP:
		go_ahead = (out_view_rect->fY <= out_cur_view_rect->fY);
		break;
	default:
		go_ahead = slim_true;
		break;
	}

	if (*out_next_pix != slim_pix_nil && new_focus && go_ahead &&
		(TRect_IntersectRect(out_view_rect, &tar_rect, slim_nil))) {
		*out_new_pane = TFocusMoveInfo_FocusedPane(&next_info);
		return SLIM_SMART_FOCUS_MOVE_FOCUS;
	} else {
		if (! go_ahead) {
			*out_view_rect = *out_cur_view_rect;
			TSmartStandardFocusHandler_ScrolledViewRect(self, &doc_rect, in_dir, out_view_rect);
		}
		*out_new_pane = cur_pane;

		if (SmartFocusHandler_IsEdgeOfDocument(&doc_rect, out_cur_view_rect, in_dir)) { 
			if (!TBrowserPane_EnablePseudoFrame(*out_new_pane)) {
				/* Only for normal frame mode, not for Flx Frame */
				if (SmartFocusHandler_IsFocusedTargetViewable(&self->fBase, &cur_info)) {
					TRect_IntersectRect(out_view_rect, TFocusMoveInfo_FocusedTargetRect(&cur_info), &cur_rect);
				} else {
					TRect_SetRect(&cur_rect, out_view_rect);
				}
				*out_new_pane = SmartFocusHandler_FindNextFrame(&self->fBase, *out_new_pane, in_dir, out_view_rect, &cur_rect, slim_false);
				if (*out_new_pane) {
					*out_next_pix = TBrowserPane_FocusedTarget(*out_new_pane);
					return SLIM_SMART_FOCUS_MOVE_FRAME;
				}
			}
			if (TSmartStandardFocusHandler_IsInIFrame(self, in_window)
				&& *out_new_pane != TBrowserWindow_RootPane(in_window)) {
				*out_new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, in_window, *out_new_pane);
				*out_next_pix = SmartFocusHandler_GetIFramePixInParentPane(&self->fBase, cur_pane);
				if (!in_guidance) {
					TSmartStandardFocusHandler_InitHistory(self);
				}
				return SLIM_SMART_FOCUS_MOVE_PARENT_FRAME;
			}
			if (TSmartStandardFocusHandler_Cyclic(self)){
				return SLIM_SMART_FOCUS_MOVE_CYCLIC;
			}
			return SLIM_SMART_FOCUS_MOVE_NONE;
		}
		return SLIM_SMART_FOCUS_MOVE_SCROLL;
	}
}


/*
 * return: slim_true  --- Focused target is still in view after adjust scroll.
 *         slim_false --- Focused target is no longer in view after adjust scroll.
 */
static slim_bool
TSmartStandardFocusHandler_AdjustScroll(TSmartStandardFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, slim_int in_dx, slim_int in_dy )
{
	TBrowserPane *cur_pane;
	TFocusMoveInfo cur_info;

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
	cur_pane = TFocusMoveInfo_FocusedPane(&cur_info);
	TBrowserWindow_ScrollPanesBy(in_window, cur_pane, in_dx, in_dy);

	return SmartFocusHandler_IsFocusedTargetViewable(&self->fBase, &cur_info);
}

static void
TSmartStandardFocusHandler_AutoSetFocusByDirection(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, TRect *in_prev_rect, slim_int in_dir)
{
	TBrowserWindow *window;
	TFocusMoveInfo before_info, after_info;

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &before_info, 0, 0);

	switch (in_dir) {
	case SLIM_UP:
		TSmartStandardFocusHandler_AutoSetFocus(self, in_pane, in_prev_rect, SLIM_SMART_FOCUS_TARGET_BOTTOM);
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		break;
	case SLIM_DOWN:
		TSmartStandardFocusHandler_AutoSetFocus(self, in_pane, in_prev_rect, SLIM_SMART_FOCUS_TARGET_TOP);
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
		break;
	case SLIM_LEFT:
		TSmartStandardFocusHandler_AutoSetFocus(self, in_pane, in_prev_rect, SLIM_SMART_FOCUS_TARGET_RIGHT);
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
		break;
	case SLIM_RIGHT:
		TSmartStandardFocusHandler_AutoSetFocus(self, in_pane, in_prev_rect, SLIM_SMART_FOCUS_TARGET_LEFT);
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		TSmartStandardFocusHandler_AutoSetFocus(self, in_pane, in_prev_rect, SLIM_SMART_FOCUS_TARGET_TOP);
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
	}

	self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
	self->fPrevDirection = in_dir;

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

	if (TFocusMoveInfo_FocusedTarget(&before_info) != TFocusMoveInfo_FocusedTarget(&after_info)) {
		self->fPrevTarget = TFocusMoveInfo_FocusedTarget(&before_info);
	}
}

static void
TSmartStandardFocusHandler_AutoSetFocusAndAdjust(TSmartStandardFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TFocusMoveInfo *in_cur_info, slim_bool in_adjust)
{
	TBrowserPane *pane;
	TFocusMoveInfo info;
	TRect cur_rect;
	slim_pix pix;
	slim_int ret, pos;

	SLIM_ASSERT(in_cur_info != slim_nil);

	pane = TFocusMoveInfo_FocusedPane(in_cur_info);
	TRect_SetRect(&cur_rect, TFocusMoveInfo_FocusedTargetRect(in_cur_info));

	switch (in_dir) {
	case SLIM_UP:
		pos = SLIM_SMART_FOCUS_TARGET_BOTTOM;
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		break;
	case SLIM_DOWN:
		pos = SLIM_SMART_FOCUS_TARGET_TOP;
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
		break;
	case SLIM_LEFT:
		pos = SLIM_SMART_FOCUS_TARGET_RIGHT;
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
		break;
	case SLIM_RIGHT:
		pos = SLIM_SMART_FOCUS_TARGET_LEFT;
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	pix = SmartFocusHandler_FindViewFirstFocusTarget(&self->fBase, pane, &cur_rect, pos);
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &info, pix, 0, 0);

	if (in_adjust) {
		ret = TSmartStandardFocusHandler_NeedAdjustScroll(self, in_window, &info, in_dir);
		if (ret != 0){
			if (!TSmartStandardFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
				pix = SmartFocusHandler_FindViewFirstFocusTarget(&self->fBase, pane, &cur_rect, pos);
			}
		}
	}

	TBrowser_SetFocus(self->fBase.fBrowser, in_window, pane, pix, 0, 0);

	self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
	self->fPrevDirection = in_dir;

	if (pix != TFocusMoveInfo_FocusedTarget(in_cur_info)) {
		self->fPrevTarget = TFocusMoveInfo_FocusedTarget(in_cur_info);
	}
}

static slim_bool
TSmartStandardFocusHandler_MoveCyclic(TSmartStandardFocusHandler *self, TBrowserWindow *in_window, TFocusMoveInfo *in_cur_info, slim_int in_dir)
{
	TBrowserPane *pane;
	TRect view_rect, doc_rect, prev_rect;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);

	self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
	self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
	self->fPrevTarget = TFocusMoveInfo_FocusedTarget(in_cur_info);

	pane = TFocusMoveInfo_FocusedPane(in_cur_info);
	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, pane, &view_rect, &doc_rect);
	TRect_SetRect(&prev_rect, TFocusMoveInfo_FocusedTargetRect(in_cur_info));
	if (in_dir == SLIM_UP) {
		/* scroll to the bottom of the content */
		TBrowser_PaneScrollBy(self->fBase.fBrowser, pane, 0, doc_rect.fHeight);
		TSmartStandardFocusHandler_AutoSetFocusByDirection(self, pane, &prev_rect, in_dir);
		return slim_true;
	} else if (in_dir == SLIM_DOWN) {
		/* scroll to the top of the content */		
		TBrowser_PaneScrollBy(self->fBase.fBrowser, pane, 0, -doc_rect.fHeight);
		TSmartStandardFocusHandler_AutoSetFocusByDirection(self, pane, &prev_rect, in_dir);
		return slim_true;
	}

	return slim_false;
}

slim_pix
TSmartStandardFocusHandler_SearchNext_4Way(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	slim_int  dx, dy, left, ex_left;
	TRect view_rect, cur_view_rect;
	slim_pix next_pix, cur_pix;
	TBrowserPane *new_pane, *biggest_pane;
	TFocusMoveInfo cur_info;
	slim_int ret, pos;

	TSmartStandardFocusHandler *self = (TSmartStandardFocusHandler*)in_self;
	slim_int ch_ret;

	if (!in_window->fFocusedPane)
		return slim_pix_nil;
	if (!TPageDepot_CheckFlag(&in_window->fFocusedPane->fPageDepot, SLIM_DEPOT_STARTED))
		return slim_pix_nil;
	
	new_pane = slim_nil;
	next_pix = slim_pix_nil;

	if (out_pane) {
		*out_pane = slim_nil;
	}

	/*
	*  SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR is on
	*  we must consider we don't have current pix
	*/
	if (in_self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR)
		TBrowser_FocusMoveInfoByLastFocusedTarget(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
	else
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);


	if (!TFocusMoveInfo_FocusedPane(&cur_info))
	{
		return next_pix;
	}

	SmartFocusHandler_GetCurPaneViewableRect(in_self, TFocusMoveInfo_FocusedPane(&cur_info), &view_rect, slim_nil);
	if((view_rect.fWidth == 0 || view_rect.fHeight == 0) && TBrowserPane_EnablePseudoFrame(TFocusMoveInfo_FocusedPane(&cur_info))) {
		/* Use biggest pane code only when the focused pane is not in screen 
		 * 0px of width and height of view_rect means view_rect is out of screen.
		 */
		biggest_pane = SmartFocusHandler_BiggestPaneInView(in_window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartStandardFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartStandardFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartStandardFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
			self->fPrevDirection = in_dir;
			if (next_pix != slim_pix_nil) {
				self->fPrevTarget = TFocusMoveInfo_FocusedTarget(&cur_info);
			}
			return next_pix;
		}
	}

	ch_ret = TSmartStandardFocusHandler_SearchNext_4Way_GetMoveType(self,in_window,in_dir,
										&view_rect, &cur_view_rect, &new_pane, &next_pix);
	
	if(new_pane == slim_nil){
		return next_pix;		
	}

	switch(ch_ret){
	case SLIM_SMART_FOCUS_MOVE_NONE:
		break;
	case SLIM_SMART_FOCUS_MOVE_CYCLIC:
		TSmartStandardFocusHandler_MoveCyclic(self, in_window, &cur_info, in_dir);
		break;
	case SLIM_SMART_FOCUS_MOVE_FRAME:
		dx = view_rect.fX - cur_view_rect.fX;
		dy = view_rect.fY - cur_view_rect.fY;
		/* Scroll parent pane which is supposed to be Frameset.
		 * Because TBrowserWindow_ScrollPanesBy can't scroll
		 * any more when the edge of current pane is in the screen
		 * even if Smart Focus Handler wants to go neighbor
		 * frame which is out of the screen.
		 */
		if (new_pane->fParent && TBrowserPane_IsFrameSet(new_pane->fParent)) {
			TBrowserWindow_ScrollPanesBy(in_window, new_pane->fParent, dx, dy);
		} else {
			TBrowserWindow_ScrollPanesBy(in_window, new_pane, dx, dy);
		}
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);

		left = TFocusMoveInfo_Left(&cur_info);
		TSmartStandardFocusHandler_TargetExInfo(self, &cur_info, &ex_left, slim_nil);

		if (left != ex_left) {
			/* cur_info is word wrapped */
			if (in_dir == SLIM_DOWN || in_dir == SLIM_LEFT) {
				self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
			} else {
				self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_SECOND;
			}
		} else {
			self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
		}

		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
		self->fPrevTarget = slim_pix_nil;
		break;
	case SLIM_SMART_FOCUS_MOVE_PARENT_FRAME:
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);

		switch (in_dir) {
		case SLIM_UP:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		case SLIM_DOWN:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		case SLIM_LEFT:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
			break;
		case SLIM_RIGHT:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
			break;
		}
		self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
		self->fPrevTarget = slim_pix_nil;
		break;
	case SLIM_SMART_FOCUS_MOVE_CHILD_FRAME:
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);

		switch (in_dir) {
		case SLIM_UP:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		case SLIM_DOWN:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		case SLIM_LEFT:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
			break;
		case SLIM_RIGHT:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
			break;
		}
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
		if (!SmartFocusHandler_IsFocusedTargetViewable(in_self, &cur_info)) {
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
		}

		left = TFocusMoveInfo_Left(&cur_info);
		TSmartStandardFocusHandler_TargetExInfo(self, &cur_info, &ex_left, slim_nil);

		if (left != ex_left) {
			/* cur_info is word wrapped */
			if (in_dir == SLIM_DOWN || in_dir == SLIM_LEFT) {
				self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
			} else {
				self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_SECOND;
			}
		} else {
			self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
		}

		self->fPrevTarget = slim_pix_nil;

		ret = TSmartStandardFocusHandler_NeedAdjustScroll(self, in_window, &cur_info, in_dir);
		if (ret != 0){
			if (!TSmartStandardFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
				TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, slim_pix_nil, 0, 0);
			}
		}
		break;
	case SLIM_SMART_FOCUS_MOVE_FOCUS:
		dx = view_rect.fX - cur_view_rect.fX;
		dy = view_rect.fY - cur_view_rect.fY;
#if 0 /* todo */
		if (self->fBase.fBrowser->fPref.fEnableColumnRendering) {
			TBrowserPane_AdjustScrollToParagraph(new_pane, new_pane->fPageLayout.fDisplayLeft, &dx, new_pane->fPageLayout.fDisplayTop, slim_nil);
		}
#endif
		TBrowserWindow_ScrollPanesBy(in_window, new_pane, dx, dy);
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		break;
	case SLIM_SMART_FOCUS_MOVE_SCROLL:
		dx = view_rect.fX - cur_view_rect.fX;
		dy = view_rect.fY - cur_view_rect.fY;
#if 0  /* todo */
		if (self->fBase.fBrowser->fPref.fEnableColumnRendering) {
			TBrowserPane_AdjustScrollToParagraph(new_pane, new_pane->fPageLayout.fDisplayLeft, &dx, new_pane->fPageLayout.fDisplayTop, slim_nil);
		}
#endif
		if (dx != 0 || dy != 0)
			TBrowserWindow_ScrollPanesBy(in_window, new_pane, dx, dy);

		/*
		* if contents is not in the viewable rect and  SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR is ON 
		*  must clear the focus.
		*/
		if (in_self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR){
			/* recalcurate the coordinates of last focus target  after scroll */
			TBrowser_FocusMoveInfoByLastFocusedTarget(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
			cur_pix = TFocusMoveInfo_FocusedTarget(&cur_info);
			if (!SmartFocusHandler_IsFocusedTargetViewable(in_self, &cur_info)) {
				/* Clear the target focus once */
				TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, slim_pix_nil, 0, 0);
				/* if we get new target by scroll, set the focus to it */
				TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, in_window, in_dir, &cur_info, slim_true);
			} else{
				/* Ugh! to make sure, maybe need this code ... */
				TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, cur_pix, 0, 0);
				if (TFocusMoveInfo_FocusedTarget(&cur_info) == slim_pix_nil) {
					TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, in_window, in_dir, &cur_info, slim_false);
				}
				ret = TSmartStandardFocusHandler_NeedAdjustScroll(self, in_window, &cur_info, in_dir);
				if (ret != 0){
					if (!TSmartStandardFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
						TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, slim_pix_nil, 0, 0);
					}
				}
			}
		} else {
			if (TFocusMoveInfo_FocusedTarget(&cur_info) == slim_pix_nil) {
				TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, in_window, in_dir, &cur_info, slim_true);
			}
		}
		break;
	case SLIM_SMART_FOCUS_MOVE_IMAGE:
		if (cur_view_rect.fWidth >= view_rect.fWidth || cur_view_rect.fX < view_rect.fX){
			dx = cur_view_rect.fX - view_rect.fX;
		}else if (cur_view_rect.fX + cur_view_rect.fWidth > view_rect.fX + view_rect.fWidth){
			dx = (cur_view_rect.fX + cur_view_rect.fWidth) - (view_rect.fX + view_rect.fWidth);
		}else{
			dx = 0;
		}

		if (cur_view_rect.fHeight >= view_rect.fHeight || cur_view_rect.fY < view_rect.fY){
			dy = cur_view_rect.fY - view_rect.fY;
		}else if (cur_view_rect.fY + cur_view_rect.fHeight > view_rect.fY + view_rect.fHeight){
			dy = (cur_view_rect.fY + cur_view_rect.fHeight) - (view_rect.fY + view_rect.fHeight);
		}else{
			dy = 0;
		}

		TBrowserWindow_ScrollPanesBy(in_window, new_pane, dx, dy);

		if (next_pix){
			TBrowser_SetFocus(in_self->fBrowser, in_window, new_pane, next_pix, 0, 0);
		}
		break;
	default:
		break;
	}
	
	self->fPrevDirection = in_dir;

	if (out_pane) {
		*out_pane = new_pane;
	}

	return next_pix;
}


slim_bool
TSmartStandardFocusHandler_SearchNext_4WayGuidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir)
{
	TRect view_rect, cur_view_rect, doc_rect;
	slim_pix next_pix;
	TBrowserPane *new_pane;
	slim_int ch_ret;
	slim_int guid_ret;
	TSmartStandardFocusHandler *self = (TSmartStandardFocusHandler*)in_self;

	new_pane = slim_nil;
	next_pix = slim_pix_nil;

	if (!in_window->fFocusedPane)
		return slim_false;
	if (!TPageDepot_CheckFlag(&in_window->fFocusedPane->fPageDepot, SLIM_DEPOT_STARTED))
		return slim_false;

	if (TSmartStandardFocusHandler_Cyclic(self) && (in_dir == SLIM_UP || in_dir == SLIM_DOWN))
		return slim_true;

	SmartFocusHandler_GetCurPaneViewableRect(in_self, TBrowserWindow_FocusedPane(in_window), &view_rect, &doc_rect);
	if((!SmartFocusHandler_IsEdgeOfDocument(&doc_rect, &view_rect, in_dir) ||
		SmartFocusHandler_IsInIFrame(in_self, in_window)) &&
		!TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(TBrowserWindow_FocusedPane(in_window)))) {
		return slim_true;
	}

	/* Get Move Type */
	ch_ret = TSmartStandardFocusHandler_SearchNext_4Way_GetMoveType_ByGuidance(self, in_window, in_dir,
										&view_rect, &cur_view_rect, &new_pane, &next_pix);

	/* Check Key guidance */
	guid_ret = slim_false;

	if(new_pane == slim_nil){
		return guid_ret;		
	}

	switch(ch_ret){
    case SLIM_SMART_FOCUS_MOVE_PARENT_FRAME:
    case SLIM_SMART_FOCUS_MOVE_CHILD_FRAME:
    case SLIM_SMART_FOCUS_MOVE_FOCUS:
		guid_ret = slim_true;
		break;
	case SLIM_SMART_FOCUS_MOVE_SCROLL:
		guid_ret = SmartFocusHandler_PaneIsScrollableByKey(new_pane, in_dir);
		break;
	case SLIM_SMART_FOCUS_MOVE_IMAGE:
		/* check Next target */
		if( next_pix != slim_pix_nil)
		{
			guid_ret = slim_true;
		}
	default:
        break;
	}
	
	return guid_ret;
}

static slim_bool
TSmartStandardFocusHandler_ScrollPanesBy_PageUpDown_InPane(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TFocusMoveInfo before_info, after_info;
	TRect view_rect, doc_rect, tar_rect;
	slim_int adjust_size_y, scroll_amount = 0;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);

	window = TBrowserPane_BrowserWindow(in_pane);
	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, &doc_rect);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &before_info, 0, 0);

	switch (self->fBase.fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		scroll_amount = self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		scroll_amount = view_rect.fHeight * self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y] / 100;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if(!SmartFocusHandler_IsEdgeOfDocument(&doc_rect, &view_rect, in_dir)) {
		switch (in_dir) {
		case SLIM_UP:
			scroll_amount = -1 * SLIM_MIN((view_rect.fY - doc_rect.fY), scroll_amount);
			break;
		case SLIM_DOWN:
			scroll_amount = SLIM_MIN(((doc_rect.fY + doc_rect.fHeight) - (view_rect.fY + view_rect.fHeight)), scroll_amount);
			break;
		}
		adjust_size_y = SmartFocusHandler_YAdjustScrollAmount(&self->fBase, in_pane);

		TBrowserWindow_ScrollPanesBy(window, in_pane, 0, scroll_amount);

		SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);

		if (TRect_IntersectRect(&view_rect, TFocusMoveInfo_FocusedTargetRect(&before_info), &tar_rect) &&
				tar_rect.fHeight >= adjust_size_y) {
			return slim_true;
		}

		switch (in_dir) {
		case SLIM_UP:
			TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, in_dir, &before_info, slim_true);
			break;
		case SLIM_DOWN:
			TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, in_dir, &before_info, slim_true);
			break;
		}

		return slim_true;
	}

	switch (in_dir) {
	case SLIM_UP:
		TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, SLIM_DOWN, &before_info, slim_false);
		break;
	case SLIM_DOWN:
		TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, SLIM_UP, &before_info, slim_false);
		break;
	}

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

	if (TFocusMoveInfo_FocusedTarget(&before_info) == TFocusMoveInfo_FocusedTarget(&after_info)) {
		return slim_false;
	}

	switch (in_dir) {
	case SLIM_UP:
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		break;
	case SLIM_DOWN:
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
		break;
	}
	return slim_true;
}

slim_bool
TSmartStandardFocusHandler_ScrollPanesBy_PageLeftRight_InPane(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TFocusMoveInfo before_info, after_info;
	TRect view_rect, doc_rect, tar_rect;
	slim_int adjust_size_x, scroll_amount = 0;

	SLIM_ASSERT(in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT);

	window = TBrowserPane_BrowserWindow(in_pane);
	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, &doc_rect);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &before_info, 0, 0);

	switch (self->fBase.fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_X]) {
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
		scroll_amount = self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X];
		break;
	case SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT:
		scroll_amount = view_rect.fWidth * self->fBase.fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_X] / 100;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if(!SmartFocusHandler_IsEdgeOfDocument(&doc_rect, &view_rect, in_dir)) {
		switch (in_dir) {
		case SLIM_LEFT:
			scroll_amount = -1 * SLIM_MIN((view_rect.fX - doc_rect.fX), scroll_amount);
			break;
		case SLIM_RIGHT:
			scroll_amount = SLIM_MIN(((doc_rect.fX + doc_rect.fWidth) - (view_rect.fX + view_rect.fWidth)), scroll_amount);
			break;
		}
		adjust_size_x = SmartFocusHandler_XAdjustScrollAmount(&self->fBase, in_pane);

		TBrowserWindow_ScrollPanesBy(window, in_pane, scroll_amount, 0);

		SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);

		if (TRect_IntersectRect(&view_rect, TFocusMoveInfo_FocusedTargetRect(&before_info), &tar_rect) &&
				tar_rect.fWidth >= adjust_size_x) {
			return slim_true;
		}

		switch (in_dir) {
		case SLIM_LEFT:
			TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, in_dir, &before_info, slim_true);
			break;
		case SLIM_RIGHT:
			TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, in_dir, &before_info, slim_true);
			break;
		}

		return slim_true;
	}

	switch (in_dir) {
	case SLIM_LEFT:
		TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, SLIM_RIGHT, &before_info, slim_false);
		break;
	case SLIM_RIGHT:
		TSmartStandardFocusHandler_AutoSetFocusAndAdjust(self, window, SLIM_LEFT, &before_info, slim_false);
		break;
	}

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

	if (TFocusMoveInfo_FocusedTarget(&before_info) == TFocusMoveInfo_FocusedTarget(&after_info)) {
		return slim_false;
	}

	switch (in_dir) {
	case SLIM_LEFT:
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
		break;
	case SLIM_RIGHT:
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
		break;
	}
	return slim_true;
}

slim_bool
TSmartStandardFocusHandler_ScrollPanesBy_HomeEnd_InPane(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TFocusMoveInfo before_info, after_info;
	TRect view_rect, doc_rect, before_rect;
	slim_int scroll_amount = 0;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &before_info, 0, 0);
	TRect_SetRect(&before_rect, TFocusMoveInfo_FocusedTargetRect(&before_info));

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, &doc_rect);
	if(!SmartFocusHandler_IsEdgeOfDocument(&doc_rect, &view_rect, in_dir)) {
		switch (in_dir) {
		case SLIM_UP:
			scroll_amount = doc_rect.fY - view_rect.fY;
			break;
		case SLIM_DOWN:
			scroll_amount = (doc_rect.fY + doc_rect.fHeight) - (view_rect.fY + view_rect.fHeight);
			break;
		}
		TBrowserWindow_ScrollPanesBy(window, in_pane, 0, scroll_amount);
	}

	switch (in_dir) {
	case SLIM_UP:
		TSmartStandardFocusHandler_AutoSetFocusByDirection(self, in_pane, &before_rect, SLIM_DOWN);
		break;
	case SLIM_DOWN:
		TSmartStandardFocusHandler_AutoSetFocusByDirection(self, in_pane, &before_rect, SLIM_UP);
		break;
	}
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

	if (scroll_amount != 0) {
		/* Screen was scrolled. */
		switch (in_dir) {
		case SLIM_UP:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		case SLIM_DOWN:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		}
		return slim_true;
	}

	if (TFocusMoveInfo_FocusedTarget(&before_info) == TFocusMoveInfo_FocusedTarget(&after_info)) {
		/* Focus doesn't move or Focus remains disappeared. */
		return slim_false;
	}

	switch (in_dir) {
	case SLIM_UP:
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		break;
	case SLIM_DOWN:
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
		break;
	}
	return slim_true;
}

/* API */
slim_bool
TSmartStandardFocusHandler_ScrollPanesBy_PageUpDown(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TBrowserPane *new_pane, *biggest_pane;
	TRect view_rect;
	TFocusMoveInfo cur_info;
	slim_pix next_pix;
	slim_int pos;

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &cur_info, 0, 0);

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);
	if(view_rect.fWidth == 0 || view_rect.fHeight == 0) {
		biggest_pane = SmartFocusHandler_BiggestPaneInView(window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartStandardFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartStandardFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartStandardFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
			self->fPrevDirection = in_dir;
			if (next_pix != slim_pix_nil) {
				self->fPrevTarget = TFocusMoveInfo_FocusedTarget(&cur_info);
			}
			return slim_true;
		}
	}

	if (TSmartStandardFocusHandler_IsIFrame(self, in_pane, TFocusMoveInfo_FocusedTarget(&cur_info)) &&
		TSmartStandardFocusHandler_CanSearchInsideIFrame(self, in_dir) &&
		!TSmartStandardFocusHandler_CanScroll(self, in_pane, &cur_info, in_dir)) {
		TSmartStandardFocusHandler_SearchNext_4Way(&self->fBase, window, in_dir, slim_nil);
		return slim_true;
	}

	if (TSmartStandardFocusHandler_ScrollPanesBy_PageUpDown_InPane(self, in_pane, in_dir)) {
		/* Scroll or focus moving occurs */
		return slim_true;
	}

	if (TSmartStandardFocusHandler_IsInIFrame(self, window) && in_pane != TBrowserWindow_RootPane(window)) {
		/* Leave from iframe */
		new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, window, in_pane);
		next_pix = TBrowserPane_FocusedTarget(new_pane);
		SLIM_ASSERT(next_pix != slim_pix_nil);
		TBrowser_SetFocus(self->fBase.fBrowser, window, new_pane, next_pix, 0, 0);

		switch (in_dir) {
		case SLIM_UP:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		case SLIM_DOWN:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		}
		self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
		self->fPrevTarget = slim_pix_nil;

		TSmartStandardFocusHandler_ScrollPanesBy_PageUpDown_InPane(self, new_pane, in_dir);
		return slim_true;
	} else {
		/* Focus is at the top or bottom of the root pane */
		return slim_false;
	}
}

slim_bool
TSmartStandardFocusHandler_ScrollPanesBy_PageLeftRight(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TBrowserPane *new_pane, *biggest_pane;
	TRect view_rect;
	TFocusMoveInfo cur_info;
	slim_pix next_pix;
	slim_int pos;

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &cur_info, 0, 0);

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);
	if(view_rect.fWidth == 0 || view_rect.fHeight == 0) {
		biggest_pane = SmartFocusHandler_BiggestPaneInView(window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartStandardFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartStandardFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartStandardFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
			self->fPrevDirection = in_dir;
			if (next_pix != slim_pix_nil) {
				self->fPrevTarget = TFocusMoveInfo_FocusedTarget(&cur_info);
			}
			return slim_true;
		}
	}

	if (TSmartStandardFocusHandler_IsIFrame(self, in_pane, TFocusMoveInfo_FocusedTarget(&cur_info)) &&
		TSmartStandardFocusHandler_CanSearchInsideIFrame(self, in_dir) &&
		!TSmartStandardFocusHandler_CanScroll(self, in_pane, &cur_info, in_dir)) {
		TSmartStandardFocusHandler_SearchNext_4Way(&self->fBase, window, in_dir, slim_nil);
		return slim_true;
	}

	if (TSmartStandardFocusHandler_ScrollPanesBy_PageLeftRight_InPane(self, in_pane, in_dir)) {
		/* Scroll or focus moving occurs */
		return slim_true;
	}

	if (TSmartStandardFocusHandler_IsInIFrame(self, window) && in_pane != TBrowserWindow_RootPane(window)) {
		/* Leave from iframe */
		new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, window, in_pane);
		next_pix = TBrowserPane_FocusedTarget(new_pane);
		SLIM_ASSERT(next_pix != slim_pix_nil);
		TBrowser_SetFocus(self->fBase.fBrowser, window, new_pane, next_pix, 0, 0);

		switch (in_dir) {
		case SLIM_LEFT:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
			break;
		case SLIM_RIGHT:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
			break;
		}
		self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
		self->fPrevTarget = slim_pix_nil;

		TSmartStandardFocusHandler_ScrollPanesBy_PageLeftRight_InPane(self, new_pane, in_dir);
		return slim_true;
	} else {
		/* Focus is at the top or bottom of the root pane */
		return slim_false;
	}
}

slim_bool
TSmartStandardFocusHandler_ScrollPanesBy_HomeEnd(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TBrowserPane *new_pane, *biggest_pane;
	TRect view_rect;
	TFocusMoveInfo cur_info;
	slim_pix next_pix;
	slim_int pos;

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &cur_info, 0, 0);
	
	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);
	if(view_rect.fWidth == 0 || view_rect.fHeight == 0) {
		biggest_pane = SmartFocusHandler_BiggestPaneInView(window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartStandardFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartStandardFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartStandardFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
			self->fPrevDirection = in_dir;
			if (next_pix != slim_pix_nil) {
				self->fPrevTarget = TFocusMoveInfo_FocusedTarget(&cur_info);
			}
			return slim_true;
		}
	}

	if (TSmartStandardFocusHandler_ScrollPanesBy_HomeEnd_InPane(self, in_pane, in_dir)) {
		return slim_true;
	}

	if (TSmartStandardFocusHandler_IsInIFrame(self, window) && in_pane != TBrowserWindow_RootPane(window)) {
		/* Leave from iframe */
		new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, window, in_pane);
		next_pix = TBrowserPane_FocusedTarget(new_pane);
		SLIM_ASSERT(next_pix != slim_pix_nil);
		TBrowser_SetFocus(self->fBase.fBrowser, window, new_pane, next_pix, 0, 0);
		switch (in_dir) {
		case SLIM_UP:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		case SLIM_DOWN:
			self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		}
		self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
		self->fPrevTarget = slim_pix_nil;

		TSmartStandardFocusHandler_ScrollPanesBy_HomeEnd_InPane(self, new_pane, in_dir);
		return slim_true;
	} else {
		/* Focus is at the top or bottom of the root pane */
		return slim_false;
	}
}

void
TSmartStandardFocusHandler_InitHistory(TSmartStandardFocusHandler *self)
{
	self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
	self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
	self->fPrevDirection = SLIM_DIRECTIONS;
	self->fPrevTarget = slim_pix_nil;
}

void
TSmartStandardFocusHandler_Initialize(TSmartStandardFocusHandler *self, TBrowser *in_browser)
{
	TFocusHandler_Initialize(&self->fBase, in_browser);
	TFocusHandler_SetHandlerType(&self->fBase, SLIM_NF_BRFOCUS_TYPE_CUSTOM);
	TFocusHandler_SetWindowView(&self->fBase, slim_true);

	self->fBase.fCustomFocusHandlerProc = TSmartStandardFocusHandler_SearchNext_4Way;
	self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
	self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
	self->fPrevDirection = SLIM_DIRECTIONS;
	self->fPrevTarget = slim_pix_nil;
}


void
TSmartStandardFocusHandler_Finalize(TSmartStandardFocusHandler *self)
{
	TFocusHandler_Finalize((TFocusHandler *)self);
	self->fBase.fCustomFocusHandlerProc = slim_nil;
}

slim_bool
TSmartStandardFocusHandler_EnterIFrame(TSmartStandardFocusHandler *self, TBrowserWindow *in_window)
{
	TFocusMoveInfo info;
	TBrowserPane *iframe_pane;

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &info, 0, 0);

	iframe_pane = SmartFocusHandler_GetIFramePaneFromPix(&self->fBase, in_window, TBrowserWindow_FocusedPane(in_window), TFocusMoveInfo_FocusedTarget(&info));
	if (!iframe_pane) {
		return slim_false;
	}

	self->fCurFocusedPart = SLIM_SMART_FOCUS_STD_PART_FIRST;
	self->fPrevTarget = slim_pix_nil;

	TSmartStandardFocusHandler_AutoSetFocusByDirection(self, iframe_pane, slim_nil, self->fPrevDirection);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &info, 0, 0);
	if (!SmartFocusHandler_IsFocusedTargetViewable(&self->fBase, &info)) {
		self->fCurFocusedBorder = SLIM_SMART_FOCUS_BORDER_NONE;
	}

	return slim_true;
}
