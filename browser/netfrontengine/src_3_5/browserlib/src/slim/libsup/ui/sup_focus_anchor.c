/*
	sup_focus_anchor.c
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
/* Use Sup Handler */
#include <sdk/sup/focusanc.h>

TURLString
TBrowser_Sup_MakeURLOfFocusedAnchor(TBrowser *self, TBrowserWindow *in_bw) 
{
	TURLString       url;	
	TFocusMoveInfo   focus_info;
	TPageElementInfo element_info;
	TBrowserPane     *pane;
	slim_pix         pix;

	TBrowser_FocusMoveInfo(self, in_bw, &focus_info, 0, 0);
	pix = TFocusMoveInfo_FocusedTarget(&focus_info);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}
	pane = TFocusMoveInfo_FocusedPane(&focus_info);
	TBrowser_PanePageElementInfoByEventTarget(self, pane, pix, &element_info);
	
	if (TPageElementInfo_IsAnchor(&element_info)) {
		url = URLString_NewUS(TPageElementInfo_AnchorURL(&element_info));
	}
	else {
		url = slim_nil;
	}
	TPageElementInfo_Tidy(&element_info);
	return url;
}
