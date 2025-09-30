/*
	smfvert.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef LIB_SMART_FOCUS_VERTICAL_H
#define LIB_SMART_FOCUS_VERTICAL_H

SLIM_BEGIN_C_LINKAGE

struct TSmartVerticalFocusHandler_ {
	TFocusHandler fBase;
	slim_int fCurFocusedIframeBorder;
};
typedef struct TSmartVerticalFocusHandler_ TSmartVerticalFocusHandler;

void TSmartVerticalFocusHandler_Initialize(TSmartVerticalFocusHandler *self, TBrowser *in_browser);
void TSmartVerticalFocusHandler_Finalize(TSmartVerticalFocusHandler *self);
void TSmartVerticalFocusHandler_InitHistory(TSmartVerticalFocusHandler *self);

/* Use Smart Focus Handler */
slim_pix TSmartVerticalFocusHandler_SearchNext_4Way(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane);
slim_bool TSmartVerticalFocusHandler_SearchNext_4WayGuidance(TFocusHandler *in_self, TBrowserWindow *in_window, slim_int in_dir);
slim_bool TSmartVerticalFocusHandler_EnterIFrame(TSmartVerticalFocusHandler *self, TBrowserWindow *in_window);
slim_bool TSmartVerticalFocusHandler_ScrollPanesBy_PageUpDown(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir);
slim_bool TSmartVerticalFocusHandler_ScrollPanesBy_HomeEnd(TSmartVerticalFocusHandler *self, TBrowserPane *in_pane, slim_int in_dir);

/* API */
#define TSmartVerticalFocusHandler_SetHandlerFlag(self, in_flag) TFocusHandler_SetHandlerFlag(&(self)->fBase, (in_flag))
#define TSmartVerticalFocusHandler_HandlerFlag(self) TFocusHandler_HandlerFlag(&(self)->fBase)
#define TSmartVerticalFocusHandler_SetUseAltList(self, in_alt) TFocusHandler_SetUseAltList(&(self)->fBase, (in_alt))
#define TSmartVerticalFocusHandler_UseAltList(self) TFocusHandler_UseAltList(&(self)->fBase)
#define TSmartVerticalFocusHandler_SetCyclic(self, in_cyclic) TFocusHandler_SetCyclic(&(self)->fBase, (in_cyclic))
#define TSmartVerticalFocusHandler_Cyclic(self) TFocusHandler_Cyclic(&(self)->fBase)
#define TSmartVerticalFocusHandler_SetAutoClear(self, in_clear) TFocusHandler_SetAutoClear(&(self)->fBase, (in_clear))
#define TSmartVerticalFocusHandler_AutoClear(self) TFocusHandler_AutoClear(&(self)->fBase)
#define TSmartVerticalFocusHandler_SetEnterControl(self, in_clear) TFocusHandler_SetEnterControl(&(self)->fBase, (in_clear))
#define TSmartVerticalFocusHandler_EnterControl(self) TFocusHandler_EnterControl(&(self)->fBase)
#define TSmartVerticalFocusHandler_SetNoHScroll(self, in_noh) TFocusHandler_SetNoHScroll(&(self)->fBase, (in_noh))
#define TSmartVerticalFocusHandler_NoHScroll(self) TFocusHandler_NoHScroll(&(self)->fBase)

#define TSmartVerticalFocusHandler_SetXBasicScrollAmount(self, in_value, in_unit) TFocusHandler_SetXBasicScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSmartVerticalFocusHandler_SetYBasicScrollAmount(self, in_value, in_unit) TFocusHandler_SetYBasicScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSmartVerticalFocusHandler_SetXAdjustScrollAmount(self, in_value, in_unit) TFocusHandler_SetXAdjustScrollAmount(&(self)->fBase, (in_value), (in_unit))
#define TSmartVerticalFocusHandler_SetYAdjustScrollAmount(self, in_value, in_unit) TFocusHandler_SetYAdjustScrollAmount(&(self)->fBase, (in_value), (in_unit))

#define TSmartVerticalFocusHandler_ScrolledViewRect(self, in_doc_rect, in_dir, inout_view_rect) SmartStandardFocusHandler_ScrolledViewRect(&(self)->fBase, (in_doc_rect), (in_dir), (inout_view_rect))
#define TSmartVerticalFocusHandler_AutoSetFocus(self, in_pane, in_rect, in_pos) SmartFocusHandler_AutoSetFocus(&(self)->fBase, in_pane, in_rect, in_pos)
#define TSmartVerticalFocusHandler_IsInIFrame(self, in_window) SmartFocusHandler_IsInIFrame(&(self)->fBase, (in_window))
#define TSmartVerticalFocusHandler_IsIFrame(self, in_pane, in_pix) SmartFocusHandler_IsIFrame(&(self)->fBase, (in_pane), (in_pix))
#define TSmartVerticalFocusHandler_FindViewFirstFocusTarget(self, in_pane, in_prev_rect, in_pos) SmartFocusHandler_FindViewFirstFocusTarget(&(self)->fBase, (in_pane), (in_prev_rect), (in_pos))
#define TSmartVerticalFocusHandler_NeedAdjustScroll(self, in_window, in_info, in_dir) SmartFocusHandler_NeedAdjustScroll(&(self)->fBase, in_window, in_info, in_dir)
#define TSmartVerticalFocusHandler_JumpToNext_Image(self, in_window, in_dir, out_view_rect, out_cur_view_rect, out_new_pane) SmartFocusHandler_JumpToNext_Image(&(self)->fBase, (in_window), (in_dir), (out_view_rect), (out_cur_view_rect), (out_new_pane))
#define TSmartVerticalFocusHandler_FindNextValidImage(self, in_window, in_cur_info, in_dir, in_cyclic, out_next_info) SmartFocusHandler_FindNextValidImage(&(self)->fBase, (in_window), (in_cur_info), (in_dir), (in_cyclic), (out_next_info))
#define TSmartVerticalFocusHandler_CheckValidImage(self, in_depot, in_pix) SmartFocusHandler_CheckValidImage(&(self)->fBase, (in_depot), (in_pix))
#define TSmartVerticalFocusHandler_TargetExInfo(self, in_info, out_left, out_baseline) SmartFocusHandler_TargetExInfo(&(self)->fBase, (in_info), (out_left), (out_baseline))
#define TSmartVerticalFocusHandler_RecursiveSetFocus(self, in_pane, in_pix) SmartFocusHandler_RecursiveSetFocus(&(self)->fBase, (in_pane), (in_pix))

SLIM_END_C_LINKAGE
#endif /* LIB_SMART_FOCUS_VERTICAL_H */
