/*
	slim_wwwpixmap_c16.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS

#define SLIM_COLOR_RGB16_PEEK_RED(c) (((c) >> 11) & 0x1f)
#define SLIM_COLOR_RGB16_PEEK_GREEN(c) (((c) >> 5) & 0x3f)
#define SLIM_COLOR_RGB16_PEEK_BLUE(c) ((c) & 0x1f)
#define SLIM_COLOR_RGB16_RGB(r, g, b) ((r) << 11 | (g) << 5 | (b))

/* RGB16 */

void
TWWWPixelMap_FillRectTransp_RGB16MASK(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			mask = mask0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_NE_AL(pixel, SLIM_COLOR_RGB16_RGB(0, 0, 0));
				*mask = SLIM_COLOR_ALPHA_TRANSPARENT;
				pixel += 2;
				mask++;
			}
			pixel0 += rowbytes;
			mask0 += maskrowbytes;
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_NE_AL(pixel, SLIM_COLOR_RGB16_RGB(0, 0, 0));
				pixel += 2;
			}
			pixel0 += rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

/* ARGB16 (1555) */

#ifdef STB_PATCHES_114
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
#define SLIM_COLOR16_ALPHA_TRANSPARENT 0x8000
#define SLIM_COLOR16_ALPHA_OPAQUE 0x0000
#define SLIM_COLOR16_ALPHA_IS_OPAQUE(c) (((c)&0x8000)!=0x8000)
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
#define SLIM_COLOR16_ALPHA_TRANSPARENT 0x0000
#define SLIM_COLOR16_ALPHA_OPAQUE 0x8000
#define SLIM_COLOR16_ALPHA_IS_OPAQUE(c) (((c)&0x8000)!=0x0000)
#endif
#endif /* STB_PATCHES_114 */

void
TWWWPixelMap_FillRect_RGB16MASK(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			mask = mask0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_NE_AL(pixel, in_color);
				*mask = SLIM_COLOR_ALPHA_OPAQUE;
				pixel += 2;
				mask++;
			}
			pixel0 += rowbytes;
			mask0 += maskrowbytes;
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_NE_AL(pixel, in_color);
				pixel += 2;
			}
			pixel0 += rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRectTransp_ARGB16(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
#ifdef STB_PATCHES_114
			SLIM_POKE_16_NE_AL(pixel, SLIM_COLOR16_ALPHA_TRANSPARENT);
#else
			SLIM_POKE_16_NE_AL(pixel, (1 << 15));
#endif	/* STB_PATCHES_114 */
			
			pixel += 2;
		}
		pixel0 += rowbytes;
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_ARGB16(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_16_NE_AL(pixel, in_color);
			pixel += 2;
		}
		pixel0 += rowbytes;
	}
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighbor_RGB16MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
											 TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_mask;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_byte *pixel, *mask;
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
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = (dest_y * self->fHeight + off_y) / in_height;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		pixel = src_pixel + src_y * self->fRowBytes;
		mask = src_mask + src_y * self->fMaskRowBytes;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = (dest_x * self->fWidth + off_x) / in_width;	/* Ugh!: divide by zero */
			SLIM_POKE_16_NE_AL(dest_pixel, SLIM_PEEK_16_NE_AL(pixel + src_x * 2));
			dest_pixel += 2;
			*dest_mask = *(mask + src_x);
			dest_mask++;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighborFixedPoint_RGB16MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
													   TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_mask0, *dest_mask;
	slim_byte *dest_pixel0, *dest_pixel;
	slim_byte *dest_pixel_limit;
	slim_byte *src_mask0, *src_mask;
	slim_byte *src_pixel0, *src_pixel;
	slim_pixmap_fixedpoint fxp_texel_delta_x, fxp_src_texel_x;
	slim_pixmap_fixedpoint fxp_texel_delta_y, fxp_src_texel_y;
	slim_word dest_limit_y;
	slim_word dest_y, src_pixel_y;
	slim_word src_pixel_x;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
	SLIM_ASSERT(in_width > 0 && in_height > 0);
	SLIM_ASSERT(in_dest_r->fWidth > 0 && in_dest_r->fHeight > 0);

	if (in_dest_r->fWidth <= 0 || in_dest_r->fHeight <= 0) {
		return slim_false;
	}
	if (in_width <= 0 || in_height <= 0) {
		return slim_false;
	}
	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap)) {
		return slim_false;
	}
	SLIM_ASSERT(TWWWPixelMap_BytesPerPixel(self) == 2);
	src_pixel0 = TWWWPixelMap_LockPixel(self, (void **)&src_mask0, slim_nil);
	dest_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask0, slim_nil);

	fxp_texel_delta_x = SLIM_WWWPIXMAP_FIXEDPOINT(self->fWidth, in_width);
	fxp_texel_delta_y = SLIM_WWWPIXMAP_FIXEDPOINT(self->fHeight, in_height);

	dest_limit_y = in_dest_r->fHeight;
	fxp_src_texel_y = SLIM_WWWPIXMAP_FIXEDPOINT_IMUL(fxp_texel_delta_y, in_dest_r->fY);
	fxp_src_texel_y += fxp_texel_delta_y / 2; /* offset for nearest-neighbor-pixel */
	for (dest_y = 0; dest_y < dest_limit_y; dest_y++) {
		src_pixel_y = SLIM_WWWPIXMAP_FIXEDPOINT_INT(fxp_src_texel_y);
		if (src_pixel_y >= (slim_word)self->fValidLines) {
			break;
		}
		SLIM_ASSERT(src_pixel_y < (slim_word)self->fHeight);
		src_pixel = src_pixel0 + src_pixel_y * self->fRowBytes;
		src_mask = src_mask0 + src_pixel_y * self->fMaskRowBytes;

		dest_pixel = dest_pixel0;
		dest_pixel_limit = dest_pixel0 + in_dest_r->fWidth * 2;
		dest_mask = dest_mask0;
		fxp_src_texel_x = SLIM_WWWPIXMAP_FIXEDPOINT_IMUL(fxp_texel_delta_x, in_dest_r->fX);
		fxp_src_texel_x += fxp_texel_delta_x / 2;	/* offset for nearest-neighbor-pixel */
		while (dest_pixel < dest_pixel_limit) {
			src_pixel_x = SLIM_WWWPIXMAP_FIXEDPOINT_INT(fxp_src_texel_x);
			SLIM_POKE_16_NE_AL(dest_pixel, SLIM_PEEK_16_NE_AL(src_pixel + src_pixel_x * 2));
			SLIM_ASSERT(src_pixel_x < (slim_word)self->fWidth);
			*dest_mask = src_mask[src_pixel_x];
			fxp_src_texel_x += fxp_texel_delta_x;
			dest_pixel += 2;
			dest_mask += 1;
		}

		fxp_src_texel_y += fxp_texel_delta_y;
		dest_pixel0 += out_pixmap->fRowBytes;
		dest_mask0 += out_pixmap->fMaskRowBytes;
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

slim_bool
TWWWPixelMap_Resize_RGB16MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
							  TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT:
		return TWWWPixelMap_ResizeNearestNeighborFixedPoint_RGB16MASK(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB16MASK(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

void
TWWWPixelMap_BitBltToSameType_RGB16MASK(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_p, *src_p, *src_m;
	slim_int x, y, src_rowbytes, src_maskbytes, dest_rowbytes;
	TColor color;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB12MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB12) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16MASK_RE && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16_RE) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16));

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 2;
	src_mask += src_maskbytes * in_src_y + in_src_x;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 2;
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		src_m = src_mask;
		dest_p = dest_pixel;
		for (x = 0; x < in_dest_r->fWidth; x++){
			color = SLIM_PEEK_16_NE_AL(src_p);
			/* Ugh!: alpha blending */
			if (SLIM_COLOR_ALPHA_IS_OPAQUE(*src_m)) {
				SLIM_POKE_16_NE_AL(dest_p, color);
			}
			src_p += 2;
			src_m++;
			dest_p += 2;
		}
		src_pixel += src_rowbytes;
		src_mask += src_maskbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

slim_bool
TWWWPixelMap_Optimize_RGB16MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *mask, *pixels, *mask_p, *src_pixel, *src_mask,
		*src_palette, *dest_pixel, *dest_mask;
	slim_int n, x, y, valid_lines;
	TWWWPixelMap pixmap;
	
	SLIM_STRUCT_UNINITIALIZE(c);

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
				SLIM_POKE_16_NE_AL(p, ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 0x1f));
				*mask_p = (slim_byte)SLIM_COLOR_PEEK_ALPHA(c);
				pixel += 4;
				p += 2;
				mask_p += 1;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
			mask_p = SLIM_ROUNDUP_A_P2(mask_p, SLIM_WWWPIXMAP_MASKLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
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
				c = SLIM_PEEK_16_NE_AL(src_palette + *src_pixel * 2);
				SLIM_POKE_16_NE_AL(dest_pixel, c);
				src_pixel++;
				dest_pixel += 2;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
		case SLIM_WWWPIXMAP_RGB12MASK:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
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
					c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & 0x0f) << 1));
					src_pixel++;
				} else {
					c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & 0xf0) >> 3));
				}
				SLIM_POKE_16_NE_AL(dest_pixel, c);
				dest_pixel += 2;
			}
			if ((x & 1) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
		case SLIM_WWWPIXMAP_RGB12MASK:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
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
					c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & 0xc0) >> 5));
					break;
				case 1:
					c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & 0x30) >> 3));
					break;
				case 2:
					c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & 0x0c) >> 1));
					break;
				case 3:
					c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & 0x03) <<1));
					src_pixel++;
					break;
				}
				SLIM_POKE_16_NE_AL(dest_pixel, c);
				dest_pixel += 2;
			}
			if ((x & 3) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
		case SLIM_WWWPIXMAP_RGB12MASK:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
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
				c = SLIM_PEEK_16_NE_AL(src_palette + ((*src_pixel & (0x80 >> (x & 7))) ? 2 : 0));
				if ((x & 7) == 7)
					src_pixel++;
				SLIM_POKE_16_NE_AL(dest_pixel, c);
				dest_pixel += 2;
			}
			if ((x & 7) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
		case SLIM_WWWPIXMAP_RGB12MASK:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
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

void
TWWWPixelMap_StretchBltToSameType_RGB16MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *src_p, *mask_p, *dest_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, mask;
	TColor color;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB12MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB12) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16MASK_RE && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16_RE) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16MASK && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16));

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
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
			color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
			mask = *(mask_p + src_x);
			/* Ugh!: alpha blending */
			if (SLIM_COLOR_ALPHA_IS_OPAQUE(mask)) {
				SLIM_POKE_16_NE_AL(dest_p, color);
			}
			dest_p += 2;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGB16MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB16MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16MASK;
	in_class->fCopyAreaProc = slim_nil;
}

/* RGB16 */

static slim_bool
TWWWPixelMap_ResizeNearestNeighbor_RGB16(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
										 TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *pixel;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int off_x, off_y;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	off_x = self->fWidth / 2;
	off_y = self->fHeight / 2;
	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = (dest_y * self->fHeight + off_y) / in_height;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		pixel = src_pixel + src_y * self->fRowBytes;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = (dest_x * self->fWidth + off_x) / in_width;	/* Ugh!: divide by zero */
			SLIM_POKE_16_NE_AL(dest_pixel, SLIM_PEEK_16_NE_AL(pixel + src_x * 2));
			dest_pixel += 2;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighborFixedPoint_RGB16(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
												   TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel0, *dest_pixel;
	slim_byte *dest_pixel_limit;
	slim_byte *src_pixel0, *src_pixel;
	slim_pixmap_fixedpoint fxp_texel_delta_x, fxp_src_texel_x;
	slim_pixmap_fixedpoint fxp_texel_delta_y, fxp_src_texel_y;
	slim_word dest_limit_y;
	slim_word dest_y, src_pixel_y;
	slim_word src_pixel_x;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
	SLIM_ASSERT(in_width > 0 && in_height > 0);
	SLIM_ASSERT(in_dest_r->fWidth > 0 && in_dest_r->fHeight > 0);

	if (in_dest_r->fWidth <= 0 || in_dest_r->fHeight <= 0) {
		return slim_false;
	}
	if (in_width <= 0 || in_height <= 0) {
		return slim_false;
	}
	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap)) {
		return slim_false;
	}
	SLIM_ASSERT(TWWWPixelMap_BytesPerPixel(self) == 2);
	src_pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	fxp_texel_delta_x = SLIM_WWWPIXMAP_FIXEDPOINT(self->fWidth, in_width);
	fxp_texel_delta_y = SLIM_WWWPIXMAP_FIXEDPOINT(self->fHeight, in_height);

	dest_limit_y = in_dest_r->fHeight;
	fxp_src_texel_y = SLIM_WWWPIXMAP_FIXEDPOINT_IMUL(fxp_texel_delta_y, in_dest_r->fY);
	fxp_src_texel_y += fxp_texel_delta_y / 2; /* offset for nearest-neighbor-pixel */
	for (dest_y = 0; dest_y < dest_limit_y; dest_y++) {
		src_pixel_y = SLIM_WWWPIXMAP_FIXEDPOINT_INT(fxp_src_texel_y);
		if (src_pixel_y >= (slim_word)self->fValidLines) {
			break;
		}
		SLIM_ASSERT(src_pixel_y < (slim_word)self->fHeight);
		src_pixel = src_pixel0 + src_pixel_y * self->fRowBytes;

		dest_pixel = dest_pixel0;
		dest_pixel_limit = dest_pixel0 + in_dest_r->fWidth * 2;
		fxp_src_texel_x = SLIM_WWWPIXMAP_FIXEDPOINT_IMUL(fxp_texel_delta_x, in_dest_r->fX);
		fxp_src_texel_x += fxp_texel_delta_x / 2;	/* offset for nearest-neighbor-pixel */
		while (dest_pixel < dest_pixel_limit) {
			src_pixel_x = SLIM_WWWPIXMAP_FIXEDPOINT_INT(fxp_src_texel_x);
			SLIM_POKE_16_NE_AL(dest_pixel, SLIM_PEEK_16_NE_AL(src_pixel + src_pixel_x * 2));
			SLIM_ASSERT(src_pixel_x < (slim_word)self->fWidth);
			fxp_src_texel_x += fxp_texel_delta_x;
			dest_pixel += 2;
		}

		fxp_src_texel_y += fxp_texel_delta_y;
		dest_pixel0 += out_pixmap->fRowBytes;
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

slim_bool
TWWWPixelMap_Resize_RGB16(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
						  TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT:
		return TWWWPixelMap_ResizeNearestNeighborFixedPoint_RGB16(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB16(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

void
TWWWPixelMap_BitBltToSameType_RGB16(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel;
	slim_int y, src_rowbytes, dest_rowbytes;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB12 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB12) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGAB16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16_RE && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16_RE) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16));

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 2;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 2;
	for (y = 0; y < in_dest_r->fHeight; y++){
		slim_memcpy(dest_pixel, src_pixel, in_dest_r->fWidth * 2);
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_Optimize_RGB16(TWWWPixelMap *self, slim_int in_to_type)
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
				SLIM_POKE_16_NE_AL(p, ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 0x1f));
				pixel += 4;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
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
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

void
TWWWPixelMap_StretchBltToSameType_RGB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB12 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB12) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGAB16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB16_RE && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB16_RE) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16));

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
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
			SLIM_POKE_16_NE_AL(dest_p, SLIM_PEEK_16_NE_AL(src_p + src_x * 2));
			dest_p += 2;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

#ifdef STB_PATCHES_137 
slim_bool scroll=slim_true;
#endif /*STB_PATCHES_137*/

void
TWWWPixelMap_CopyArea_RGB16(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	slim_byte *pixel, *src_pixel, *dest_pixel;
	slim_int rowbytes, y;

	pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	src_pixel = pixel + in_rect->fY * rowbytes + in_rect->fX * 2;
	dest_pixel = src_pixel + in_dy * rowbytes + in_dx * 2;
	if (dest_pixel < src_pixel) {
		for(y = 0; y < in_rect->fHeight; y++) {
			slim_memcpy(dest_pixel, src_pixel, in_rect->fWidth * 2);
			src_pixel += rowbytes;
			dest_pixel += rowbytes;
		}
	} else {
		src_pixel += in_rect->fHeight * rowbytes;
		dest_pixel += in_rect->fHeight * rowbytes;
		for(y = in_rect->fHeight - 1; y >= 0; y--) {
			src_pixel -= rowbytes;
			dest_pixel -= rowbytes;
			slim_memmove(dest_pixel, src_pixel, in_rect->fWidth * 2);
		}
	}
	TWWWPixelMap_UnlockPixel(self);
#ifdef STB_PATCHES_137
	scroll=slim_false;
#endif /* STB_PATCHES_137 */
}

void
WWWPixelMap_RGB16_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB16;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
}

/* RGB16MASK_RE */

static slim_bool
TWWWPixelMap_ResizeAverage_RGB16MASK_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height,
										TRect *in_dest_r, TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_mask, *pixel, *mask;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int src_y2, src_x2, r, g, b, m, x, y, n, c;
	slim_int rowbytes, mask_rowbytes;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
	SLIM_ASSERT(self->fWidth > in_width && self->fHeight > in_height);
	if ((in_width <= 0) || (in_height <= 0))
		return slim_false;

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	rowbytes = self->fRowBytes;
	mask_rowbytes = self->fMaskRowBytes;
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_height;
		src_y2 = (dest_y + 1) * self->fHeight / in_height;
		if (src_y >= self->fValidLines)
			break;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_width;
			src_x2 = (dest_x + 1) * self->fWidth / in_width;
			n = 0;
			r = g = b = m = 0;
			for(y = src_y; y < src_y2; y++) {
				pixel = src_pixel + y * rowbytes;
				mask = src_mask + y * mask_rowbytes;
				for(x = src_x; x < src_x2; x++) {
					c = SLIM_PEEK_16_RE_AL(pixel);
					r += SLIM_COLOR_RGB16_PEEK_RED(c);
					g += SLIM_COLOR_RGB16_PEEK_GREEN(c);
					b += SLIM_COLOR_RGB16_PEEK_BLUE(c);
					m = *mask;
					n++;
					pixel += 2;
					mask++;
				}
			}
			SLIM_ASSERT(n != 0);
			r /= n; g /= n; b /= n; m /= n;
			SLIM_POKE_16_RE_AL(dest_pixel, SLIM_COLOR_RGB16_RGB(r, g, b));
			dest_pixel += 2;
			*dest_mask = (slim_byte)m;
			dest_mask++;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_ResizeBilinear_RGB16MASK_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height,
										 TRect *in_dest_r, TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_mask;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int x, y, c, r[2][2], g[2][2], b[2][2], m[2][2], red, green, blue, mask, alpha, beta;
	slim_int rowbytes, mask_rowbytes;
	slim_int wh, betaw;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	c = 0;
	mask = 0;
#endif

	SLIM_INT_UNINITIALIZE(c);
	SLIM_INT_UNINITIALIZE(mask);

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	rowbytes = self->fRowBytes;
	mask_rowbytes = self->fMaskRowBytes;
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	wh = in_width * in_height;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_height;	/* Ugh!: divide by zero */
		beta = dest_y * self->fHeight % in_height;
		betaw = beta * in_width;
		if (src_y >= self->fValidLines)
			break;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_width;	/* Ugh!: divide by zero */
			alpha = dest_x * self->fWidth % in_width;	/* Ugh!: divide by zero */
			for(y = 0; y < 2; y++) {
				for(x = 0; x < 2; x++) {
					if (src_y + y < self->fHeight && src_x + x < self->fWidth) {
						c = SLIM_PEEK_16_RE_AL(src_pixel + (src_y + y) * rowbytes + (src_x + x) * 2);
						mask = *(src_mask + (src_y + y) * mask_rowbytes + (src_x + x));
					}
					r[y][x] = SLIM_COLOR_RGB16_PEEK_RED(c);
					g[y][x] = SLIM_COLOR_RGB16_PEEK_GREEN(c);
					b[y][x] = SLIM_COLOR_RGB16_PEEK_BLUE(c);
					m[y][x] = mask;
				}
			}
			red = (r[0][0] * wh + (-r[0][0] + r[0][1]) * alpha * in_height + (-r[0][0] + r[1][0]) * betaw
				+ (r[0][0] - r[1][0] - r[0][1] + r[1][1]) * alpha * beta) / (wh);
			green = (g[0][0] * wh + (-g[0][0] + g[0][1]) * alpha * in_height + (-g[0][0] + g[1][0]) * betaw
				+ (g[0][0] - g[1][0] - g[0][1] + g[1][1]) * alpha * beta) / (wh);
			blue = (b[0][0] * wh + (-b[0][0] + b[0][1]) * alpha * in_height + (-b[0][0] + b[1][0]) * betaw
				+ (b[0][0] - b[1][0] - b[0][1] + b[1][1]) * alpha * beta) / (wh);
			SLIM_POKE_16_RE_AL(dest_pixel, SLIM_COLOR_RGB16_RGB(red, green, blue));
			dest_pixel += 2;
			mask = (m[0][0] * wh + (-m[0][0] + m[0][1]) * alpha * in_height + (-m[0][0] + m[1][0]) * betaw
				+ (m[0][0] - m[1][0] - m[0][1] + m[1][1]) * alpha * beta) / (wh);
			*dest_mask = (slim_byte)mask;
			dest_mask++;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

slim_bool
TWWWPixelMap_Resize_RGB16MASK_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
								 TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT:
		return TWWWPixelMap_ResizeNearestNeighborFixedPoint_RGB16MASK(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_AVERAGE:
		return TWWWPixelMap_ResizeAverage_RGB16MASK_RE(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_BILINEAR:
		return TWWWPixelMap_ResizeBilinear_RGB16MASK_RE(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB16MASK(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

static slim_bool
TWWWPixelMap_Optimize_RGB16MASK_RE(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *mask, *pixels, *mask_p;
	slim_int n, x, y;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
	SLIM_ASSERT(self->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 && in_to_type == SLIM_WWWPIXMAP_RGB16MASK_RE);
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
				SLIM_POKE_16_RE_AL(p, ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 0x1f));
				*mask_p = (slim_byte)SLIM_COLOR_PEEK_ALPHA(c);
				pixel += 4;
				p += 2;
				mask_p += 1;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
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
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static void
TWWWPixelMap_FillRectTransp_RGB16MASK_RE(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			mask = mask0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_RE_AL(pixel, SLIM_COLOR_RGB16_RGB(0, 0, 0));
				*mask = SLIM_COLOR_ALPHA_TRANSPARENT;
				pixel += 2;
				mask++;
			}
			pixel0 += rowbytes;
			mask0 += maskrowbytes;
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_RE_AL(pixel, SLIM_COLOR_RGB16_RGB(0, 0, 0));
				pixel += 2;
			}
			pixel0 += rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_RGB16MASK_RE(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			mask = mask0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_RE_AL(pixel, in_color);
				*mask = SLIM_COLOR_ALPHA_OPAQUE;
				pixel += 2;
				mask++;
			}
			pixel0 += rowbytes;
			mask0 += maskrowbytes;
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_16_RE_AL(pixel, in_color);
				pixel += 2;
			}
			pixel0 += rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGB16MASK_RE_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB16MASK_RE;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK_RE;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK_RE;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16MASK_RE;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB16MASK_RE;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16MASK;
	in_class->fCopyAreaProc = slim_nil;
}

/* RGB16_RE */

static slim_bool
TWWWPixelMap_ResizeAverage_RGB16_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height,
									TRect *in_dest_r, TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel, *pixel;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int src_y2, src_x2, r, g, b, x, y, n, c;
	slim_int rowbytes;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);
	SLIM_ASSERT(self->fWidth > in_width && self->fHeight > in_height);
	if ((in_width <= 0) || (in_height <= 0))
		return slim_false;

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_height;
		src_y2 = (dest_y + 1) * self->fHeight / in_height;
		if (src_y >= self->fValidLines)
			break;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_width;
			src_x2 = (dest_x + 1) * self->fWidth / in_width;
			n = 0;
			r = g = b = 0;
			for(y = src_y; y < src_y2; y++) {
				pixel = src_pixel + y * rowbytes;
				for(x = src_x; x < src_x2; x++) {
					c = SLIM_PEEK_16_RE_AL(pixel);
					r += SLIM_COLOR_RGB16_PEEK_RED(c);
					g += SLIM_COLOR_RGB16_PEEK_GREEN(c);
					b += SLIM_COLOR_RGB16_PEEK_BLUE(c);
					n++;
					pixel += 2;
				}
			}
			SLIM_ASSERT(n != 0);
			r /= n; g /= n; b /= n;
			SLIM_POKE_16_RE_AL(dest_pixel, SLIM_COLOR_RGB16_RGB(r, g, b));
			dest_pixel += 2;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_ResizeBilinear_RGB16_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height,
									 TRect *in_dest_r, TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel, *src_pixel;
	slim_int dest_x, dest_y, src_x, src_y, right, bottom;
	slim_int x, y, c, r[2][2], g[2][2], b[2][2], red, green, blue, alpha, beta;
	slim_int rowbytes;
	slim_int wh, betaw;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	c = 0;
#endif

	SLIM_INT_UNINITIALIZE(c);

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);

	TWWWPixelMap_SetSize(out_pixmap, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;
	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	right = in_dest_r->fX + in_dest_r->fWidth;
	bottom = in_dest_r->fY + in_dest_r->fHeight;
	wh = in_width * in_height;
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_height;	/* Ugh!: divide by zero */
		beta = dest_y * self->fHeight % in_height;
		betaw = beta * in_width;
		if (src_y >= self->fValidLines)
			break;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_width;	/* Ugh!: divide by zero */
			alpha = dest_x * self->fWidth % in_width;	/* Ugh!: divide by zero */
			for(y = 0; y < 2; y++) {
				for(x = 0; x < 2; x++) {
					if (src_y + y < self->fHeight && src_x + x < self->fWidth)
						c = SLIM_PEEK_16_RE_AL(src_pixel + (src_y + y) * rowbytes + (src_x + x) * 2);
					r[y][x] = SLIM_COLOR_RGB16_PEEK_RED(c);
					g[y][x] = SLIM_COLOR_RGB16_PEEK_GREEN(c);
					b[y][x] = SLIM_COLOR_RGB16_PEEK_BLUE(c);
				}
			}
			red = (r[0][0] * wh + (-r[0][0] + r[0][1]) * alpha * in_height + (-r[0][0] + r[1][0]) * betaw
				+ (r[0][0] - r[1][0] - r[0][1] + r[1][1]) * alpha * beta) / (wh);
			green = (g[0][0] * wh + (-g[0][0] + g[0][1]) * alpha * in_height + (-g[0][0] + g[1][0]) * betaw
				+ (g[0][0] - g[1][0] - g[0][1] + g[1][1]) * alpha * beta) / (wh);
			blue = (b[0][0] * wh + (-b[0][0] + b[0][1]) * alpha * in_height + (-b[0][0] + b[1][0]) * betaw
				+ (b[0][0] - b[1][0] - b[0][1] + b[1][1]) * alpha * beta) / (wh);
			SLIM_POKE_16_RE_AL(dest_pixel, SLIM_COLOR_RGB16_RGB(red, green, blue));
			dest_pixel += 2;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

slim_bool
TWWWPixelMap_Resize_RGB16_RE(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
							 TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT:
		return TWWWPixelMap_ResizeNearestNeighborFixedPoint_RGB16(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_AVERAGE:
		return TWWWPixelMap_ResizeAverage_RGB16_RE(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_BILINEAR:
		return TWWWPixelMap_ResizeBilinear_RGB16_RE(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB16(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

static slim_bool
TWWWPixelMap_Optimize_RGB16_RE(TWWWPixelMap *self, slim_int in_to_type)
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
				SLIM_POKE_16_RE_AL(p, ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 0x1f));
				pixel += 4;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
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
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

void
WWWPixelMap_RGB16_RE_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB16_RE;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK_RE;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK_RE;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16_RE;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB16_RE;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
}

/* ARGB16 (1555) */

static void
TWWWPixelMap_BitBltToSameType_ARGB16(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *dest_p, *src_p;
	slim_int x, y, src_rowbytes, dest_rowbytes;
	TColor color;

	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_BitBltToSameType_RGB16(self, in_src_x, in_src_y, out_pixmap, in_dest_r);
		return;
	}

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 2;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 2;
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		dest_p = dest_pixel;
		for (x = 0; x < in_dest_r->fWidth; x++){
			color = SLIM_PEEK_16_NE_AL(src_p);
			if ((color & (1 << 15)) == 0) {
				SLIM_POKE_16_NE_AL(dest_p, color);
			}
			src_p += 2;
			dest_p += 2;
		}
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_Optimize_ARGB16(TWWWPixelMap *self, slim_int in_to_type)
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
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		p = pixel = pixels;
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
				c = SLIM_PEEK_32_NE_AL(pixel);
				if (SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_ALPHA(c))) {
					/* ARRR RRGG GGGB BBBB */
#ifdef STB_PATCHES_114
					SLIM_POKE_16_NE_AL(p, SLIM_COLOR16_ALPHA_OPAQUE | ((c >> 9) & 0x7c00) | ((c >> 6) & 0x03e0) | ((c >> 3) & 0x001f));
#else
					SLIM_POKE_16_NE_AL(p, ((c >> 9) & 0x7c00) | ((c >> 6) & 0x03e0) | ((c >> 3) & 0x001f));
#endif /* STB_PATCHES_114 */
				} else {
#ifdef STB_PATCHES_114
					SLIM_POKE_16_NE_AL(p, SLIM_COLOR16_ALPHA_TRANSPARENT);
#else
					SLIM_POKE_16_NE_AL(p, (1 << 15)); /* Ugh!: customize? */
#endif /* STB_PATCHES_114 */
				}
				pixel += 4;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		TWWWPixelMap_ChangeType(self, SLIM_WWWPIXMAP_ARGB16);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_ARGB16_RE:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		p = pixel = pixels;
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
				c = SLIM_PEEK_16_RE_AL(pixel);
				SLIM_POKE_16_NE_AL(p, c);
				pixel += 2;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static void
TWWWPixelMap_StretchBltToSameType_ARGB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;
	TColor color;

	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_StretchBltToSameType_RGB16(self, out_pixmap, in_dest_r, in_clip_r);
		return;
	}

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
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
			color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
#ifdef STB_PATCHES_114
			if (SLIM_COLOR16_ALPHA_IS_OPAQUE(color)) {
#else
			if ((color & (1 << 15)) == 0) {
#endif /* STB_PATCHES_114 */
				SLIM_POKE_16_NE_AL(dest_p, color);
			}
			dest_p += 2;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_ARGB16_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_ARGB16;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_ARGB16;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_ARGB16;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_ARGB16;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_ARGB16;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_ARGB16;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
}

/* R(5) G(5) A(opaque:1) B(5) */

static void
TWWWPixelMap_BitBltToSameType_RGAB16(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *dest_p, *src_p;
	slim_int x, y, src_rowbytes, dest_rowbytes;
	TColor color;

	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_BitBltToSameType_RGB16(self, in_src_x, in_src_y, out_pixmap, in_dest_r);
		return;
	}

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 2;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 2;
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		dest_p = dest_pixel;
		for (x = 0; x < in_dest_r->fWidth; x++){
			color = SLIM_PEEK_16_NE_AL(src_p);
			if ((color & (1 << 5)) != 0) {
				SLIM_POKE_16_NE_AL(dest_p, color);
			}
			src_p += 2;
			dest_p += 2;
		}
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_Optimize_RGAB16(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *pixels;
	slim_int n, x, y;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
	SLIM_ASSERT(in_to_type == SLIM_WWWPIXMAP_RGAB16);
#ifndef SLIM_CONFIG_COLOR_RGB
	SLIM_ASSERT(slim_false);
#endif

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		p = pixel = pixels;
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
				c = SLIM_PEEK_32_NE_AL(pixel);
				if (SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_ALPHA(c))) {
					/* opaque */
					/* RRRR RGGG GGAB BBBB */
					SLIM_POKE_16_NE_AL(p, ((c >> 8) & 0xf800) | ((c >> 5) & 0x07c0) | (1 << 5)
									   | ((c >> 3) & 0x001f));
				} else {
					/* transparent */
					SLIM_POKE_16_NE_AL(p, 0);
				}
				pixel += 4;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		TWWWPixelMap_ChangeType(self, SLIM_WWWPIXMAP_RGAB16);
		break;
	case SLIM_WWWPIXMAP_ARGB16:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		p = pixel = pixels;
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_NE_AL(pixel);
				if (c & (1 << 15)) {
					/* transparent */
					SLIM_POKE_16_NE_AL(p, 0);
				} else {
					/* RRRR RGGG GGAB BBBB */
					SLIM_POKE_16_NE_AL(p, (((c & 0x7fe0) << 1) | (1 << 5) | (c  & 0x001f)));
				}
				pixel += 2;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
			pixel = SLIM_ROUNDUP_A_P2(pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		TWWWPixelMap_ChangeType(self, SLIM_WWWPIXMAP_RGAB16);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static void
TWWWPixelMap_StretchBltToSameType_RGAB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;
	TColor color;

	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_StretchBltToSameType_RGB16(self, out_pixmap, in_dest_r, in_clip_r);
		return;
	}

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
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
			color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
			if ((color & (1 << 5)) != 0) {
				SLIM_POKE_16_NE_AL(dest_p, color);
			}
			dest_p += 2;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRectTransp_RGAB16(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0 + y * rowbytes;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_16_NE_AL(pixel, 0); /* ugh! we should use memset instead */
			pixel += 2;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_RGAB16(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0 + y * rowbytes;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_16_NE_AL(pixel, (in_color | (1 << 5)));
			pixel += 2;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGAB16_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGAB16;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGAB16;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGAB16;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGAB16;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGAB16;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGAB16;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
}

/* SPECIAL16MASK, SPECIAL16 */

#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
static slim_bool
TWWWPixelMap_Optimize_SPECIAL16MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	slim_byte *mask, *pixels;
	slim_int n;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));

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
		SLIM_LOG_FUNCENTER(PixelMap, Optimize, self, ("slimPixelMapOptimizePeer %d->%d width=%d height=%d", self->fPixelMapType, in_to_type, self->fWidth, self->fHeight));
		slimPixelMapOptimizePeer(self->fPixelMapType, self->fWidth, self->fHeight, pixels, mask, slim_nil, in_to_type);
		SLIM_LOG_FUNCEXIT((""));
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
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
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

void
WWWPixelMap_SPECIAL16MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_SPECIAL16MASK;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_SPECIAL16MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16MASK;
	in_class->fCopyAreaProc = slim_nil;
}

static void
TWWWPixelMap_BitBltToSameType_SPECIAL16(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_BitBltToSameType_RGB16(self, in_src_x, in_src_y, out_pixmap, in_dest_r);
		return;
	}
	/* not yet */
	SLIM_ASSERT(slim_false);
}

static void
TWWWPixelMap_StretchBltToSameType_SPECIAL16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_StretchBltToSameType_RGB16(self, out_pixmap, in_dest_r, in_clip_r);
		return;
	}
	/* not yet */
	SLIM_ASSERT(slim_false);
}

static slim_bool
TWWWPixelMap_Optimize_SPECIAL16(TWWWPixelMap *self, slim_int in_to_type)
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
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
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
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

void
WWWPixelMap_SPECIAL16_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_SPECIAL16;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_SPECIAL16;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_SPECIAL16;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_SPECIAL16;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
}

#endif


/* ARGB12 */
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS

#ifdef USE_ARGB4444CLUT
static slim_byte argb4444_clut[] = {
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0d,0x0e,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0e,
0x01,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,
0x00,0x01,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,
0x00,0x01,0x02,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0d,
0x00,0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0d,
0x00,0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,
0x00,0x01,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,
0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0d,
0x01,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x01,0x02,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,0x0e,
0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0e,
0x01,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,
0x01,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0d,0x0e,
0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0e,
0x02,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,
0x00,0x01,0x01,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,
0x00,0x01,0x02,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,
0x00,0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,
0x00,0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0c,
0x01,0x01,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0d,
0x01,0x02,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,
0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,
0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,
0x01,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0d,0x0d,
0x02,0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,0x0e,
0x02,0x03,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0e,
0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,
0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0d,0x0d,0x0e,
0x02,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,0x0e,0x0e,
0x03,0x03,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x02,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,
0x00,0x01,0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,
0x00,0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0a,0x0b,
0x00,0x01,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0b,
0x01,0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,
0x01,0x02,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,
0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0b,0x0c,
0x01,0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0c,
0x02,0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,
0x02,0x03,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,
0x02,0x03,0x04,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,
0x02,0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0d,
0x03,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,
0x03,0x04,0x04,0x05,0x06,0x07,0x07,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0d,0x0d,0x0e,
0x03,0x04,0x05,0x05,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0e,0x0e,
0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,
0x00,0x01,0x01,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,
0x00,0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,
0x01,0x01,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,
0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,
0x01,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,
0x02,0x02,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0c,
0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,
0x02,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,
0x03,0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,
0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,
0x03,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0d,
0x04,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,
0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0d,0x0e,
0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,0x0e,0x0e,
0x05,0x05,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0d,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x01,0x02,0x03,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x07,0x08,0x09,
0x00,0x01,0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x08,0x09,
0x00,0x01,0x02,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x09,
0x01,0x01,0x02,0x03,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,
0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x08,0x09,0x0a,0x0a,
0x02,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x09,0x0a,0x0b,
0x02,0x03,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0a,0x0b,
0x02,0x03,0x04,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0b,
0x03,0x03,0x04,0x05,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,
0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,
0x04,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0d,
0x04,0x05,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,
0x04,0x05,0x06,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,0x0d,
0x05,0x05,0x06,0x07,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0d,0x0d,0x0e,
0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,0x0e,0x0e,
0x06,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,0x0d,0x0e,0x0f,
0x00,0x00,0x01,0x01,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x08,
0x00,0x01,0x01,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,
0x00,0x01,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,
0x01,0x01,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,
0x01,0x02,0x02,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,
0x02,0x02,0x03,0x03,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,
0x02,0x03,0x03,0x04,0x04,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,
0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,
0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,
0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,
0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,
0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,
0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0c,0x0c,0x0d,0x0d,
0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0d,0x0d,0x0e,
0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,0x0e,0x0e,
0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,0x0d,0x0e,0x0f,
0x00,0x00,0x00,0x01,0x01,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,
0x00,0x01,0x01,0x01,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,
0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,
0x01,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,
0x02,0x02,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,
0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,
0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,
0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,
0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,
0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0b,0x0b,
0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0c,
0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,
0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,
0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,0x0d,0x0d,
0x07,0x07,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,0x0d,0x0e,0x0e,
0x08,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0d,0x0d,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x06,
0x00,0x01,0x01,0x01,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x05,0x05,0x05,0x06,0x06,
0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x06,0x06,0x06,0x07,
0x01,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x07,0x07,0x07,
0x02,0x02,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x08,0x08,
0x03,0x03,0x03,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x09,
0x03,0x04,0x04,0x04,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x08,0x08,0x08,0x09,0x09,
0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x09,0x09,0x09,0x0a,
0x04,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0a,
0x05,0x05,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0b,0x0b,
0x06,0x06,0x06,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0c,
0x06,0x07,0x07,0x07,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,
0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,
0x07,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0d,0x0d,0x0d,
0x08,0x08,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,0x0d,0x0e,0x0e,
0x09,0x09,0x09,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0d,0x0d,0x0d,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x01,0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x04,0x05,
0x00,0x01,0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x05,
0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x05,0x06,0x06,
0x02,0x02,0x02,0x03,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x06,0x07,
0x02,0x03,0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x07,
0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x07,0x08,0x08,
0x04,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x08,0x09,
0x04,0x05,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x09,
0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,
0x06,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0b,
0x06,0x07,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,
0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,
0x08,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,
0x08,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,
0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0e,0x0e,
0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0e,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x02,0x02,0x02,0x02,0x03,0x03,0x03,0x04,
0x00,0x01,0x01,0x01,0x01,0x02,0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x04,0x04,0x04,
0x01,0x01,0x02,0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x05,0x05,
0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x06,
0x02,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x06,
0x03,0x03,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x06,0x07,0x07,0x07,
0x04,0x04,0x04,0x05,0x05,0x05,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x08,0x08,
0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x09,
0x05,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,
0x06,0x06,0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,
0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,
0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0c,
0x08,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,
0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,
0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0e,0x0e,
0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0d,0x0e,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x01,0x02,0x02,0x02,0x02,0x02,0x03,
0x00,0x01,0x01,0x01,0x01,0x01,0x02,0x02,0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x03,
0x01,0x01,0x02,0x02,0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,
0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,
0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x05,0x06,0x06,
0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x06,0x06,0x07,
0x04,0x05,0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x07,
0x05,0x05,0x06,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x08,
0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x08,0x09,0x09,0x09,
0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x09,0x0a,0x0a,
0x08,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0a,0x0b,
0x08,0x09,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0b,
0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,
0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,
0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0d,0x0d,0x0e,0x0e,
0x0c,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0d,0x0d,0x0e,0x0e,0x0e,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x02,
0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x02,0x02,0x02,0x02,0x02,0x02,0x02,
0x01,0x01,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x03,0x03,
0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x04,
0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,
0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x06,0x06,0x06,
0x05,0x05,0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x07,0x07,
0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x08,
0x06,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,
0x07,0x07,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x09,0x09,0x09,
0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,
0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0b,
0x0a,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,
0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,
0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0e,0x0e,
0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,
0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
0x01,0x01,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,
0x02,0x02,0x02,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,
0x03,0x03,0x03,0x03,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,
0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,
0x05,0x05,0x05,0x05,0x05,0x05,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,
0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,
0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,
0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x09,0x09,0x09,
0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,
0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0b,0x0b,0x0b,0x0b,0x0b,
0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0c,0x0c,0x0c,0x0c,
0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0d,0x0d,0x0d,
0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0e,0x0e,
0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0f,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,
0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,
0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,
0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,
0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,
0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,
0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,
0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,
0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,
0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,0x0b,
0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,0x0c,
0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,0x0d,
0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,0x0e,
0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f,0x0f};

#define SLIM_COLOR_ARGB12_LOOKUP_RED(a, s, d) ((a << 8)  | (SLIM_COLOR_ARGB12_PEEK_RED(s) << 4)  | SLIM_COLOR_ARGB12_PEEK_RED(d))  
#define SLIM_COLOR_ARGB12_LOOKUP_GREEN(a, s, d) ((a << 8)| (SLIM_COLOR_ARGB12_PEEK_GREEN(s) << 4)| SLIM_COLOR_ARGB12_PEEK_GREEN(d))  
#define SLIM_COLOR_ARGB12_LOOKUP_BLUE(a, s, d) ((a << 8) | (SLIM_COLOR_ARGB12_PEEK_BLUE(s) << 4) | SLIM_COLOR_ARGB12_PEEK_BLUE(d))  
#endif

#define SLIM_COLOR_ARGB12_PEEK_RED(c)    (((c) >>  8) & 0x0f)
#define SLIM_COLOR_ARGB12_PEEK_GREEN(c)  (((c) >>  4) & 0x0f)
#define SLIM_COLOR_ARGB12_PEEK_BLUE(c)   (((c) >>  0) & 0x0f)
#define SLIM_COLOR_ARGB12_PEEK_ALPHA(c)  (((c) >> 12) & 0x0f)
#define SLIM_COLOR_RGB12(r, g, b) (((r & 0x0f) << 8) | ((g & 0x0f) << 4) | (b & 0x0f))
#define SLIM_COLOR_ARGB12(a, r, g, b) (((a & 0x0f) << 12) | ((r & 0x0f) << 8) | ((g & 0x0f) << 4) | (b & 0x0f))
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
#define SLIM_COLOR_ARGB12_TRANSPARENT        0xF000
#define SLIM_COLOR_ARGB12_ALPHA_TRANSPARENT        0xF0
#define SLIM_COLOR_ARGB12_ALPHA_OPAQUE (0x0)
#define SLIM_COLOR_ARGB12_IS_OPAQUE(c) (((c)&0xF000)==0x0000)
#define SLIM_COLOR_ARGB12_IS_TRANSPARENT(c) (((c)&0xF000)==0xF000)
#define SLIM_COLOR_ARGB12_ALPHA_IS_OPAQUE(c) (((c)&0x0F)==0x00)
#define SLIM_COLOR_ARGB12_ALPHA_TO_OPAQUE(a) (0x0F-(a))
#define SLIM_COLOR_TRANSPARENTNEW(a1, a2) (a1 & a2)
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
#define SLIM_COLOR_ARGB12_TRANSPARENT        0x0000
#define SLIM_COLOR_ARGB12_ALPHA_TRANSPARENT        0x00
#define SLIM_COLOR_ARGB12_ALPHA_OPAQUE (0xF)
#define SLIM_COLOR_ARGB12_IS_OPAQUE(c) (((c)&0xF000)==0xF000)
#define SLIM_COLOR_ARGB12_IS_TRANSPARENT(c) (((c)&0xF000)==0x0000)
#define SLIM_COLOR_ARGB12_ALPHA_IS_OPAQUE(c) (((c)&0x0F)==0x0F)
#define SLIM_COLOR_ARGB12_ALPHA_TO_OPAQUE(a) (a)
#define SLIM_COLOR_TRANSPARENTNEW(a1, a2) (a1 | a2)
#endif


#ifdef STB_PATCHES_135
slim_bool bg_drawn = slim_false;

static void RealBitblt(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r, slim_bool in_fill0)
{
	slim_byte *dest_pixel, *src_pixel, *dest_p, *src_p;
	slim_int x, y, src_rowbytes, dest_rowbytes,bytes;
	TColor color;
	
	TColor dst_color;
	unsigned int transparent;
	unsigned int red;
	unsigned int green;
	unsigned int blue;

	slim_bool opaque=slim_false;
	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	if (!(self->fPixelMapFlag&SLIM_WWWPIXMAP_FLAG_ALLOPAQUE)&&(self->fPixelMapFlag&SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA))
#endif
		opaque=slim_true;
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 2;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 2;
	bytes = 2 * in_dest_r->fWidth;
	
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		dest_p = dest_pixel;
#ifdef PERFORMANCE
		if(opaque && !in_fill0)
		{
#endif	
			for (x = 0; x < in_dest_r->fWidth; x++){
			
				dst_color = SLIM_PEEK_16_NE_AL(dest_p);

				color     = SLIM_PEEK_16_NE_AL(src_p);
				if(color != dst_color){
#ifdef PERFORMANCE
				if (!(SLIM_COLOR_ARGB12_IS_OPAQUE(color) /*&& SLIM_COLOR_ARGB12_IS_OPAQUE(dst_color)*/)) {
#else
					if (!(SLIM_COLOR_ARGB12_IS_OPAQUE(color) && SLIM_COLOR_ARGB12_IS_OPAQUE(dst_color))) {
#endif
						transparent = SLIM_COLOR_ARGB12_ALPHA_TO_OPAQUE(SLIM_COLOR_ARGB12_PEEK_ALPHA(color));
#ifdef USE_ARGB4444CLUT
						red   = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_RED(transparent, color, dst_color)];
						green = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_GREEN(transparent, color, dst_color)];
						blue  = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_BLUE(transparent, color, dst_color)];
#else
						red   = (SLIM_COLOR_ARGB12_PEEK_RED(dst_color)   * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_RED(color)   * transparent) / 0x0f;
						green = (SLIM_COLOR_ARGB12_PEEK_GREEN(dst_color) * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_GREEN(color) * transparent) / 0x0f;
						blue  = (SLIM_COLOR_ARGB12_PEEK_BLUE(dst_color)  * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_BLUE(color)  * transparent) / 0x0f;
#endif
						color = SLIM_COLOR_ARGB12(SLIM_COLOR_TRANSPARENTNEW(SLIM_COLOR_ARGB12_PEEK_ALPHA(color), SLIM_COLOR_ARGB12_PEEK_ALPHA(dst_color)),red, green, blue);
						
					}
					if (!in_fill0)
						SLIM_POKE_16_NE_AL(dest_p, color);
					else
						SLIM_POKE_16_NE_AL(dest_p, 0);
				}
				
				
				src_p += 2;
				dest_p += 2;
				}
				
				
#ifdef PERFORMANCE 
				
			}
			else
			{
				if (in_fill0)
					slim_memset(dest_p, 0, bytes);	
				else
					slim_memcpy(dest_p, src_p, bytes);
			}
#endif
			src_pixel += src_rowbytes;
			dest_pixel += dest_rowbytes;
		}
		TWWWPixelMap_UnlockPixel(out_pixmap);
		TWWWPixelMap_UnlockPixel(self);
}

static slim_bool IsWholeScreen(TRect *in_dest_r)
{
	return in_dest_r->fX == 0 && in_dest_r->fY == 0 /*&& in_dest_r->fWidth == 720 && in_dest_r->fHeight == 576*/;
}

extern slim_bool bg_image;

static void
TWWWPixelMap_BitBltToSameType_ARGB12(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	if(bg_image==slim_false)
	{
		RealBitblt(self, in_src_x, in_src_y,out_pixmap, in_dest_r,slim_false);
		return;
	}

	if (IsWholeScreen(in_dest_r) && !bg_drawn)
	{ 
		RealBitblt(self, in_src_x, in_src_y,out_pixmap, in_dest_r,slim_false);
		bg_drawn = slim_true;
	}
	else
		RealBitblt(self, in_src_x, in_src_y,out_pixmap, in_dest_r,slim_false);


}

#else /* !STB_PATCHES_135 */

static void
TWWWPixelMap_BitBltToSameType_ARGB12(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *dest_p, *src_p;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef PERFORMANCE
	slim_int x, y, src_rowbytes, dest_rowbytes,bytes;
#else
	slim_int x, y, src_rowbytes, dest_rowbytes;
#endif
#else
	slim_int x, y, src_rowbytes, dest_rowbytes,bytes;
#endif
	TColor color;

	TColor dst_color;
	unsigned int transparent;
	unsigned int red;
	unsigned int green;
	unsigned int blue;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef PERFORMANCE
	slim_bool opaque=slim_false;
#endif
#else
	slim_bool opaque=slim_false;
#endif
	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	if (!(self->fPixelMapFlag&SLIM_WWWPIXMAP_FLAG_ALLOPAQUE)&&(self->fPixelMapFlag&SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA))
#endif
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef PERFORMANCE
	opaque=slim_true;
#endif
#else
	opaque=slim_true;
#endif
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 2;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 2;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef PERFORMANCE
	bytes = 2 * in_dest_r->fWidth;
#endif
#else
	bytes = 2 * in_dest_r->fWidth;
#endif
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		dest_p = dest_pixel;
#ifdef PERFORMANCE
		if(opaque)
		{
#endif	
		for (x = 0; x < in_dest_r->fWidth; x++){
			color     = SLIM_PEEK_16_NE_AL(src_p);
	
	
			dst_color = SLIM_PEEK_16_NE_AL(dest_p);

#ifdef PERFORMANCE
			if (!(SLIM_COLOR_ARGB12_IS_OPAQUE(color) /*&& SLIM_COLOR_ARGB12_IS_OPAQUE(dst_color)*/)) {
#else
			if (!(SLIM_COLOR_ARGB12_IS_OPAQUE(color) && SLIM_COLOR_ARGB12_IS_OPAQUE(dst_color))) {
#endif
			transparent = SLIM_COLOR_ARGB12_ALPHA_TO_OPAQUE(SLIM_COLOR_ARGB12_PEEK_ALPHA(color));
#ifdef USE_ARGB4444CLUT
				red   = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_RED(transparent, color, dst_color)];
				green = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_GREEN(transparent, color, dst_color)];
				blue  = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_BLUE(transparent, color, dst_color)];
#else
				red   = (SLIM_COLOR_ARGB12_PEEK_RED(dst_color)   * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_RED(color)   * transparent) / 0x0f;
				green = (SLIM_COLOR_ARGB12_PEEK_GREEN(dst_color) * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_GREEN(color) * transparent) / 0x0f;
				blue  = (SLIM_COLOR_ARGB12_PEEK_BLUE(dst_color)  * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_BLUE(color)  * transparent) / 0x0f;
#endif
				color = SLIM_COLOR_ARGB12(SLIM_COLOR_TRANSPARENTNEW(SLIM_COLOR_ARGB12_PEEK_ALPHA(color), SLIM_COLOR_ARGB12_PEEK_ALPHA(dst_color)),red, green, blue);
			}

			SLIM_POKE_16_NE_AL(dest_p, color);
			src_p += 2;
			dest_p += 2;
		}
#ifdef PERFORMANCE 
			
		}
		else
		{
			slim_memcpy(dest_p, src_p, bytes);
		}
#endif
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}
#endif /* STB_PATCHES_135 */


static slim_bool
TWWWPixelMap_Optimize_ARGB12(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *pixels;
	slim_int n, x, y;

	slim_bool static_pixmap = slim_false;
	TWWWPixelMap out_pixmap;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
#ifndef SLIM_CONFIG_COLOR_RGB
	SLIM_ASSERT(slim_false);
#endif

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		p = pixel = pixels;
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
			    c = SLIM_PEEK_32_NE_AL(pixel);
			    /* AAAA RRRR GGGG BBBB -> AA RR GG BB */
			    SLIM_POKE_16_NE_AL(p, ((c >> 16) & 0xf000) | ((c >> 12) & 0x0f00) | ((c >> 8) & 0x00f0) | ((c >> 4) & 0x000f));
			    pixel += 4;
			    p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
		n = SLIM_ROUNDUP_P2(self->fWidth * 2, SLIM_WWWPIXMAP_SCANLINEALIGN) * self->fHeight;
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		SLIM_WWWPIXMAP_HANDLE_REALLOC(self->u.Handle.fPixel, n);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

		TWWWPixelMap_ChangeType(self, SLIM_WWWPIXMAP_ARGB12);
		break;
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGB16:
		pixels = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		pixel = p = pixels;
/* HACK for resources since UIEditor supports ARGB12 */	    
		if ((self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DATAMASK) == SLIM_WWWPIXMAP_FLAG_STATIC)
		{
			static_pixmap = slim_true;
			TWWWPixelMap_Initialize(&out_pixmap, self->fPixelMapClassPool);
			TWWWPixelMap_SetType(&out_pixmap, in_to_type);
			TWWWPixelMap_SetSize(&out_pixmap, self->fWidth, self->fHeight);
		    
			if (!TWWWPixelMap_AllocPixels(&out_pixmap))
				return slim_false;

			p = SLIM_WWWPIXMAP_HANDLE_LOCK(out_pixmap.u.Handle.fPixel);
		}
/* END HACK */	    
		for (y = 0; y < self->fHeight; y++){
			for (x = 0; x < self->fWidth; x++){
				c = SLIM_PEEK_16_NE_AL(pixel);
				if (self->fPixelMapType == SLIM_WWWPIXMAP_RGB16)
				{
				    /* RRRR RGGG GGGB BBBB (565) -> AAAA RRRR GGGG BBBB */
				    SLIM_POKE_16_NE_AL(p, ((c >> 4) & 0x0f00) | ((c >> 3) & 0x00f0) | ((c >> 1) & 0x000f));
				}else{
				    /* ARRR RRGG GGGB BBBB (1555) -> AAAA RRRR GGGG BBBB */
				    SLIM_POKE_16_NE_AL(p, ((c >> 3) & 0xf000) | ((c >> 3) & 0x0f00) | ((c >> 2) & 0x00f0) | ((c >> 1) & 0x000f));
				}
				pixel += 2;
				p += 2;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
			pixel = SLIM_ROUNDUP_A_P2(pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
/* HACK */
		if (static_pixmap)
		{
			SLIM_WWWPIXMAP_HANDLE_UNLOCK(out_pixmap.u.Handle.fPixel);
		    
			self->u.Handle.fPixel   = out_pixmap.u.Handle.fPixel;
			self->u.Handle.fMask    = out_pixmap.u.Handle.fMask;
			self->u.Handle.fPalette = out_pixmap.u.Handle.fPalette;

			self->u.Static.fPixel   = out_pixmap.u.Handle.fPixel;
			self->u.Static.fMask    = out_pixmap.u.Handle.fMask;
			self->u.Static.fPalette = out_pixmap.u.Handle.fPalette;
		    
			self->fPixelMapFlag = (self->fPixelMapFlag & ~SLIM_WWWPIXMAP_FLAG_DATAMASK) | SLIM_WWWPIXMAP_FLAG_HANDLE;
		}
/* END HACK */	    
		TWWWPixelMap_ChangeType(self, SLIM_WWWPIXMAP_ARGB12);

		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static void
TWWWPixelMap_StretchBltToSameType_ARGB12(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;
	TColor color;

	TColor dst_color;
	unsigned int transparent;
	unsigned int red;
	unsigned int green;
	unsigned int blue;

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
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
			color     = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
			dst_color = SLIM_PEEK_16_NE_AL(dest_p);
			if (!(SLIM_COLOR_ARGB12_IS_OPAQUE(color) && SLIM_COLOR_ARGB12_IS_OPAQUE(dst_color))) {
				transparent = SLIM_COLOR_ARGB12_ALPHA_TO_OPAQUE(SLIM_COLOR_ARGB12_PEEK_ALPHA(color));
#ifdef USE_ARGB4444CLUT
				red   = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_RED(transparent, color, dst_color)];
				green = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_GREEN(transparent, color, dst_color)];
				blue  = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_BLUE(transparent, color, dst_color)];
#else
				red   = (SLIM_COLOR_ARGB12_PEEK_RED(dst_color)   * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_RED(color)   * transparent) / 0x0f;
				green = (SLIM_COLOR_ARGB12_PEEK_GREEN(dst_color) * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_GREEN(color) * transparent) / 0x0f;
				blue  = (SLIM_COLOR_ARGB12_PEEK_BLUE(dst_color)  * (0x0f - transparent) + SLIM_COLOR_ARGB12_PEEK_BLUE(color)  * transparent) / 0x0f;
#endif
				color = SLIM_COLOR_ARGB12(SLIM_COLOR_TRANSPARENTNEW(SLIM_COLOR_ARGB12_PEEK_ALPHA(color), SLIM_COLOR_ARGB12_PEEK_ALPHA(dst_color)),red, green, blue);
			}
	        SLIM_POKE_16_NE_AL(dest_p, color);

			dest_p += 2;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRectTransp_ARGB12(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_16_NE_AL(pixel, SLIM_COLOR_ARGB12_TRANSPARENT);
			pixel += 2;
		}
		pixel0 += rowbytes;
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_ARGB12(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	slim_bool opaque;
#endif
	slim_int bytes = 2 * in_r->fWidth;

	
	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	opaque = SLIM_COLOR_ARGB12_IS_OPAQUE(in_color);
	
#ifdef STB_PATCHES_135
	if(bg_image==slim_false){
	pixel = pixel0;
	for (x = 0; x < in_r->fWidth; x++){
		SLIM_POKE_16_NE_AL(pixel, 0x0FFF);
		pixel += 2;
	}
	pixel = pixel0;
	for (y = 1; y < in_r->fHeight; y++){
		pixel += rowbytes;
		slim_memcpy(pixel, pixel0, bytes);
		
	}
	}
#endif /* STB_PATCHES_135 */

	if(opaque)
	{
#endif		
		
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_16_NE_AL(pixel, in_color);
			pixel += 2;
		}
		pixel = pixel0;
		for (y = 1; y < in_r->fHeight; y++){
			pixel += rowbytes;
			slim_memcpy(pixel, pixel0, bytes);
			
		}
		self->fPixelMapFlag|= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		self->fPixelMapFlag&= ~SLIM_WWWPIXMAP_FLAG_TRANSPARENT;
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
		self->fPixelMapFlag&= ~SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
	}
	else
	{
		TColor dst_color, color;
		unsigned int red, red_semi;
		unsigned int green, green_semi;
		unsigned int blue, blue_semi;
		unsigned int transparent, peek_alpha;
		unsigned int subtract;

		peek_alpha = SLIM_COLOR_ARGB12_PEEK_ALPHA(in_color);
		transparent = SLIM_COLOR_ARGB12_ALPHA_TO_OPAQUE(peek_alpha);
		red_semi = SLIM_COLOR_ARGB12_PEEK_RED(in_color)   * transparent;
		green_semi = SLIM_COLOR_ARGB12_PEEK_GREEN(in_color) * transparent;
		blue_semi = SLIM_COLOR_ARGB12_PEEK_BLUE(in_color)  * transparent;
		subtract= 0x0f - transparent;
		
			color = in_color;
		
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				dst_color = SLIM_PEEK_16_NE_AL(pixel);
#ifdef STB_PATCHES_135
				if(in_color != dst_color){
#endif /* STB_PATCHES_135 */
 				if (!SLIM_COLOR_ARGB12_IS_TRANSPARENT(dst_color)) {

#ifdef USE_ARGB4444CLUT
					red   = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_RED(transparent, in_color, dst_color)];
					green = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_GREEN(transparent, in_color, dst_color)];
					blue  = argb4444_clut[SLIM_COLOR_ARGB12_LOOKUP_BLUE(transparent, in_color, dst_color)];
#else
					red   = (SLIM_COLOR_ARGB12_PEEK_RED(dst_color)   * (subtract) + red_semi) >> 4;
					green = (SLIM_COLOR_ARGB12_PEEK_GREEN(dst_color) * (subtract) + green_semi) >> 4;
					blue  = (SLIM_COLOR_ARGB12_PEEK_BLUE(dst_color)  * (subtract) + blue_semi) >> 4;
#endif			    
					color = SLIM_COLOR_ARGB12(SLIM_COLOR_TRANSPARENTNEW(peek_alpha, SLIM_COLOR_ARGB12_PEEK_ALPHA(dst_color)),red, green, blue);
			}
#ifdef STB_PATCHES_135
			}
#endif /* STB_PATCHES_135 */
			SLIM_POKE_16_NE_AL(pixel, color);
			pixel += 2;
		}
		pixel0 += rowbytes;
	}
		self->fPixelMapFlag&= ~SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		self->fPixelMapFlag|= SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
	}
#endif
	TWWWPixelMap_UnlockPixel(self);

}

#if !defined STB_PATCHES_135 && !defined WIN32
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
void pixelmapCopyAreaPeer(TWWWPixelMap *in_context, TRect *in_rect, slim_int in_dx, slim_int in_dy);
#endif /* ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER */
#endif /* STB_PATCHES_135 */
void
WWWPixelMap_ARGB12_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_ARGB12;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_ARGB12;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_ARGB12;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_ARGB12;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_ARGB12;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_ARGB12;
#if !defined STB_PATCHES_135 && !defined WIN32
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	in_class->fCopyAreaProc = pixelmapCopyAreaPeer;
#else /* !ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER */
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
#endif /* ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER */
#else
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
#endif /* STB_PATCHES_135 */
}
#endif /* ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS */


#endif
