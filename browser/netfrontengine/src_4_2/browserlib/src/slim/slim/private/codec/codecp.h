/*
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_decoder.c */

void slim_decoder_calc_scale(slim_int *inout_w, slim_int *inout_h, slim_int in_hint_w, slim_int in_hint_h);
slim_bool TWWWImage_AppendFirstFrame2(TWWWImage self, slim_int in_pixmap_type, slim_int in_width, slim_int in_height);
slim_bool TWWWImage_AppendFrame2(TWWWImage self, slim_int in_pixmap_type, slim_int in_frame);
void TWWWImage_CopyFrame(TWWWImage self, slim_int in_src_frame, slim_int in_dest_frame);
TWWWImage TWWWImage_NewTiledImage(TWWWImage self, slim_int in_w, slim_int in_h);
slim_int TWWWImage_DecodedFrames(TWWWImage self);

/* slim_decoder_bmp.c */


/* slim_decoder_gif.c */


/* slim_decoder_ico.c */


/* slim_decoder_ijgjpeg.c */


/* slim_decoder_libpng.c */

#ifdef SLIM_CONFIG_USE_PNG
slim_bool LIBPNGDecoder_IsValidSignature(slim_byte *in_buf, slim_int in_length);
void TLIBPNGDecoder_SetUserPalette(TImageDecoder in_decoder, TColor *in_palette, slim_int in_num_palette);
void TLIBPNGDecoder_SetSkipSignature(TImageDecoder in_decoder);
void TLIBPNGDecoder_SetCLUTSpecialPNGMode(TImageDecoder in_decoder);
#endif /* SLIM_CONFIG_USE_PNG */

/* slim_decoder_mng.c */

#ifdef SLIM_CONFIG_USE_MNG
slim_bool MNGDecoder_IsValidSignature(slim_byte *in_buf, slim_int in_length);
void TMNGDecoder_SetUserPalette(TImageDecoder in_decoder, TColor *in_palette, slim_int in_num_palette);
void TMNGDecoder_SetCLUTSpecialMNGMode(TImageDecoder in_decoder);
#endif /* SLIM_CONFIG_USE_MNG */

/* slim_decoder_wbmp.c */


/* slim_encoder.c */


/* slim_encoder_libpng.c */


/* slim_wwwpixmap.c */

void TWWWPixelMap_ChangeType(TWWWPixelMap *self, slim_int in_type);
slim_int TWWWPixelMap_DetermineResizeAlgorithm(TWWWPixelMap *self, slim_int in_resize_width, slim_int in_resize_height);
void TWWWPixelMap_FillRectTransp(TWWWPixelMap *self, TRect *in_r);
void TWWWPixelMap_FillRect(TWWWPixelMap *self, TRect *in_r, TColor in_color);
void TWWWPixelMap_CopyAllToSameType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap);

/* slim_wwwpixmap_c12.c */

#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
void WWWPixelMap_RGB12MASK_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_RGB12_Init(TWWWPixelMapClass *in_class);
#endif

/* slim_wwwpixmap_c16.c */

#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
void TWWWPixelMap_FillRectTransp_RGB16MASK(TWWWPixelMap *self, TRect *in_r);
void TWWWPixelMap_FillRect_RGB16MASK(TWWWPixelMap *self, TRect *in_r, TColor in_color);
slim_bool TWWWPixelMap_Resize_RGB16MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r, TWWWPixelMap *out_pixmap);
void TWWWPixelMap_BitBltToSameType_RGB16MASK(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
slim_bool TWWWPixelMap_Optimize_RGB16MASK(TWWWPixelMap *self, slim_int in_to_type);
void TWWWPixelMap_StretchBltToSameType_RGB16MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r);
void WWWPixelMap_RGB16MASK_Init(TWWWPixelMapClass *in_class);
slim_bool TWWWPixelMap_Resize_RGB16(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r, TWWWPixelMap *out_pixmap);
void TWWWPixelMap_BitBltToSameType_RGB16(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
void TWWWPixelMap_StretchBltToSameType_RGB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r);
void TWWWPixelMap_CopyArea_RGB16(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy);
void WWWPixelMap_RGB16_Init(TWWWPixelMapClass *in_class);
slim_bool TWWWPixelMap_Resize_RGB16MASK_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r, TWWWPixelMap *out_pixmap);
void WWWPixelMap_RGB16MASK_RE_Init(TWWWPixelMapClass *in_class);
slim_bool TWWWPixelMap_Resize_RGB16_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r, TWWWPixelMap *out_pixmap);
void WWWPixelMap_RGB16_RE_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_ARGB16_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_RGAB16_Init(TWWWPixelMapClass *in_class);

#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
void WWWPixelMap_ARGB12_Init(TWWWPixelMapClass *in_class);
#endif

#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
void WWWPixelMap_SPECIAL16MASK_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_SPECIAL16_Init(TWWWPixelMapClass *in_class);
#endif
#endif

/* slim_wwwpixmap_c32.c */

void WWWPixelMap_ARGB32_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_RGB32_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_RGB32MASK_Init(TWWWPixelMapClass *in_class);
#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
void WWWPixelMap_SPECIAL32MASK_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_SPECIAL32_Init(TWWWPixelMapClass *in_class);
#endif

/* slim_wwwpixmap_c8.c */

#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
void WWWPixelMap_RGB8MASK_Init(TWWWPixelMapClass *in_class);
void TWWWPixelMap_BitBltToSameType_RGB8(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
void TWWWPixelMap_StretchBltToSameType_RGB8(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r);
void TWWWPixelMap_CopyArea_RGB8(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy);
void WWWPixelMap_RGB8_Init(TWWWPixelMapClass *in_class);
#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
void WWWPixelMap_SPECIAL8MASK_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_SPECIAL8_Init(TWWWPixelMapClass *in_class);
#endif
#endif

/* slim_wwwpixmap_ix.c */

#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
void TWWWPixelMap_BitBltToSameType_CLUTINDEX(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
void WWWPixelMap_CLUTINDEX_Init(TWWWPixelMapClass *in_class);
void WWWPixelMap_INDEX8_Init(TWWWPixelMapClass *in_class);
#endif
