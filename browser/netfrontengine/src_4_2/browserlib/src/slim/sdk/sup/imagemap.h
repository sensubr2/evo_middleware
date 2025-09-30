/*
	imagemap.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SUP_ELEMENT_H
#define SUP_ELEMENT_H

SLIM_BEGIN_C_LINKAGE

enum {
	SUP_IMAGEMAP_NONE = 0,
	SUP_IMAGEMAP_INPUT,
	SUP_IMAGEMAP_ISMAP
};

slim_int
TBrowserPane_Sup_ImageMapInfo(TBrowserPane *self, TRect *out_rect);

void
TBrowserPane_Sup_TransToViewport(TBrowserPane *self, 
								 slim_int *inout_x, slim_int *inout_y);

SLIM_END_C_LINKAGE

#endif
