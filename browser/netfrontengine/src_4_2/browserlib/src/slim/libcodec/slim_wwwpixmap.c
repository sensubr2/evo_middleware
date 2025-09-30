/*
	slim_wwwpixmap.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

static TWWWPixelMapClass *
WWWPixelMap_FindClass(TWWWPixelMapClassPool *in_pool, slim_int in_type)
{
	switch (in_type) {
	case SLIM_WWWPIXMAP_ARGB32:
		return &in_pool->fPixelMapClassARGB32;
	case SLIM_WWWPIXMAP_RGB32:
		return &in_pool->fPixelMapClassRGB32;
	case SLIM_WWWPIXMAP_RGB32MASK:
		return &in_pool->fPixelMapClassRGB32MASK;
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
	case SLIM_WWWPIXMAP_RGB16MASK:
		return &in_pool->fPixelMapClassRGB16MASK;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		return &in_pool->fPixelMapClassRGB16MASK_RE;
	case SLIM_WWWPIXMAP_ARGB16:
		return &in_pool->fPixelMapClassARGB16;
	case SLIM_WWWPIXMAP_RGB16:
		return &in_pool->fPixelMapClassRGB16;
	case SLIM_WWWPIXMAP_RGB16_RE:
		return &in_pool->fPixelMapClassRGB16_RE;
	case SLIM_WWWPIXMAP_RGAB16:
		return &in_pool->fPixelMapClassRGAB16;
		
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	case SLIM_WWWPIXMAP_ARGB12:
		return &in_pool->fPixelMapClassARGB12;
#endif

	case SLIM_WWWPIXMAP_RGB12MASK:
		return &in_pool->fPixelMapClassRGB12MASK;
	case SLIM_WWWPIXMAP_RGB12:
		return &in_pool->fPixelMapClassRGB12;
#endif
#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
	case SLIM_WWWPIXMAP_RGB8MASK:
		return &in_pool->fPixelMapClassRGB8MASK;
	case SLIM_WWWPIXMAP_RGB8:
		return &in_pool->fPixelMapClassRGB8;
	case SLIM_WWWPIXMAP_CLUTINDEX:
		return &in_pool->fPixelMapClassCLUTINDEX;
		break;
	case SLIM_WWWPIXMAP_INDEX8:
		return &in_pool->fPixelMapClassINDEX8;
		break;
#endif
#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		return &in_pool->fPixelMapClassSPECIAL32MASK;
	case SLIM_WWWPIXMAP_SPECIAL32:
		return &in_pool->fPixelMapClassSPECIAL32;
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
		return &in_pool->fPixelMapClassSPECIAL16MASK;
	case SLIM_WWWPIXMAP_SPECIAL16:
		return &in_pool->fPixelMapClassSPECIAL16;
#endif
#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
	case SLIM_WWWPIXMAP_SPECIAL8MASK:
		return &in_pool->fPixelMapClassSPECIAL8MASK;
	case SLIM_WWWPIXMAP_SPECIAL8:
		return &in_pool->fPixelMapClassSPECIAL8;
#endif
#endif
	default:
		return &in_pool->fPixelMapClassARGB32;	/* Ugh!: */
	}
}

static void
WWWPixelMap_Global_Init(TWWWPixelMapClassGlobal *in_class_global)
{
	in_class_global->fDetermineResizeAlgorithmProc = slim_nil;
}

/* TWWWPixelMap API */

SLIM_API void
WWWPixelMap_Initialize(TWWWPixelMapClassPool *in_pool)
{
	WWWPixelMap_Global_Init(&in_pool->fPixelMapClassGlobal);
	WWWPixelMap_ARGB32_Init(&in_pool->fPixelMapClassARGB32);
	WWWPixelMap_RGB32_Init(&in_pool->fPixelMapClassRGB32);
	WWWPixelMap_RGB32MASK_Init(&in_pool->fPixelMapClassRGB32MASK);
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
	WWWPixelMap_RGB16MASK_Init(&in_pool->fPixelMapClassRGB16MASK);
	WWWPixelMap_RGB16MASK_RE_Init(&in_pool->fPixelMapClassRGB16MASK_RE);
	WWWPixelMap_ARGB16_Init(&in_pool->fPixelMapClassARGB16);
	WWWPixelMap_RGB16_Init(&in_pool->fPixelMapClassRGB16);
	WWWPixelMap_RGB16_RE_Init(&in_pool->fPixelMapClassRGB16_RE);
	WWWPixelMap_RGAB16_Init(&in_pool->fPixelMapClassRGAB16);
	
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	WWWPixelMap_ARGB12_Init(&in_pool->fPixelMapClassARGB12);
#endif
	
	WWWPixelMap_RGB12MASK_Init(&in_pool->fPixelMapClassRGB12MASK);
	WWWPixelMap_RGB12_Init(&in_pool->fPixelMapClassRGB12);
#endif
#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
	WWWPixelMap_RGB8MASK_Init(&in_pool->fPixelMapClassRGB8MASK);
	WWWPixelMap_RGB8_Init(&in_pool->fPixelMapClassRGB8);
	WWWPixelMap_CLUTINDEX_Init(&in_pool->fPixelMapClassCLUTINDEX);
	WWWPixelMap_INDEX8_Init(&in_pool->fPixelMapClassINDEX8);
#endif
#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
	WWWPixelMap_SPECIAL32MASK_Init(&in_pool->fPixelMapClassSPECIAL32MASK);
	WWWPixelMap_SPECIAL32_Init(&in_pool->fPixelMapClassSPECIAL32);
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
	WWWPixelMap_SPECIAL16MASK_Init(&in_pool->fPixelMapClassSPECIAL16MASK);
	WWWPixelMap_SPECIAL16_Init(&in_pool->fPixelMapClassSPECIAL16);
#endif
#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
	WWWPixelMap_SPECIAL8MASK_Init(&in_pool->fPixelMapClassSPECIAL8MASK);
	WWWPixelMap_SPECIAL8_Init(&in_pool->fPixelMapClassSPECIAL8);
#endif
#endif
}

SLIM_API void
WWWPixelMap_Finalize(TWWWPixelMapClassPool *in_pool)
{
}

SLIM_API void
WWWPixelMap_SetDetermineResizeAlgorithmProc(TWWWPixelMapClassPool *in_pool, WWWPixelMap_DetermineResizeAlgorithmProc in_proc)
{
	in_pool->fPixelMapClassGlobal.fDetermineResizeAlgorithmProc = in_proc;
}

SLIM_API void
TWWWPixelMap_Initialize(TWWWPixelMap *self, TWWWPixelMapClassPool *in_pool)
{
	self->fPixelMapClassPool = in_pool;
	self->fPixelMapType = SLIM_WWWPIXMAP_TYPE_UNKNOWN;
	self->fPaletteType = SLIM_WWWPIXMAP_TYPE_UNKNOWN;
	self->fPixelMapFlag = SLIM_WWWPIXMAP_FLAG_NODATA;
	self->fValidLines = 0;
	self->fDirtyLines = 0;
	self->fDelayTime = -1;
}

SLIM_API void
TWWWPixelMap_Finalize(TWWWPixelMap *self)
{
	TWWWPixelMap_FreePixels(self);
}

SLIM_API void
TWWWPixelMap_SetType(TWWWPixelMap *self, slim_int in_type)
{
	self->fPixelMapType = in_type;
	self->fPixelMapClass = WWWPixelMap_FindClass(self->fPixelMapClassPool, in_type);
#if 0	/* Ugh! */
	SLIM_ASSERT(self->fPixelMapClass->fPixelMapType == self->fPixelMapType);
#endif
	switch(in_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_SPECIAL32:
	case SLIM_WWWPIXMAP_SPECIAL16:
	case SLIM_WWWPIXMAP_SPECIAL8:
		self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		break;
	}
}

void
TWWWPixelMap_ChangeType(TWWWPixelMap *self, slim_int in_type)
{
	self->fPixelMapType = in_type;
	self->fPixelMapClass = WWWPixelMap_FindClass(self->fPixelMapClassPool, in_type);
	SLIM_ASSERT(self->fPixelMapClass->fPixelMapType == self->fPixelMapType);
	self->fRowBytes = SLIM_ROUNDUP_P2(self->fWidth * TWWWPixelMap_BytesPerPixel(self), SLIM_WWWPIXMAP_SCANLINEALIGN);
}

SLIM_API void
TWWWPixelMap_SetPaletteType(TWWWPixelMap *self, slim_int in_palette_type)
{
	self->fPaletteType = in_palette_type;
	switch(in_palette_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB8:
		self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		break;
	}
}

SLIM_API void
TWWWPixelMap_SetSize(TWWWPixelMap *self, slim_int in_width, slim_int in_height)
{
	slim_int bytes;

	SLIM_ASSERT(self->fPixelMapType != SLIM_WWWPIXMAP_TYPE_UNKNOWN);

	bytes = TWWWPixelMap_BytesPerPixel(self);
	self->fWidth = in_width;
	self->fHeight = in_height;
	self->fRowBytes = SLIM_ROUNDUP_P2(self->fWidth * bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);
	self->fMaskRowBytes = SLIM_ROUNDUP_P2(self->fWidth * 1, SLIM_WWWPIXMAP_MASKLINEALIGN);
}

SLIM_API slim_bool
TWWWPixelMap_AllocPixels(TWWWPixelMap *self)
{
	slim_int pixel_len, mask_len;

	SLIM_ASSERT(self->fPixelMapType != SLIM_WWWPIXMAP_TYPE_UNKNOWN);
	SLIM_ASSERT((self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DATAMASK) == SLIM_WWWPIXMAP_FLAG_NODATA);

	pixel_len = self->fRowBytes * self->fHeight;

	mask_len = 0;
	switch (self->fPixelMapType){
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_RGB8MASK:
	case SLIM_WWWPIXMAP_RGB8MASK_PAL216:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
	case SLIM_WWWPIXMAP_SPECIAL8MASK:
		mask_len = self->fMaskRowBytes * self->fHeight;
		break;
	}

	SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_PIXELMAP);

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#ifdef STB_EXT_PIXMAP
	self->u.Handle.fPixel = SLIM_WWWPIXMAP_HANDLE_ALLOC(pixel_len, self->fHeight, self->fWidth);
#else
	self->u.Handle.fPixel = SLIM_WWWPIXMAP_HANDLE_ALLOC(pixel_len);
#endif
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	SLIM_FROM_POP();
	if (self->u.Handle.fPixel == slim_nil)
		return slim_false;
	if (mask_len > 0){
		SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_PIXELMAP);

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#ifdef STB_EXT_PIXMAP
		self->u.Handle.fMask = SLIM_WWWPIXMAP_HANDLE_ALLOC(mask_len, self->fHeight, self->fWidth);
#else
		self->u.Handle.fMask = SLIM_WWWPIXMAP_HANDLE_ALLOC(mask_len);
#endif
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		SLIM_FROM_POP();
		if (self->u.Handle.fMask == slim_nil){

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
			slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
			SLIM_WWWPIXMAP_HANDLE_FREE(self->u.Handle.fPixel);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
			slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

			return slim_false;
		}
	}else{
		self->u.Handle.fMask = slim_nil;
	}
	self->u.Handle.fPalette = slim_nil;
#ifdef STB_PATCHES_114 /*STB_PATCHES_114_1*/

#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	self->fPixelMapFlag = (self->fPixelMapFlag & ~SLIM_WWWPIXMAP_FLAG_DATAMASK) | SLIM_WWWPIXMAP_FLAG_HANDLE| SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
#else
	self->fPixelMapFlag = (self->fPixelMapFlag & ~SLIM_WWWPIXMAP_FLAG_DATAMASK) | SLIM_WWWPIXMAP_FLAG_HANDLE;
#endif

#else /* !STB_PATCHES_114*/
	self->fPixelMapFlag = (self->fPixelMapFlag & ~SLIM_WWWPIXMAP_FLAG_DATAMASK) | SLIM_WWWPIXMAP_FLAG_HANDLE;
#endif /* end of STB_PATCHES_114 */
	return slim_true;
}

SLIM_API void
TWWWPixelMap_FreePixels(TWWWPixelMap *self)
{
	TWWWPixelMapClassPool *pool = self->fPixelMapClassPool;

	if ((self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DATAMASK) == SLIM_WWWPIXMAP_FLAG_HANDLE){
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		if (self->u.Handle.fPixel)
			SLIM_WWWPIXMAP_HANDLE_FREE(self->u.Handle.fPixel);
		if (self->u.Handle.fMask)
			SLIM_WWWPIXMAP_HANDLE_FREE(self->u.Handle.fMask);
		if (self->u.Handle.fPalette)
			SLIM_WWWPIXMAP_HANDLE_FREE(self->u.Handle.fPalette);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	}
	TWWWPixelMap_Initialize(self, pool);
}

SLIM_API void
TWWWPixelMap_SetStaticPixels(TWWWPixelMap *self, void *in_pixel, void *in_mask, void *in_palette)
{
	self->u.Static.fPixel = in_pixel;
	self->u.Static.fMask = in_mask;
	self->u.Static.fPalette = in_palette;
	self->fPixelMapFlag = (self->fPixelMapFlag & ~SLIM_WWWPIXMAP_FLAG_DATAMASK) | SLIM_WWWPIXMAP_FLAG_STATIC;
	self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	self->fValidLines = self->fHeight;
}

SLIM_API void
TWWWPixelMap_SetExternalizedPixels(TWWWPixelMap *self, slim_opaque in_userdata,
								   slim_wwwpixmap_externalized_lockunlock_pixel_proc in_lockunlock_pixel_proc)
{
	SLIM_ASSERT(in_lockunlock_pixel_proc != slim_nil);

	self->u.Externalized.fUserData = in_userdata;
	self->u.Externalized.fLockUnlockPixelProc = in_lockunlock_pixel_proc;
	self->fPixelMapFlag = (self->fPixelMapFlag & ~SLIM_WWWPIXMAP_FLAG_DATAMASK) | 	SLIM_WWWPIXMAP_FLAG_EXTERNALIZED;
	self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	self->fValidLines = self->fHeight;
}

SLIM_API void *
TWWWPixelMap_LockPixel(TWWWPixelMap *self, void **out_mask, void **out_palette)
{
	void *pixel, *mask, *palette;
	pixel = slim_nil; mask = slim_nil; palette = slim_nil;

	switch ((self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DATAMASK)) {
	case SLIM_WWWPIXMAP_FLAG_HANDLE:
		pixel = SLIM_WWWPIXMAP_HANDLE_LOCK(self->u.Handle.fPixel);
		if (self->u.Handle.fMask)
			mask = SLIM_WWWPIXMAP_HANDLE_LOCK(self->u.Handle.fMask);
		if (self->u.Handle.fPalette)
			palette = SLIM_WWWPIXMAP_HANDLE_LOCK(self->u.Handle.fPalette);
		break;
	case SLIM_WWWPIXMAP_FLAG_STATIC:
		pixel = self->u.Static.fPixel;
		mask = self->u.Static.fMask;
		palette = self->u.Static.fPalette;
		break;
	case SLIM_WWWPIXMAP_FLAG_EXTERNALIZED:
		if (self->u.Externalized.fLockUnlockPixelProc)
			pixel = (*self->u.Externalized.fLockUnlockPixelProc)(self->u.Externalized.fUserData, &mask, &palette, slim_true);
		SLIM_ASSERT(pixel != slim_nil);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (out_mask)
		*out_mask = mask;
	if (out_palette)
		*out_palette = palette;
	return pixel;
}

SLIM_API void
TWWWPixelMap_UnlockPixel(TWWWPixelMap *self)
{
	switch ((self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DATAMASK)) {
	case SLIM_WWWPIXMAP_FLAG_HANDLE:
		SLIM_WWWPIXMAP_HANDLE_UNLOCK(self->u.Handle.fPixel);
		if (self->u.Handle.fMask)
			SLIM_WWWPIXMAP_HANDLE_UNLOCK(self->u.Handle.fMask);
		if (self->u.Handle.fPalette)
			SLIM_WWWPIXMAP_HANDLE_UNLOCK(self->u.Handle.fPalette);
		break;
	case SLIM_WWWPIXMAP_FLAG_EXTERNALIZED:
		if (self->u.Externalized.fLockUnlockPixelProc)
			(*self->u.Externalized.fLockUnlockPixelProc)(self->u.Externalized.fUserData, slim_nil, slim_nil, slim_false);
		break;
	case SLIM_WWWPIXMAP_FLAG_STATIC:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_int
TWWWPixelMap_DetermineResizeAlgorithm(TWWWPixelMap *self, slim_int in_resize_width, slim_int in_resize_height)
{
	TWWWPixelMapClassGlobal *global;

	global = &self->fPixelMapClassPool->fPixelMapClassGlobal;
	if (global->fDetermineResizeAlgorithmProc) {
		return global->fDetermineResizeAlgorithmProc(self, in_resize_width, in_resize_height);
	} else {
		return SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR;
	}
}

SLIM_API slim_bool
TWWWPixelMap_Resize(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TWWWPixelMap *out_pixmap)
{
	TRect r;

	TRect_SetXYWH(&r, 0, 0, in_width, in_height);
	return TWWWPixelMap_ResizePartial(self, in_width, in_height, &r, out_pixmap);
}

void
TWWWPixelMap_FillRectTransp(TWWWPixelMap *self, TRect *in_r)
{
	if (self->fPixelMapClass->fFillRectTranspProc) {
		(*self->fPixelMapClass->fFillRectTranspProc)(self, in_r);
	} else {
		SLIM_ASSERT(slim_false);
	}
}

void
TWWWPixelMap_FillRect(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	if (self->fPixelMapClass->fFillRectProc) {
		(*self->fPixelMapClass->fFillRectProc)(self, in_r, in_color);
	} else {
		SLIM_ASSERT(slim_false);
	}
}

void
TWWWPixelMap_CopyAllToSameType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap)
{
	void *dest_pixel, *src_pixel, *dest_mask, *src_mask;
	slim_int pixel_len, mask_len;

	SLIM_ASSERT(self->fWidth == out_pixmap->fWidth && self->fHeight == out_pixmap->fHeight);

#ifdef SLIM_CONFIG_DEBUG
	/* Ugh!: ARGB32 <-> RGB32 in CopyFrame */
	if ((self->fPixelMapType       != SLIM_WWWPIXMAP_ARGB32 && self->fPixelMapType       != SLIM_WWWPIXMAP_RGB32) ||
		(out_pixmap->fPixelMapType != SLIM_WWWPIXMAP_ARGB32 && out_pixmap->fPixelMapType != SLIM_WWWPIXMAP_RGB32))
		SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
#endif

	src_pixel = TWWWPixelMap_LockPixel(self, &src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, &dest_mask, slim_nil);
	pixel_len = self->fRowBytes * self->fHeight;
	slim_memcpy(dest_pixel, src_pixel, pixel_len);
	switch (self->fPixelMapType){
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_RGB8MASK:
	case SLIM_WWWPIXMAP_RGB8MASK_PAL216:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
	case SLIM_WWWPIXMAP_SPECIAL8MASK:
		mask_len = self->fMaskRowBytes * self->fHeight;
		slim_memcpy(dest_mask, src_mask, mask_len);
		break;
	}

	out_pixmap->fValidLines = self->fHeight;
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

SLIM_API void
TWWWPixelMap_CopyPartialToSameType(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
								   TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *dest_mask, *src_mask;
	slim_int bytes, y, pixel_line_len, mask_line_len;
	slim_int src_pixel_rowbytes, dest_pixel_rowbytes, src_mask_rowbytes, dest_mask_rowbytes;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
	SLIM_ASSERT(in_src_x >= 0 && in_src_y >= 0);
	SLIM_ASSERT(in_src_x + out_pixmap->fWidth <= self->fWidth);
	SLIM_ASSERT(in_src_y + out_pixmap->fHeight <= self->fHeight);

	bytes = TWWWPixelMap_BytesPerPixel(self);
	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
#ifdef STB_PATCHES_155
	if ( (slim_nil == src_pixel) || (slim_nil == dest_pixel) ) {
		TWWWPixelMap_UnlockPixel(out_pixmap);
		TWWWPixelMap_UnlockPixel(self);
		return;
	}
#endif
	src_pixel_rowbytes = self->fRowBytes;
	dest_pixel_rowbytes = out_pixmap->fRowBytes;
	src_pixel += in_src_y * src_pixel_rowbytes + in_src_x * bytes;
	pixel_line_len = out_pixmap->fWidth * bytes;
	for (y = 0; y < out_pixmap->fHeight; y++) {
		slim_memcpy(dest_pixel, src_pixel, pixel_line_len);
		src_pixel += src_pixel_rowbytes;
		dest_pixel += dest_pixel_rowbytes;
	}

	switch (self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_RGB8MASK:
	case SLIM_WWWPIXMAP_RGB8MASK_PAL216:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
	case SLIM_WWWPIXMAP_SPECIAL8MASK:
		src_mask_rowbytes = self->fMaskRowBytes;
		dest_mask_rowbytes = out_pixmap->fMaskRowBytes;
		src_mask += in_src_y * src_mask_rowbytes + in_src_x * 1;
		mask_line_len = out_pixmap->fWidth * 1;
		for (y = 0; y < out_pixmap->fHeight; y++) {
			slim_memcpy(dest_mask, src_mask, mask_line_len);
			src_mask += src_mask_rowbytes;
			dest_mask += dest_mask_rowbytes;
		}
		break;
	}
	out_pixmap->fValidLines = out_pixmap->fHeight;
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

SLIM_API slim_bool
TWWWPixelMap_ResizePartial(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
						   TWWWPixelMap *out_pixmap)
{
	slim_int y0, y1, y2;
	slim_int off_y;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
	SLIM_ASSERT(in_dest_r->fX >= 0 && in_dest_r->fY >= 0);
	SLIM_ASSERT(in_dest_r->fX + in_dest_r->fWidth <= in_width);
	SLIM_ASSERT(in_dest_r->fY + in_dest_r->fHeight <= in_height);

	if (self->fPixelMapClass->fResizeProc) {
		if (!(*self->fPixelMapClass->fResizeProc)(self, in_width, in_height, in_dest_r, out_pixmap))
			return slim_false;
	} else {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	off_y = self->fHeight / 2;
	y0 = self->fValidLines;
	y1 = self->fDirtyLineStart;
	y2 = y1 + self->fDirtyLines;
	y0 = (y0 * in_height - off_y) / self->fHeight + ((y0 * in_height - off_y) % self->fHeight == 0 ? 0 : 1);
	y1 = (y1 * in_height - off_y) / self->fHeight + ((y1 * in_height - off_y) % self->fHeight == 0 ? 0 : 1);
	y2 = (y2 * in_height - off_y) / self->fHeight + ((y2 * in_height - off_y) % self->fHeight == 0 ? 0 : 1);
	y0 = SLIM_MAX(0, SLIM_MIN(in_dest_r->fHeight, y0 - in_dest_r->fY));
	y1 = SLIM_MAX(0, SLIM_MIN(in_dest_r->fHeight, y1 - in_dest_r->fY));
	y2 = SLIM_MAX(0, SLIM_MIN(in_dest_r->fHeight, y2 - in_dest_r->fY));
	out_pixmap->fValidLines = y0;
	out_pixmap->fDirtyLineStart = y1;
	out_pixmap->fDirtyLines = y2 - y1;

	SLIM_ASSERT(out_pixmap->fValidLines <= out_pixmap->fHeight);
	SLIM_ASSERT(SLIM_IF_THEN((self->fHeight == self->fValidLines), (out_pixmap->fValidLines == in_dest_r->fHeight)));
	
	out_pixmap->fPixelMapFlag |= self->fPixelMapFlag & (SLIM_WWWPIXMAP_FLAG_OPTIMIZED
		| SLIM_WWWPIXMAP_FLAG_ALLOPAQUE);
	return slim_true;
}

SLIM_API void
TWWWPixelMap_BitBltToSameType(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *inout_pixmap, TRect *in_dest_r)
{
	if (self->fPixelMapClass->fBitBltToSameTypeProc) {
		(*self->fPixelMapClass->fBitBltToSameTypeProc)(self, in_src_x, in_src_y,
			inout_pixmap, in_dest_r);
	} else {
		SLIM_ASSERT(slim_false);
	}
}

SLIM_API slim_bool
TWWWPixelMap_Optimize(TWWWPixelMap *self, slim_int in_to_type)
{
	TWWWPixelMapClass *classe;

	if (self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED)
		return slim_true;
	if (self->fPixelMapType != in_to_type) {
		classe = WWWPixelMap_FindClass(self->fPixelMapClassPool, in_to_type);
		if (classe->fOptimizeProc) {
			if (!(*classe->fOptimizeProc)(self, in_to_type))
				return slim_false;
		} else {
			SLIM_ASSERT(slim_false);
			return slim_false;
		}
	}
	self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
	return slim_true;
}

SLIM_API void
TWWWPixelMap_StretchBltToSameType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	SLIM_ASSERT(TRect_IsRectIn(in_dest_r, in_clip_r));
	SLIM_ASSERT(in_clip_r->fX + in_clip_r->fWidth <= out_pixmap->fWidth &&
		in_clip_r->fY + in_clip_r->fHeight <= out_pixmap->fHeight);

	if (self->fPixelMapClass->fStretchBltToSameTypeProc) {
		(*self->fPixelMapClass->fStretchBltToSameTypeProc)(self, out_pixmap, in_dest_r, in_clip_r);
	} else {
		SLIM_ASSERT(slim_false);
	}
}

SLIM_API void
TWWWPixelMap_CopyArea(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	TRect r, clip;

	TRect_SetXYWH(&clip, 0, 0, self->fWidth, self->fHeight);
	TRect_SetRect(&r, &clip);
	TRect_Offset(&r, -in_dx, -in_dy);
	TRect_IntersectRect(&r, &clip, &clip);
	TRect_IntersectRect(in_rect, &clip, &r);

	if (self->fPixelMapClass->fCopyAreaProc) {
		(*self->fPixelMapClass->fCopyAreaProc)(self, &r, in_dx, in_dy);
	} else {
		SLIM_ASSERT(slim_false);
	}
}

SLIM_API slim_bool
TWWWPixelMap_InitializePixelMap(TWWWPixelMap *self, slim_int in_to_type,
	slim_int in_to_width, slim_int in_to_height, TWWWPixelMap *in_org_pixmap)
{
	slim_bool b;

	TWWWPixelMap_Initialize(self, in_org_pixmap->fPixelMapClassPool);
	TWWWPixelMap_SetType(self, in_org_pixmap->fPixelMapType);
	if (in_org_pixmap->fWidth == in_to_width && in_org_pixmap->fHeight == in_to_height) {
			TWWWPixelMap_SetSize(self, in_to_width, in_to_height);
		b = TWWWPixelMap_AllocPixels(self);
		if (b) {
			TWWWPixelMap_CopyAllToSameType(in_org_pixmap, self);
			self->fValidLines = in_org_pixmap->fValidLines;
			self->fDirtyLineStart = in_org_pixmap->fDirtyLineStart;
			self->fDirtyLines = in_org_pixmap->fDirtyLines;
		}
	} else {
		b = TWWWPixelMap_Resize(in_org_pixmap, in_to_width, in_to_height, self);
	}
	if (b) {
		self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
		if (in_org_pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED)
			self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
		b = TWWWPixelMap_Optimize(self, in_to_type);
	}
	if (!b)
		TWWWPixelMap_Finalize(self);
	return b;
}

SLIM_API slim_bool
TWWWPixelMap_InitializePartialPixelMap(TWWWPixelMap *self, slim_int in_to_type,
	slim_int in_to_width, slim_int in_to_height, TRect *in_dest_r, TWWWPixelMap *in_org_pixmap)
{
	slim_bool b;

	TWWWPixelMap_Initialize(self, in_org_pixmap->fPixelMapClassPool);
	TWWWPixelMap_SetType(self, in_org_pixmap->fPixelMapType);
	if (in_org_pixmap->fWidth == in_to_width && in_org_pixmap->fHeight == in_to_height) {
			TWWWPixelMap_SetSize(self, in_dest_r->fWidth, in_dest_r->fHeight);
		b = TWWWPixelMap_AllocPixels(self);
		if (b) {
			TWWWPixelMap_CopyPartialToSameType(in_org_pixmap, in_dest_r->fX, in_dest_r->fY, self);
			self->fValidLines = SLIM_MAX(0, SLIM_MIN(in_org_pixmap->fValidLines - in_dest_r->fY, in_dest_r->fHeight));
			self->fDirtyLineStart = SLIM_MAX(0, SLIM_MIN(in_org_pixmap->fDirtyLineStart - in_dest_r->fY, in_dest_r->fHeight));
			self->fDirtyLines = SLIM_MAX(0, SLIM_MIN(in_org_pixmap->fDirtyLineStart + in_org_pixmap->fDirtyLines - in_dest_r->fY, in_dest_r->fHeight)) - self->fDirtyLineStart;
		}
	} else {
		b = TWWWPixelMap_ResizePartial(in_org_pixmap, in_to_width, in_to_height, in_dest_r, self);
	}
	if (b) {
		self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
		if (in_org_pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED)
			self->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
		b = TWWWPixelMap_Optimize(self, in_to_type);
	}
	if (!b)
		TWWWPixelMap_Finalize(self);
	return b;
}


SLIM_API slim_bool
TWWWPixelMap_IsAllOpaque(TWWWPixelMap *self)
{
	return (self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_ALLOPAQUE) != SLIM_FLAG_NONE;
}

