/*
	slim_smart_focus_vertical.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/smfocus/smfstd.h>
#include <slim/package/libbrow/smfocus/smfvert.h>
#include <slim/package/libbrow/smfocus/smfcs.h>

/* Requirements for Smart Vertical Focus Handler
 *
 * Following settings are required for Smart Vertical Focus Handler.
 * 1. There must not be horizontal scroll. => fit-into-pane
 * 2. Frames (including iframe and frame) must be always expanded
 *    not to have vertical scroll in frames. => expand-frame
 * 3. Set a value other than DOCTREE for fTabOrder.
 *
 * Therefore Vertical Focus Handler is match for Smart-Fit mode.
 */

/* 
*  don't change the order of SLIM_SMART_FOCUS_TARGET_INTERSECT_XXX
*  it affects priority of next candidates.
*/
enum{
	SLIM_SMART_FOCUS_TARGET_INTERSECT_SAME =0,
	SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDE,
	SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDED,
	SLIM_SMART_FOCUS_TARGET_INTERSECT_PART_OF,
	SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT,
	SLIM_SMART_FOCUS_TARGET_INTERSECTS
};

struct TSmartVerticalFocusPriority_{
	slim_int fIntersectType;
	slim_int fDeltaY;
	slim_int fOverlapLen;
	slim_int fDeltaCenterPoints;

};
typedef struct TSmartVerticalFocusPriority_ TSmartVerticalFocusPriority;

/*
* Ugh! SLIM_SMART_FOCUS_VERTICAL_FOCUS_MERGIN is the value of case fY given by core fuinction is minus value.
*/
#define SLIM_SMART_FOCUS_VERTICAL_FOCUS_MERGIN 100

#define SmartVerticalFocusHandler_IsUseLaterCandidate() (slim_false)

#define TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveType_ByGuidance(self, in_window, in_dir, out_view_r, out_cur_view_r, out_new_pane, out_next_pix) TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveTypeX((self), (in_window), (in_dir), (out_view_r), (out_cur_view_r), (out_new_pane), (out_next_pix), slim_true)
#define TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveType(self, in_window, in_dir, out_view_r, out_cur_view_r, out_new_pane, out_next_pix) TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveTypeX((self), (in_window), (in_dir), (out_view_r), (out_cur_view_r), (out_new_pane), (out_next_pix), slim_false)


enum{
	SLIM_SMART_FOCUS_PRIORITY_MODE_DEFAULT,
	SLIM_SMART_FOCUS_PRIORITY_MODE_VERTICAL,
	SLIM_SMART_FOCUS_PRIORITY_MODES
};

/* This is configurable value by customer request */
#define SLIM_SMART_FOCUS_PRIORITY_VERTICAL_MERGIN 25 

static slim_int
SmartVerticalFocusHandler_GetTargetPositionFromDirection(slim_int in_dir)
{
	switch (in_dir) {
	case SLIM_UP:
	case SLIM_LEFT:
		return SLIM_SMART_FOCUS_TARGET_BOTTOM;
	case SLIM_DOWN:
	case SLIM_RIGHT:
		return SLIM_SMART_FOCUS_TARGET_TOP;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SMART_FOCUS_TARGET_TOP;
	}
}


static slim_bool 
SmartVerticalFocusHandler_IsVerticalMode(TSmartVerticalFocusPriority *in_priority, slim_int in_mergin)
{
	if ((in_priority->fIntersectType == SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT)
		&& (in_priority->fDeltaY <= in_mergin)
		&& (in_priority->fOverlapLen > 0))
		return slim_true;

	return slim_false;
}

/*
* Determin the mode for calculating prioroty. 
*/
static slim_int 
SmartVerticalFocusHandler_DeterminPriorityMode(TSmartVerticalFocusPriority *in_cand_priority, TSmartVerticalFocusPriority *in_cur_priority, slim_int in_mergin, slim_int in_mode)
{
	slim_int mode;

	mode = in_mode;
	switch (mode) {
	case SLIM_SMART_FOCUS_PRIORITY_MODE_VERTICAL:
		if (in_cand_priority->fIntersectType < SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT)
			mode = SLIM_SMART_FOCUS_PRIORITY_MODE_DEFAULT;
		break;
	case SLIM_SMART_FOCUS_PRIORITY_MODE_DEFAULT:
		/* if find the target which is intersecting already, don't change to the vertical mode anymore. */
		if (in_cur_priority->fIntersectType < SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT)
			break;

		/* check wheather the target is in vertical mode condition */
		if (SmartVerticalFocusHandler_IsVerticalMode( in_cand_priority, in_mergin))
			mode  = SLIM_SMART_FOCUS_PRIORITY_MODE_VERTICAL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return mode;
}

static slim_int
SmartVerticalFocusHandler_CalcIntersect(TRect *in_cur_rect, TRect *in_tar_rect)
{
	slim_int ret;

	if (TRect_IsEqual(in_tar_rect, in_cur_rect)){
		ret = SLIM_SMART_FOCUS_TARGET_INTERSECT_SAME;
	} else if (TRect_IsRectIn(in_tar_rect, in_cur_rect)){
		ret = SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDED;
	} else {
		if (TRect_IsRectIn(in_cur_rect, in_tar_rect)){
			ret = SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDE;
		} else if (TRect_IntersectRect(in_cur_rect, in_tar_rect, slim_nil)){
			ret = SLIM_SMART_FOCUS_TARGET_INTERSECT_PART_OF;
		} else{
			ret = SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT;
		}
	}

	return ret;
}

static slim_bool
SmartVerticalFocusHandler_CanBeCandidate(TRect *in_cur_rect, TRect *in_tar_rect, slim_int in_dir)
{
	slim_int intersect_type = SmartVerticalFocusHandler_CalcIntersect(in_cur_rect, in_tar_rect);

	if (intersect_type == SLIM_SMART_FOCUS_TARGET_INTERSECT_SAME)
		return slim_false;

	switch(in_dir){
	case SLIM_UP:
		switch(intersect_type){
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDE:
			return slim_false;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDED:
			return slim_true;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_PART_OF:
			/*
			*        +----+
			*        l    l
			*        l  +----+
			*        +--lcur l
			*           +----+
			*/
			
			/* 
			*  This is not candidate.
			*        +--+--+---+
			*        l cur |   l
			*        +-----+   |
			*           |      |
			*           +------+
			* 
			*/

			if (in_cur_rect->fY - in_tar_rect->fY <= 0)
				return slim_false;
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT:
			/*
			*
			*        +---+
			*        |cur|
			*        +---+
			*
			*           +---+
			*           l   l
			*           +---+
			*/
			if (in_cur_rect->fY < in_tar_rect->fY + in_tar_rect->fHeight)
					return slim_false;
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_SAME:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_DOWN:
		switch(intersect_type){
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDE:
			return slim_true;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDED:
			return slim_false;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_PART_OF:
			/*
			*    This is candidate!
			*        +----+
			*        lcur l
			*        l  +----+
			*        +--l    l
			*           +----+
			*/

			/* 
			*  This is not candidate.
			*        +--+--+---+
			*        l cur |   l
			*        +-----+   |
			*           |      |
			*           +------+
			* 
			*/
			if (in_cur_rect->fY -  in_tar_rect->fY >= 0)
				return slim_false;

			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT:
			/*
			*
			*        +---+
			*        |   |
			*        +---+
			*
			*           +---+
			*           lcurl
			*           +---+
			*/
			if (in_cur_rect->fY + in_cur_rect->fHeight > in_tar_rect->fY)
					return slim_false;
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_SAME:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_LEFT:
	case SLIM_RIGHT:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return slim_true;
}

static void
SmartVerticalFocusHandler_CalcCenterPoint(TRect *in_cur_rect, slim_int *out_x, slim_int *out_y)
{
	if (out_x != slim_nil)
		*out_x = in_cur_rect->fX + (in_cur_rect->fWidth/2);
	if (out_y != slim_nil)
		*out_y = in_cur_rect->fY + (in_cur_rect->fHeight/2);
}

static slim_int
SmartVerticalFocusHandler_CalcCenterPointDeltaX(TRect *in_cur_rect, TRect *in_tar_rect)
{
	slim_int cur_x, tar_x;
	slim_int ret;

	SmartVerticalFocusHandler_CalcCenterPoint(in_cur_rect, &cur_x, slim_nil);
	SmartVerticalFocusHandler_CalcCenterPoint(in_tar_rect, &tar_x, slim_nil);

	ret = SLIM_ABS(cur_x - tar_x);

	return ret;
}

static slim_int
SmartVerticalFocusHandler_CalcOverlapLength(TRect *in_cur_rect, TRect *in_tar_rect)
{
	TRect rect1, rect2, rect3;

	/* make same height to check the lengt of intersecting part by X coordinate.
	*
	*      +--------+
	*      l   cur  l
	*      +--------+
	*
	*           +--------+
	*           l        l
	*           +--------+
	*
	*           +---+
	*            return value (r3.fWidth). ( = overlap_len )
	*
	*
	*/

	TRect_SetXYWH(&rect1, in_cur_rect->fX,0,in_cur_rect->fWidth,1);
	TRect_SetXYWH(&rect2, in_tar_rect->fX,0,in_tar_rect->fWidth,1);

	TRect_IntersectRect(&rect1, &rect2, &rect3);

	return rect3.fWidth;
}

static slim_int
SmartVerticalFocusHandler_CalcDeltaY(TRect *in_cur_rect, TRect *in_tar_rect, slim_int in_dir)
{
	slim_int ret = 0;

	switch(in_dir){
	case SLIM_UP:
		/*      ____
		*      |    |  <-target
		*      |____|  ___
		*               |
		*           ret |
		*              _|_   ____
		*                   |    |
		*         current-> |____|
		*/
		ret = in_cur_rect->fY - (in_tar_rect->fY + in_tar_rect->fHeight);
		break;
	case SLIM_DOWN:
		/*      ____
		*      |    |  <-current
		*      |____|  ___
		*               |
		*           ret |
		*              _|_   ____
		*                   |    |
		*          target-> |____|
		*/
		ret = in_tar_rect->fY - (in_cur_rect->fY + in_cur_rect->fHeight);
		break;	
	case SLIM_RIGHT:
	case SLIM_LEFT:
		/* currrently RIGHT and LEFT never comes here */
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

/*
*  SmartVerticalFocusHandler_CalcPriority
*/

static void
SmartVerticalFocusHandler_CalcPriority(TRect *in_cur_rect, TRect *in_tar_rect, slim_int in_dir, TSmartVerticalFocusPriority *out_priority)
{
	slim_int intersect_type, delta_y, overlap_len, delta_centerpoints;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);

	/* initialize  */
	intersect_type = SLIM_INT_MAX;
	delta_y = SLIM_INT_MAX;
	overlap_len = 0;
	delta_centerpoints = SLIM_INT_MAX;

	intersect_type = SmartVerticalFocusHandler_CalcIntersect(in_cur_rect, in_tar_rect);

	if (in_dir == SLIM_UP || in_dir == SLIM_DOWN){
		switch(intersect_type){
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDE:
			/*
			*    +----------+
			*    l   cur    l
			*    l  +----+  l
			*    l  l    l  l
			*    l  +----+  l
			*    +----------+
			*/
			delta_y = in_tar_rect->fY - in_cur_rect->fY;
			overlap_len = in_tar_rect->fWidth;
			delta_centerpoints = SmartVerticalFocusHandler_CalcCenterPointDeltaX(in_cur_rect, in_tar_rect);
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_INCLUDED:
			/*
			*    +----------+
			*    l  +----+  l
			*    l  lcur l  l
			*    l  +----+  l
			*    +----------+
			*/
			delta_y = in_cur_rect->fY - in_tar_rect->fY;
			overlap_len = in_cur_rect->fWidth;
			delta_centerpoints = SmartVerticalFocusHandler_CalcCenterPointDeltaX(in_cur_rect, in_tar_rect);
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_PART_OF:
			if (in_dir == SLIM_UP){
				/*
				*        +----+
				*        l    l
				*        l  +----+
				*        +--lcur l
				*           +----+
				*/
				delta_y = in_cur_rect->fY -  in_tar_rect->fY;
			} else {/* SLIM_DOWN */
				/*
				*        +----+
				*        lcur l
				*        l  +----+
				*        +--l    l
				*           +----+
				*/
				delta_y = (in_tar_rect->fY + in_tar_rect->fHeight) - (in_cur_rect->fY + in_cur_rect->fHeight);
			}
			overlap_len = SmartVerticalFocusHandler_CalcOverlapLength(in_cur_rect, in_tar_rect);
			delta_centerpoints = SmartVerticalFocusHandler_CalcCenterPointDeltaX(in_cur_rect, in_tar_rect);
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT:
				/*
				*         +----+
				*         lcur l
				*         +----+
				*  +----+   +----+
				*  l    l   l    l
				*  +----+   +----+
				*/

			delta_y = SmartVerticalFocusHandler_CalcDeltaY(in_cur_rect, in_tar_rect, in_dir);
			overlap_len = SmartVerticalFocusHandler_CalcOverlapLength(in_cur_rect, in_tar_rect);
			delta_centerpoints = SmartVerticalFocusHandler_CalcCenterPointDeltaX(in_cur_rect, in_tar_rect);
			break;
		case SLIM_SMART_FOCUS_TARGET_INTERSECT_SAME:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

	} 


	SLIM_SMART_FOCUS_DP(("intersect_type=%d, delta_y=%d, overlap_len=%d, delta_centerpoints=%d", intersect_type, delta_y, overlap_len, delta_centerpoints));

	out_priority->fIntersectType = intersect_type;
	out_priority->fDeltaY = delta_y;
	out_priority->fOverlapLen = overlap_len;
	out_priority->fDeltaCenterPoints = delta_centerpoints;

}

static slim_bool
SmartVerticalFocusHandler_IsSperiorDefault(TSmartVerticalFocusPriority *in_cand_priority, TSmartVerticalFocusPriority *in_cur_priority)
{
	/* First Priority compares the target level ( intersecting, part of intersecting, not intersecting )*/
	if (in_cur_priority->fIntersectType < in_cand_priority->fIntersectType){
		return slim_false;
	} else if (in_cur_priority->fIntersectType > in_cand_priority->fIntersectType){
		return  slim_true;
	}
	SLIM_ASSERT(in_cur_priority->fIntersectType == in_cand_priority->fIntersectType);

	/* Second Proprit compares delta-y */
	if (in_cur_priority->fDeltaY < in_cand_priority->fDeltaY){
		return slim_false;
	} else if (in_cur_priority->fDeltaY > in_cand_priority->fDeltaY){
		return slim_true;
	}
	SLIM_ASSERT(in_cur_priority->fDeltaY == in_cand_priority->fDeltaY);

	/* 
	 * Third Priority compares the length of delta-x intersecting current and candidate
	 * Note!!! different from other priority!! 
	 * if this value is higher, priority is higher 
	 */

	if (in_cur_priority->fOverlapLen > in_cand_priority->fOverlapLen){
		return slim_false;
	} else if (in_cur_priority->fOverlapLen < in_cand_priority->fOverlapLen) {
		return slim_true;
	}
	SLIM_ASSERT(in_cur_priority->fOverlapLen == in_cand_priority->fOverlapLen);

	/* Fourth Priority compares the delta-x  */
	if (in_cur_priority->fDeltaCenterPoints < in_cand_priority->fDeltaCenterPoints){
		return slim_false;
	} else if (in_cur_priority->fDeltaCenterPoints > in_cand_priority->fDeltaCenterPoints) {
		return slim_true;
	}
	SLIM_ASSERT(in_cur_priority->fDeltaCenterPoints == in_cand_priority->fDeltaCenterPoints);
	
	/* Every priority is same value */
	return SmartVerticalFocusHandler_IsUseLaterCandidate();
}

static slim_bool
SmartVerticalFocusHandler_IsSperiorVerticalMode(TSmartVerticalFocusPriority *in_cand_priority, TSmartVerticalFocusPriority *in_cur_priority, slim_int *inout_mergin)
{

	SLIM_ASSERT(in_cand_priority->fIntersectType == SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT);

	if (in_cand_priority->fOverlapLen == 0 ){
		return slim_false;
	}

	if (*inout_mergin < in_cand_priority->fDeltaY){
		return slim_false;
	} else if (*inout_mergin > in_cand_priority->fDeltaY){
		*inout_mergin = in_cand_priority->fDeltaY;
		return slim_true;
	}
	SLIM_ASSERT(*inout_mergin == in_cand_priority->fDeltaY);


	if (in_cur_priority->fOverlapLen > in_cand_priority->fOverlapLen){
		return slim_false;
	} else if (in_cur_priority->fOverlapLen < in_cand_priority->fOverlapLen) {
		return slim_true;
	}
	SLIM_ASSERT(in_cur_priority->fOverlapLen == in_cand_priority->fOverlapLen);

	if (in_cur_priority->fDeltaCenterPoints < in_cand_priority->fDeltaCenterPoints){
		return slim_false;
	} else if (in_cur_priority->fDeltaCenterPoints > in_cand_priority->fDeltaCenterPoints) {
		return slim_true;
	}
	SLIM_ASSERT(in_cur_priority->fDeltaCenterPoints == in_cand_priority->fDeltaCenterPoints);
	
	/* Every priority is same value */
	return SmartVerticalFocusHandler_IsUseLaterCandidate();
}

static slim_bool
SmartVerticalFocusHandler_IsSperior(TSmartVerticalFocusPriority *in_cand_priority, TSmartVerticalFocusPriority *in_cur_priority, slim_int *inout_mergin, slim_int *inout_mode)
{
	slim_bool ret;
	slim_int mode;
	slim_int mergin;

	ret = slim_false;
	mergin = *inout_mergin;
	mode = *inout_mode;

	mode = SmartVerticalFocusHandler_DeterminPriorityMode(in_cand_priority, in_cur_priority, mergin, mode);
	switch (mode){
	case SLIM_SMART_FOCUS_PRIORITY_MODE_VERTICAL:
		ret = SmartVerticalFocusHandler_IsSperiorVerticalMode(in_cand_priority, in_cur_priority, &mergin);
		break;
	case SLIM_SMART_FOCUS_PRIORITY_MODE_DEFAULT:
		ret = SmartVerticalFocusHandler_IsSperiorDefault(in_cand_priority, in_cur_priority);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	*inout_mergin = mergin;
	*inout_mode = mode;

	return ret;
}

/*
*  name: TSmartVerticalFocusHandler_PaneScrollBy
*
*  desc: Scroll pane. 
*         if "expand iframe" mode , always scroll root pane.
*         otherise scroll only in_pane.
*  arg : self       --- pointer to TFocusHandler.
*        in_window  --- currnt TBrowserWindow.
*        in_pane    --- current TBrowserPane which has iframe.
*        in_dx      --- distance of x.
*        in_dy      --- distance of y.
*  ret : none
* 
*/
void
TSmartVerticalFocusHandler_PaneScrollBy(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window,
								TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy)
{
	TFocusHandler *handler;
	TBrowserPane *parent_pane, *pane;
	
	handler = &self->fBase;
	if (handler->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) {
		pane = parent_pane = in_pane;
		while (pane){
			pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, in_window, pane);
			if (pane) {
				parent_pane = pane;
			} else {
				break;
			}
		}
		TBrowserPane_ScrollBy(parent_pane, in_dx, in_dy);
	} else {
		TBrowserPane_ScrollBy(in_pane, in_dx, in_dy);
	}
	TBrowser_WakeUpApplication(handler->fBrowser);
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
TSmartVerticalFocusHandler_ScrollAmountForNextTarget(TSmartVerticalFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										slim_int in_view_pos, slim_int in_view_len,
										slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_adjust)
{
	slim_int i, d1, d2, db, da;

	i = in_is_y ? SLIM_NF_BRFOCUS_COORDINATE_Y : SLIM_NF_BRFOCUS_COORDINATE_X;
	d1 = in_target_pos - in_view_pos;
	d2 = (in_target_pos + in_target_len) - (in_view_pos + in_view_len);

	da = db =0;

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


/* Looking for a focus target horizontally.
 * @return: event target pix of slim_pix_nil if not found.
 */
static slim_pix
TSmartVerticalFocusHandler_FindNextFocusTarget_LR(
    TSmartVerticalFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view_rect, TRect *in_doc_rect,
	slim_int in_dir, TFocusMoveInfo *out_next_info, slim_bool in_guidance)
{

	slim_pix temp_pix;
	slim_int list_dir, evt_dir;
	
	TFocusMoveInfo temp_info;
	SLIM_ASSERT(in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT);

	if (in_dir == SLIM_LEFT) {
#ifdef SLIM_CONFIG_FOCUS_USE_TOPANDBASETREE
		evt_dir = SLIM_EVT_PREV_ALT;
	} else {
		evt_dir = SLIM_EVT_NEXT_ALT;
#else
		evt_dir = SLIM_EVT_PREV;
	} else {
		evt_dir = SLIM_EVT_NEXT;
#endif
	}

	if (!SmartFocusHandler_GetDisplayListDirection(&self->fBase, evt_dir, &list_dir)) {
		list_dir = evt_dir;
	}

	temp_pix = TFocusMoveInfo_FocusTarget(in_cur_info, list_dir);
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &temp_info, temp_pix, 0, 0);	
	/* return the next pix by the order of contents drawing */
	*out_next_info = temp_info;

	return temp_pix;

}

static void
TSmartVerticalFocusHandler_SearchNextTargetByDirection(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window,
		TFocusMoveInfo *in_cur_info, TRect *in_doc_rect, TRect *in_cur_rect, slim_int in_dir, slim_int in_list_dir,
		TFocusMoveInfo *inout_info, slim_pix *inout_pix, TSmartVerticalFocusPriority *inout_priority,
		slim_bool in_guidance, slim_int *inout_mergin, slim_int *inout_mode)
{
	slim_int temp_left, temp_baseline, wrap_check_width;
	TFocusMoveInfo cand_info,temp_info;
	TSmartVerticalFocusPriority cand_priority;
	TSmartVerticalFocusPriority temp_priority;
	slim_pix temp_pix, cand_pix;
	TRect tar_rect;
	slim_int temp_mergin;
	slim_int mode; /* mode is used by comparing priority default or vertical */

	/* 
	* Ugh! 
	* wrap_check_width used to check the wheather there is word wrapping or not.
	* if the left + fWidth is bigger than wrap_check_width, 
	* we think there is a wrapping text.
	* But we currently don't consider the case text in the table width.
	*/
	wrap_check_width = in_doc_rect->fWidth;

	temp_left = temp_baseline =0;
	temp_info = *in_cur_info;
	temp_mergin = *inout_mergin;
	mode = *inout_mode;

	cand_pix = *inout_pix;
	cand_info = *inout_info;
	cand_priority = *inout_priority;

	for (;;) {
		temp_pix = TFocusMoveInfo_FocusTarget(&temp_info, in_list_dir);

		/* if the current focus target has no candidate */
		if (temp_pix == slim_pix_nil){
			break;
		}

		/* set the rect information of cnext candidate */
		TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &temp_info, temp_pix, 0, 0);
		TSmartVerticalFocusHandler_TargetExInfo(self, &temp_info, &temp_left, &temp_baseline);

		/* set the rect information of next target */
		if (temp_left != TFocusMoveInfo_Left(&temp_info) && temp_left + temp_info.fFocusedTargetRect.fWidth > wrap_check_width){
			TRect_SetXYWH(&tar_rect, temp_left, TFocusMoveInfo_Top(&temp_info) + SLIM_SMART_FOCUS_VERTICAL_FOCUS_MERGIN, TFocusMoveInfo_FocusedTargetRect(&temp_info)->fWidth, temp_baseline - TFocusMoveInfo_Top(&temp_info));
		} else {
			TRect_SetXYWH(&tar_rect, temp_left, TFocusMoveInfo_Top(&temp_info) + SLIM_SMART_FOCUS_VERTICAL_FOCUS_MERGIN, TFocusMoveInfo_FocusedTargetRect(&temp_info)->fWidth, TFocusMoveInfo_FocusedTargetRect(&temp_info)->fHeight);
		}


		SLIM_SMART_FOCUS_RECT_DP(SLIM_T("target"), temp_pix, &tar_rect);

		/* check wheather next target can be candidate or not */
		if (SmartVerticalFocusHandler_CanBeCandidate(in_cur_rect, &tar_rect, in_dir)) {
			/*  calculate the priority of next fopcus target */
			SmartVerticalFocusHandler_CalcPriority(in_cur_rect, &tar_rect, in_dir, &temp_priority);

			/* compare the priority of current candidate and next candidate */
			if (SmartVerticalFocusHandler_IsSperior(&temp_priority, &cand_priority, &temp_mergin, &mode)){

				cand_priority = temp_priority;
				cand_info = temp_info;
				cand_pix = temp_pix;
				SLIM_SMART_FOCUS_DP(("Focus Candidate Updated!"));

				/* if this function is called by TBrowserLib_UpdateUIGuidance, stop searching when handler find first candidate */
				if (in_guidance)
					break;
			}
		}

	}

	*inout_priority = cand_priority;
	*inout_pix = cand_pix;
	*inout_info = cand_info;
	*inout_mergin = temp_mergin;
	*inout_mode = mode;
}

/* Look for next event target vertically. */
static slim_pix
TSmartVerticalFocusHandler_FindNextFocusTarget_UpDown(
	TSmartVerticalFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view_rect, TRect *in_doc_rect,
	slim_int in_dir, TFocusMoveInfo *inout_next_info, slim_bool in_guidance)
{
	TFocusMoveInfo temp_info;
	TSmartVerticalFocusPriority temp_priority;
	slim_pix temp_pix;
	slim_int cur_left, cur_baseline;
	TRect cur_rect;
	slim_int wrap_check_width, pos;
	slim_int temp_mergin;
	slim_int temp_mode; /* mode is used by comparing priority default or vertical */

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);
	SLIM_ASSERT(in_cur_info != inout_next_info);

	if (TFocusMoveInfo_FocusedTarget(in_cur_info) == slim_pix_nil)
		return slim_pix_nil;

	/* 
	* Ugh! 
	* wrap_check_width used to check the wheather there is word wrapping or not.
	* if the left + fWidth is bigger than wrap_check_width, 
	* we think there is a wrapping text.
	* But we currently don't consider the case text in the table width.
	*/
	wrap_check_width = in_doc_rect->fWidth;

	/* set the rect information of current target */
	TSmartVerticalFocusHandler_TargetExInfo(self, in_cur_info, &cur_left, &cur_baseline);
	if (cur_left != TFocusMoveInfo_FocusedTargetRect(in_cur_info)->fX && cur_left + TFocusMoveInfo_FocusedTargetRect(in_cur_info)->fWidth > wrap_check_width){
		/* 
		*   this case is wrapping text 
		*             left       fWidth
		*             l            l
		*   +--------------+   abcdefghijk
		*   l -  -  -  -  -l
		*   l         abcdel
		*   lefghijk       l 
		*   l -  -  -  -  -l
		*   l              l
		*   l              l
		*   +--------------+
		*    wrap_check_width
		*/
		TRect_SetXYWH(&cur_rect, cur_left, TFocusMoveInfo_Top(in_cur_info) + SLIM_SMART_FOCUS_VERTICAL_FOCUS_MERGIN, TFocusMoveInfo_FocusedTargetRect(in_cur_info)->fWidth, cur_baseline - TFocusMoveInfo_Top(in_cur_info));
	} else {
		TRect_SetXYWH(&cur_rect, cur_left, TFocusMoveInfo_Top(in_cur_info) + SLIM_SMART_FOCUS_VERTICAL_FOCUS_MERGIN, TFocusMoveInfo_FocusedTargetRect(in_cur_info)->fWidth, TFocusMoveInfo_FocusedTargetRect(in_cur_info)->fHeight);
	}


	SLIM_SMART_FOCUS_RECT_DP(SLIM_T("current"), TFocusMoveInfo_FocusedTarget(in_cur_info), &cur_rect);

	temp_priority.fIntersectType = SLIM_SMART_FOCUS_TARGET_INTERSECT_NOT;
	temp_priority.fDeltaY = SLIM_INT_MAX;
	temp_priority.fOverlapLen = 0;
	temp_priority.fDeltaCenterPoints = SLIM_INT_MAX;
	temp_mergin = SLIM_SMART_FOCUS_PRIORITY_VERTICAL_MERGIN;
	temp_mode = SLIM_SMART_FOCUS_PRIORITY_MODE_DEFAULT;
	temp_pix = slim_pix_nil;
	temp_info = *inout_next_info;

	/* after expanding frame to 0,0,0,0 sometimes can't find neighbor target from TFocusMoveInfo even though there is target. */
	if (TFocusMoveInfo_FocusTarget(&temp_info, SLIM_EVT_PREV) == slim_pix_nil && 
		TFocusMoveInfo_FocusTarget(&temp_info, SLIM_EVT_NEXT) == slim_pix_nil) {
		TPageDepot *depot;
		depot = &temp_info.fFocusedPane->fPageDepot;
		/* check whether event target is only one or not */
		if (depot->fHeadTabbableEventTarget != depot->fTailTabbableEventTarget){
			pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
			temp_pix = SmartFocusHandler_FindDocFirstFocusTarget(&self->fBase, temp_info.fFocusedPane, in_doc_rect, pos);
			if (temp_pix != slim_pix_nil)
				TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &temp_info, temp_pix, 0, 0);	
		}
	}

	TSmartVerticalFocusHandler_SearchNextTargetByDirection(self, in_window, in_cur_info, in_doc_rect, &cur_rect, in_dir, SLIM_EVT_PREV, &temp_info, &temp_pix, &temp_priority, in_guidance, &temp_mergin, &temp_mode);
	/* need to search opposite direction */
	TSmartVerticalFocusHandler_SearchNextTargetByDirection(self, in_window, in_cur_info, in_doc_rect, &cur_rect, in_dir, SLIM_EVT_NEXT, &temp_info, &temp_pix, &temp_priority, in_guidance, &temp_mergin, &temp_mode);

	*inout_next_info = temp_info;
	return temp_pix;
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
TSmartVerticalFocusHandler_FindNextFocusTarget(
	TSmartVerticalFocusHandler *self, TBrowserWindow *in_window,
	TFocusMoveInfo *in_cur_info, TRect *in_view_rect, TRect *in_doc_rect,
	slim_int in_dir, TFocusMoveInfo *out_next_info, slim_bool in_guidance)
{
	TFocusMoveInfo cur_info;

	TBrowser_FocusMoveInfoByLastFocusedTarget(self->fBase.fBrowser, in_window, &cur_info, 0, 0);

	if (in_dir == SLIM_UP || in_dir == SLIM_DOWN) {
		return TSmartVerticalFocusHandler_FindNextFocusTarget_UpDown(self, in_window,
															&cur_info, in_view_rect, in_doc_rect,
															in_dir, out_next_info, in_guidance);
	}
	SLIM_ASSERT(in_dir == SLIM_LEFT || in_dir == SLIM_RIGHT);
	return TSmartVerticalFocusHandler_FindNextFocusTarget_LR(self, in_window,
													  &cur_info, in_view_rect, in_doc_rect,
													  in_dir, out_next_info, in_guidance);
}

/*
*  name: TSmartVerticalFocusHandler_CanSearchInsideIframe
*
*  desc: check whether FocusHandler should search inside iframe or not.
*  arg : self       --- pointer to TSmartVerticalFocusHandler.
*        in_dir     --- the key direction which user presses
*  ret : slim_true  --- FocusHandler search inside of frame.
*        slim_false --- FocusHandler serch outside of frame.
*/


static slim_bool
TSmartVerticalFocusHandler_CanSearchInsideIframe(TSmartVerticalFocusHandler *self, slim_int in_dir)
{
	switch(in_dir){
	case SLIM_UP:
	case SLIM_LEFT:
		if (self->fCurFocusedIframeBorder == SLIM_SMART_FOCUS_BORDER_BOTTOM ||
			self->fCurFocusedIframeBorder == SLIM_SMART_FOCUS_BORDER_RIGHT)
			return slim_true;
		break;
	case SLIM_DOWN:
	case SLIM_RIGHT:
		if (self->fCurFocusedIframeBorder == SLIM_SMART_FOCUS_BORDER_TOP ||
			self->fCurFocusedIframeBorder == SLIM_SMART_FOCUS_BORDER_LEFT)
			return slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return slim_false;
}

/*
*  name: TSmartVerticalFocusHandler_FindTargetInIFrame
*
*  desc: find first target when you enter the iframe.
*  arg : self        --- pointer to TSmartVerticalFocusHandler.
*        in_window   --- currnt TBrowserWindow.
*        in_cur_pane --- current TBrowserPane which has iframe.
*        in_cur_pix  --- pix of iframe.
*        **out_pane  --- pointer to iframe pane.
*        in_dir      ---  the key direction which user presses
*  ret : pix of the item ofiframe depend on each direction key.
*/

static slim_pix
TSmartVerticalFocusHandler_FindTargetInIFrame(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_cur_pane, slim_pix in_cur_pix, TBrowserPane **out_pane, slim_int in_dir)
{
	TBrowserPane *pane;
	slim_pix pix;
	slim_int pos;

	SLIM_ASSERT(in_window);
	SLIM_ASSERT(in_cur_pane);
	SLIM_ASSERT(in_cur_pix != slim_pix_nil);

	pix = slim_pix_nil;

	pane = SmartFocusHandler_GetIFramePaneFromPix(&(self)->fBase, in_window, in_cur_pane, in_cur_pix);
	if (!pane)
		return slim_pix_nil;

	pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
	pix = TSmartVerticalFocusHandler_FindViewFirstFocusTarget(self, pane, slim_nil, pos);

	*out_pane = pane;

	return pix;

	
}

static slim_int
TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveTypeX(TSmartVerticalFocusHandler *self,TBrowserWindow *in_window, slim_int in_dir,
											TRect *out_view_rect, TRect *out_cur_view_rect, TBrowserPane **out_new_pane, 
											slim_pix *out_next_pix, slim_bool in_guidance)
{
	TBrowserPane *cur_pane;
	slim_int dy, scroll_amount;
	TFocusMoveInfo cur_info, next_info;
	TRect cur_rect, doc_rect, tar_rect;
	slim_pix cur_pix;
	slim_bool key_dir, new_focus;
	slim_bool go_ahead;
	slim_bool scroll_dir;

	go_ahead = slim_false;
	new_focus = slim_false;

	if (in_dir == SLIM_DOWN || in_dir == SLIM_RIGHT)
		scroll_dir = SLIM_DOWN;
	else /* in_dir = SLIM_UP or SLIM_LEFT */
		scroll_dir = SLIM_UP;

	key_dir  = (in_dir == SLIM_DOWN || in_dir == SLIM_RIGHT);

	cur_pane = TBrowserWindow_FocusedPane(in_window);
	if (!cur_pane) {
		return SLIM_SMART_FOCUS_MOVE_NONE;
	}

	/* Check Select Image Mode */
	if (TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(cur_pane))){
		*out_next_pix = TSmartVerticalFocusHandler_JumpToNext_Image(self, in_window, in_dir, 
												out_view_rect, out_cur_view_rect, out_new_pane);
		return SLIM_SMART_FOCUS_MOVE_IMAGE;
	}

	/* Get current data */
	/* This should be TBrowser_FocusMoveInfoByLastFocusedTarget() */
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &next_info, 0, 0);
	cur_pix = TFocusMoveInfo_FocusedTarget(&cur_info);

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, cur_pane, out_cur_view_rect, &doc_rect);

	SLIM_SMART_FOCUS_DP(("current view rect fX = %d, fY = %d, fWidth = %d, fHeight = %d", out_cur_view_rect->fX, out_cur_view_rect->fY, out_cur_view_rect->fWidth, out_cur_view_rect->fHeight));
	SLIM_SMART_FOCUS_DP(("document rect  fX = %d, fY = %d, fWidth = %d, fHeight = %d", doc_rect.fX, doc_rect.fY, doc_rect.fWidth, doc_rect.fHeight));

	if (TSmartVerticalFocusHandler_IsIFrame(self, cur_pane, cur_pix) &&
			TSmartVerticalFocusHandler_CanSearchInsideIframe(self, in_dir)) {
		*out_next_pix = TSmartVerticalFocusHandler_FindTargetInIFrame(self, in_window, cur_pane, cur_pix, out_new_pane, in_dir);
		return SLIM_SMART_FOCUS_MOVE_CHILD_FRAME;
	}

    *out_view_rect = *out_cur_view_rect;

	/* Try to scroll whitin current focus target */
	if (cur_pix != slim_pix_nil) {
		TRect_SetRect(&cur_rect, TFocusMoveInfo_FocusedTargetRect(&cur_info));
		TRect_IntersectRect(&cur_rect, &doc_rect, &cur_rect);

		scroll_amount = SmartFocusHandler_ScrollAmountForCurrentTarget(&self->fBase, &cur_rect, out_view_rect, scroll_dir);
		
		if (scroll_amount != 0) {
			SmartFocusHandler_ScrolledViewRectX(&doc_rect, 0, scroll_amount, out_view_rect);
			*out_new_pane = cur_pane;
			*out_next_pix = slim_pix_nil;
			return SLIM_SMART_FOCUS_MOVE_SCROLL;
		}
	}

	/* Try to find next focus target. It can be out of viewport. */
	*out_next_pix = TSmartVerticalFocusHandler_FindNextFocusTarget(self, in_window, &cur_info, out_view_rect, &doc_rect, in_dir, &next_info, in_guidance);

	if (!TRect_IntersectRect(TFocusMoveInfo_FocusedTargetRect(&next_info), &doc_rect, slim_nil)){
		/* in abnormal case (such as imagemap area outside image), 
		 * there are event targets outside canvas... */
		*out_next_pix = slim_pix_nil;
	}

	if (*out_next_pix == slim_pix_nil) {
		/* if next target does not exitst, 
		   scroll at first, then AutoSetFocus */
		TSmartVerticalFocusHandler_ScrolledViewRect(self, &doc_rect, scroll_dir, out_view_rect);
	} else {
		TRect_SetRect(&tar_rect, TFocusMoveInfo_FocusedTargetRect(&next_info));

		dy = TSmartVerticalFocusHandler_ScrollAmountForNextTarget(self, 
				tar_rect.fY, tar_rect.fHeight, out_view_rect->fY, out_view_rect->fHeight,
				slim_true, key_dir, slim_false);

		/* check  SLIM_SMART_FOCUS_MOVE_FOCUS or SLIM_SMART_FOCUS_MOVE_SCROLL */
		if (dy != 0)
			SmartFocusHandler_ScrolledViewRectX(&doc_rect, 0, dy, out_view_rect);

		if (tar_rect.fY + tar_rect.fHeight > out_view_rect->fY &&
			out_view_rect->fY + out_view_rect->fHeight > tar_rect.fY) {
			new_focus = slim_true;
		}

	}

    switch (in_dir) {
    case SLIM_DOWN:
	case SLIM_RIGHT:
		go_ahead = (out_view_rect->fY >= out_cur_view_rect->fY);
		break;
    case SLIM_UP:
	case SLIM_LEFT:
		go_ahead = (out_view_rect->fY <= out_cur_view_rect->fY);
		break;
    default:
        SLIM_ASSERT(slim_false);
		break;
    }

	if (*out_next_pix != slim_pix_nil && new_focus && go_ahead &&
		(TRect_IntersectRect(out_view_rect, &tar_rect, slim_nil))) {
		*out_new_pane = TFocusMoveInfo_FocusedPane(&next_info);
		return SLIM_SMART_FOCUS_MOVE_FOCUS;
	} else {
		if (! go_ahead) {
			*out_view_rect = *out_cur_view_rect;
			TSmartVerticalFocusHandler_ScrolledViewRect(self, &doc_rect, scroll_dir, out_view_rect);
		}
		*out_new_pane = cur_pane;

		if (SmartFocusHandler_IsEdgeOfDocument(&doc_rect, out_cur_view_rect, scroll_dir)) { 

			if (TSmartVerticalFocusHandler_IsInIFrame(self, in_window) &&
					*out_new_pane != TBrowserWindow_RootPane(in_window)) {
				*out_new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, in_window, *out_new_pane);
				*out_next_pix = SmartFocusHandler_GetIFramePixInParentPane(&self->fBase, cur_pane);
				return SLIM_SMART_FOCUS_MOVE_PARENT_FRAME;
			}

			if (TSmartVerticalFocusHandler_Cyclic(self)){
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
TSmartVerticalFocusHandler_AdjustScroll(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, slim_int in_dx, slim_int in_dy )
{
	TFocusMoveInfo cur_info;

	SLIM_ASSERT(in_dx == 0);

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);

	if (in_dy != 0) {
		TSmartVerticalFocusHandler_PaneScrollBy(self, in_window, TFocusMoveInfo_FocusedPane(&cur_info), 0, in_dy);
	}

	SLIM_SMART_FOCUS_DP(("TSmartVerticalFocusHandler_AdjustScroll: %d", in_dy));

	/* new_info may be same as cur_info */
	if (SmartFocusHandler_IsFocusedTargetViewable(&self->fBase, &cur_info)) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static void
TSmartVerticalFocusHandler_AutoSetFocusByDirection(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	slim_int pos;

	pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
	TSmartVerticalFocusHandler_AutoSetFocus(self, in_pane, slim_nil, pos);
}

static void
TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TFocusMoveInfo *in_cur_info, slim_bool in_adjust)
{
	TBrowserPane *pane;
	TFocusMoveInfo info;
	TRect cur_rect;
	slim_pix pix;
	slim_int ret, pos;

	SLIM_ASSERT(in_cur_info != slim_nil);

	pane = TFocusMoveInfo_FocusedPane(in_cur_info);
	TRect_SetRect(&cur_rect, TFocusMoveInfo_FocusedTargetRect(in_cur_info));

	pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
	pix = SmartFocusHandler_FindViewFirstFocusTarget(&self->fBase, pane, &cur_rect, pos);
	TBrowser_FocusMoveInfoByTarget(self->fBase.fBrowser, in_window, &info, pix, 0, 0);

	if (in_adjust) {
		ret = TSmartVerticalFocusHandler_NeedAdjustScroll(self, in_window, &info, in_dir);
		if (ret != 0){
			if (!TSmartVerticalFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
				pix = SmartFocusHandler_FindViewFirstFocusTarget(&self->fBase, pane, &cur_rect, pos);
			}
		}
	}

	TBrowser_SetFocus(self->fBase.fBrowser, in_window, pane, pix, 0, 0);
}

static slim_bool
TSmartVerticalFocusHandler_MoveCyclic(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window, TFocusMoveInfo *in_cur_info, slim_int in_dir)
{
	TBrowserPane *pane;
	TRect view_rect, doc_rect;

	pane = TFocusMoveInfo_FocusedPane(in_cur_info);
	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, pane, &view_rect, &doc_rect);
	if (in_dir == SLIM_UP) {
		/* scroll to the bottom of the content */
		TBrowser_PaneScrollBy(self->fBase.fBrowser, pane, 0 , doc_rect.fHeight);
		TSmartVerticalFocusHandler_AutoSetFocusByDirection(self, pane, in_dir);
		self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
		return slim_true;
	} else if (in_dir == SLIM_DOWN) {
		/* scroll to the top of the content */		
		TBrowser_PaneScrollBy(self->fBase.fBrowser, pane, 0 , -doc_rect.fHeight);
		TSmartVerticalFocusHandler_AutoSetFocusByDirection(self, pane, in_dir);
		self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_TOP;
		return slim_true;
	}

	return slim_false;
}


static void
TSmartVerticalFocusHandler_SetCurFocusedIframeBorder(TSmartVerticalFocusHandler *self, slim_int in_dir, slim_bool in_from_inside)
{
	if (in_from_inside){
		switch(in_dir){
		case SLIM_DOWN:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		case SLIM_UP:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		case SLIM_RIGHT:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
			break;
		case SLIM_LEFT:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	} else { /* from out side */
		switch(in_dir){
		case SLIM_DOWN:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_TOP;
			break;
		case SLIM_UP:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_BOTTOM;
			break;
		case SLIM_RIGHT:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_LEFT;
			break;
		case SLIM_LEFT:
			self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_RIGHT;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
}

#define TSmartVerticalFocusHandler_SetCurFocusedIframeBorderInside(self, in_dir) TSmartVerticalFocusHandler_SetCurFocusedIframeBorder( (self), (in_dir), slim_true)
#define TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir) TSmartVerticalFocusHandler_SetCurFocusedIframeBorder( (self), (in_dir), slim_false)

static void
TSmartVerticalFocusHandler_ClearCurFocusedIframeBorder(TSmartVerticalFocusHandler *self )
{
	self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_NONE;
}

static void
TSmartVerticalFocusHandler_ChangeFocusedIframeBorder(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window, TFocusMoveInfo *before_info, TFocusMoveInfo *after_info, slim_int in_move_type, slim_int in_dir)
{
	TBrowserPane *before_parent_pane;

	if ( !TSmartVerticalFocusHandler_IsIFrame(self, TFocusMoveInfo_FocusedPane(after_info), TFocusMoveInfo_FocusedTarget(after_info))) {
		TSmartVerticalFocusHandler_ClearCurFocusedIframeBorder(self);
		return;
	}

	before_parent_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, in_window, TFocusMoveInfo_FocusedPane(before_info));

	switch(in_move_type){
	case SLIM_SMART_FOCUS_MOVE_NONE:
		break;
	case SLIM_SMART_FOCUS_MOVE_PARENT_FRAME:
	case SLIM_SMART_FOCUS_MOVE_CHILD_FRAME:
	case SLIM_SMART_FOCUS_MOVE_FRAME:
		if (before_parent_pane == TFocusMoveInfo_FocusedPane(after_info)) {
			/* the case leaving from iframe */
			TSmartVerticalFocusHandler_SetCurFocusedIframeBorderInside(self, in_dir);
		} else if (TSmartVerticalFocusHandler_IsIFrame(self, TFocusMoveInfo_FocusedPane(after_info), TFocusMoveInfo_FocusedTarget(after_info)) ){
			/* the case which first item is iframe when you set focus at that pane */
			TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);
		} else {
			/* other case */
			TSmartVerticalFocusHandler_ClearCurFocusedIframeBorder(self);
		}
		break;
	case SLIM_SMART_FOCUS_MOVE_CYCLIC:
	case SLIM_SMART_FOCUS_MOVE_FOCUS:
		TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);		
		break;
	case SLIM_SMART_FOCUS_MOVE_SCROLL:
		if (TFocusMoveInfo_FocusedTarget(after_info) == TFocusMoveInfo_FocusedTarget(before_info)){
			break;
		}
		TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);
		break;
	case SLIM_SMART_FOCUS_MOVE_IMAGE:
		/* TODO Implement */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

}

slim_pix
TSmartVerticalFocusHandler_SearchNext_4Way(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
	slim_int  dx, dy;
	TRect view_rect, cur_view_rect;
	slim_pix next_pix, cur_pix;
	TBrowserPane *new_pane, *biggest_pane;
	TFocusMoveInfo cur_info;
	slim_int ret, pos;
	TFocusMoveInfo before_info, after_info;

	TSmartVerticalFocusHandler *self = (TSmartVerticalFocusHandler*)in_self;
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

	SLIM_SMART_FOCUS_DP(("TSmartVerticalFocusHandler_SearchNext_4Way dir=%d", in_dir));

	/*
	*  SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR is on
	*  we must consider we don't have current pix
	*/
	if (in_self->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR)
		TBrowser_FocusMoveInfoByLastFocusedTarget(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
	else
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);

	cur_pix = TFocusMoveInfo_FocusedTarget(TFocusMoveInfo_FocusedPane(&cur_info));

	if (!TFocusMoveInfo_FocusedPane(&cur_info))
	{
		return next_pix;
	}

	SmartFocusHandler_GetCurPaneViewableRect(in_self, TFocusMoveInfo_FocusedPane(&cur_info), &view_rect, slim_nil);
	if(view_rect.fWidth == 0 || view_rect.fHeight == 0) {
		biggest_pane = SmartFocusHandler_BiggestPaneInView(in_window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartVerticalFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartVerticalFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			return next_pix;
		}
	}

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &before_info, 0, 0);

	ch_ret = TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveType(self,in_window,in_dir,
										&view_rect, &cur_view_rect, &new_pane, &next_pix);
	
	if(new_pane == slim_nil){
		return next_pix;		
	}

	switch(ch_ret){
	case SLIM_SMART_FOCUS_MOVE_NONE:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_NONE"));	
		break;
	case SLIM_SMART_FOCUS_MOVE_CYCLIC:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_CYCLIC"));	
		TSmartVerticalFocusHandler_MoveCyclic(self, in_window, &cur_info, in_dir);
		break;
	case SLIM_SMART_FOCUS_MOVE_PARENT_FRAME:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_PARENT_FRAME dir=%d pix=%d", in_dir, next_pix));
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
		ret = TSmartVerticalFocusHandler_NeedAdjustScroll(self, in_window, &cur_info, in_dir);
		if (ret != 0){
			if (!TSmartVerticalFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
				TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, slim_pix_nil, 0, 0);
			}
		}
		break;
	case SLIM_SMART_FOCUS_MOVE_CHILD_FRAME:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_CHILD_FRAME dir=%d pix=%d", in_dir, next_pix));
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &cur_info, 0, 0);
		ret = TSmartVerticalFocusHandler_NeedAdjustScroll(self, in_window, &cur_info, in_dir);
		if (ret != 0){
			if (!TSmartVerticalFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
				TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, slim_pix_nil, 0, 0);
			}
		}
		break;
	case SLIM_SMART_FOCUS_MOVE_FRAME:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_FRAME dir=%d pix=%d", in_dir, next_pix));
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		break;
	case SLIM_SMART_FOCUS_MOVE_FOCUS:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_FOCUS dir=%d pix=%d", in_dir, next_pix));
		dx = view_rect.fX - cur_view_rect.fX;
		dy = view_rect.fY - cur_view_rect.fY;
		if (dx != 0 || dy != 0)
			TSmartVerticalFocusHandler_PaneScrollBy(self, in_window, new_pane, dx, dy);
		TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, next_pix, 0, 0);
		break;
	case SLIM_SMART_FOCUS_MOVE_SCROLL:
		SLIM_SMART_FOCUS_DP(("SLIM_SMART_FOCUS_MOVE_SCROLL dir=%d", in_dir));
		dx = view_rect.fX - cur_view_rect.fX;
		dy = view_rect.fY - cur_view_rect.fY;
		if (dx != 0 || dy != 0)
			TSmartVerticalFocusHandler_PaneScrollBy(self, in_window, new_pane, dx, dy);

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
				TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, in_window, in_dir, &cur_info, slim_true);
			} else{
				/* Ugh! to make sure, maybe need this code ... */
				TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, cur_pix, 0, 0);
				if (TFocusMoveInfo_FocusedTarget(&cur_info) == slim_pix_nil) {
					TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, in_window, in_dir, &cur_info, slim_false);
				}

				ret = TSmartVerticalFocusHandler_NeedAdjustScroll(self, in_window, &cur_info, in_dir);
				if (ret != 0){
					if (!TSmartVerticalFocusHandler_AdjustScroll(self, in_window, in_dir, 0, ret)) {
						TBrowser_SetFocus(self->fBase.fBrowser, in_window, new_pane, slim_pix_nil, 0, 0);
					}
				}
			}
		} else {
			if (TFocusMoveInfo_FocusedTarget(TFocusMoveInfo_FocusedPane(&cur_info)) == slim_pix_nil) {
				TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, in_window, in_dir, &cur_info, slim_true);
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

		TSmartVerticalFocusHandler_PaneScrollBy(self, in_window, new_pane, dx, dy);

		if (next_pix){
			TBrowser_SetFocus(in_self->fBrowser, in_window, new_pane, next_pix, 0, 0);
		}
		break;
	default:
		break;
	}

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &after_info, 0, 0);

	TSmartVerticalFocusHandler_ChangeFocusedIframeBorder(self, in_window, &before_info, &after_info, ch_ret, in_dir);

	if (out_pane) {
		*out_pane = new_pane;
	}

	return next_pix;
}

slim_bool
TSmartVerticalFocusHandler_SearchNext_4WayGuidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir)
{
	TRect view_rect, cur_view_rect, doc_rect;
	slim_pix next_pix;
	TBrowserPane *new_pane;
	slim_int ch_ret;
	slim_int guid_ret;
	TSmartVerticalFocusHandler *self = (TSmartVerticalFocusHandler*)in_self;

	new_pane = slim_nil;
	next_pix = slim_pix_nil;

	if (!in_window->fFocusedPane)
		return slim_false;
	if (!TPageDepot_CheckFlag(&in_window->fFocusedPane->fPageDepot, SLIM_DEPOT_STARTED))
		return slim_false;

	if (TSmartVerticalFocusHandler_Cyclic(self) && (in_dir == SLIM_UP || in_dir == SLIM_DOWN))
		return slim_true;

	SmartFocusHandler_GetCurPaneViewableRect(in_self, TBrowserWindow_FocusedPane(in_window), &view_rect, &doc_rect);
	if((!SmartFocusHandler_IsEdgeOfDocument(&doc_rect, &view_rect, in_dir) ||
		SmartFocusHandler_IsInIFrame(in_self, in_window)) &&
		!TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_window->fFocusedPane))) {
		return slim_true;
	}

	/* Get Move Type */
	ch_ret = TSmartVerticalFocusHandler_SearchNext_4Way_GetMoveType_ByGuidance(self,in_window,in_dir,
										&view_rect, &cur_view_rect, &new_pane, &next_pix);

	/* Check Key guidance */
	guid_ret = slim_false;

	if(new_pane == slim_nil){
		return guid_ret;		
	}

	switch(ch_ret){
    case SLIM_SMART_FOCUS_MOVE_PARENT_FRAME:
    case SLIM_SMART_FOCUS_MOVE_CHILD_FRAME:
    case SLIM_SMART_FOCUS_MOVE_FRAME:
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
TSmartVerticalFocusHandler_ScrollPanesBy_PageUpDown_InPane(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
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

		TSmartVerticalFocusHandler_PaneScrollBy(self, window, in_pane, 0, scroll_amount);

		SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);

		if (TRect_IntersectRect(&view_rect, TFocusMoveInfo_FocusedTargetRect(&before_info), &tar_rect) &&
				tar_rect.fHeight >= adjust_size_y) {
			return slim_true;
		}

		switch (in_dir) {
		case SLIM_UP:
			TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, window, in_dir, &before_info, slim_true);
			break;
		case SLIM_DOWN:
			TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, window, in_dir, &before_info, slim_true);
			break;
		}
		TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);
		return slim_true;
	}

	switch (in_dir) {
	case SLIM_UP:
		TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, window, SLIM_DOWN, &before_info, slim_false);
		break;
	case SLIM_DOWN:
		TSmartVerticalFocusHandler_AutoSetFocusAndAdjust(self, window, SLIM_UP, &before_info, slim_false);
		break;
	}

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

	if (TFocusMoveInfo_FocusedTarget(&before_info) == TFocusMoveInfo_FocusedTarget(&after_info)) {
		return slim_false;
	}

	TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);
	return slim_true;
}

static slim_bool
TSmartVerticalFocusHandler_ScrollPanesBy_HomeEnd_InPane(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TFocusMoveInfo before_info, after_info;
	TRect view_rect, doc_rect;
	slim_int scroll_amount = 0;

	SLIM_ASSERT(in_dir == SLIM_UP || in_dir == SLIM_DOWN);

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &before_info, 0, 0);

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
		TSmartVerticalFocusHandler_PaneScrollBy(self, window, in_pane, 0, scroll_amount);
	}

	switch (in_dir) {
	case SLIM_UP:
		TSmartVerticalFocusHandler_AutoSetFocusByDirection(self, in_pane, SLIM_DOWN);
		break;
	case SLIM_DOWN:
		TSmartVerticalFocusHandler_AutoSetFocusByDirection(self, in_pane, SLIM_UP);
		break;
	}
	TSmartVerticalFocusHandler_SetCurFocusedIframeBorderInside(self, in_dir);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

	if (scroll_amount != 0) {
		/* Screen was scrolled. */
		TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);
		return slim_true;
	}
	if (TFocusMoveInfo_FocusedTarget(&before_info) == TFocusMoveInfo_FocusedTarget(&after_info)) {
		/* Focus doesn't move or Focus remains disappeared. */
		return slim_false;
	}
	TSmartVerticalFocusHandler_SetCurFocusedIframeBorderOutside(self, in_dir);
	return slim_true;
}

/* API */
slim_bool
TSmartVerticalFocusHandler_ScrollPanesBy_PageUpDown(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TBrowserPane *new_pane, *biggest_pane;
	TRect view_rect;
	TFocusMoveInfo cur_info, after_info;
	slim_pix next_pix;
	slim_int pos;

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &cur_info, 0, 0);

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);
	if(view_rect.fWidth == 0 || view_rect.fHeight == 0) {
		biggest_pane = SmartFocusHandler_BiggestPaneInView(window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartVerticalFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartVerticalFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			return slim_true;
		}
	}

	if (TSmartVerticalFocusHandler_IsIFrame(self, in_pane, TFocusMoveInfo_FocusedTarget(&cur_info)) 
		&& TSmartVerticalFocusHandler_CanSearchInsideIframe(self, in_dir)){
		TSmartVerticalFocusHandler_SearchNext_4Way(&self->fBase, window, in_dir, &new_pane);
		return slim_true;
	}

	if (TSmartVerticalFocusHandler_ScrollPanesBy_PageUpDown_InPane(self, in_pane, in_dir)) {
		/* Scroll or focus moving occurs */
		return slim_true;
	}

	if (TSmartVerticalFocusHandler_IsInIFrame(self, window) && in_pane != TBrowserWindow_RootPane(window)) {
		/* Leave from iframe */
		new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, window, in_pane);
		next_pix = TBrowserPane_FocusedTarget(new_pane);
		SLIM_ASSERT(next_pix != slim_pix_nil);
		TBrowser_SetFocus(self->fBase.fBrowser, window, new_pane, next_pix, 0, 0);
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

		TSmartVerticalFocusHandler_ChangeFocusedIframeBorder(self, window, &cur_info, &after_info, SLIM_SMART_FOCUS_MOVE_PARENT_FRAME, in_dir);

		TSmartVerticalFocusHandler_ScrollPanesBy_PageUpDown_InPane(self, new_pane, in_dir);
		return slim_true;
	} else {
		/* Focus is at the top or bottom of the root pane. */
		return slim_false;
	}
}

slim_bool
TSmartVerticalFocusHandler_ScrollPanesBy_HomeEnd(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TBrowserWindow *window;
	TBrowserPane *new_pane, *biggest_pane;
	TFocusMoveInfo before_info, after_info;
	TRect view_rect;
	slim_pix next_pix;
	slim_int pos;

	window = TBrowserPane_BrowserWindow(in_pane);
	TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &before_info, 0, 0);

	SmartFocusHandler_GetCurPaneViewableRect(&self->fBase, in_pane, &view_rect, slim_nil);
	if(view_rect.fWidth == 0 || view_rect.fHeight == 0) {
		biggest_pane = SmartFocusHandler_BiggestPaneInView(window);
		SLIM_ASSERT(biggest_pane);

		if (biggest_pane) {
			pos = SmartVerticalFocusHandler_GetTargetPositionFromDirection(in_dir);
			next_pix = TSmartVerticalFocusHandler_FindViewFirstFocusTarget(self, biggest_pane, slim_nil, pos);

			TSmartVerticalFocusHandler_RecursiveSetFocus(self, biggest_pane, next_pix);
			return slim_true;
		}
	}

	if (TSmartVerticalFocusHandler_ScrollPanesBy_HomeEnd_InPane(self, in_pane, in_dir)) {
		/* Scroll or focus moving occurs */
		return slim_true;
	}

	if (TSmartVerticalFocusHandler_IsInIFrame(self, window) && in_pane != TBrowserWindow_RootPane(window)) {
		/* Leave from iframe */
		new_pane = TBrowser_WindowSearchParentFrame(self->fBase.fBrowser, window, in_pane);
		next_pix = TBrowserPane_FocusedTarget(new_pane);
		SLIM_ASSERT(next_pix != slim_pix_nil);
		TBrowser_SetFocus(self->fBase.fBrowser, window, new_pane, next_pix, 0, 0);
		TBrowser_FocusMoveInfo(self->fBase.fBrowser, window, &after_info, 0, 0);

		TSmartVerticalFocusHandler_ChangeFocusedIframeBorder(self, window, &before_info, &after_info, SLIM_SMART_FOCUS_MOVE_PARENT_FRAME, in_dir);

		TSmartVerticalFocusHandler_ScrollPanesBy_HomeEnd_InPane(self, new_pane, in_dir);
		return slim_true;
	} else {
		/* Focus is at the top or bottom of the root pane. */
		return slim_false;
	}
}

void
TSmartVerticalFocusHandler_InitHistory(TSmartVerticalFocusHandler *self)
{
	self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_TOP;
}

void
TSmartVerticalFocusHandler_Initialize(TSmartVerticalFocusHandler *self, TBrowser *in_browser)
{
	TFocusHandler_Initialize(&self->fBase, in_browser);
	TFocusHandler_SetHandlerType(&self->fBase, SLIM_NF_BRFOCUS_TYPE_CUSTOM);
	TFocusHandler_SetWindowView(&self->fBase, slim_true);

	self->fBase.fCustomFocusHandlerProc = TSmartVerticalFocusHandler_SearchNext_4Way;
	self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_NONE;
}

void
TSmartVerticalFocusHandler_Finalize(TSmartVerticalFocusHandler *self)
{
	TFocusHandler_Finalize((TFocusHandler *)self);
	self->fBase.fCustomFocusHandlerProc = slim_nil;
	self->fCurFocusedIframeBorder = SLIM_SMART_FOCUS_BORDER_NONE;
}

slim_bool
TSmartVerticalFocusHandler_EnterIFrame(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window)
{
	TFocusMoveInfo before_info, after_info;
	TBrowserPane *iframe_pane = slim_nil;
	slim_int dir;

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &before_info, 0, 0);

	iframe_pane = SmartFocusHandler_GetIFramePaneFromPix(&self->fBase, in_window, TFocusMoveInfo_FocusedPane(&before_info), TFocusMoveInfo_FocusedTarget(&before_info));
	if (!iframe_pane){
		return slim_false;
	}

	switch (self->fCurFocusedIframeBorder) {
	case SLIM_SMART_FOCUS_BORDER_TOP:
		dir = SLIM_DOWN;
		break;
	case SLIM_SMART_FOCUS_BORDER_BOTTOM:
		dir = SLIM_UP;
		break;
	case SLIM_SMART_FOCUS_BORDER_LEFT:
		dir = SLIM_RIGHT;
		break;
	case SLIM_SMART_FOCUS_BORDER_RIGHT:
		dir = SLIM_LEFT;
		break;
	case SLIM_SMART_FOCUS_BORDER_NONE:
	default:
		SLIM_ASSERT(slim_false);
		dir = SLIM_DOWN;
	}

	TSmartVerticalFocusHandler_AutoSetFocusByDirection(self, iframe_pane, dir);

	TBrowser_FocusMoveInfo(self->fBase.fBrowser, in_window, &after_info, 0, 0);
	
	TSmartVerticalFocusHandler_ChangeFocusedIframeBorder(self, in_window, &before_info, &after_info, SLIM_SMART_FOCUS_MOVE_CHILD_FRAME, dir);


	return slim_true;
}
