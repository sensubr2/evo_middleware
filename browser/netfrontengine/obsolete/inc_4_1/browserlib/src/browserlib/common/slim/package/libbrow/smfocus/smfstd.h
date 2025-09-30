/*
	smfstd.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef LIB_SMART_FOCUS_STANDARD_H
#define LIB_SMART_FOCUS_STANDARD_H

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_DIRECTION_NONE = SLIM_DIRECTIONS
};

struct TSmartStandardFocusHandler_ {
	TFocusHandler fBase;

	/* To distinguish which part is focused if target is word wrapped. */
	slim_int fCurFocusedPart;

	/* To decide which border of focused target has focus.
	 * In Smart Standard Focus Handler, focus is on the border of target,
	 * not on focused target itself.
	 */
	slim_int fCurFocusedBorder;

	/* previously input direction */
	slim_int fPrevDirection;

	/* previously focused target */
	slim_pix fPrevTarget;
};
typedef struct TSmartStandardFocusHandler_ TSmartStandardFocusHandler;

void TSmartStandardFocusHandler_Initialize(TSmartStandardFocusHandler *self, TBrowser *in_browser);
void TSmartStandardFocusHandler_Finalize(TSmartStandardFocusHandler *self);
void TSmartStandardFocusHandler_InitHistory(TSmartStandardFocusHandler *self);

/* Use Smart Focus Handler */
slim_pix TSmartStandardFocusHandler_SearchNext_4Way(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane);
slim_bool TSmartStandardFocusHandler_SearchNext_4WayGuidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir);
slim_bool TSmartStandardFocusHandler_EnterIFrame(TSmartStandardFocusHandler *self, TBrowserWindow *in_window);
slim_bool TSmartStandardFocusHandler_ScrollPanesBy_PageUpDown(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir);
slim_bool TSmartStandardFocusHandler_ScrollPanesBy_PageLeftRight(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir);
slim_bool TSmartStandardFocusHandler_ScrollPanesBy_HomeEnd(TSmartStandardFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir);

/* API */
#define TSmartStandardFocusHandler_SetHandlerFlag(self, in_flag) TFocusHandler_SetHandlerFlag(&(self)->fBase, (in_flag))
#define TSmartStandardFocusHandler_HandlerFlag(self) TFocusHandler_HandlerFlag(&(self)->fBase)
#define TSmartStandardFocusHandler_SetUseAltList(self, in_alt) TFocusHandler_SetUseAltList(&(self)->fBase, (in_alt))
#define TSmartStandardFocusHandler_UseAltList(self) TFocusHandler_UseAltList(&(self)->fBase)
#define TSmartStandardFocusHandler_SetCyclic(self, in_cyclic) TFocusHandler_SetCyclic(&(self)->fBase, (in_cyclic))
#define TSmartStandardFocusHandler_Cyclic(self) TFocusHandler_Cyclic(&(self)->fBase)
#define TSmartStandardFocusHandler_SetAutoClear(self, in_clear) TFocusHandler_SetAutoClear(&(self)->fBase, (in_clear))
#define TSmartStandardFocusHandler_AutoClear(self) TFocusHandler_AutoClear(&(self)->fBase)
#define TSmartStandardFocusHandler_SetEnterControl(self, in_clear) TFocusHandler_SetEnterControl(&(self)->fBase, (in_clear))
#define TSmartStandardFocusHandler_EnterControl(self) TFocusHandler_EnterControl(&(self)->fBase)
#define TSmartStandardFocusHandler_SetNoHScroll(self, in_noh) TFocusHandler_SetNoHScroll(&(self)->fBase, (in_noh))
#define TSmartStandardFocusHandler_NoHScroll(self) TFocusHandler_NoHScroll(&(self)->fBase)

#define TSmartStandardFocusHandler_SetXBasicScrollAmount(self, in_value, in_unit) TFocusHandler_SetXBasicScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSmartStandardFocusHandler_SetYBasicScrollAmount(self, in_value, in_unit) TFocusHandler_SetYBasicScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSmartStandardFocusHandler_SetXAdjustScrollAmount(self, in_value, in_unit) TFocusHandler_SetXAdjustScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSmartStandardFocusHandler_SetYAdjustScrollAmount(self, in_value, in_unit) TFocusHandler_SetYAdjustScrollAmount(&(self)->fBase, (in_value), (in_unit))

#define TSmartStandardFocusHandler_ScrolledViewRect(self, in_doc_rect, in_dir, inout_view_rect) SmartStandardFocusHandler_ScrolledViewRect(&(self)->fBase, (in_doc_rect), (in_dir), (inout_view_rect))
#define TSmartStandardFocusHandler_AutoSetFocus(self, in_pane, in_rect, in_pos) SmartFocusHandler_AutoSetFocus(&(self)->fBase, in_pane, in_rect, in_pos)
#define TSmartStandardFocusHandler_IsInIFrame(self, in_window) SmartFocusHandler_IsInIFrame(&(self)->fBase, (in_window))
#define TSmartStandardFocusHandler_IsIFrame(self, in_pane, in_pix) SmartFocusHandler_IsIFrame(&(self)->fBase, (in_pane), (in_pix))
#define TSmartStandardFocusHandler_FindViewFirstFocusTarget(self, in_pane, in_prev_rect, in_pos) SmartFocusHandler_FindViewFirstFocusTarget(&(self)->fBase, (in_pane), (in_prev_rect), (in_pos))
#define TSmartStandardFocusHandler_NeedAdjustScroll(self, in_window, in_info, in_dir) SmartFocusHandler_NeedAdjustScroll(&(self)->fBase, in_window, in_info, in_dir)
#define TSmartStandardFocusHandler_JumpToNext_Image(self, in_window, in_dir, out_view_rect, out_cur_view_rect, out_new_pane) SmartFocusHandler_JumpToNext_Image(&(self)->fBase, (in_window), (in_dir), (out_view_rect), (out_cur_view_rect), (out_new_pane))
#define TSmartStandardFocusHandler_FindNextValidImage(self, in_window, in_cur_info, in_dir, in_cyclic, out_next_info) SmartFocusHandler_FindNextValidImage(&(self)->fBase, (in_window), (in_cur_info), (in_dir), (in_cyclic), (out_next_info))
#define TSmartStandardFocusHandler_CheckValidImage(self, in_depot, in_pix) SmartFocusHandler_CheckValidImage(&(self)->fBase, (in_depot), (in_pix))
#define TSmartStandardFocusHandler_TargetExInfo(self, in_info, out_left, out_baseline) SmartFocusHandler_TargetExInfo(&(self)->fBase, (in_info), (out_left), (out_baseline))
#define TSmartStandardFocusHandler_RecursiveSetFocus(self, in_pane, in_pix) SmartFocusHandler_RecursiveSetFocus(&(self)->fBase, (in_pane), (in_pix))

SLIM_END_C_LINKAGE
#endif /* LIB_SMART_FOCUS_STANDARD_H */
