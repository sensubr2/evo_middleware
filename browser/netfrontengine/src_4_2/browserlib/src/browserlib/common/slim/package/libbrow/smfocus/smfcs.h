/*
	smfcs.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef LIB_SLIM_SMART_FOCUS_H
#define LIB_SLIM_SMART_FOCUS_H

SLIM_BEGIN_C_LINKAGE

/* enum */
enum {
	SLIM_SMART_FOCUS_BORDER_NONE = -1,
	SLIM_SMART_FOCUS_BORDER_TOP,
	SLIM_SMART_FOCUS_BORDER_BOTTOM,
	SLIM_SMART_FOCUS_BORDER_LEFT,
	SLIM_SMART_FOCUS_BORDER_RIGHT,
	SLIM_SMART_FOCUS_BORDERS
};

enum {
	SLIM_SMART_FOCUS_TARGET_NONE = -1,
	SLIM_SMART_FOCUS_TARGET_BOTTOM,
	SLIM_SMART_FOCUS_TARGET_TOP,
	SLIM_SMART_FOCUS_TARGET_RIGHT,
	SLIM_SMART_FOCUS_TARGET_LEFT,
	SLIM_SMART_FOCUS_TARGETS
};

/* for SearchNext_4Way_GetMoveType */
enum{
	SLIM_SMART_FOCUS_MOVE_NONE,
	SLIM_SMART_FOCUS_MOVE_FRAME,
	SLIM_SMART_FOCUS_MOVE_PARENT_FRAME,
	SLIM_SMART_FOCUS_MOVE_CHILD_FRAME,
	SLIM_SMART_FOCUS_MOVE_FOCUS,
	SLIM_SMART_FOCUS_MOVE_SCROLL,
	SLIM_SMART_FOCUS_MOVE_CYCLIC,
	SLIM_SMART_FOCUS_MOVE_IMAGE
};

/* smart focus handler */
/* structure */
struct TSmartFocusHandler_ {
	TFocusHandler fBase;
	slim_int fType;
	TSmartVerticalFocusHandler fVerticalFocusHandler;
	TSmartStandardFocusHandler fStandardFocusHandler;

};
typedef struct TSmartFocusHandler_ TSmartFocusHandler;

enum {
	SLIM_SMART_FOCUS_HANDLER_TYPE_NONE =0,
	SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD,
	SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL,
	SLIM_SMART_FOCUS_HANDLER_TYPES
};

#define TSmartFocusHandler_SetFocusHandlerType(self, in_type) ((self)->fType = in_type)
#define TSmartFocusHandler_GetFocusHandlerType(self) ((self)->fType)
TSmartVerticalFocusHandler * TSmartFocusHandler_VerticalFocusHandler(TSmartFocusHandler *self);
TSmartStandardFocusHandler * TSmartFocusHandler_StandardFocusHandler(TSmartFocusHandler *self);
slim_bool SmartFocusHandler_ScrollPanesBy_PageUpDown(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir);
slim_bool SmartFocusHandler_ScrollPanesBy_PageLeftRight(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir);
slim_bool SmartFocusHandler_ScrollPanesBy_HomeEnd(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir);
#define SmartFocusHandler_ScrollPanesBy_PageUp(in_self, in_pane) SmartFocusHandler_ScrollPanesBy_PageUpDown(in_self, in_pane, SLIM_UP)
#define SmartFocusHandler_ScrollPanesBy_PageDown(in_self, in_pane) SmartFocusHandler_ScrollPanesBy_PageUpDown(in_self, in_pane, SLIM_DOWN)
#define SmartFocusHandler_ScrollPanesBy_PageLeft(in_self, in_pane) SmartFocusHandler_ScrollPanesBy_PageLeftRight(in_self, in_pane, SLIM_LEFT)
#define SmartFocusHandler_ScrollPanesBy_PageRight(in_self, in_pane) SmartFocusHandler_ScrollPanesBy_PageLeftRight(in_self, in_pane, SLIM_RIGHT)
#define SmartFocusHandler_ScrollPanesBy_Home(in_self, in_pane) SmartFocusHandler_ScrollPanesBy_HomeEnd(in_self, in_pane, SLIM_UP)
#define SmartFocusHandler_ScrollPanesBy_End(in_self, in_pane) SmartFocusHandler_ScrollPanesBy_HomeEnd(in_self, in_pane, SLIM_DOWN)
void TSmartFocusHandler_Initialize(TSmartFocusHandler *self, TBrowser *in_browser);
void TSmartFocusHandler_Finalize(TSmartFocusHandler *self);

slim_bool TSmartFocusHandler_SearchNext_4WayGuidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir);
void TSmartFocusHandler_SetCyclic(TSmartFocusHandler *self, slim_bool in_set);
void TSmartFocusHandler_InitHistory(TSmartFocusHandler *self);


#define TFocusMoveInfo_Right(info) ((info)->fFocusedTargetRect.fX + (info)->fFocusedTargetRect.fWidth)
#define TFocusMoveInfo_Top(info) ((info)->fFocusedTargetRect.fY)
#define TFocusMoveInfo_Left(info) ((info)->fFocusedTargetRect.fX)
#define TFocusMoveInfo_Bottom(info) ((info)->fFocusedTargetRect.fY + (info)->fFocusedTargetRect.fHeight)

void SmartFocusHandler_AutoSetFocus(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *in_rect, slim_int in_pos);
slim_pix SmartFocusHandler_FindViewFirstFocusTarget(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *in_prev_target_rect, slim_int in_pos);
slim_pix SmartFocusHandler_JumpToNext_Image(TFocusHandler *in_handler, TBrowserWindow *in_window, slim_int in_dir, TRect *out_view_rect, TRect *out_cur_view_rect, TBrowserPane **out_new_pane);
slim_pix SmartFocusHandler_FindNextValidImage(TFocusHandler *in_handler, TBrowserWindow *in_window, TFocusMoveInfo *in_cur_info, slim_int in_dir, slim_bool in_cyclic, TFocusMoveInfo *out_next_info);
slim_bool SmartFocusHandler_CheckValidImage(TFocusHandler *in_handler, TPageDepot *in_depot, slim_pix in_pix);
void SmartFocusHandler_TargetExInfo(TFocusHandler *in_handler, TFocusMoveInfo *in_info, slim_int *out_left, slim_int *out_baseline);
void SmartFocusHandler_RecursiveSetFocus(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_pix in_pix);

slim_pix TFocusHandler_FindFocusTargetX(TFocusHandler *in_handler, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_dir);
slim_bool SmartFocusHandler_IsEdgeOfDocument(TRect *in_doc_rect, TRect *in_view_rect, slim_int in_dir);
slim_bool SmartFocusHandler_IsFocusedTargetViewable(TFocusHandler *in_handler, TFocusMoveInfo *in_cur_info);
slim_bool SmartFocusHandler_GetDisplayListDirection(TFocusHandler *in_handler, slim_int in_dir, slim_int *out_dir);
void SmartFocusHandler_GetCurPaneViewableRect(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *out_view_rect, TRect *out_doc_rect);
slim_int SmartFocusHandler_PaneIsScrollableByKey(TBrowserPane *in_pane, slim_int in_dir);
slim_pix SmartFocusHandler_FindDocFirstFocusTarget(TFocusHandler *in_handler, TBrowserPane *in_pane, TRect *in_doc_rect, slim_int in_pos);
TBrowserPane * SmartFocusHandler_FindNextFrame(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_int in_dir, TRect *inout_view_rect, TRect *inout_target_rect, slim_bool in_is_inside);
TBrowserPane * SmartFocusHandler_BiggestPaneInView(TBrowserWindow *in_window);

/* Iframe */
slim_bool TSmartFocusHandler_EnterIFrame(TSmartFocusHandler *self, TBrowserWindow *in_window);
TBrowserPane * SmartFocusHandler_GetIFramePaneFromPix(TFocusHandler *in_handler, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix);
slim_pix SmartFocusHandler_GetIFramePixInParentPane(TFocusHandler *in_handler, TBrowserPane *in_pane);
slim_bool SmartFocusHandler_IsInIFrame(TFocusHandler *in_handler, TBrowserWindow *in_window);
slim_bool SmartFocusHandler_IsIFrame(TFocusHandler *in_handler, TBrowserPane *in_pane, slim_pix in_pix);

/* Scroll */
slim_bool SmartFocusHandler_ScrolledViewRectX(TRect *in_doc, slim_int in_dx, slim_int in_dy, TRect *inout_view);
slim_bool SmartStandardFocusHandler_ScrolledViewRect(TFocusHandler *in_handler, TRect *in_doc_rect, slim_int in_dir, TRect *inout_view_rect);

/* Adjust scroll */
slim_int SmartFocusHandler_XAdjustScrollAmount(TFocusHandler *in_handler, TBrowserPane *in_pane);
slim_int SmartFocusHandler_YAdjustScrollAmount(TFocusHandler *in_handler, TBrowserPane *in_pane);
slim_int SmartFocusHandler_ScrollAmountForCurrentTarget(TFocusHandler *in_handler, TRect *in_target_rect, TRect *in_view_rect, slim_int in_dir);
slim_int SmartFocusHandler_NeedAdjustScroll(TFocusHandler *in_handler, TBrowserWindow *in_window, TFocusMoveInfo *in_info, slim_int in_dir);

/* debug */
/* #define SLIM_SMART_FOCUS_DEBUG */
#ifdef SLIM_SMART_FOCUS_DEBUG
#define SLIM_SMART_FOCUS_RECT_DP(msg, pix, rect)	SLIM_DP(("%s pix = %d, fX = %d, fY = %d, fWidth = %d, fHeight = %d", (msg), (pix), (rect)->fX, (rect)->fY, (rect)->fWidth, (rect)->fHeight))
#define SLIM_SMART_FOCUS_DP(msg)					SLIM_DP(msg)
#else
#define SLIM_SMART_FOCUS_RECT_DP(msg, pix, rect)
#define SLIM_SMART_FOCUS_DP(msg)
#endif

SLIM_END_C_LINKAGE
#endif /* LIB_SLIM_SMART_FOCUS_H */
