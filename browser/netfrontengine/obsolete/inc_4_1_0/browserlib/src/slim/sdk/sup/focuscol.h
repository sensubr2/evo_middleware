/*
	focuscol.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SUP_FOCUSCOLOR_H
#define SUP_FOCUSCOLOR_H

SLIM_BEGIN_C_LINKAGE

void TBrowser_Sup_EnableFocusHighlight(TBrowser *self, slim_bool in_highlight);
void TBrowser_Sup_SetFocusColor(TBrowser *self, TColor in_text_color, TColor in_bg_color);

SLIM_END_C_LINKAGE

#endif

