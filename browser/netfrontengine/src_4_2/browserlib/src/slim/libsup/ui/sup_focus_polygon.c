/*
	sup_focus_polygon.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/focuspol.h>

/* constants */
enum { /* must be clockwise. */
	DIR_RIGHT = 0, DIR_DOWN, DIR_LEFT, DIR_UP
};

SLIM_ROM slim_int cSlimDir[4] = {
	SLIM_RIGHT, SLIM_DOWN, SLIM_LEFT, SLIM_UP
};


/* calc focus polygon */
static slim_int
TPageEditor_Sup_AddTextRegion(TPageEditor *self, slim_pix in_pix, 
						  TEditorItem *in_item, slim_pix in_anchor_pix, 
						  TRegion inout_region)
{
	slim_int err;
	slim_pix text_frag_pix;
	TEditorItem *text_frag;
	TRect r;

	if(in_item->uObject.fType->fID != SLIM_EDITOR_TYPEID_TEXT)
		return SLIM_E_INVAL;
	err = SLIM_E_OK;
	text_frag_pix = TPageEditor_FirstChild(self, in_pix);
	while (text_frag_pix){
		text_frag = TPageEditor_LockItem(self, text_frag_pix);
		switch(text_frag->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
			if(text_frag->uTextFragment.fText.len < 1
			   || text_frag->uTextFragment.fWidth <= 0 || text_frag->uTextFragment.fHeight <= 0 ){
				/* empty fragment; skip */
				break;
			}
			if(text_frag->uTextFragment.fY == SLIM_INT_MIN){
				/* not yet formatted */
				err = SLIM_E_WOULDBLOCK;
				break;
			}
			TRect_SetXYWH(&r, text_frag->uTextFragment.fX, text_frag->uTextFragment.fY,
				      text_frag->uTextFragment.fWidth, text_frag->uTextFragment.fHeight);
			TPageEditor_TransCoordToDoc(self, in_pix, &r.fX, &r.fY);
			TRegion_AddRect(inout_region, &r);
			break;
		}
		TPageEditor_UnlockItem(self, text_frag_pix);
		text_frag_pix = TPageEditor_NextItem(self, text_frag_pix);
		if(err != SLIM_E_OK)
			break;
	}
	return err;
}

static slim_int
TPageEditor_Sup_CollectElementRegion_AddRegion(TPageEditor *self, 
										   slim_pix in_pix,
										   TEditorItem *in_item, 
										   slim_pix in_anchor_pix,
										   TRegion inout_region)
{
	slim_int err;
	TEditorStyle_InlineEx *style_ex;
	TRect rr;

	err = SLIM_E_OK;
	switch (in_item->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXT:
		err = TPageEditor_Sup_AddTextRegion(self, in_pix, in_item, in_anchor_pix, inout_region);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		if(in_item->uReplaced.fRect.fY == SLIM_INT_MIN){
			/* not yet formatted */
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		if (in_item->uReplaced.fInnerRect.fWidth != 0 && in_item->uReplaced.fInnerRect.fHeight != 0){
			rr = in_item->uReplaced.fRect;
			style_ex = TPageEditor_LocateInlineStyleEx(self, in_item->uReplaced.fInline);
			rr.fX += style_ex->fMargin[SLIM_STYLE_LEFT];
			rr.fY += style_ex->fMargin[SLIM_STYLE_TOP];
			rr.fWidth -= style_ex->fMargin[SLIM_STYLE_LEFT] + style_ex->fMargin[SLIM_STYLE_RIGHT];
			rr.fHeight -= style_ex->fMargin[SLIM_STYLE_TOP] + style_ex->fMargin[SLIM_STYLE_BOTTOM];
			TPageEditor_UnlocateInlineStyleEx(self, in_item->uReplaced.fInline);
			TPageEditor_TransCoordToDoc(self, in_pix, &rr.fX, &rr.fY);
			TRegion_AddRect(inout_region, &rr);
		}
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		rr = in_item->uBlock.fRect;
		TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, in_pix), &rr.fX, &rr.fY);
		TRegion_AddRect(inout_region, &rr);
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
#if 0	/* TODO: fix */
		if (in_item->uOpenInline.fInlineBGMark == slim_pix_nil) {
			break;
		}
		bgmark = TPageEditor_LocateItem(self, in_item->uOpenInline.fInlineBGMark);
		if (bgmark->uLineBGMark.fInline == in_anchor_pix) {
			rr = bgmark->uLineBGMark.fRect;
			TPageEditor_UnlocateItem(self, in_item->uOpenInline.fInlineBGMark);
			TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, in_item->uOpenInline.fInlineBGMark), &rr.fX, &rr.fY);
			TRegion_AddRect(inout_region, &rr);
		} else {
			TPageEditor_UnlocateItem(self, in_item->uOpenInline.fInlineBGMark);
		}
#endif
		break;
	}

	return err;
}

static slim_int
TPageEditor_Sup_CollectElementRegion(TPageEditor *self, 
									 slim_pix in_element_pix, 
									 TRegion inout_region, 
									 slim_bool in_include_self)
{
	slim_pix pix, box_pix, anchor_pix;
	slim_int dir, err;
	TPageEditorTraverse trav;
	TEditorItem *item;

/*fix for event out of viewport 2008-04-18 start*/
	TRect bound;
	slim_bool addreg_flag;

	addreg_flag = slim_true;
/*fix for event out of viewport 2008-04-18 end*/

	item = TPageEditor_LocateItem(self, in_element_pix);
	anchor_pix = item->uElement.fBox;
	TPageEditor_UnlocateItem(self, in_element_pix);

	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	if (!in_include_self) {
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	}
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir != SLIM_DOWN)
			continue;
		item = TPageEditor_LocateItem(self, pix);
		box_pix = TPageEditor_CollectElemRect_GetBoxPix(self, item);
		TPageEditor_UnlocateItem(self, pix);
		if(!box_pix)
			continue;
		item = TPageEditor_LockItem(self, box_pix);
		err = TPageEditor_Sup_CollectElementRegion_AddRegion(self, box_pix, item, anchor_pix, inout_region);
		if(err == SLIM_E_WOULDBLOCK){
			/* not formatted yet */
			TPageEditor_UnlockItem(self, box_pix);
			return SLIM_E_WOULDBLOCK;
		}
		TPageEditor_UnlockItem(self, box_pix);
	}

	if (!TRegion_IsEmpty(inout_region)) {
		TRegion_Sup_BoundRect(inout_region, &bound);
		if ((bound.fX + bound.fWidth) > 0 && (bound.fY + bound.fHeight) > 0)
			addreg_flag = slim_false;
	}

	if (addreg_flag) {
		item = TPageEditor_LocateItem(self, in_element_pix);
		box_pix = TPageEditor_CollectElemRect_GetBoxPix(self, item);
		TPageEditor_UnlocateItem(self, in_element_pix);
		if(!box_pix)
			return SLIM_E_OK;
			item = TPageEditor_LockItem(self, box_pix);
		err = TPageEditor_Sup_CollectElementRegion_AddRegion(self, box_pix, item, anchor_pix, inout_region);
		TPageEditor_UnlockItem(self, box_pix);
		if(err == SLIM_E_WOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
	}

	return SLIM_E_OK;
}



/* outliner support functions */
static void
TRegion_Sup_RemoveItem(TRegion self, slim_pix in_pix)
{
	iTRegion *iself = (iTRegion*)slim_handle_lock((slim_handle)self);
	TSpecList_Remove(&iself->fRectList, in_pix);
	slim_handle_unlock((slim_handle)self);
}

static void
TRegion_Sup_GetItem(TRegion self, slim_pix in_pix, TRect *out_rect)
{
	iTRegion *iself = (iTRegion*)slim_handle_locate((slim_handle)self);
	TSpecList_GetItem(&iself->fRectList, in_pix, out_rect);
	slim_handle_unlocate((slim_handle)self);
}


static TRect *
TRegion_Sup_VisitAt(TRegion self, slim_pix in_pix, TRegionVisit *inout_visit)
{
	return (TRect *)TSpecList_VisitAt(&inout_visit->fLockPtr->fRectList,
									  in_pix, &inout_visit->fBase);
}

void
TRegion_Sup_BoundRect(TRegion self, TRect *out_rect)
{
	TRegionVisit visit;
	TRect *r;

	TRect_SetXYWH(out_rect, 0, 0, 0, 0);

	if (!TRegion_BeginVisit(self, &visit)) return;

	r = TRegion_VisitFirst(self, &visit);
	while (r) {
		TRect_UnionRect(out_rect, r, out_rect);
		r = TRegion_VisitNext(self, &visit);
	}
	TRegion_EndVisit(self, &visit);
}

static slim_pix
TRegion_Sup_MinItem(TRegion self, TRect *out_rect) 
{
	TRegionVisit visit;
	TRect *r;
	slim_int min_y, min_x;
	slim_pix result = slim_pix_nil;

	if (!TRegion_BeginVisit(self, &visit)) return slim_pix_nil;

	min_y = min_x = SLIM_INT_MAX;

	r = TRegion_VisitFirst(self, &visit);
	while (r) {
		if (r->fY < min_y || (r->fY == min_y && r->fX < min_x)) {
			min_y = r->fY; min_x = r->fX;
			result = visit.fBase.fIndex;
			*out_rect = *r;
		}
		r = TRegion_VisitNext(self, &visit);
	}
	TRegion_EndVisit(self, &visit);
	return result;
}

/* Find first intersected rect from specified connected rects in in_region
 * along with specified direction.
 */
static slim_pix
TRegion_Sup_FindHit(TRegion self, slim_pix in_conn[], slim_int in_nconn,
				TRect *in_r, slim_int in_dir, 
				slim_int *out_x, slim_int *out_y, TRect *out_rect)
{
	TRegionVisit visit;
	TRect *r, r1;
	slim_int x, y;
	slim_pix result;
	slim_int i;

	if (!TRegion_BeginVisit(self, &visit)) return slim_pix_nil;

	if (in_dir == DIR_UP || in_dir == DIR_LEFT) {
		x = y = SLIM_INT_MIN;
	} else {
		x = y = SLIM_INT_MAX;
	}

	result = slim_pix_nil;
	for (i = 0; i < in_nconn; i++) {
		r = TRegion_Sup_VisitAt(self, in_conn[i], &visit);
		if (TRect_IntersectRect(in_r, r, &r1)) {
			switch (in_dir) {
			case DIR_RIGHT:
				if (r1.fX < x) {
					result = visit.fBase.fIndex;
					x = r1.fX;
					*out_rect = *r;
				}
				break;
			case DIR_DOWN:
				if (r1.fY < y) {
					result = visit.fBase.fIndex;
					y = r1.fY;
					*out_rect = *r;
				}
				break;
			case DIR_LEFT:
				if (r1.fX + r1.fWidth > x) {
					result = visit.fBase.fIndex;
					x = r1.fX + r1.fWidth;
					*out_rect = *r;
				}
				break;
			case DIR_UP:
				if (r1.fY + r1.fHeight > y) {
					result = visit.fBase.fIndex;
					y = r1.fY + r1.fHeight;
					*out_rect = *r;
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
		}
	}
	TRegion_EndVisit(self, &visit);
	if (result != slim_pix_nil) {
		if (in_dir == DIR_UP || in_dir == DIR_DOWN) {
			*out_y = y;
		} else {
			*out_x = x;
		}
	}
	return result;
}

slim_int
TRegion_Sup_ConnectedItems(TRegion self, slim_pix inout_pixs[], slim_int in_npixs, slim_int in_maxpixs, slim_int in_margin)
{
	slim_int i, j;
	TRect *r, r1;
	TRegionVisit v0;
	slim_int edge_width = in_margin * 2;

	for (i = 0; i < in_npixs; i++) {
		TRegion_Sup_GetItem(self, inout_pixs[i], &r1);
		TRect_Inset(&r1, -edge_width, -edge_width);

		if(TRegion_BeginVisit(self, &v0)) {
		r = TRegion_VisitFirst(self, &v0);
		while (r) {
			if (in_npixs < in_maxpixs && 
				TRect_IntersectRect(r, &r1, slim_nil)) {

				for (j = 0; j < in_npixs; j++) {
					if (v0.fBase.fIndex == inout_pixs[j]) {
						break;
					}
				}
				if (j >= in_npixs) {
					inout_pixs[in_npixs++] = v0.fBase.fIndex;
				}
			}
			r = TRegion_VisitNext(self, &v0);
		}
		TRegion_EndVisit(self, &v0);
		}
	}
	return in_npixs;
}

slim_int TBrowser_Sup_CalcPaneFocusRegionWithCheck(TBrowser *self,
								 TBrowserPane *in_pane,
								 slim_pix in_event_target_pix,
								 TRegion* out_region)
{
	TRegion region;
	TPageEditor *editor;
	TPageDepot *depot;
	slim_pix editor_pix;
	TPageEventTarget *event_target;
	slim_int dispx, dispy;
	slim_int flag;
	TRect p_r;
	slim_int err = SLIM_E_OK;

	if (in_event_target_pix == slim_pix_nil) {
		in_event_target_pix = in_pane->fFocusedEventTarget;
		if (in_event_target_pix == slim_pix_nil)
		{
			*out_region = slim_nil;
			return err;
		}
	}

#ifdef SLIM_CONFIG_USE_PLATE
	if (in_pane->fAWSPane) {
		slim_int r_x, r_y, r_width, r_height;
		TPWSPane_GetPosition(in_pane->fAWSPane, &r_x, &r_y);
		TPWSPane_GetGeometry(in_pane->fAWSPane, &r_width, &r_height);
		TRect_SetXYWH(&p_r, r_x, r_y, r_width, r_height);
	} else {
		slim_memset(&p_r, 0, sizeof(TRect));
	}
	dispx = in_pane->fPageLayout.fDisplayLeft - p_r.fX;
	dispy = in_pane->fPageLayout.fDisplayTop - p_r.fY;
#else
	dispx = in_pane->fPageLayout.fDisplayLeft;
	dispy = in_pane->fPageLayout.fDisplayTop;
#endif
	depot = &in_pane->fPageDepot;
	event_target = TPageDepot_LocateItem(depot, in_event_target_pix);
	flag = event_target->fEventTargetFlag;
#ifdef SLIM_CONFIG_USE_PLATE
	if (flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE
		|| flag & SLIM_PAGEEVENT_TARGET_CONTROL) {
#else
	if (flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
#endif
		TRect r = event_target->fBoundRect;
		TPageDepot_UnlocateItem(depot, in_event_target_pix);

		region = Region_New();
		TRect_Offset(&r, -dispx, -dispy);
		TRegion_AddRect(region, &r);

		*out_region = region;
		return err;
	}

	editor_pix = event_target->fEditorElement;
	TPageDepot_UnlocateItem(depot, in_event_target_pix);

	editor = TBrowserPane_PageEditor(in_pane);
	region = Region_New();
	if (region == slim_nil)
	{
		*out_region = slim_nil;
		return err;
	}

	err = TPageEditor_Sup_CollectElementRegion
		(editor, editor_pix, region, 
		 (flag & (SLIM_PAGEEVENT_TARGET_CONTROL |
				  SLIM_PAGEEVENT_TARGET_IMAGE_INPUT |
				  SLIM_PAGEEVENT_TARGET_BUTTON |
				  SLIM_PAGEEVENT_TARGET_IFRAME |
				  SLIM_PAGEEVENT_TARGET_PLUGIN)) != 0);

	if(err == SLIM_E_OK)
		TRegion_Offset(region, -dispx, -dispy);

	*out_region = region;
	return err;
}

/** API **/
TRegion
TBrowser_Sup_CalcPaneFocusRegion(TBrowser *self,
								 TBrowserPane *in_pane,
								 slim_pix in_event_target_pix)
{
	TRegion region;
	TPageEditor *editor;
	TPageDepot *depot;
	slim_pix editor_pix;
	TPageEventTarget *event_target;
	slim_int dispx, dispy;
	slim_int flag;
	TRect p_r;

	if (in_event_target_pix == slim_pix_nil) {
		in_event_target_pix = in_pane->fFocusedEventTarget;
		if (in_event_target_pix == slim_pix_nil) return slim_nil;
	}

	if (in_pane->fAWSPane) {
		slim_int r_x, r_y, r_width, r_height;
		TPWSPane_GetPosition(in_pane->fAWSPane, &r_x, &r_y);
		TPWSPane_GetGeometry(in_pane->fAWSPane, &r_width, &r_height);
		TRect_SetXYWH(&p_r, r_x, r_y, r_width, r_height);
	} else {
		slim_memset(&p_r, 0, sizeof(TRect));
	}
	dispx = in_pane->fPageLayout.fDisplayLeft - p_r.fX;
	dispy = in_pane->fPageLayout.fDisplayTop - p_r.fY;
	depot = &in_pane->fPageDepot;
	event_target = TPageDepot_LocateItem(depot, in_event_target_pix);
	flag = event_target->fEventTargetFlag;
	if (flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE
		|| flag & SLIM_PAGEEVENT_TARGET_CONTROL) {
		TRect r = event_target->fBoundRect;
		TPageDepot_UnlocateItem(depot, in_event_target_pix);

		region = Region_New();
		TRect_Offset(&r, -dispx, -dispy);
		TRegion_AddRect(region, &r);
		return region;
	}

	editor_pix = event_target->fEditorElement;
	TPageDepot_UnlocateItem(depot, in_event_target_pix);

	editor = TBrowserPane_PageEditor(in_pane);
	region = Region_New();
	if (region == slim_nil) return slim_nil;

	TPageEditor_Sup_CollectElementRegion
		(editor, editor_pix, region, 
		 (flag & (SLIM_PAGEEVENT_TARGET_CONTROL |
				  SLIM_PAGEEVENT_TARGET_IMAGE_INPUT |
				  SLIM_PAGEEVENT_TARGET_BUTTON |
				  SLIM_PAGEEVENT_TARGET_IFRAME |
				  SLIM_PAGEEVENT_TARGET_PLUGIN)) != 0);
	TRegion_Offset(region, -dispx, -dispy);
	return region;
}

slim_bool
TRegionOutliner_Initialize(TRegionOutliner *self,
						   TRegion in_region,
						   slim_int in_width)
{
	if (self == slim_nil)
		return slim_false;

	slim_memset(self, 0, sizeof(TRegionOutliner));
	self->fRegion = in_region;
	self->fWidth = in_width;
	self->fNConnected = 0;
	return slim_true;
}

void
TRegionOutliner_Finalize(TRegionOutliner *self)
{
	TRegion_Delete(self->fRegion);
}

slim_int
TRegionOutliner_NextEdge(TRegionOutliner *self,
						 slim_int *out_x, slim_int *out_y, 
						 slim_int *out_dir, slim_int *out_turn)
{
	TRect edge;
	TRect *cur = &self->fCur;
	slim_int dwidth = self->fWidth * 2;
	slim_int turn, i, newx, newy, len;

	len = 0;

	if (self->fNConnected == 0) {
		if (TRegion_IsEmpty(self->fRegion)) return -1;

		self->fConnected[0] = TRegion_Sup_MinItem(self->fRegion, cur);
		self->fX = self->fStartX = cur->fX; 
		self->fY = self->fStartY = cur->fY;
		self->fNConnected = 
			TRegion_Sup_ConnectedItems(self->fRegion, self->fConnected, 1,
								   SLIM_ARRAYSIZE(self->fConnected),
								   self->fWidth);
		self->fDir = DIR_RIGHT;
		SLIM_ASSERT(self->fNConnected >= 1);
	}

	/* get edge rectangle */
	switch (self->fDir) {
	case DIR_RIGHT:
		SLIM_ASSERT(cur->fY == self->fY);
		newx = cur->fX + cur->fWidth; newy = self->fY;
		edge.fX = self->fX;
		edge.fWidth = newx + dwidth - self->fX;
		edge.fY = self->fY - dwidth;
		edge.fHeight = dwidth;
		break;
	case DIR_DOWN:
		SLIM_ASSERT(cur->fX + cur->fWidth == self->fX);
		newx = self->fX; newy = cur->fY + cur->fHeight;
		edge.fX = self->fX;
		edge.fWidth = dwidth;
		edge.fY = self->fY;
		edge.fHeight =  newy + dwidth - self->fY; 
		break;
	case DIR_LEFT:
		SLIM_ASSERT(cur->fY + cur->fHeight == self->fY);
		newx = cur->fX; newy = self->fY;
		edge.fX = newx - dwidth;
		edge.fWidth = self->fX - edge.fX;
		edge.fY = self->fY;
		edge.fHeight = dwidth;
		break;
	case DIR_UP:
		SLIM_ASSERT(cur->fX == self->fX);
		newx = self->fX; newy = cur->fY;
		edge.fX = self->fX - dwidth;
		edge.fWidth = dwidth;
		edge.fY = newy - dwidth;
		edge.fHeight = self->fY - edge.fY;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	turn = 1;
	if (TRegion_Sup_FindHit(self->fRegion, self->fConnected, self->fNConnected,
						&edge, self->fDir, &newx, &newy, cur)) {
		turn = -1;
	}

	*out_x = self->fX; *out_y = self->fY;
	*out_dir = cSlimDir[self->fDir]; 
	*out_turn = turn;

	switch (self->fDir) {
	case DIR_RIGHT:
		len = newx - self->fX; SLIM_ASSERT(newy == self->fY);
		break;
	case DIR_DOWN:
		len = newy - self->fY; SLIM_ASSERT(newx == self->fX);
		break;
	case DIR_LEFT:
		len = self->fX - newx; SLIM_ASSERT(newy == self->fY);
		break;
	case DIR_UP:
		len = self->fY - newy; SLIM_ASSERT(newx == self->fX);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}		
	SLIM_ASSERT(len >= 0);

	if (newx == self->fStartX && newy == self->fStartY) {
		for (i = 0; i < self->fNConnected; i++) {
			TRegion_Sup_RemoveItem(self->fRegion, self->fConnected[i]);
		}
		self->fNConnected = 0;
	} else {
		self->fDir = (self->fDir + turn) & 3;
		self->fX = newx; self->fY = newy;
	}
	return len;
}



