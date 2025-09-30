/*
	offsc.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_OFFSCREENP_H
#define SLIM_OFFSCREENP_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_OFFSCREEN

enum {
	SLIM_OFFSCREEN_LEFT_TOP = 0,
	SLIM_OFFSCREEN_RIGHT_TOP,
	SLIM_OFFSCREEN_RIGHT_BOTTOM,
	SLIM_OFFSCREEN_LEFT_BOTTOM
};

enum {
	SLIM_OFFSCREEN_LEFT_TOP_R = 0,
	SLIM_OFFSCREEN_RIGHT_TOP_R,
	SLIM_OFFSCREEN_RIGHT_BOTTOM_R,
	SLIM_OFFSCREEN_LEFT_BOTTOM_R
};

/* slim_offscreen.c */
#define OffScreen_MagnifyAndRoundDown(in_val,in_elem,in_denom) ((in_val)*(in_elem)/(in_denom))

#endif /* SLIM_CONFIG_USE_OFFSCREEN */

SLIM_END_C_LINKAGE

#endif /*SLIM_OFFSCREENP_H*/

