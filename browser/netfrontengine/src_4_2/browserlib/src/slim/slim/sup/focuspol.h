/*
	focuspol.h
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SUP_FOCUSPOL_H
#define SUP_FOCUSPOL_H

#define SLIM_SDK_CONNECTED_MAX 32

SLIM_BEGIN_C_LINKAGE

struct TRegionOutliner_ {
	TRect fCur;
	slim_int fX, fY; /* Current point */
	slim_int fStartX, fStartY;
	slim_int fDir;   /* Direction */
	slim_int fWidth; /* width of outline */
	TRegion fRegion;
	slim_int fNConnected;
	slim_pix fConnected[SLIM_SDK_CONNECTED_MAX];
};
typedef struct TRegionOutliner_ TRegionOutliner;

/* Calculate focus region */
TRegion
TBrowser_Sup_CalcPaneFocusRegion(TBrowser *self,
								 TBrowserPane *in_pane,
								 slim_pix in_event_target_pix);

slim_int TBrowser_Sup_CalcPaneFocusRegionWithCheck(TBrowser *self,
								 TBrowserPane *in_pane,
								 slim_pix in_event_target_pix,
								 TRegion* out_region);

void TRegion_Sup_BoundRect(TRegion self, TRect *out_rect);


/* Initialize RegionOutliner.
 * @param:
 *   in_region: region to outline. Its ownership is yeilded to self.
 *              RegionOutliner modifies it.
 *   in_width:  width of outline.
 */
slim_bool
TRegionOutliner_Initialize(TRegionOutliner *self, 
							  TRegion in_region, slim_int in_width);

/* Finalize RegionOutliner */
void
TRegionOutliner_Finalize(TRegionOutliner *self);

/* Calculate next edge of outline clockwise.
 * @param:
 *  *out_x, *out_y: start point of caliculated edge.
 *  *out_dir:		direction of edge (SLIM_UP/RIGHT/DOWN/LEFT)
 *  *out_turn:      next turn direction. 1: clockwise, -1: anti-clockwise.
 * @return:
 *  length of edge ( >= 0) or no more edghe (< 0)
 */
slim_int
TRegionOutliner_NextEdge(TRegionOutliner *self,
						 slim_int *out_x, slim_int *out_y, 
						 slim_int *out_dir, slim_int *out_turn);

SLIM_END_C_LINKAGE

#endif
	
