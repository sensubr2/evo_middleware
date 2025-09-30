/*
	slim_decoder.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

/* utility */
void
slim_decoder_calc_scale(slim_int *inout_w, slim_int *inout_h,
						   slim_int in_hint_w, slim_int in_hint_h)
{
	slim_int w, h;
	w = *inout_w; h = *inout_h;
	/* support only reduction */
	if (in_hint_w <= 0 && in_hint_h <= 0)
		return;
	else if (in_hint_w > 0 && in_hint_h <= 0) {
		if (*inout_w > in_hint_w) {
			*inout_h = *inout_h * in_hint_w / *inout_w;
			*inout_w = in_hint_w;
		}
	} else if (in_hint_w <= 0 && in_hint_h > 0) {
		if (*inout_h > in_hint_h) {
			*inout_w = *inout_w * in_hint_h / *inout_h;
			*inout_h = in_hint_h;
		}
	} else {
		if (*inout_w > in_hint_w)
			*inout_w = in_hint_w;
		if (*inout_h > in_hint_h)
			*inout_h = in_hint_h;
	}
	if (w > *inout_w && *inout_w == 0)
		*inout_w = 1;
	if (h > *inout_h && *inout_h == 0)
		*inout_h = 1;
}

/* TImageDecoder API */

SLIM_API slim_int
ImageDecoder_GetSize(void *in_class, void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	return (*((TImageDecoderClass*)in_class)->fGetSizeProc)(in_buf, in_cur_len, in_whole_len,
		in_output_width, in_output_height, out_width, out_height);
}

SLIM_API TImageDecoder
ImageDecoder_New(void *in_class)
{
	return (*((TImageDecoderClass*)in_class)->fNewProc)(in_class);
}

SLIM_API slim_int
TImageDecoder_Progress(TImageDecoder self, TWWWImage in_image, slim_byte *in_buf,
	slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height)
{
	TImageDecoderClass *classe;
	iTImageDecoder *decoder;
	
	decoder = slim_handle_locate((slim_handle)self);
	classe = decoder->fClass;
	slim_handle_unlocate((slim_handle)self);
	return (*classe->fProgressProc)(self, in_image, in_buf, in_cur_len, in_whole_len,
		in_output_width, in_output_height);
}

SLIM_API void
TImageDecoder_Delete(TImageDecoder self)
{
	TImageDecoderClass *classe;
	iTImageDecoder *decoder;
	
	decoder = slim_handle_locate((slim_handle)self);
	classe = decoder->fClass;
	slim_handle_unlocate((slim_handle)self);
	(*classe->fDeleteProc)(self);
}

SLIM_API slim_int
TImageDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	TImageDecoderClass *classe;
	iTImageDecoder *decoder;
	
	decoder = slim_handle_locate((slim_handle)self);
	classe = decoder->fClass;
	slim_handle_unlocate((slim_handle)self);
	return (*classe->fSetClipRectProc)(self, in_clip_rect);
}

SLIM_API void
TImageDecoder_TidyFrame(TImageDecoder self, TWWWImage in_image, slim_int in_frame)
{
	TImageDecoderClass *classe;
	iTImageDecoder *decoder;
	
	decoder = slim_handle_locate((slim_handle)self);
	classe = decoder->fClass;
	slim_handle_unlocate((slim_handle)self);
	(*classe->fTidyFrameProc)(self, in_image, in_frame);
}

static slim_int
slim_decoder_src_type_to(slim_int in_src_type)
{
	switch (in_src_type) {
	case SLIM_WWWIMAGE_SRC_RGB32:	return SLIM_WWWPIXMAP_RGB32;
	case SLIM_WWWIMAGE_SRC_ARGB32:	return SLIM_WWWPIXMAP_ARGB32;
	case SLIM_WWWIMAGE_SRC_ARGB16:	return SLIM_WWWPIXMAP_ARGB16;
#ifdef STB_PATCHES_125
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	case SLIM_WWWIMAGE_SRC_ARGB4444:	return SLIM_WWWPIXMAP_ARGB12;
#endif
#else
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	case SLIM_WWWIMAGE_SRC_ARGB12:	return SLIM_WWWPIXMAP_ARGB12;
#endif
#endif /* STB_PATCHES_125 */
	case SLIM_WWWIMAGE_SRC_RGB8:	return SLIM_WWWPIXMAP_RGB32;
	case SLIM_WWWIMAGE_SRC_A1RGB8:	return SLIM_WWWPIXMAP_ARGB32;
	case SLIM_WWWIMAGE_SRC_A8RGB8:	return SLIM_WWWPIXMAP_ARGB32;
	case SLIM_WWWIMAGE_SRC_CLUTINDEX:	return SLIM_WWWPIXMAP_CLUTINDEX;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return SLIM_WWWPIXMAP_TYPE_UNKNOWN;
}

/* TWWWImage API */

SLIM_API void
WWWImage_Initialize(TWWWImageClass *in_class, TWWWPixelMapClassPool *in_pool)
{
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32MASK].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB16].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB16_RE].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16_RE;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB16].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB16_RE].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK_RE;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB16MASK].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB16MASK_RE].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK_RE;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGAB16].fNativePixelMapType = SLIM_WWWPIXMAP_RGAB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB12].fNativePixelMapType = SLIM_WWWPIXMAP_RGB12;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB12].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB12;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB12MASK].fNativePixelMapType = SLIM_WWWPIXMAP_RGB12MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8MASK].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8_PAL216].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8_PAL216].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8MASK_PAL216].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fAnimationImageMaxLoops = -1; /* no limit */
	in_class->fPixelMapClassPool = in_pool;
}

SLIM_API void
WWWImage_Finalize(TWWWImageClass *in_class)
{
}

SLIM_API void
WWWImage_SetNativePixelMapType(TWWWImageClass *in_class, slim_int in_org_type, slim_int in_native_type)
{
	SLIM_ASSERT(in_org_type >= 0 && in_org_type < SLIM_WWWPIXMAP_TYPES);
	SLIM_ASSERT(in_native_type >= 0 && in_native_type < SLIM_WWWPIXMAP_TYPES);
	in_class->fPixelMapTypeTo[in_org_type].fNativePixelMapType = in_native_type;
}

SLIM_API TWWWImage
WWWImage_New(TWWWImageClass *in_class)
{
	TWWWImage obj;
	iTWWWImage *img;

	SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_PIXELMAP);
	obj = (TWWWImage)slim_handle_alloc(sizeof(iTWWWImage));
	SLIM_FROM_POP();
	if (obj == slim_nil)
		return slim_nil;
	img = TWWWImage_Locate(obj);
	img->fClass = in_class;
	img->fFlag = SLIM_FLAG_NONE;
	img->fFrames = 0;
	img->fLoops = -1;	/* unknown loop count */
	img->fCurFrame = -1;
	/* fNextFrameExpire will be compared by slimGetTickCount(), so should not be 0 */
	img->fNextFrameExpire = slimGetTickCount();
	img->fCurLoop = 0;
	img->fPixelMapArray = slim_nil;
	TWWWImage_Unlocate(obj);
	return obj;
}

SLIM_API void
TWWWImage_Delete(TWWWImage self)
{
	iTWWWImage *img;
	TWWWPixelMap *pixmap;

	img = TWWWImage_Locate(self);
	if (img->fFrames > 0){
		TWWWPixelMap_Finalize(&img->fPixelMap0);
		if (img->fFrames > 1){
			pixmap = slim_vhandle_locate(img->fPixelMapArray);
			while (--img->fFrames > 0){
				TWWWPixelMap_Finalize(pixmap);
				pixmap++;
			}
			slim_vhandle_unlocate(img->fPixelMapArray);
		}
		if (img->fPixelMapArray)
			slim_vhandle_free(img->fPixelMapArray);
	}
	TWWWImage_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

SLIM_API iTWWWImage *
(TWWWImage_Lock)(TWWWImage self)
{
	return (iTWWWImage *)slim_handle_lock((slim_handle)self);
}

SLIM_API void
(TWWWImage_Unlock)(TWWWImage self)
{
	slim_handle_unlock((slim_handle)self);
}

SLIM_API slim_int
TWWWImage_Frames(TWWWImage self)
{
	slim_int frames;
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	frames = img->fFrames;
	TWWWImage_Unlocate(self);
	return frames;
}

SLIM_API slim_int
TWWWImage_Loops(TWWWImage self)
{
	slim_int loops;
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	loops = img->fLoops;
	TWWWImage_Unlocate(self);
	return loops;
}

SLIM_API slim_int
TWWWImage_NextFrameExpire(TWWWImage self)
{
	slim_int expire;
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	expire = img->fNextFrameExpire;
	TWWWImage_Unlocate(self);
	return expire;
}

SLIM_API slim_int
TWWWImage_Width(TWWWImage self)
{
	slim_int width;
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	width = img->fWidth;
	TWWWImage_Unlocate(self);
	return width;
}

SLIM_API slim_int
TWWWImage_Height(TWWWImage self)
{
	slim_int height;
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	height = img->fHeight;
	TWWWImage_Unlocate(self);
	return height;
}

SLIM_API slim_int
TWWWImage_Flag(TWWWImage self)
{
	slim_int flag;
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	flag = img->fFlag;
	TWWWImage_Unlocate(self);
	return flag;
}

SLIM_API slim_bool
TWWWImage_AppendFirstFrame(TWWWImage self, slim_int in_src_type, slim_int in_width, slim_int in_height)
{
	return TWWWImage_AppendFirstFrame2(self, slim_decoder_src_type_to(in_src_type), in_width, in_height);
}

slim_bool
TWWWImage_AppendFirstFrame2(TWWWImage self, slim_int in_pixmap_type, slim_int in_width, slim_int in_height)
{
	iTWWWImage *img;
	TWWWPixelMap *pixmap;

	img = TWWWImage_Lock(self);
	pixmap = &img->fPixelMap0;
	if ((img->fFrames != 0) && (pixmap->fPixelMapFlag != SLIM_WWWPIXMAP_FLAG_NODATA)) {
		SLIM_ASSERT(slim_false);
		TWWWImage_Unlock(self);
		return slim_false;
	}
	TWWWPixelMap_Initialize(pixmap, img->fClass->fPixelMapClassPool);
	TWWWPixelMap_SetType(pixmap, in_pixmap_type);
	TWWWPixelMap_SetSize(pixmap, in_width, in_height);
	if (!TWWWPixelMap_AllocPixels(pixmap)){
		TWWWPixelMap_Finalize(pixmap);
		goto error_exit;
	}
	img->fWidth = in_width; img->fHeight = in_height;
	if (img->fFrames == 0)
		img->fFrames = 1;
	TWWWImage_Unlock(self);
	return slim_true;
error_exit:
	TWWWImage_Unlock(self);
	return slim_false;
}

SLIM_API slim_bool
TWWWImage_AppendFrame(TWWWImage self, slim_int in_src_type, slim_int in_frame)
{
	return TWWWImage_AppendFrame2(self, slim_decoder_src_type_to(in_src_type), in_frame);
}

slim_bool
TWWWImage_AppendFrame2(TWWWImage self, slim_int in_pixmap_type, slim_int in_frame)
{
	iTWWWImage *img;
	TWWWPixelMap *pixmap;

	img = TWWWImage_Lock(self);
	SLIM_ASSERT(img->fFrames > 0);
	SLIM_ASSERT(in_frame <= img->fFrames);
	if (in_frame > img->fFrames) {
		goto error_exit;
	} else if (in_frame == img->fFrames) {
		if (img->fFrames == 1){
			SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_PIXELMAP);
			img->fPixelMapArray = slim_vhandle_alloc(sizeof(TWWWPixelMap));
			SLIM_FROM_POP();
			if (img->fPixelMapArray == slim_nil)
				goto error_exit;
		}else{
			/* note that img->fFrames is not yet incremented */
			if (!slim_vhandle_realloc(img->fPixelMapArray, sizeof(TWWWPixelMap) * img->fFrames))
				goto error_exit;
		}
	}
	pixmap = (TWWWPixelMap *)slim_vhandle_lock(img->fPixelMapArray) + in_frame - 1;
	SLIM_ASSERT(in_frame == img->fFrames || pixmap->fPixelMapFlag == SLIM_WWWPIXMAP_FLAG_NODATA);
	TWWWPixelMap_Initialize(pixmap, img->fClass->fPixelMapClassPool);
	TWWWPixelMap_SetType(pixmap, in_pixmap_type);
	TWWWPixelMap_SetSize(pixmap, img->fWidth, img->fHeight);
	if (!TWWWPixelMap_AllocPixels(pixmap)){
		TWWWPixelMap_Finalize(pixmap);
		slim_vhandle_unlock(img->fPixelMapArray);
		goto error_exit;
	}
	slim_vhandle_unlock(img->fPixelMapArray);
	if (in_frame == img->fFrames)
		img->fFrames++;
	TWWWImage_Unlock(self);
	return slim_true;
error_exit:
	TWWWImage_Unlock(self);
	return slim_false;
}

SLIM_API TWWWPixelMap *
TWWWImage_LockPixelMap(TWWWImage self, slim_int in_frame)
{
	iTWWWImage *img;
	TWWWPixelMap *pixmap;

	img = TWWWImage_Lock(self);
	SLIM_ASSERT(SLIM_IF_THEN(in_frame >= 0, in_frame < img->fFrames));
	if (in_frame <= 0 || img->fFrames == 1){
		pixmap = &img->fPixelMap0;
	}else{
		pixmap = (TWWWPixelMap *)slim_vhandle_lock(img->fPixelMapArray) + in_frame - 1;
	}
	return pixmap;
}

SLIM_API void
TWWWImage_UnlockPixelMap(TWWWImage self, slim_int in_frame)
{
	iTWWWImage *img;

	img = TWWWImage_Locate(self);
	SLIM_ASSERT(SLIM_IF_THEN(in_frame >= 0, in_frame < img->fFrames));
	if (!(in_frame <= 0 || img->fFrames == 1))
		slim_vhandle_unlock(img->fPixelMapArray);
	TWWWImage_Unlocate(self);
	TWWWImage_Unlock(self);
}

void
TWWWImage_CopyFrame(TWWWImage self, slim_int in_src_frame, slim_int in_dest_frame)
{
	TWWWPixelMap *src, *dest;

	src = TWWWImage_LockPixelMap(self, in_src_frame);
	dest = TWWWImage_LockPixelMap(self, in_dest_frame);
	TWWWPixelMap_CopyAllToSameType(src, dest);
	TWWWImage_UnlockPixelMap(self, in_dest_frame);
	TWWWImage_UnlockPixelMap(self, in_src_frame);
}

SLIM_API void
TWWWImage_TidyFrame(TWWWImage self, slim_int in_frame)
{
	iTWWWImage *img;
	TWWWPixelMap *pixmap;

	img = TWWWImage_Locate(self);
	SLIM_ASSERT(SLIM_IF_THEN(in_frame >= 0, in_frame < img->fFrames));
	if (in_frame <= 0 || img->fFrames == 1){
		pixmap = &img->fPixelMap0;
		TWWWPixelMap_Finalize(pixmap);
	}else{
		pixmap = (TWWWPixelMap *)slim_vhandle_locate(img->fPixelMapArray) + in_frame - 1;
		TWWWPixelMap_Finalize(pixmap);
		slim_vhandle_unlocate(img->fPixelMapArray);
	}
	TWWWImage_Unlocate(self);
}

SLIM_API slim_bool
TWWWImage_Optimize(TWWWImage self)
{
	iTWWWImage *img;
	slim_int i;
	TWWWPixelMap *pixel;
	slim_bool b;

	b = slim_true;
	img = TWWWImage_Lock(self);
	for(i = 0; i < img->fFrames; i++) {
		pixel = TWWWImage_LockPixelMap(self, i);
		if (pixel->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED) {
			if (!TWWWPixelMap_Optimize(pixel, img->fClass->fPixelMapTypeTo[pixel->fPixelMapType].fNativePixelMapType))
				b = slim_false;
		}
		TWWWImage_UnlockPixelMap(self, i);
	}
	TWWWImage_Unlock(self);
	return b;
}

TWWWImage
TWWWImage_NewTiledImage(TWWWImage self, slim_int in_w, slim_int in_h)
{
	iTWWWImage *src_img;
	TWWWImageClass *classe;
	TWWWImage image;
	slim_int ww, hh, w, h, pixmap_type, rowbytes, x, y, rowbytes_s, bytes;
	TWWWPixelMap *src_pixmap, *dst_pixmap;
	slim_byte *src_p, *dst_p, *src_mask, *dst_mask;

	SLIM_ASSERT(in_w != 0 && in_h != 0);
	src_img = TWWWImage_Locate(self);
	classe = src_img->fClass;
	ww = src_img->fWidth;
	hh = src_img->fHeight;
	w = SLIM_ROUNDUP(in_w, ww);
	h = SLIM_ROUNDUP(in_h, hh);
	src_pixmap = TWWWImage_LockPixelMap(self, src_img->fCurFrame);
	pixmap_type = src_pixmap->fPixelMapType;
	TWWWImage_UnlockPixelMap(self, src_img->fCurFrame);
	TWWWImage_Unlocate(self);
	image = WWWImage_New(classe);
	if (image == slim_nil)
		return slim_nil;
	if (!TWWWImage_AppendFirstFrame2(image, pixmap_type, w, h)){
		TWWWImage_Delete(image);
		return slim_nil;
	}
	src_img = TWWWImage_Lock(self);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/* In certain cases a background image which is actually marked as WAITFORDECODING so not decoded
	   is sent to be used as source - which leads to a crash in the memory copy operation later on */
	if (src_img->fCurFrame >= 0)
	{
#endif
	src_pixmap = TWWWImage_LockPixelMap(self, src_img->fCurFrame);
	dst_pixmap = TWWWImage_LockPixelMap(image, 0);
	dst_pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	if (src_pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED)
		dst_pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
	dst_pixmap->fValidLines = dst_pixmap->fHeight;
	src_p = TWWWPixelMap_LockPixel(src_pixmap, (void **)&src_mask, slim_nil);
	dst_p = TWWWPixelMap_LockPixel(dst_pixmap, (void **)&dst_mask, slim_nil);
	bytes = TWWWPixelMap_BytesPerPixel(src_pixmap);
	rowbytes_s = SLIM_ROUNDUP_P2(ww * bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);
	rowbytes = SLIM_ROUNDUP_P2(w * bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);
	for (y = 0; y < hh; y++){
		for (x = 0; x < w; x += ww){
			slim_memcpy(dst_p + x * bytes + y * rowbytes, src_p + y * rowbytes_s, ww * bytes);
		}
	}
	for (y = 0; y < h; y += hh){
		slim_memcpy(dst_p + y * rowbytes, dst_p, rowbytes * hh);
	}
	if (src_mask && dst_mask){
		rowbytes_s = SLIM_ROUNDUP_P2(ww, SLIM_WWWPIXMAP_MASKLINEALIGN);
		rowbytes = SLIM_ROUNDUP_P2(w, SLIM_WWWPIXMAP_MASKLINEALIGN);
		for (y = 0; y < hh; y++){
			for (x = 0; x < w; x += ww){
				slim_memcpy(dst_mask + x + y * rowbytes, src_mask + y * rowbytes_s, ww);
			}
		}
		for (y = 0; y < h; y += hh){
			slim_memcpy(dst_mask + y * rowbytes, dst_mask, rowbytes * hh);
		}
	}
	TWWWPixelMap_UnlockPixel(dst_pixmap);
	TWWWPixelMap_UnlockPixel(src_pixmap);
	if (!TWWWPixelMap_Optimize(dst_pixmap, classe->fPixelMapTypeTo[pixmap_type].fNativePixelMapType)) {
		TWWWImage_UnlockPixelMap(image, 0);
		TWWWImage_UnlockPixelMap(self, src_img->fCurFrame);
		TWWWImage_Unlock(self);
		TWWWImage_Delete(image);
		return slim_nil;
	}
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	}
	else
	{
		TWWWImage_UnlockPixelMap(image, 0);
		TWWWImage_UnlockPixelMap(self, src_img->fCurFrame);
		TWWWImage_Unlock(self);
		TWWWImage_Delete(image);
		return slim_nil;
	}
#endif
	TWWWImage_UnlockPixelMap(image, 0);
	TWWWImage_UnlockPixelMap(self, src_img->fCurFrame);
	TWWWImage_Unlock(self);
	return image;
}

SLIM_API void
TWWWImage_Reset(TWWWImage self)
{
	iTWWWImage *img = TWWWImage_Lock(self);
	slim_int i;

	for (i = 0; i < img->fFrames; i++) {
		TWWWImage_TidyFrame(self, i);
	}
	if (img->fPixelMapArray) {
		slim_vhandle_free(img->fPixelMapArray);
	}

	img->fFlag = SLIM_FLAG_NONE;
	img->fFrames = 0;
	img->fLoops = -1;	/* unkown loop count */
	img->fCurFrame = -1;
	img->fCurLoop = 0;
	img->fPixelMapArray = slim_nil;
	TWWWImage_Unlock(self);
}

slim_int
TWWWImage_DecodedFrames(TWWWImage self)
{
	slim_int i, frames, decoded;
	TWWWPixelMap *pixmap;

	decoded = 0;
	frames = TWWWImage_Frames(self);
	for(i = 0; i < frames; i++) {
		pixmap = TWWWImage_LockPixelMap(self, i);
		if (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED)
			decoded++;
		TWWWImage_UnlockPixelMap(self, i);
	}
	return decoded;
}
