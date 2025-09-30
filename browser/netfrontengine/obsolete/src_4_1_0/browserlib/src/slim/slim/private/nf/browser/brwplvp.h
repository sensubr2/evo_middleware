/*
	brwplvp.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwplvp.h
 */

#ifndef SLIM_NF_BROWSER_PLATE_VP_H_PRIVATE
#define SLIM_NF_BROWSER_PLATE_VP_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

typedef void (*PlateVP_BackUpFocusColorProc)(TPageEditor *self, slim_pix in_inline_pix, TColor *out_text_color, TColor *out_bg_color);

slim_bool TBrowser_PlateVP_UseSoftCursor(TBrowser *self);
slim_bool TBrowser_PlateVP_SetPointerDrawMagPoint(TBrowser *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y);
slim_bool TBrowser_PlateVP_GetPointerDrawMagPoint(TBrowser *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y);
slim_int TBrowserWindow_PlateVP_GetDrawMagNumer(TBrowserWindow *self);
slim_int TBrowserWindow_PlateVP_GetDrawMagDenom(TBrowserWindow *self);

SLIM_END_C_LINKAGE

#endif /* SLIM_NF_BROWSER_PLATE_VP_H_PRIVATE */
