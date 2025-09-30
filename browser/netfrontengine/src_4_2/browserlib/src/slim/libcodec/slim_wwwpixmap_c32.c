/*
	slim_wwwpixmap_c32.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/wave/wvpeer.h>

#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
#define SLIM_COLOR_ARGB32_IS_OPAQUE(c) (((c)&0xFF000000)==0x00000000)
#define SLIM_COLOR_ARGB32_IS_TRANSPARENT(c) (((c)&0xFF000000)==0xFF000000)
#define SLIM_COLOR_TRANSPARENTNEW(a1, a2) (a1 & a2)
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
#define SLIM_COLOR_ARGB32_IS_OPAQUE(c) (((c)&0xFF000000)==0xFF000000)
#define SLIM_COLOR_ARGB32_IS_TRANSPARENT(c) (((c)&0xFF000000)==0x00000000)
#define SLIM_COLOR_TRANSPARENTNEW(a1, a2) (a1 | a2)
#endif

static void
TWWWPixelMap_FillRectTransp_ARGB32(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 4;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_32_NE_AL(pixel, SLIM_COLOR_TRANSPARENT);
			pixel += 4;
		}
		pixel0 += rowbytes;
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_ARGB32(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	slim_bool opaque;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	/*slim_int bytes = 4 * in_r->fWidth;*/
#else
	slim_int bytes = 4 * in_r->fWidth;
#endif
#endif

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 4;
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
		opaque = SLIM_COLOR_ARGB32_IS_OPAQUE(in_color);
		
		if(opaque)
		{
#endif

	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_32_NE_AL(pixel, in_color);
			pixel += 4;
		}
		pixel0 += rowbytes;
	}

	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
			self->fPixelMapFlag&= ~SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
				
		}
		else
		{
			TColor dst_color, color;
#ifndef STB_PATCHES_175
	/* skipping completely this part otherwise we have problems when hiding the application
	   because when refreshing the desktop with black transparent the result is actually blended with the background */
			unsigned int red, semi_red;
			unsigned int green, semi_green;
			unsigned int blue, semi_blue;
			unsigned int transparent, peek_alpha;
			unsigned int subtract;
			peek_alpha = SLIM_COLOR_PEEK_ALPHA(in_color);
			transparent = SLIM_COLOR_ALPHA_TO_OPAQUE(peek_alpha);
			semi_red = SLIM_COLOR_PEEK_RED(in_color)   * transparent;
			semi_green = SLIM_COLOR_PEEK_GREEN(in_color) * transparent;
			semi_blue = SLIM_COLOR_PEEK_BLUE(in_color)	* transparent;
			
			subtract = 0xff - transparent;
#endif /*STB_PATCHES_175*/

			color	  = in_color;
	
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				for (x = 0; x < in_r->fWidth; x++){
#ifndef STB_PATCHES_175
	/* skipping completely this part otherwise we have problems when hiding the application */
					dst_color = SLIM_PEEK_32_NE_AL(pixel);
#ifdef STB_PATCHES_174
					if ( (!SLIM_COLOR_ARGB32_IS_TRANSPARENT(dst_color)) && (SLIM_COLOR_TRANSPARENT != color) ) {
#else
					if (!SLIM_COLOR_ARGB32_IS_TRANSPARENT(dst_color)) {
#endif
						red   = (SLIM_COLOR_PEEK_RED(dst_color)   * (subtract) + semi_red) >> 8; 
						green = (SLIM_COLOR_PEEK_GREEN(dst_color) * (subtract) + semi_green) >> 8; 
						blue  = (SLIM_COLOR_PEEK_BLUE(dst_color)  * (subtract) + semi_blue) >> 8; 
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
						color = SLIM_COLOR_ARGB(SLIM_COLOR_TRANSPARENTNEW(peek_alpha, SLIM_COLOR_PEEK_ALPHA(dst_color)),red, green, blue);
#else
						color = SLIM_COLOR_ARGB(SLIM_COLOR_ALPHA_OPAQUE, red, green, blue);
#endif
					}
#endif /*STB_PATCHES_175*/
					SLIM_POKE_32_NE_AL(pixel, color);
				pixel += 4;
			}
			pixel0 += rowbytes;
		}
			self->fPixelMapFlag&= ~SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
			self->fPixelMapFlag|= SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
		}
#endif
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighbor_ARGB32(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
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
			SLIM_POKE_32_NE_AL(dest_pixel, SLIM_PEEK_32_NE_AL(pixel + src_x * 4));
			dest_pixel += 4;
		}
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighborFixedPoint_ARGB32(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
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
	SLIM_ASSERT(TWWWPixelMap_BytesPerPixel(self) == 4);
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
		dest_pixel_limit = dest_pixel0 + in_dest_r->fWidth * 4;
		fxp_src_texel_x = SLIM_WWWPIXMAP_FIXEDPOINT_IMUL(fxp_texel_delta_x, in_dest_r->fX);
		fxp_src_texel_x += fxp_texel_delta_x / 2;	/* offset for nearest-neighbor-pixel */
		while (dest_pixel < dest_pixel_limit) {
			src_pixel_x = SLIM_WWWPIXMAP_FIXEDPOINT_INT(fxp_src_texel_x);
			SLIM_POKE_32_NE_AL(dest_pixel, SLIM_PEEK_32_NE_AL(src_pixel + src_pixel_x * 4));
			SLIM_ASSERT(src_pixel_x < (slim_word)self->fWidth);
			fxp_src_texel_x += fxp_texel_delta_x;
			dest_pixel += 4;
		}

		fxp_src_texel_y += fxp_texel_delta_y;
		dest_pixel0 += out_pixmap->fRowBytes;
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_Resize_ARGB32(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
						   TWWWPixelMap *out_pixmap)
{
#ifdef STB_EXT_RESIZE_IMG
	return wavePixelMapResizeARGB32Peer(self, in_width, in_height, in_dest_r, out_pixmap);
#else
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT:
		return TWWWPixelMap_ResizeNearestNeighborFixedPoint_ARGB32(self, in_width, in_height, in_dest_r, out_pixmap);
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_ARGB32(self, in_width, in_height, in_dest_r, out_pixmap);
	}
#endif
}

static void
TWWWPixelMap_BitBltToSameType_ARGB32(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *dest_p, *src_p;
	slim_int x, y, src_rowbytes, dest_rowbytes;
	TColor color;
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
		TColor dst_color;
		unsigned int transparent;
		unsigned int red;
		unsigned int green;
		unsigned int blue;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		slim_int bytes;
		slim_bool opaque = slim_false;
#endif
#endif

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32);

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 4;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 4;

	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
			bytes = 4 * in_dest_r->fWidth;
		if((self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_ALLOPAQUE) && !(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA))
		opaque = slim_true;
#endif
#endif

	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		dest_p = dest_pixel;
		for (x = 0; x < in_dest_r->fWidth; x++){
			color = SLIM_PEEK_32_NE_AL(src_p);
			
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
			if (!SLIM_COLOR_ARGB32_IS_OPAQUE(color)) {
				dst_color = SLIM_PEEK_32_NE_AL(dest_p);
									
				transparent = SLIM_COLOR_ALPHA_TO_OPAQUE(SLIM_COLOR_PEEK_ALPHA(color));
				red   = (SLIM_COLOR_PEEK_RED(dst_color)   * (0xff - transparent) + SLIM_COLOR_PEEK_RED(color)	* transparent) / 0xff;
				green = (SLIM_COLOR_PEEK_GREEN(dst_color) * (0xff - transparent) + SLIM_COLOR_PEEK_GREEN(color) * transparent) / 0xff;
				blue  = (SLIM_COLOR_PEEK_BLUE(dst_color)  * (0xff - transparent) + SLIM_COLOR_PEEK_BLUE(color)	* transparent) / 0xff;
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
				color = SLIM_COLOR_ARGB(SLIM_COLOR_TRANSPARENTNEW(SLIM_COLOR_PEEK_ALPHA(color), SLIM_COLOR_PEEK_ALPHA(dst_color)),red, green, blue);
#else
				color = SLIM_COLOR_ARGB(SLIM_COLOR_ALPHA_OPAQUE, red, green, blue);
#endif
			}
							
			SLIM_POKE_32_NE_AL(dest_p, color);
#else
			/* Ugh!: alpha blending */
			if (SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_ALPHA(color))) {
				SLIM_POKE_32_NE_AL(dest_p, color);
			}
#endif
			
			src_p += 4;
			dest_p += 4;
		}
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToSameType_ARGB32(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;
	TColor color;

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32);

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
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
			color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
			/* Ugh!: alpha blending */
			if (SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_ALPHA(color))) {
				SLIM_POKE_32_NE_AL(dest_p, color);
			}
			dest_p += 4;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_Optimize_ARGB32(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *src_pixel, *src_mask, *src_palette, *dest_pixel, *dest_mask, *mask_s;
	slim_int x, y, valid_lines;
	TWWWPixelMap pixmap;

	SLIM_STRUCT_UNINITIALIZE(c);

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));

	switch(self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB16:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_NE_AL(src_pixel);
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_RGB(
					((c & 0xf800) >> 8), ((c & 0x07e0) >> 3), ((c & 0x001f) << 3)));
				src_pixel += 2;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_RE_AL(src_pixel);
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_RGB(
					((c & 0xf800) >> 8), ((c & 0x07e0) >> 3), ((c & 0x001f) << 3)));
				src_pixel += 2;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		mask_s = src_mask;
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_NE_AL(src_pixel);
				if (SLIM_COLOR_ALPHA_IS_OPAQUE(*mask_s)) {
					SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_RGB(
						((c & 0xf800) >> 8), ((c & 0x07e0) >> 3), ((c & 0x001f) << 3)));
				} else {
					SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_TRANSPARENT);
				}
				src_pixel += 2;
				mask_s++;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			mask_s = SLIM_ROUNDUP_A_P2(mask_s, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		mask_s = src_mask;
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_RE_AL(src_pixel);
				if (SLIM_COLOR_ALPHA_IS_OPAQUE(*mask_s)) {
					SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_RGB(
						((c & 0xf800) >> 8), ((c & 0x07e0) >> 3), ((c & 0x001f) << 3)));
				} else {
					SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_TRANSPARENT);
				}
				src_pixel += 2;
				mask_s++;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			mask_s = SLIM_ROUNDUP_A_P2(mask_s, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_ARGB16:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_NE_AL(src_pixel);
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_ARGB(
					((c & 0x8000) ? 0xff : 0x00),
					((c & 0x7c00) >> 7), ((c & 0x03e0) >> 2), ((c & 0x001f) << 3)));
				src_pixel += 2;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_ARGB16_RE:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_RE_AL(src_pixel);
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_ARGB(
					((c & 0x8000) ? 0xff : 0x00),
					((c & 0x7c00) >> 7), ((c & 0x03e0) >> 2), ((c & 0x001f) << 3)));
				src_pixel += 2;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_RGAB16:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_NE_AL(src_pixel);
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_ARGB(
					((c & 0x0020) ? 0x00 : 0xff),
					((c & 0xf800) >> 8), ((c & 0x07c0) >> 3), ((c & 0x001f) << 3)));
				src_pixel += 2;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_RGB12:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = SLIM_PEEK_16_NE_AL(src_pixel);
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_RGB(
					((c & 0x0f00) >> 4), (c & 0x00f0), ((c & 0x000f) << 4)));
				src_pixel += 2;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
		break;
	case SLIM_WWWPIXMAP_RGB8:
		TWWWPixelMap_Initialize(&pixmap, self->fPixelMapClassPool);
		TWWWPixelMap_SetType(&pixmap, in_to_type);
		TWWWPixelMap_SetSize(&pixmap, self->fWidth, self->fHeight);
		if (!TWWWPixelMap_AllocPixels(&pixmap))
			return slim_false;

		valid_lines = self->fValidLines;
		src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
		dest_pixel = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
		for (y = 0; y < self->fHeight; y++) {
			for (x = 0; x < self->fWidth; x++) {
				c = *src_pixel;
				SLIM_POKE_32_NE_AL(dest_pixel, SLIM_COLOR_RGB(
					(c & 0x00e0), ((c & 0x001c) << 3), ((c & 0x0003) << 6)));
				src_pixel++;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_Finalize(self);
		slim_memcpy(self, &pixmap, sizeof(TWWWPixelMap)); /* move */
		self->fValidLines = valid_lines;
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
				c = SLIM_PEEK_32_NE_AL(src_palette + *src_pixel * 4);
				SLIM_POKE_32_NE_AL(dest_pixel, c);
				src_pixel++;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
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
					c = SLIM_PEEK_32_NE_AL(src_palette + ((*src_pixel & 0x0f) << 2));
					src_pixel++;
				} else {
					c = SLIM_PEEK_32_NE_AL(src_palette + ((*src_pixel & 0xf0) >> 2));
				}
				SLIM_POKE_32_NE_AL(dest_pixel, c);
				dest_pixel += 4;
			}
			if ((x & 1) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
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
					c = SLIM_PEEK_32_NE_AL(src_palette + ((*src_pixel & 0xc0) >> 4));
					break;
				case 1:
					c = SLIM_PEEK_32_NE_AL(src_palette + ((*src_pixel & 0x30) >> 2));
					break;
				case 2:
					c = SLIM_PEEK_32_NE_AL(src_palette + (*src_pixel & 0x0c));
					break;
				case 3:
					c = SLIM_PEEK_32_NE_AL(src_palette + ((*src_pixel & 0x03) << 2));
					src_pixel++;
					break;
				}
				SLIM_POKE_32_NE_AL(dest_pixel, c);
				dest_pixel += 4;
			}
			if ((x & 3) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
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
				c = SLIM_PEEK_32_NE_AL(src_palette + ((*src_pixel & (0x80 >> (x & 7))) ? 4 : 0));
				if ((x & 7) == 7)
					src_pixel++;
				SLIM_POKE_32_NE_AL(dest_pixel, c);
				dest_pixel += 4;
			}
			if ((x & 7) != 0)
				src_pixel++;
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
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

#if defined STB_PATCHES_105 && !defined WIN32
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
void pixelmapCopyAreaPeer(TWWWPixelMap *in_context, TRect *in_rect, slim_int in_dx, slim_int in_dy);
#endif
#endif


void
WWWPixelMap_ARGB32_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_ARGB32;
	in_class->fBytesPerPixel = 4;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
#ifdef STB_EXT_PIXMAP_FILLRECT_BITBLT
	in_class->fFillRectTranspProc = wavePixelMapFillRectTranspARGB32Peer;
	in_class->fFillRectProc = wavePixelMapFillRectARGB32Peer;
	in_class->fBitBltToSameTypeProc = wavePixelMapBitBltToSameTypeARGB32Peer;
#else
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_ARGB32;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_ARGB32;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_ARGB32;
#endif /* STB_EXT_PIXMAP_FILLRECT_BITBLT */
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_ARGB32;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_ARGB32;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_ARGB32;
	in_class->fCopyAreaProc = slim_nil;
}

static void
TWWWPixelMap_BitBltToSameType_RGB32(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel;
	slim_int y, src_rowbytes, dest_rowbytes;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB32 && (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32 || out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32)) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL32 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL32));

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 4;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 4;
	for (y = 0; y < in_dest_r->fHeight; y++){
		slim_memcpy(dest_pixel, src_pixel, in_dest_r->fWidth * 4);
		src_pixel += src_rowbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToSameType_RGB32(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *dest_pixel, *src_p, *dest_p;
	slim_int src_rowbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y;

	SLIM_ASSERT(
		(self->fPixelMapType == SLIM_WWWPIXMAP_RGB32 && (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32 || out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32)) ||
		(self->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL32 && out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL32));

	src_pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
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
			SLIM_POKE_32_NE_AL(dest_p, SLIM_PEEK_32_NE_AL(src_p + src_x * 4));
			dest_p += 4;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_CopyArea_RGB32(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	slim_byte *pixel, *src_pixel, *dest_pixel;
	slim_int rowbytes, y;

	pixel = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	src_pixel = pixel + in_rect->fY * rowbytes + in_rect->fX * 4;
	dest_pixel = src_pixel + in_dy * rowbytes + in_dx * 4;
	if (dest_pixel < src_pixel) {
		for(y = 0; y < in_rect->fHeight; y++) {
			slim_memcpy(dest_pixel, src_pixel, in_rect->fWidth * 4);
			src_pixel += rowbytes;
			dest_pixel += rowbytes;
		}
	} else {
		src_pixel += in_rect->fHeight * rowbytes;
		dest_pixel += in_rect->fHeight * rowbytes;
		for(y = in_rect->fHeight - 1; y >= 0; y--) {
			src_pixel -= rowbytes;
			dest_pixel -= rowbytes;
			slim_memmove(dest_pixel, src_pixel, in_rect->fWidth * 4);
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGB32_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB32;
	in_class->fBytesPerPixel = 4;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
#ifdef STB_EXT_PIXMAP_FILLRECT_BITBLT
	in_class->fFillRectTranspProc = wavePixelMapFillRectTranspARGB32Peer;
	in_class->fFillRectProc = wavePixelMapFillRectARGB32Peer;
#else
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_ARGB32;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_ARGB32;
#endif /* STB_EXT_PIXMAP_FILLRECT_BITBLT */
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_ARGB32;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB32;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_ARGB32;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB32;

#if defined STB_PATCHES_105 && !defined WIN32
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	in_class->fCopyAreaProc = pixelmapCopyAreaPeer;
#else
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB32;
#endif
#else /* !STB_PATCHES_105 */
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB32;
#endif /* end of STB_PATCHES_105*/
}

/* RGB32MASK */
static slim_bool
TWWWPixelMap_Optimize_RGB32MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *mask, *pixels, *mask_p, *src_pixel, *src_mask,
		*src_palette, *dest_pixel, *dest_mask;
	slim_int x, y, valid_lines;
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
				SLIM_POKE_32_NE_AL(p, c);
				*mask_p = (slim_byte)SLIM_COLOR_PEEK_ALPHA(c);
				pixel += 4;
				p += 4;
				mask_p += 1;
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		TWWWPixelMap_UnlockPixel(self);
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
				c = SLIM_PEEK_32_NE_AL(src_palette + *src_pixel * 4);
				SLIM_POKE_32_NE_AL(dest_pixel, c);
				src_pixel++;
				dest_pixel += 4;
			}
			src_pixel = SLIM_ROUNDUP_A_P2(src_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
			dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		}
		switch (self->fPaletteType){ /* correct ? */
		case SLIM_WWWPIXMAP_RGB32:
		case SLIM_WWWPIXMAP_RGB32MASK:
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
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX1:
		return TWWWPixelMap_Optimize_ARGB32(self, in_to_type);
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static slim_bool
TWWWPixelMap_ResizeNearestNeighbor_RGB32MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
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
	for (dest_y = in_dest_r->fY; dest_y < bottom; dest_y++){
		src_y = (dest_y * self->fHeight + off_y) / in_height;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		pixel = src_pixel + src_y * self->fRowBytes;
		mask = src_mask + src_y * self->fMaskRowBytes;
		for (dest_x = in_dest_r->fX; dest_x < right; dest_x++){
			src_x = (dest_x * self->fWidth + off_x) / in_width;	/* Ugh!: divide by zero */
			SLIM_POKE_32_NE_AL(dest_pixel, SLIM_PEEK_32_NE_AL(pixel + src_x * 4));
			dest_pixel += 4;
			*dest_mask = *(mask + src_x);
			dest_mask++;
		}
		dest_pixel = SLIM_ROUNDUP_A_P2(dest_pixel, SLIM_WWWPIXMAP_SCANLINEALIGN);
		dest_mask = SLIM_ROUNDUP_A_P2(dest_mask, SLIM_WWWPIXMAP_MASKLINEALIGN);
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_Resize_RGB32MASK(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
							  TWWWPixelMap *out_pixmap)
{
	slim_int resize_algorithm;

	resize_algorithm = TWWWPixelMap_DetermineResizeAlgorithm(self, in_width, in_height);
	switch (resize_algorithm) {
	case SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR:
	default:
		return TWWWPixelMap_ResizeNearestNeighbor_RGB32MASK(self, in_width, in_height, in_dest_r, out_pixmap);
	}
}

static void
TWWWPixelMap_BitBltToSameType_RGB32MASK(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel, *src_pixel, *src_mask, *dest_p, *src_p, *src_m;
	slim_int x, y, src_rowbytes, src_maskbytes, dest_rowbytes;
	TColor color;

	SLIM_ASSERT(out_pixmap->fPixelMapClass->fBytesPerPixel == 4);

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel += src_rowbytes * in_src_y + in_src_x * 4;
	src_mask += src_maskbytes * in_src_y + in_src_x;
	dest_pixel += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 4;
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_p = src_pixel;
		src_m = src_mask;
		dest_p = dest_pixel;
		for (x = 0; x < in_dest_r->fWidth; x++){
			color = SLIM_PEEK_32_NE_AL(src_p);
			/* Ugh!: alpha blending */
			if (*src_m != SLIM_COLOR_ALPHA_TRANSPARENT) {
				SLIM_POKE_32_NE_AL(dest_p, color);
			}
			src_p += 4;
			src_m++;
			dest_p += 4;
		}
		src_pixel += src_rowbytes;
		src_mask += src_maskbytes;
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToSameType_RGB32MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *src_p, *dest_p, *mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, mask;
	TColor color;

	SLIM_ASSERT(out_pixmap->fPixelMapClass->fBytesPerPixel == 4);

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	for (dest_y = top; dest_y < bottom; dest_y++){
		src_y = dest_y * self->fHeight / in_dest_r->fHeight;	/* Ugh!: divide by zero */
		if (src_y >= self->fValidLines)
			break;
		src_p = src_pixel + src_rowbytes;
		mask_p = src_mask + src_y * src_maskbytes;
		dest_p = dest_pixel;
		for (dest_x = left; dest_x < right; dest_x++){
			src_x = dest_x * self->fWidth / in_dest_r->fWidth;	/* Ugh!: divide by zero */
			color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
			/* Ugh!: alpha blending */
			mask = *(mask_p + src_x);
			if (mask != SLIM_COLOR_ALPHA_TRANSPARENT) {
				SLIM_POKE_32_NE_AL(dest_p, color);
			}
			dest_p += 4;
		}
		dest_pixel += dest_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

void
WWWPixelMap_RGB32MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB32MASK;
	in_class->fBytesPerPixel = 4;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = slim_nil;
	in_class->fFillRectProc = slim_nil;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB32MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB32MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB32MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB32MASK;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB32;
}


/* SPECIAL32, SPECIAL32MASK */

#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
static void
TWWWPixelMap_FillRectTransp_SPECIAL32MASK(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 4;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			mask = mask0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_32_NE_AL(pixel, 0);
				*mask = SLIM_COLOR_ALPHA_TRANSPARENT;
				pixel += 4;
				mask++;
			}
			pixel0 += rowbytes;
			mask0 += maskrowbytes;
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_32_NE_AL(pixel, 0);
				pixel += 4;
			}
			pixel0 += rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_FillRect_SPECIAL32MASK(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 4;
	if (mask0) {
		maskrowbytes = self->fMaskRowBytes;
		mask0 += maskrowbytes * in_r->fY + in_r->fX;
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			mask = mask0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_32_NE_AL(pixel, in_color);
				*mask = SLIM_COLOR_ALPHA_OPAQUE;
				pixel += 4;
				mask++;
			}
			pixel0 += rowbytes;
			mask0 += maskrowbytes;
		}
	} else {
		for (y = 0; y < in_r->fHeight; y++){
			pixel = pixel0;
			for (x = 0; x < in_r->fWidth; x++){
				SLIM_POKE_32_NE_AL(pixel, in_color);
				pixel += 4;
			}
			pixel0 += rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

static slim_bool
TWWWPixelMap_Optimize_SPECIAL32MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	slim_byte *mask, *pixels;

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
		SLIM_LOG_FUNCENTER(PixelMap, Optimize, 0, ("%d->%d width=%d height=%d", self->fPixelMapType, in_to_type, self->fWidth, self->fHeight));
		slimPixelMapOptimizePeer(self->fPixelMapType, self->fWidth, self->fHeight, pixels, mask, slim_nil, in_to_type);
		SLIM_LOG_FUNCEXIT((""));
		TWWWPixelMap_UnlockPixel(self);
		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_ARGB32(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

void
WWWPixelMap_SPECIAL32MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_SPECIAL32MASK;
	in_class->fBytesPerPixel = 4;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_SPECIAL32MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_SPECIAL32MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB32MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB32MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_SPECIAL32MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB32MASK;
	in_class->fCopyAreaProc = slim_nil;
}

static void
TWWWPixelMap_BitBltToSameType_SPECIAL32(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_BitBltToSameType_RGB32(self, in_src_x, in_src_y, out_pixmap, in_dest_r);
		return;
	}
	/* not yet */
	SLIM_ASSERT(slim_false);
}

static void
TWWWPixelMap_StretchBltToSameType_SPECIAL32(TWWWPixelMap *self, TWWWPixelMap *out_pixmap,
									  TRect *in_dest_r, TRect *in_clip_r)
{
	if (TWWWPixelMap_IsAllOpaque(self)) {
		TWWWPixelMap_StretchBltToSameType_RGB32(self, out_pixmap, in_dest_r, in_clip_r);
		return;
	}
	/* not yet */
	SLIM_ASSERT(slim_false);
}

static slim_bool
TWWWPixelMap_Optimize_SPECIAL32(TWWWPixelMap *self, slim_int in_to_type)
{
	slim_byte *pixels;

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
		TWWWPixelMap_ChangeType(self, in_to_type);
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_ARGB32(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

void
WWWPixelMap_SPECIAL32_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_SPECIAL32;
	in_class->fBytesPerPixel = 4;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_SPECIAL32MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_SPECIAL32MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_ARGB32;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_SPECIAL32;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_SPECIAL32;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_SPECIAL32;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB32;
}

#endif
