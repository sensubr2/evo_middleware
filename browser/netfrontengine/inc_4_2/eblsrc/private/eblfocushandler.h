/*
    eblfocushandler.h
	Copyright(c) 2007 ACCESS Systems Europe GmbH
	All rights are reserved by ACCESS Systems Europe GmbH
	whether the whole or part of the source code including any modifications.
*/

/*!
*	\file eblfocushandler.h
*	\brief EBLFocusHandler.h
*/

#ifndef _EBL_FOCUSHANDLER_H_
#define _EBL_FOCUSHANDLER_H_

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/brwlib.h>

#include <ebl.h>
#include <eblsettings.h>

enum
{
	SLIM_NF_BRFOCUS_TYPE_CUSTOM_2WAY = SLIM_NF_BRFOCUS_TYPE_CUSTOM,
	SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY
};


#ifdef __cplusplus
extern "C" 
{
#endif



void 
EBLUtil_FocusHandler_Initialize(TFocusHandler *self, 
							   TBrowser *in_browser, 
							   slim_int in_handler_type);

TBrowserPane *
EBLRootIFrame(TBrowserWindow *self, TBrowserPane *in_pane);

TBrowserPane *
EBL_SearchNextFrame(TBrowserWindow *self, 
					   TBrowserPane *in_pane, 
					   slim_bool in_ignore_iframe, 
					   slim_int in_dir,
					   TRect *inout_target_rect);
slim_pix
EBLFocusHandler_HandleSearch(TFocusHandler *self, 
								 TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane);

void
EBLFocusHandler_SetFocus(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane,
					   slim_pix in_target_pix, slim_int in_dx, slim_int in_dy);

slim_bool
EBLFocusHandler_ScrolledViewRectX(TFocusHandler *self, TRect *in_doc, slim_int in_dx, slim_int in_dy,
								TRect *inout_view);

void
EBLFocusHandler_GetMaxIFrameRect(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_iframe_pane,
							   TRect *in_view_r, TRect *out_iframe_r);

slim_bool
EBLUtil_FocusHandler_TargetIsFixedPosition(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_pix);

slim_int
EBLUtil_FocusHandler_ScrollAmountForIFrame(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
									slim_int in_view_pos, slim_int in_view_len,
									slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_search);

slim_bool
EBLUtil_FocusHandler_EventTargetRect(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix, TRect *out_r);

slim_bool
EBLUtil_FocusHandler_IsSelectImageMode(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane);

slim_pix
EBLUtil_FocusHandler_FindViewFirstFocusTarget(TFocusHandler *self, TBrowserPane *in_pane,
									   TRect *in_view, TRect *in_doc,
									   slim_int in_dir, slim_bool in_only_view);

slim_pix
EBLUtil_FocusHandler_FindDocFirstFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, TRect *in_doc, slim_int in_dir);

slim_bool
EBLUtil_FocusHandler_DetermineClearFocus(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
								  TRect *in_view, slim_int in_dir);

void
EBLUtil_FocusHandler_DeterminePaneToHandle(TFocusHandler *self, TBrowserPane *in_pane, TBrowserPane **out_focus_pane,
									TBrowserPane **out_scroll_pane, TBrowserPane **out_scroll_target_pane,
									slim_pix *out_scroll_target_pix);


slim_bool
EBLUtil_FocusHandler_EventTargetIsInView(TFocusHandler *self, TBrowserPane *in_pane,
								  slim_pix in_target_pix, slim_int in_dx, slim_int in_dy);

slim_bool
EBLUtil_FocusHandler_CalcViewDocRect(TFocusHandler *self, TBrowserPane *in_pane,
							  TRect *out_view_r, TRect *out_doc_r);

slim_bool
EBLUtil_FocusHandler_ScrolledViewRect(TFocusHandler *self, TRect *in_doc, slim_int in_dir, TRect *inout_view);

slim_bool
EBLUtil_FocusHandler_GetProfile(TFocusHandler *self, TBrowserWindow *in_window,
						 TBrowserPane **out_focus_pane, slim_pix *out_focus_cur_pix,
						 TBrowserPane **out_scroll_pane, slim_pix *out_scroll_cur_pix,
						 TBrowserPane **out_scroll_target_pane, slim_pix *out_scroll_target_pix);
slim_int
EBLUtil_FocusHandler_CalcFocusTargetDelta(TFocusHandler *self, TRect *in_r, slim_int in_left, slim_int in_baseline,
										  TRect *in_target_r, slim_int in_target_left, slim_int in_target_baseline,
										  TRect *in_view_r, TRect *in_doc_r, slim_int in_dir,
										  slim_bool in_taborder, slim_bool in_forward,
								   slim_int *out_dx, slim_int *out_dy, slim_int *out_level);


void
EBLUtil_FocusHandler_TargetExInfo(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix,
						   TRect *in_target_r, slim_int *out_left, slim_int *out_baseline);

slim_pix
EBLUtil_FocusHandler_NeighborTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_target_pix, slim_int in_dir);

slim_pix
EBLUtil_FocusHandler_FindNextFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix *inout_target_pix,
								  TRect *in_view, TRect *in_doc, slim_int in_dir,
								  slim_bool in_cyclic, slim_bool in_search, TRect *out_next_r);

slim_int
EBLUtil_FocusHandler_ScrollAmountForNextTarget(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										slim_int in_view_pos, slim_int in_view_len,
										slim_bool in_is_y, slim_bool in_is_positive, slim_bool in_adjust);

slim_int
EBLUtil_FocusHandler_ScrollAmountForCurrentTarget(TFocusHandler *self, slim_int in_target_pos, slim_int in_target_len,
										   slim_int in_view_pos, slim_int in_view_len,
										   slim_bool in_is_y, slim_bool in_is_positive);


void
EBLUtil_FocusHandler_Behavior_IFrame(TFocusHandler *self, TBrowserPane *in_scroll_pane, TBrowserPane *in_focus_pane,
							  TBrowserPane *in_iframe_pane, slim_pix in_iframe_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_bool in_search, slim_int *out_dx, slim_int *out_dy);

void
EBLUtil_FocusHandler_PaneScrollBy(TFocusHandler *self, TBrowserWindow *in_window,
						   TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy);

void
EBLUtil_FocusHandler_Behavior_Search(TFocusHandler *self, TBrowserPane *in_pane,
							  slim_pix in_cur_pix, slim_pix in_next_pix,
							  slim_int in_dir, TRect *in_view_r, TRect *in_doc_r,
							  slim_int *out_dx, slim_int *out_dy, slim_pix *out_focus_pix);

#ifdef STB_PATCHES_106
void 
EBLUtil_FocusHandler_Initialize(TFocusHandler *self, 
							   TBrowser *in_browser, slim_int in_handler_type);
#endif



#ifdef __cplusplus
}
#endif

#endif

