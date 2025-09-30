/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_eagle_base.c */


/* slim_eagle_draw.c */

#ifdef SLIM_CONFIG_USE_EAGLE
SLIM_API slim_word slim_eagle_reduce_color(TColor in_c, slim_int in_pmtype);
SLIM_API void slim_eagle_optimize_pixmap_special16s(slim_int in_src_type, slim_int in_width, slim_int in_height, slim_byte *in_pixels, slim_byte *in_masks, slim_byte *in_palette, slim_int in_dest_type);
SLIM_API void TWWWPixelMap_EAGLEFillRect(TWWWPixelMap* in_pixelmap, TRect* in_rect, TColor in_color);
SLIM_API void TWWWPixelMap_EAGLEFillRectTransp(TWWWPixelMap* in_pixelmap, TRect* in_rect);
#endif /* SLIM_CONFIG_USE_EAGLE */

/* slim_eagle_nf_textdraw.c */

#ifdef SLIM_CONFIG_USE_EAGLE
SLIM_API slim_bool TNFTextDraw_Initialize(TNFTextDraw* in_draw);
SLIM_API void TNFTextDraw_Finalize(TNFTextDraw* in_draw);
SLIM_API void TNFTextDraw_SetDrawTextToPixelMapProc(TNFTextDraw* self, EAGLETextDraw_DrawTextToPixelMapProc in_proc);
#endif /* SLIM_CONFIG_USE_EAGLE */
