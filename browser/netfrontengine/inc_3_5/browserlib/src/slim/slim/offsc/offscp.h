/*
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_offscreen.c */

#ifdef SLIM_CONFIG_USE_OFFSCREEN
SLIM_API void * TOffScreenCookie_GetPixel(TOffScreenCookie *self, slim_int in_x, slim_int in_y);
SLIM_API void * TOffScreenCookie_GetNextLine(TOffScreenCookie *self);
SLIM_API void * TOffScreenCookie_GetNextBlock(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset);
SLIM_API void * TOffScreenCookie_GetPixelAndMask(TOffScreenCookie *self, slim_int in_x, slim_int in_y, void **out_mask);
SLIM_API void * TOffScreenCookie_GetNextLineAndMask(TOffScreenCookie *self, void **out_mask);
SLIM_API void * TOffScreenCookie_GetNextBlockAndMask(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset, void **out_mask, slim_int *out_mask_offset);
SLIM_API slim_int TOffScreenCookie_ColorType(TOffScreenCookie *self);
#endif /* SLIM_CONFIG_USE_OFFSCREEN */

/* slim_offscreen_color_util.c */

