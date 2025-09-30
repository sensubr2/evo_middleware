/*
	pmoffsc.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PIXMAP_OFFSCREEN_H
#define SLIM_PIXMAP_OFFSCREEN_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_OFFSCREEN

struct TPixelMapOffScreenClass_ {
	TOffScreenClass fBase;
	TWWWPixelMapClassPool fPixelMapClassPool;
};
typedef struct TPixelMapOffScreenClass_ TPixelMapOffScreenClass;

struct iTPixelMapOffScreen_ {
	iTOffScreen fBase;
	TWWWPixelMap fPixelMap;
};
typedef struct iTPixelMapOffScreen_ iTPixelMapOffScreen;

slim_bool TPixelMapOffScreenClass_Initialize(TPixelMapOffScreenClass *self, slim_int in_color_type);
void TPixelMapOffScreenClass_Finalize(TPixelMapOffScreenClass *self);

#endif /* SLIM_CONFIG_USE_OFFSCREEN */

SLIM_END_C_LINKAGE

#endif

