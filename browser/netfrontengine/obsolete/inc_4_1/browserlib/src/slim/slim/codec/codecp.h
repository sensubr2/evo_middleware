/*
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_decoder.c */

SLIM_API slim_int ImageDecoder_GetSize(void *in_class, void *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height);
SLIM_API TImageDecoder ImageDecoder_New(void *in_class);
SLIM_API slim_int TImageDecoder_Progress(TImageDecoder self, TWWWImage in_image, slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height);
SLIM_API void TImageDecoder_Delete(TImageDecoder self);
SLIM_API slim_int TImageDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect);
SLIM_API void TImageDecoder_TidyFrame(TImageDecoder self, TWWWImage in_image, slim_int in_frame);
SLIM_API void WWWImage_Initialize(TWWWImageClass *in_class, TWWWPixelMapClassPool *in_pool);
SLIM_API void WWWImage_Finalize(TWWWImageClass *in_class);
SLIM_API void WWWImage_SetNativePixelMapType(TWWWImageClass *in_class, slim_int in_org_type, slim_int in_native_type);
SLIM_API TWWWImage WWWImage_New(TWWWImageClass *in_class);
SLIM_API void TWWWImage_Delete(TWWWImage self);
SLIM_API iTWWWImage * (TWWWImage_Lock)(TWWWImage self);
SLIM_API void (TWWWImage_Unlock)(TWWWImage self);
SLIM_API slim_int TWWWImage_Frames(TWWWImage self);
SLIM_API slim_int TWWWImage_Loops(TWWWImage self);
SLIM_API slim_int TWWWImage_NextFrameExpire(TWWWImage self);
SLIM_API slim_int TWWWImage_Width(TWWWImage self);
SLIM_API slim_int TWWWImage_Height(TWWWImage self);
SLIM_API slim_int TWWWImage_Flag(TWWWImage self);
SLIM_API slim_bool TWWWImage_AppendFirstFrame(TWWWImage self, slim_int in_src_type, slim_int in_width, slim_int in_height);
SLIM_API slim_bool TWWWImage_AppendFrame(TWWWImage self, slim_int in_src_type, slim_int in_frame);
SLIM_API TWWWPixelMap * TWWWImage_LockPixelMap(TWWWImage self, slim_int in_frame);
SLIM_API void TWWWImage_UnlockPixelMap(TWWWImage self, slim_int in_frame);
SLIM_API void TWWWImage_TidyFrame(TWWWImage self, slim_int in_frame);
SLIM_API slim_bool TWWWImage_Optimize(TWWWImage self);
SLIM_API void TWWWImage_Reset(TWWWImage self);

/* slim_decoder_bmp.c */

#ifdef SLIM_CONFIG_USE_BMP
SLIM_API void BMPDecoder_Initialize(TBMPDecoderClass *in_class);
SLIM_API void BMPDecoder_Finalize(TBMPDecoderClass *in_class);
#endif /* SLIM_CONFIG_USE_BMP */

/* slim_decoder_gif.c */

#ifdef SLIM_CONFIG_USE_GIF
SLIM_API void GIFDecoder_Initialize(TGIFDecoderClass *in_class);
SLIM_API void GIFDecoder_Finalize(TGIFDecoderClass *in_class);
#endif /* SLIM_CONFIG_USE_GIF */

/* slim_decoder_ico.c */

#ifdef SLIM_CONFIG_USE_ICO
SLIM_API void ICODecoder_Initialize(TICODecoderClass *in_class);
SLIM_API void ICODecoder_Finalize(TICODecoderClass *in_class);
#endif /* SLIM_CONFIG_USE_ICO */

/* slim_decoder_ijgjpeg.c */

#ifdef SLIM_CONFIG_USE_JPEG
SLIM_API void IJGJPEGDecoder_Initialize(TIJGJPEGDecoderClass *in_class);
SLIM_API void IJGJPEGDecoder_Finalize(TIJGJPEGDecoderClass *in_class);
SLIM_API void IJGJPEGDecoder_SetDctMethod(TIJGJPEGDecoderClass *in_class, slim_int in_dct_method);
SLIM_API void IJGJPEGDecoder_DoFancyUpsampling(TIJGJPEGDecoderClass *in_class, slim_bool in_do_fancy_upsampling);
#endif /* SLIM_CONFIG_USE_JPEG */

/* slim_decoder_libpng.c */

#ifdef SLIM_CONFIG_USE_PNG
SLIM_API void LIBPNGDecoder_Initialize(TLIBPNGDecoderClass *in_class);
SLIM_API void LIBPNGDecoder_Finalize(TLIBPNGDecoderClass *in_class);
#endif /* SLIM_CONFIG_USE_PNG */

/* slim_decoder_mng.c */

#ifdef SLIM_CONFIG_USE_MNG
SLIM_API void MNGDecoder_Initialize(TMNGDecoderClass *in_class, TLIBPNGDecoderClass *in_LIBPNGDecoderClass, TIJGJPEGDecoderClass *in_IJGJPEGDecoderClass);
SLIM_API void MNGDecoder_Finalize(TMNGDecoderClass *in_class);
#endif /* SLIM_CONFIG_USE_MNG */

/* slim_decoder_wbmp.c */

#ifdef SLIM_CONFIG_USE_WBMP
SLIM_API void WBMPDecoder_Initialize(TWBMPDecoderClass *in_class);
SLIM_API void WBMPDecoder_Finalize(TWBMPDecoderClass *in_class);
#endif /* SLIM_CONFIG_USE_WBMP */

/* slim_encoder.c */

#ifdef SLIM_CONFIG_USE_IMAGE_ENCODER
SLIM_API TImageEncoder ImageEncoder_New(void *in_class);
SLIM_API slim_int TImageEncoder_Progress(TImageEncoder self, TWWWImage in_image, slim_byte *out_buf, slim_int in_max_len, slim_int *out_written_len, slim_int in_max_stay);
SLIM_API void TImageEncoder_Delete(TImageEncoder self);
#endif /* SLIM_CONFIG_USE_IMAGE_ENCODER */

/* slim_encoder_libpng.c */

#ifdef	SLIM_CONFIG_USE_PNG_ENCODER
SLIM_API void LIBPNGEncoder_Initialize(TLIBPNGEncoderClass *in_class);
SLIM_API void LIBPNGEncoder_Finalize(TLIBPNGEncoderClass *in_class);
#endif /* SLIM_CONFIG_USE_PNG_ENCODER */

/* slim_wwwpixmap.c */

SLIM_API void WWWPixelMap_Initialize(TWWWPixelMapClassPool *in_pool);
SLIM_API void WWWPixelMap_Finalize(TWWWPixelMapClassPool *in_pool);
SLIM_API void WWWPixelMap_SetDetermineResizeAlgorithmProc(TWWWPixelMapClassPool *in_pool, WWWPixelMap_DetermineResizeAlgorithmProc in_proc);
SLIM_API void TWWWPixelMap_Initialize(TWWWPixelMap *self, TWWWPixelMapClassPool *in_pool);
SLIM_API void TWWWPixelMap_Finalize(TWWWPixelMap *self);
SLIM_API void TWWWPixelMap_SetType(TWWWPixelMap *self, slim_int in_type);
SLIM_API void TWWWPixelMap_SetPaletteType(TWWWPixelMap *self, slim_int in_palette_type);
SLIM_API void TWWWPixelMap_SetSize(TWWWPixelMap *self, slim_int in_width, slim_int in_height);
SLIM_API slim_bool TWWWPixelMap_AllocPixels(TWWWPixelMap *self);
SLIM_API void TWWWPixelMap_FreePixels(TWWWPixelMap *self);
SLIM_API void TWWWPixelMap_SetStaticPixels(TWWWPixelMap *self, void *in_pixel, void *in_mask, void *in_palette);
SLIM_API void TWWWPixelMap_SetExternalizedPixels(TWWWPixelMap *self, slim_opaque in_userdata, slim_wwwpixmap_externalized_lockunlock_pixel_proc in_lockunlock_pixel_proc);
SLIM_API void * TWWWPixelMap_LockPixel(TWWWPixelMap *self, void **out_mask, void **out_palette);
SLIM_API void TWWWPixelMap_UnlockPixel(TWWWPixelMap *self);
SLIM_API slim_bool TWWWPixelMap_Resize(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TWWWPixelMap *out_pixmap);
SLIM_API void TWWWPixelMap_CopyPartialToSameType(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap);
SLIM_API slim_bool TWWWPixelMap_ResizePartial(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r, TWWWPixelMap *out_pixmap);
SLIM_API void TWWWPixelMap_BitBltToSameType(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *inout_pixmap, TRect *in_dest_r);
SLIM_API slim_bool TWWWPixelMap_Optimize(TWWWPixelMap *self, slim_int in_to_type);
SLIM_API void TWWWPixelMap_StretchBltToSameType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r);
SLIM_API void TWWWPixelMap_CopyArea(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy);
SLIM_API slim_bool TWWWPixelMap_InitializePixelMap(TWWWPixelMap *self, slim_int in_to_type, slim_int in_to_width, slim_int in_to_height, TWWWPixelMap *in_org_pixmap);
SLIM_API slim_bool TWWWPixelMap_InitializePartialPixelMap(TWWWPixelMap *self, slim_int in_to_type, slim_int in_to_width, slim_int in_to_height, TRect *in_dest_r, TWWWPixelMap *in_org_pixmap);
SLIM_API slim_bool TWWWPixelMap_IsAllOpaque(TWWWPixelMap *self);

/* slim_wwwpixmap_c12.c */


/* slim_wwwpixmap_c16.c */


/* slim_wwwpixmap_c32.c */


/* slim_wwwpixmap_c8.c */


/* slim_wwwpixmap_ix.c */

