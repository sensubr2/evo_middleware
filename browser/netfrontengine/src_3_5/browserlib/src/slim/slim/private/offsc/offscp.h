/*
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_offscreen.c */

#ifdef SLIM_CONFIG_USE_OFFSCREEN
TOffScreenClass * TOffScreen_OffScreenClass(TOffScreen self);
void TOffScreen_CalcRealRect(TOffScreen self, TRect *in_virtual_r, TRect *out_real_r, slim_int in_edge);
TOffScreen OffScreen_New(TOffScreenClass *in_offscreen_class, slim_int in_virtual_width, slim_int in_virtual_height, slim_int in_real_width, slim_int in_real_height);
void TOffScreen_Delete(TOffScreen self);
void TOffScreen_FillRect(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_edge);
void TOffScreen_BitBltFromPixelMap(TOffScreen self, slim_int in_dest_x, slim_int in_dest_y, TWWWPixelMap *in_pixmap, TRect *in_src_r);
void TOffScreen_BitBltToPixelMap(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
void TOffScreen_BitBlt(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r);
void TOffScreen_AlphaBlend(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r, slim_int in_alpha);
void TOffScreen_DrawFocusOutline(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_width);
void TOffScreen_DrawBorder(TOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type);
void TOffScreen_DrawText(TOffScreen self, TWWWPixelMapClassPool *in_pool, TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
void TOffScreen_DrawSymbolMarker(TOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
void TOffScreen_Clear(TOffScreen self, TColor in_color);
void TOffScreen_SetClipRect(TOffScreen self, TRect *in_r);
void TOffScreen_GetClipRect(TOffScreen self, TRect *out_r);
void TOffScreen_GetRealClipRect(TOffScreen self, TRect *out_r);
void TOffScreen_GetVirtualSize(TOffScreen self, slim_int *out_width, slim_int *out_height);
void TOffScreen_GetRealSize(TOffScreen self, slim_int *out_width, slim_int *out_height);
void TOffScreen_SetVirtualSize(TOffScreen self, slim_int in_width, slim_int in_height);
slim_bool TOffScreenClass_Initialize(TOffScreenClass *self, slim_int in_color_type, TOffScreenClassInterface *in_interface);
void TOffScreenClass_Finalize(TOffScreenClass *self);
void TOffScreen_LockAll(TOffScreen self, TOffScreenCookie *out_cookie);
void TOffScreen_UnlockAll(TOffScreen self, TOffScreenCookie *in_cookie);
void TOffScreen_LockRect(TOffScreen self, TRect *in_r, TOffScreenCookie *out_cookie);
void TOffScreen_UnlockRect(TOffScreen self, TOffScreenCookie *in_cookie);
#endif /* SLIM_CONFIG_USE_OFFSCREEN */

/* slim_offscreen_color_util.c */

#ifdef SLIM_CONFIG_USE_OFFSCREEN
slim_word slim_color_convert(slim_word in_color, slim_int in_from_type, slim_int in_to_type);
slim_word slim_color_composite(slim_int in_dest_alpha, slim_word in_dest_color, slim_int in_dest_type, slim_int in_src_alpha, slim_word in_src_color, slim_int in_src_type, slim_int *out_alpha);
slim_word slim_color_reduce(TColor in_color, slim_int in_to_type);
slim_int slim_color_alpha(slim_word in_color, slim_int in_type);
#endif /* SLIM_CONFIG_USE_OFFSCREEN */
