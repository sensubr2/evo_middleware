/*
	slim_wwwpixmap_c8.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

/* RGB8MASK, RGB8 */

#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS

static void
TWWWPixelMap_FillRectTransp_RGB8MASK(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++) {
			pixel = pixel0 + y * rowbytes;
			mask = mask0 + y * maskrowbytes;
			for (x = 0; x < in_r->fWidth; x++) {
				*pixel++ = 0;
				*mask++ = SLIM_COLOR_ALPHA_TRANSPARENT;
			}
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++) {
			pixel = pixel0 + y * rowbytes;
			for (x = 0; x < in_r->fWidth; x++) {
				*pixel++ =  0;
			}
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_RGB8MASK(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++) {
			pixel = pixel0 + y * rowbytes;
			mask = mask0 + y * maskrowbytes;
			for (x = 0; x < in_r->fWidth; x++) {
				*pixel++ = (slim_byte)in_color;
				*mask++ = SLIM_COLOR_ALPHA_OPAQUE;
			}
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++) {
			pixel = pixel0 + y * rowbytes;
			for (x = 0; x < in_r->fWidth; x++) {
				*pixel++ = (slim_byte)in_color;
			}
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighbor_RGB8MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
											TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_mask, *pixel, *mask;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int off_x, off_y;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	off_x = self->fWidth / 2;
	off_y = self->fHeight / 2;
	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	dest_pixel -= in_dest_r->fX;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = (dest_y * self->fHeight + off_y) / in_height;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		pixel = src_pixel + src_y * self->fRowBytes;
		mask = src_mask + src_y * self->fMaskRowBytes;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = (dest_x * self->fWidth + off_x) / in_width;	/* Ugh!: divide by zero */
			*(dest_pixel + dest_x) = *(pixel + src_x);
			*dest_mask = *(mask + src_x);
			dest_mask++;
		}
		dest_pixel += SLIM_ROUNDUP_P2(in_dest_r->fWidth, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_Resize_RGB8MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
							 TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB8MASK(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

static slim_bool
TWWWPixelMap_Optimize_RGB8MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *mask, *pixels, *mask_p, *src_pixel, *src_mask,
		*src_palette, *dest_pixel, *dest_mask;
	slim_int n, x, y, valid_lines;
	TWWWPixelMap pixmap;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
#ifndef SLIM_CONFIG_COLOR_RGB
	SLIM_ASSERT(slim_false);
#endif

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_ARGB32:
		SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_PIXELMAP);
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#ifdef STB_EXT_PIXMAP
		self->u.Handle.fMask = SLIM_WWWPIXMAP_HANDLE_ALLOC(SLIM_ROUNDUP_P2(self->fWidth * 1, SLIM_WWWPIXMAP_MASKLINEALIGN) * self->fHeight, self->fHeight, self->fWidth);
#else
		self->u.Handle.fMask = SLIM_WWWPIXMAP_HANDLE_ALLOC(SLIM_ROUNDUP_P2(self->fWidth * 1, SLIM_WWWPIXMAP_MASKLINEALIGN) * self->fHeight);
#endif
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */		

		SLIM_FROM_POP();
		if (self->u.Handle.fMask == slim_nil)
			return slim_false;

		pixels = TWWWPixelMap_LockPixel(self, (void **)&mask, slim_nil);
		p = pixel = pixels;
		mask_p = mask;
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
				c = SLIM_PEEK_32_NE_AL(pixel);
				/* RRRG GGBB */
				*p = (slim_byte)(((c >> 16) & 0xe0) | ((c >> 11) & 0x1c) | ((c >> 6) & 0x03));
				*mask_p = (slim_byte)SLIM_COLOR_PEEK_ALPHA(c);
				pixel += 4;
				p++;
				mask_p += 1;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */		

		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_INDEX8:
		SLIM_ASSERT(self->fPaletteType == in_to_type);

		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, (void **)&src_palette);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, (void **)&dest_mask, slim_nil);
		for(y = 0; y < self->fHeight; y++) {
			for(x = 0; x < self->fWidth; x++) {
				*dest_pixel++ = *(src_palette + *src_pixel);
				src_pixel++;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB8MASK:
		case SLIM_WWWPIXMAP_SPECIAL8MASK:
			if (src_mask)
				slim_memcpy(dest_mask, src_mask, self->fMaskRowBytes * self->fHeight);
			break;
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_INDEX4:
		SLIM_ASSERT(self->fPaletteType == in_to_type);

		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, (void **)&src_palette);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, (void **)&dest_mask, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				if (x & 1) {
					*dest_pixel++ = *(src_palette + (*src_pixel & 0x0f));
					src_pixel++;
				} else {
					*dest_pixel++ = *(src_palette + ((*src_pixel & 0xf0) >> 4));
				}
			}
			if ((x & 1) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB8MASK:
		case SLIM_WWWPIXMAP_SPECIAL8MASK:
			if (src_mask)
				slim_memcpy(dest_mask, src_mask, self->fMaskRowBytes * self->fHeight);
			break;
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_INDEX2:
		SLIM_ASSERT(self->fPaletteType == in_to_type);

		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, (void **)&src_palette);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, (void **)&dest_mask, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				switch (x & 3) {
				case 0:
					*dest_pixel++ = *(src_palette + ((*src_pixel & 0xc0) >> 6));
					break;
				case 1:
					*dest_pixel++ = *(src_palette + ((*src_pixel & 0x30) >> 4));
					break;
				case 2:
					*dest_pixel++ = *(src_palette + ((*src_pixel & 0x0c) >> 2));
					break;
				case 3:
					*dest_pixel++ = *(src_palette + (*src_pixel & 0x03));
					src_pixel++;
					break;
				}
			}
			if ((x & 3) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB8MASK:
		case SLIM_WWWPIXMAP_SPECIAL8MASK:
			if (src_mask)
				slim_memcpy(dest_mask, src_mask, self->fMaskRowBytes * self->fHeight);
			break;
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_INDEX1:
		SLIM_ASSERT(self->fPaletteType == in_to_type);

		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, (void **)&src_palette);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, (void **)&dest_mask, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				*dest_pixel++ = *(src_palette + ((*src_pixel & (0x80 >> (x & 7))) ? 1 : 0));
				if ((x & 7) == 7)
					src_pixel++;
			}
			if ((x & 7) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB8MASK:
		case SLIM_WWWPIXMAP_SPECIAL8MASK:
			if (src_mask)
				slim_memcpy(dest_mask, src_mask, self->fMaskRowBytes * self->fHeight);
			break;
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static void
TWWWPixelMap_BitBltToSameType_RGB8MASK(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_p, *src_p, *src_m;
	slim_int x, y, src_rowbytes, src_maskbytes, dest_rowbytes;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB8MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB8) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8));
	SLIM_ASSERT(out_pixmap->fPixelMapClass->fBytesPerPixel == 1);

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x;
	src_mask += src_maskbytes * in_src_y + in_src_x;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX;
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		src_m = src_mask;
		dest_p = dest_pixel;
		for (x = 0; x < in_dest_r->fWidth; x++){
			if (SLIM_COLOR_ALPHA_IS_OPAQUE(*src_m))
				*dest_p = *src_p;
			src_p++;
			src_m++;
			dest_p++;
		}
		src_pixel += src_rowbytes;
		src_mask += src_maskbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToSameType_RGB8MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *src_p, *mask_p, *dest_p, color;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, mask;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB8MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB8) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8));
	SLIM_ASSERT(out_pixmap->fPixelMapClass->fBytesPerPixel == 1);

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 1;
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	for (dest_y = top; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_dest_r->fHeight;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		src_p = src_pixel + src_y * src_rowbytes;
		mask_p = src_mask + src_y * src_maskbytes;
		dest_p = dest_pixel;
		for (dest_x = left; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_dest_r->fWidth;	/* Ugh!: divide by zero */
			color = *(src_p + src_x);
			/* Ugh!: alpha blending */
			mask = *(mask_p + src_x);
			if (SLIM_COLOR_ALPHA_IS_OPAQUE(mask))
				*dest_p = color;
			dest_p++;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGB8MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB8MASK;
	in_class->fBytesPerPixel = 1;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB8MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB8MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB8MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB8MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB8MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB8MASK;
	in_class->fCopyAreaProc = slim_nil;
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighbor_RGB8(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
										TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_mask, *pixel;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int off_x, off_y;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	off_x = self->fWidth / 2;
	off_y = self->fHeight / 2;
	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	dest_pixel -= in_dest_r->fX;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = (dest_y * self->fHeight + off_y) / in_height;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		pixel = src_pixel + src_y * self->fRowBytes;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = (dest_x * self->fWidth + off_x) / in_width;	/* Ugh!: divide by zero */
			*(dest_pixel + dest_x) = *(pixel + src_x);
		}
		dest_pixel += SLIM_ROUNDUP_P2(in_dest_r->fWidth, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_Resize_RGB8(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
						 TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB8(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

void
TWWWPixelMap_BitBltToSameType_RGB8(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel;
	slim_int y, src_rowbytes, dest_rowbytes;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB8 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB8) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8));

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX;
	for (y = 0; y < in_dest_r->fHeight; y++){
		slim_memcpy(dest_pixel, src_pixel, in_dest_r->fWidth * 1);
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_Optimize_RGB8(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *pixels;
	slim_int n, x, y;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
#ifndef SLIM_CONFIG_COLOR_RGB
	SLIM_ASSERT(slim_false);
#endif

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB32:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		p = pixel = pixels;
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
				c = SLIM_PEEK_32_NE_AL(pixel);
				/* RRRG GGBB */
				*p = (slim_byte)(((c >> 16) & 0xe0) | ((c >> 11) & 0x1c) | ((c >> 6) & 0x03));
				pixel += 4;
				p++;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */		

		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB8MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

void
TWWWPixelMap_StretchBltToSameType_RGB8(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB8 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB8) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8));

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	for (dest_y = top; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_dest_r->fHeight;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		src_p = src_pixel + src_y * src_rowbytes;
		dest_p = dest_pixel;
		for (dest_x = left; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_dest_r->fWidth;	/* Ugh!: divide by zero */
			*dest_p++ = *(src_p + src_x);
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

void
TWWWPixelMap_CopyArea_RGB8(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	slim_byte *pixel, *src_pixel, *dest_pixel;
	slim_int rowbytes, y;

	pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	src_pixel = pixel + in_rect->fY * rowbytes + in_rect->fX;
	dest_pixel = src_pixel + in_dy * rowbytes + in_dx;
	if (dest_pixel < src_pixel) {
		for(y = 0; y < in_rect->fHeight; y++) {
			slim_memcpy(dest_pixel, src_pixel, in_rect->fWidth * 1);
			src_pixel += rowbytes;
			dest_pixel += rowbytes;
		}
	} else {
		src_pixel += in_rect->fHeight * rowbytes;
		dest_pixel += in_rect->fHeight * rowbytes;
		for(y = in_rect->fHeight - 1; y >= 0; y--) {
			src_pixel -= rowbytes;
			dest_pixel -= rowbytes;
			slim_memmove(dest_pixel, src_pixel, in_rect->fWidth * 1);
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGB8_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB8;
	in_class->fBytesPerPixel = 1;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB8MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB8MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB8;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB8;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB8;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB8;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB8;
}

/* SPECIAL8MASK, SPECIAL8 */

#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
static slim_bool
TWWWPixelMap_Optimize_SPECIAL8MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	slim_byte *mask, *pixels;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32:
		SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_PIXELMAP);
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#ifdef STB_EXT_PIXMAP
		self->u.Handle.fMask = SLIM_WWWPIXMAP_HANDLE_ALLOC(SLIM_ROUNDUP_P2(self->fWidth * 1, SLIM_WWWPIXMAP_MASKLINEALIGN) * self->fHeight, self->fHeight, self->fWidth);
#else
		self->u.Handle.fMask = SLIM_WWWPIXMAP_HANDLE_ALLOC(SLIM_ROUNDUP_P2(self->fWidth * 1, SLIM_WWWPIXMAP_MASKLINEALIGN) * self->fHeight);
#endif
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		SLIM_FROM_POP();
		if (self->u.Handle.fMask == slim_nil)
			return slim_false;
		pixels = TWWWPixelMap_LockPixel(self, (void **)&mask, slim_nil);
		SLIM_LOG_FUNCENTER(PixelMap, Optimize, self, ("slimPixelMapOptimizePeer %d->%d width=%d height=%d", self->fPixelMapType, in_to_type, self->fWidth, self->fHeight));
		slimPixelMapOptimizePeer(self->fPixelMapType, self->fWidth, self->fHeight, pixels, mask, slim_nil, in_to_type);
		SLIM_LOG_FUNCEXIT((""));
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB8MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

void
WWWPixelMap_SPECIAL8MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_SPECIAL8MASK;
	in_class->fBytesPerPixel = 1;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB8MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB8MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB8MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB8MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_SPECIAL8MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB8MASK;
	in_class->fCopyAreaProc = slim_nil;
}

static void
TWWWPixelMap_BitBltToSameType_SPECIAL8(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_BitBltToSameType_RGB8(self, in_src_x, in_src_y, out_pixmap, in_dest_r);
		return;
	}
	/* not yet */
	SLIM_ASSERT(slim_false);
}

static void
TWWWPixelMap_StretchBltToSameType_SPECIAL8(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_StretchBltToSameType_RGB8(self, out_pixmap, in_dest_r, in_clip_r);
		return;
	}
	/* not yet */
	SLIM_ASSERT(slim_false);
}

static slim_bool
TWWWPixelMap_Optimize_SPECIAL8(TWWWPixelMap *self, slim_int in_to_type)
{
	slim_byte *pixels;
	slim_int n;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		SLIM_LOG_FUNCENTER(PixelMap, Optimize, self, ("slimPixelMapOptimizePeer %d->%d width=%d height=%d", self->fPixelMapType, in_to_type, self->fWidth, self->fHeight));
		slimPixelMapOptimizePeer(self->fPixelMapType, self->fWidth, self->fHeight, pixels, slim_nil, slim_nil, in_to_type);
		SLIM_LOG_FUNCEXIT((""));
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 1, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB8MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

void
WWWPixelMap_SPECIAL8_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_SPECIAL8;
	in_class->fBytesPerPixel = 1;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB8MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB8MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB8;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_SPECIAL8;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_SPECIAL8;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_SPECIAL8;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB8;
}

#endif

#endif
