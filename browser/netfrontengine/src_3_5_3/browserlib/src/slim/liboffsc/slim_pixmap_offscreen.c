/*
	slim_pixmap_offscreen.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwww.h>
#include <slim/liboffsc.h>
#include <slim/offsc/pmoffsc.h>

#ifdef SLIM_CONFIG_USE_OFFSCREEN

#define SLIM_OFFSCREEN_DOTTED_LINE_LENGTH 1
#define SLIM_OFFSCREEN_DOTTED_INTERVAL 1
#define SLIM_OFFSCREEN_DASHED_LINE_LENGTH 3
#define SLIM_OFFSCREEN_DASHED_INTERVAL 3

static void
TWWWPixelMap_AlphaBlendRect(TWWWPixelMap *self, TRect *in_r, TColor in_color)
{
	slim_word color;
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes, src_alpha, dest_alpha, alpha, type;

	type = self->fPixelMapType;
	src_alpha = SLIM_COLOR_PEEK_ALPHA(in_color);
	if (src_alpha == SLIM_COLOR_ALPHA_TRANSPARENT) {
		return;
	}
	if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
		color = slim_color_reduce(in_color, type);
		TWWWPixelMap_FillRect(self, in_r, color);
	} else {
		pixel0 = TWWWPixelMap_LockPixel(self, (void **)&mask0, slim_nil);
		rowbytes = self->fRowBytes;
		maskrowbytes = self->fMaskRowBytes;
		switch (type) {
		case SLIM_WWWPIXMAP_RGB32MASK:
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
			pixel0 += rowbytes * in_r->fY + in_r->fX * 4;
			mask0 += maskrowbytes * in_r->fY + in_r->fX;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				mask = mask0;
				for (x = 0; x < in_r->fWidth; x++){
					color = SLIM_PEEK_32_NE_AL(pixel);
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					SLIM_POKE_32_NE_AL(pixel, color);
					*mask = (slim_byte)alpha;
					pixel += 4;
					mask++;
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB32:
		case SLIM_WWWPIXMAP_ARGB32:
		case SLIM_WWWPIXMAP_SPECIAL32:
			pixel0 += rowbytes * in_r->fY + in_r->fX * 4;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				for (x = 0; x < in_r->fWidth; x++){
					color = SLIM_PEEK_32_NE_AL(pixel);
					dest_alpha = slim_color_alpha(color, type);
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					SLIM_POKE_32_NE_AL(pixel, color);
					pixel += 4;
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB12MASK:
			pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
			mask0 += maskrowbytes * in_r->fY + in_r->fX;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				mask = mask0;
				for (x = 0; x < in_r->fWidth; x++){
					color = SLIM_PEEK_16_NE_AL(pixel);
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					SLIM_POKE_16_NE_AL(pixel, color);
					*mask = (slim_byte)alpha;
					pixel += 2;
					mask++;
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16:
		case SLIM_WWWPIXMAP_ARGB16:
		case SLIM_WWWPIXMAP_RGAB16:
		case SLIM_WWWPIXMAP_RGB12:
		case SLIM_WWWPIXMAP_ARGB12:
			pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				for (x = 0; x < in_r->fWidth; x++){
					color = SLIM_PEEK_16_NE_AL(pixel);
					dest_alpha = slim_color_alpha(color, type);
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					SLIM_POKE_16_NE_AL(pixel, color);
					pixel += 2;
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
			pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
			mask0 += maskrowbytes * in_r->fY + in_r->fX;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				mask = mask0;
				for (x = 0; x < in_r->fWidth; x++){
					color = SLIM_PEEK_16_RE_AL(pixel);
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					SLIM_POKE_16_RE_AL(pixel, color);
					*mask = (slim_byte)alpha;
					pixel += 2;
					mask++;
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16_RE:
		case SLIM_WWWPIXMAP_ARGB16_RE:
			pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				for (x = 0; x < in_r->fWidth; x++){
					color = SLIM_PEEK_16_RE_AL(pixel);
					dest_alpha = slim_color_alpha(color, type);
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					SLIM_POKE_16_RE_AL(pixel, color);
					pixel += 2;
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB8MASK:
			pixel0 += rowbytes * in_r->fY + in_r->fX;
			mask0 += maskrowbytes * in_r->fY + in_r->fX;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				mask = mask0;
				for (x = 0; x < in_r->fWidth; x++){
					color = *pixel;
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					*pixel = (slim_byte)color;
					*mask = (slim_byte)alpha;
					pixel++;
					mask++;
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB8:
		case SLIM_WWWPIXMAP_ARGB8:
			pixel0 += rowbytes * in_r->fY + in_r->fX;
			for (y = 0; y < in_r->fHeight; y++){
				pixel = pixel0;
				for (x = 0; x < in_r->fWidth; x++){
					color = *pixel;
					dest_alpha = slim_color_alpha(color, type);
					color = slim_color_composite(dest_alpha, color, type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					*pixel = (slim_byte)color;
					pixel++;
				}
				pixel0 += rowbytes;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TWWWPixelMap_UnlockPixel(self);
	}
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGB32MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB32MASK || src_type == SLIM_WWWPIXMAP_SPECIAL32MASK);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_ARGB32(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_ARGB32 || src_type == SLIM_WWWPIXMAP_RGB32 || src_type == SLIM_WWWPIXMAP_SPECIAL32);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_reduce(src_color, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGB16MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16MASK || src_type == SLIM_WWWPIXMAP_RGB12MASK);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16 || src_type == SLIM_WWWPIXMAP_RGB12 || src_type == SLIM_WWWPIXMAP_ARGB12);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGB16MASK_RE(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16MASK_RE);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					SLIM_POKE_16_RE_AL(dest_p, src_color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					SLIM_POKE_16_RE_AL(dest_p, src_color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGB16_RE(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_type, dest_type;
	slim_word color, src_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16_RE);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				SLIM_POKE_16_RE_AL(dest_p, src_color);
				*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				*dest_p = (slim_byte)color;
				*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				color = slim_color_convert(src_color, src_type, dest_type);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_ARGB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_type, dest_type;
	slim_word color, src_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_ARGB16);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGAB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_type, dest_type;
	slim_word color, src_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGAB16);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				if (src_color & (1 << 5)) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_ARGB16_RE(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_type, dest_type;
	slim_word color, src_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_ARGB16_RE);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				if (!(src_color & (1 << 15))) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_RGB8MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB8MASK);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					*dest_p = (slim_byte)src_color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType_ARGB8(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_ARGB8 || src_type == SLIM_WWWPIXMAP_RGB8);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_32_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_32_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_32_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_32_NE_AL(dest_p, color);
				}
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_NE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_NE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_NE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_NE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					SLIM_POKE_16_RE_AL(dest_p, color);
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					SLIM_POKE_16_RE_AL(dest_p, color);
				} else {
					dest_color = SLIM_PEEK_16_RE_AL(dest_p);
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					SLIM_POKE_16_RE_AL(dest_p, color);
				}
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
					*dest_mask_p = SLIM_COLOR_ALPHA_OPAQUE;
				} else {
					dest_color = *dest_p;
					dest_alpha = *dest_mask_p;
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
					*dest_p = (slim_byte)color;
					*dest_mask_p = (slim_byte)alpha;
				}
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
					color = slim_color_convert(src_color, src_type, dest_type);
					*dest_p = (slim_byte)color;
				} else {
					dest_color = *dest_p;
					dest_alpha = slim_color_alpha(dest_color, dest_type);
					color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
					*dest_p = (slim_byte)color;
				}
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchBltToDifferentType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r)
{
	if (TRect_IsEmpty(in_dest_r)) {
		return;
	}
	switch (self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		TWWWPixelMap_StretchBltToDifferentType_RGB32MASK(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		TWWWPixelMap_StretchBltToDifferentType_ARGB32(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		TWWWPixelMap_StretchBltToDifferentType_RGB16MASK(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		TWWWPixelMap_StretchBltToDifferentType_RGB16(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		TWWWPixelMap_StretchBltToDifferentType_RGB16MASK_RE(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
		TWWWPixelMap_StretchBltToDifferentType_RGB16_RE(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_ARGB16:
		TWWWPixelMap_StretchBltToDifferentType_ARGB16(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGAB16:
		TWWWPixelMap_StretchBltToDifferentType_RGAB16(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_ARGB16_RE:
		TWWWPixelMap_StretchBltToDifferentType_ARGB16_RE(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		TWWWPixelMap_StretchBltToDifferentType_RGB8MASK(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		TWWWPixelMap_StretchBltToDifferentType_ARGB8(self, out_pixmap, in_dest_r, in_clip_r);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB32MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB32MASK || src_type == SLIM_WWWPIXMAP_SPECIAL32MASK);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_ARGB32(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_ARGB32 || src_type == SLIM_WWWPIXMAP_RGB32 || src_type == SLIM_WWWPIXMAP_SPECIAL32);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_32_NE_AL(src_p + src_x * 4);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16MASK || src_type == SLIM_WWWPIXMAP_RGB12MASK);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16 || src_type == SLIM_WWWPIXMAP_ARGB16 || src_type == SLIM_WWWPIXMAP_RGAB16 ||
		src_type == SLIM_WWWPIXMAP_RGB12 || src_type == SLIM_WWWPIXMAP_ARGB12);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_NE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16MASK_RE(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16MASK_RE);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16_RE(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB16_RE || src_type == SLIM_WWWPIXMAP_ARGB16_RE);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = SLIM_PEEK_16_RE_AL(src_p + src_x * 2);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB8MASK(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *src_mask_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_RGB8MASK);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			src_mask_p = src_mask + src_y * src_maskbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = *(src_mask_p + src_x);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType_ARGB8(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	slim_byte *src_pixel, *src_mask, *dest_pixel, *dest_mask, *src_p, *dest_p, *dest_mask_p;
	slim_int src_rowbytes, src_maskbytes, dest_rowbytes, dest_maskbytes, left, right, top, bottom,
		dest_x, dest_y, src_x, src_y, src_alpha, dest_alpha, src_type, dest_type, alpha, opacity, opacity256;
	slim_word color, src_color, dest_color;

	src_pixel = TWWWPixelMap_LockPixel(self, (void **)&src_mask, slim_nil);
	dest_pixel = TWWWPixelMap_LockPixel(out_pixmap, (void **)&dest_mask, slim_nil);
	src_rowbytes = self->fRowBytes;
	src_maskbytes = self->fMaskRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	dest_maskbytes = out_pixmap->fMaskRowBytes;
	if (dest_mask != slim_nil) {
		dest_mask += in_clip_r->fY * dest_maskbytes + in_clip_r->fX;
	}
	src_type = self->fPixelMapType;
	dest_type = out_pixmap->fPixelMapType;
	SLIM_ASSERT(src_type == SLIM_WWWPIXMAP_ARGB8 || src_type == SLIM_WWWPIXMAP_RGB8);
	left = in_clip_r->fX - in_dest_r->fX;
	right = in_clip_r->fX + in_clip_r->fWidth - in_dest_r->fX;
	top = in_clip_r->fY - in_dest_r->fY;
	bottom = in_clip_r->fY + in_clip_r->fHeight - in_dest_r->fY;
	opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
	if (opacity256 >= 128) {
		opacity256++;
	}
	switch (dest_type) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_32_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 4;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 4;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_32_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_32_NE_AL(dest_p, color);
				dest_p += 4;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_NE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_NE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_NE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				SLIM_POKE_16_RE_AL(dest_p, color);
				*dest_mask_p = (slim_byte)alpha;
				dest_p += 2;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX * 2;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = SLIM_PEEK_16_RE_AL(dest_p);
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				SLIM_POKE_16_RE_AL(dest_p, color);
				dest_p += 2;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			dest_mask_p = dest_mask;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = *dest_mask_p;
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, &alpha);
				*dest_p = (slim_byte)color;
				*dest_mask_p = (slim_byte)alpha;
				dest_p++;
				dest_mask_p++;
			}
			dest_pixel += dest_rowbytes;
			dest_mask += dest_maskbytes;
		}
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		dest_pixel += in_clip_r->fY * dest_rowbytes + in_clip_r->fX;
		for (dest_y = top; dest_y < bottom; dest_y++){
			src_y = dest_y * self->fHeight / in_dest_r->fHeight;
			if (src_y >= self->fValidLines)
				break;
			src_p = src_pixel + src_y * src_rowbytes;
			dest_p = dest_pixel;
			for (dest_x = left; dest_x < right; dest_x++){
				src_x = dest_x * self->fWidth / in_dest_r->fWidth;
				src_color = *(src_p + src_x);
				src_alpha = slim_color_alpha(src_color, src_type);
				opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(src_alpha) * opacity256) >> 8;
				src_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
				dest_color = *dest_p;
				dest_alpha = slim_color_alpha(dest_color, dest_type);
				color = slim_color_composite(dest_alpha, dest_color, dest_type, src_alpha, src_color, src_type, slim_nil);
				*dest_p = (slim_byte)color;
				dest_p++;
			}
			dest_pixel += dest_rowbytes;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

static void
TWWWPixelMap_StretchAlphaBlendToDifferentType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r, slim_int in_alpha)
{
	SLIM_ASSERT(in_alpha >= 0 && in_alpha <= 255);

	if (TRect_IsEmpty(in_dest_r)) {
		return;
	}
	if (in_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
		TWWWPixelMap_StretchBltToDifferentType(self, out_pixmap, in_dest_r, in_clip_r);
		return;
	}
	switch (self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB32MASK(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_ARGB32(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB12MASK:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16MASK(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16MASK_RE(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_ARGB16_RE:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB16_RE(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB8MASK:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_RGB8MASK(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		TWWWPixelMap_StretchAlphaBlendToDifferentType_ARGB8(self, out_pixmap, in_dest_r, in_clip_r, in_alpha);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

#define TPixelMapOffScreen_Lock(self) ((iTPixelMapOffScreen *)slim_handle_lock((slim_handle)self))
#define TPixelMapOffScreen_Unlock(self) (slim_handle_unlock((slim_handle)self))
#define TPixelMapOffScreen_Locate(self) ((iTPixelMapOffScreen *)slim_handle_locate((slim_handle)self))
#define TPixelMapOffScreen_Unlocate(self) (slim_handle_unlocate((slim_handle)self))

static void TPixelMapOffScreen_DrawBorder(TOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type);

static TOffScreen
PixelMapOffScreen_New(TOffScreenClass *in_offscreen_class, slim_int in_width, slim_int in_height)
{
	TOffScreen offscreen;
	iTPixelMapOffScreen *iself;
	TPixelMapOffScreenClass *mpoffsccls;

	offscreen = (TOffScreen)slim_handle_alloc(sizeof(iTPixelMapOffScreen));
	if (offscreen == slim_nil) {
		return slim_nil;
	}
	mpoffsccls = (TPixelMapOffScreenClass *)in_offscreen_class;
	iself = TPixelMapOffScreen_Lock(offscreen);
	TWWWPixelMap_Initialize(&iself->fPixelMap, &mpoffsccls->fPixelMapClassPool);
	TWWWPixelMap_SetType(&iself->fPixelMap, in_offscreen_class->fColorType);
	TWWWPixelMap_SetSize(&iself->fPixelMap, in_width, in_height);
	if (!TWWWPixelMap_AllocPixels(&iself->fPixelMap)) {
		TWWWPixelMap_Finalize(&iself->fPixelMap);
		TPixelMapOffScreen_Unlock(offscreen);
		slim_handle_free((slim_handle)offscreen);
		return slim_nil;
	}
	iself->fPixelMap.fValidLines = in_height;
	TPixelMapOffScreen_Unlock(offscreen);
	return offscreen;
}

static void
TPixelMapOffScreen_Delete(TOffScreen self)
{
	iTPixelMapOffScreen *iself;

	iself = TPixelMapOffScreen_Lock(self);
	TWWWPixelMap_FreePixels(&iself->fPixelMap);
	TWWWPixelMap_Finalize(&iself->fPixelMap);
	TPixelMapOffScreen_Unlock(self);
	slim_handle_free((slim_handle)self);
}

static void
TPixelMapOffScreen_FillRect(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_edge)
{
	iTPixelMapOffScreen *iself;
	TRect r, clip_r;

	TOffScreen_CalcRealRect(self, in_r, &r, in_edge);
	TOffScreen_GetRealClipRect(self, &clip_r);
	if (TRect_IntersectRect(&r, &clip_r, &r)) {
		iself = TPixelMapOffScreen_Lock(self);
		TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
		TPixelMapOffScreen_Unlock(self);
	}
}

static void
TPixelMapOffScreen_BitBltFromPixelMap(TOffScreen self, slim_int in_dest_x, slim_int in_dest_y, TWWWPixelMap *in_pixmap, TRect *in_src_r)
{
	iTPixelMapOffScreen *iself;
	TRect vdest_r, rdest_r, vclip_r, rclip_r, clip_r;

	TRect_SetXYWH(&vdest_r, in_dest_x - in_src_r->fX, in_dest_y - in_src_r->fY, in_pixmap->fWidth, in_pixmap->fHeight);
	TRect_SetXYWH(&vclip_r, in_dest_x, in_dest_y, in_src_r->fWidth, in_src_r->fHeight);
	TOffScreen_CalcRealRect(self, &vdest_r, &rdest_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	TOffScreen_CalcRealRect(self, &vclip_r, &rclip_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	if (!TRect_IsEmpty(&rdest_r)) {
		TRect_InsetEdges(&rdest_r, (rclip_r.fY - rdest_r.fY) * in_pixmap->fHeight / rdest_r.fHeight < in_src_r->fY ? -1 : 0, 0, 0,
			(rclip_r.fX - rdest_r.fX) * in_pixmap->fWidth / rdest_r.fWidth < in_src_r->fX ? -1 : 0);
	}
	TOffScreen_GetRealClipRect(self, &clip_r);
	if (TRect_IntersectRect(&rclip_r, &clip_r, &rclip_r)) {
		iself = TPixelMapOffScreen_Lock(self);
		TWWWPixelMap_StretchBltToDifferentType(in_pixmap, &iself->fPixelMap, &rdest_r, &rclip_r);
		TPixelMapOffScreen_Unlock(self);
	}
}

static void
TPixelMapOffScreen_BitBltToPixelMap(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	iTPixelMapOffScreen *iself;
	TRect dest_r, clip_r;

	iself = TPixelMapOffScreen_Lock(self);
	TRect_SetXYWH(&dest_r, in_dest_r->fX - in_src_x, in_dest_r->fY - in_src_y, iself->fPixelMap.fWidth, iself->fPixelMap.fHeight);
	TRect_SetXYWH(&clip_r, in_dest_r->fX, in_dest_r->fY, in_dest_r->fWidth, in_dest_r->fHeight);
	if (!TRect_IsEmpty(&dest_r)) {
		TRect_InsetEdges(&dest_r, (clip_r.fY - dest_r.fY) * iself->fPixelMap.fHeight / dest_r.fHeight < in_src_y ? -1 : 0, 0, 0,
			(clip_r.fX - dest_r.fX) * iself->fPixelMap.fWidth / dest_r.fWidth < in_src_x ? -1 : 0);
	}
	TWWWPixelMap_StretchBltToDifferentType(&iself->fPixelMap, out_pixmap, &dest_r, &clip_r);
	TPixelMapOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_BitBlt(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r)
{
	iTPixelMapOffScreen *iself, *ipmoffsc;
	TRect vdest_r, rdest_r, vclip_r, rclip_r, clip_r;

	iself = TPixelMapOffScreen_Lock(self);
	TRect_SetXYWH(&vdest_r, in_dest_r->fX - in_src_x, in_dest_r->fY - in_src_y, iself->fPixelMap.fWidth, iself->fPixelMap.fHeight);
	TRect_SetXYWH(&vclip_r, in_dest_r->fX, in_dest_r->fY, in_dest_r->fWidth, in_dest_r->fHeight);
	TOffScreen_CalcRealRect(out_offscreen, &vdest_r, &rdest_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	TOffScreen_CalcRealRect(out_offscreen, &vclip_r, &rclip_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	if (!TRect_IsEmpty(&rdest_r)) {
		TRect_InsetEdges(&rdest_r, (rclip_r.fY - rdest_r.fY) * iself->fPixelMap.fHeight / rdest_r.fHeight < in_src_y ? -1 : 0, 0, 0,
			(rclip_r.fX - rdest_r.fX) * iself->fPixelMap.fWidth / rdest_r.fWidth < in_src_x ? -1 : 0);
	}
	TOffScreen_GetRealClipRect(out_offscreen, &clip_r);
	if (TRect_IntersectRect(&rclip_r, &clip_r, &rclip_r)) {
		ipmoffsc = TPixelMapOffScreen_Lock(out_offscreen);
		TWWWPixelMap_StretchBltToDifferentType(&iself->fPixelMap, &ipmoffsc->fPixelMap, &rdest_r, &rclip_r);
		TPixelMapOffScreen_Unlock(out_offscreen);
	}
	TPixelMapOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_AlphaBlend(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r, slim_int in_alpha)
{
	iTPixelMapOffScreen *iself, *ipmoffsc;
	TRect vdest_r, rdest_r, vclip_r, rclip_r, clip_r;

	iself = TPixelMapOffScreen_Lock(self);
	TRect_SetXYWH(&vdest_r, in_dest_r->fX - in_src_x, in_dest_r->fY - in_src_y, iself->fPixelMap.fWidth, iself->fPixelMap.fHeight);
	TRect_SetXYWH(&vclip_r, in_dest_r->fX, in_dest_r->fY, in_dest_r->fWidth, in_dest_r->fHeight);
	TOffScreen_CalcRealRect(out_offscreen, &vdest_r, &rdest_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	TOffScreen_CalcRealRect(out_offscreen, &vclip_r, &rclip_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	if (!TRect_IsEmpty(&rdest_r)) {
		TRect_InsetEdges(&rdest_r, (rclip_r.fY - rdest_r.fY) * iself->fPixelMap.fHeight / rdest_r.fHeight < in_src_y ? -1 : 0, 0, 0,
			(rclip_r.fX - rdest_r.fX) * iself->fPixelMap.fWidth / rdest_r.fWidth < in_src_x ? -1 : 0);
	}
	TOffScreen_GetRealClipRect(out_offscreen, &clip_r);
	if (TRect_IntersectRect(&rclip_r, &clip_r, &rclip_r)) {
		ipmoffsc = TPixelMapOffScreen_Lock(out_offscreen);
		TWWWPixelMap_StretchAlphaBlendToDifferentType(&iself->fPixelMap, &ipmoffsc->fPixelMap, &rdest_r, &rclip_r, in_alpha);
		TPixelMapOffScreen_Unlock(out_offscreen);
	}
	TPixelMapOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_DrawFocusOutline(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_width)
{
	TRect outer_r;
	TColor color[4];
	slim_int style[4];
	
	TRect_SetRect(&outer_r, in_r);
	TRect_Inset(&outer_r, -in_width, -in_width);
	color[0] = color[1] = color[2] = color[3] = in_color;
	style[0] = style[1] = style[2] = style[3] = SLIM_STYLE_ENUM_DOTTED;
	TPixelMapOffScreen_DrawBorder(self, &outer_r, in_r, color, style);
}

static void
iTPixelMapOffScreen_FillTriangle(iTPixelMapOffScreen *iself, TRect *in_r, TRect *in_clip_r, TColor in_color, slim_int in_type)
{
	TRect clip_r;
	slim_word color;
	slim_int src_alpha, dest_alpha, alpha, pixmap_type;
	slim_int x, y, ix, iy, iwidth, iheight, cx, cy, cwidth, cheight;
	slim_int line_start, line_end;
	slim_int rowbytes, maskrowbytes;
	slim_decimal_fixed_point width_fp, line_start_fp, line_end_fp, dx_fp, dy_fp, half_fp;
	slim_byte *pixel0, *pixel, *mask0, *mask;

	src_alpha = SLIM_COLOR_PEEK_ALPHA(in_color);
	if (src_alpha == SLIM_COLOR_ALPHA_TRANSPARENT) {
		return;
	}
	if (!TRect_IntersectRect(in_clip_r, in_r, &clip_r)) {
		return;
	}
	ix = in_r->fX;
	iy = in_r->fY;
	iwidth = in_r->fWidth;
	iheight = in_r->fHeight;
	cx = clip_r.fX;
	cy = clip_r.fY;
	cwidth = clip_r.fWidth;
	cheight = clip_r.fHeight;
	if (iwidth == 0 || iheight == 0) {
		return;
	}
	dx_fp = SLIM_DECIMAL_FIXED_POINT(iwidth, iheight);
	dy_fp = SLIM_DECIMAL_FIXED_POINT(iheight, iwidth);

	switch (in_type) {
	case SLIM_OFFSCREEN_RIGHT_TOP_R:
		line_start_fp = SLIM_DECIMAL_FIXED_POINT_IMUL(dx_fp, (cy - iy));
		line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp);
		line_end_fp = SLIM_DECIMAL_FIXED_POINT((cx + cwidth - ix), 1);
		line_end =  SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp);
		break;
	case SLIM_OFFSCREEN_LEFT_TOP_R:
		width_fp = SLIM_DECIMAL_FIXED_POINT(iwidth, 1);
		line_start_fp = SLIM_DECIMAL_FIXED_POINT((cx - ix), 1);
		line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp);
		line_end_fp = width_fp - SLIM_DECIMAL_FIXED_POINT_IMUL(dx_fp, (cy - iy));
		line_end =  SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp);
		dx_fp = -dx_fp;
		break;
	case SLIM_OFFSCREEN_LEFT_BOTTOM_R:
		line_start_fp = SLIM_DECIMAL_FIXED_POINT((cx - ix), 1);
		line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp);
		line_end_fp = SLIM_DECIMAL_FIXED_POINT_IMUL(dx_fp, (cy - iy));
		line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp);
		break;
	case SLIM_OFFSCREEN_RIGHT_BOTTOM_R:
		width_fp = SLIM_DECIMAL_FIXED_POINT(iwidth, 1);
		line_start_fp = width_fp - SLIM_DECIMAL_FIXED_POINT_IMUL(dx_fp, (cy - iy));
		line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp);
		line_end_fp = SLIM_DECIMAL_FIXED_POINT((cx + cwidth - ix), 1);
		line_end =  SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp);
		dx_fp = -dx_fp;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}

	pixel0 = TWWWPixelMap_LockPixel(&iself->fPixelMap, (void **)&mask0, slim_nil);
	rowbytes = iself->fPixelMap.fRowBytes;
	maskrowbytes = iself->fPixelMap.fMaskRowBytes;
	pixmap_type = iself->fPixelMap.fPixelMapType;
	half_fp = SLIM_DECIMAL_FIXED_POINT(1, 2);
	if (src_alpha == SLIM_COLOR_ALPHA_OPAQUE) {
		color = slim_color_reduce(in_color, pixmap_type);
		switch (pixmap_type) {
		case SLIM_WWWPIXMAP_RGB32MASK:
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
			pixel0 += rowbytes * cy + 4 * ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 4 * line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					SLIM_POKE_32_NE_AL(pixel, color);
					*mask = SLIM_COLOR_ALPHA_OPAQUE;
					pixel += 4;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB32:
		case SLIM_WWWPIXMAP_ARGB32:
		case SLIM_WWWPIXMAP_SPECIAL32:
			pixel0 += rowbytes * cy + 4 * ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 4 * line_start;
				for (x = line_start; x < line_end; x++) {
					SLIM_POKE_32_NE_AL(pixel, color);
					pixel += 4;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB12MASK:
			pixel0 += rowbytes * cy + 2 * ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					SLIM_POKE_16_NE_AL(pixel, color);
					*mask = SLIM_COLOR_ALPHA_OPAQUE;
					pixel += 2;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16:
		case SLIM_WWWPIXMAP_ARGB16:
		case SLIM_WWWPIXMAP_RGAB16:
		case SLIM_WWWPIXMAP_RGB12:
		case SLIM_WWWPIXMAP_ARGB12:
			pixel0 += rowbytes * cy + 2 * ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				for (x = line_start; x < line_end; x++) {
					SLIM_POKE_16_NE_AL(pixel, color);
					pixel += 2;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
			pixel0 += rowbytes * cy + 2 * ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					SLIM_POKE_16_RE_AL(pixel, color);
					*mask = SLIM_COLOR_ALPHA_OPAQUE;
					pixel += 2;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16_RE:
		case SLIM_WWWPIXMAP_ARGB16_RE:
			pixel0 += rowbytes * cy + 2 * ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				for (x = line_start; x < line_end; x++) {
					SLIM_POKE_16_RE_AL(pixel, color);
					pixel += 2;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB8MASK:
			pixel0 += rowbytes * cy + ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					*pixel = (slim_byte)color;
					*mask = SLIM_COLOR_ALPHA_OPAQUE;
					pixel++;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB8:
		case SLIM_WWWPIXMAP_ARGB8:
			pixel0 += rowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + line_start;
				for (x = line_start; x < line_end; x++) {
					*pixel = (slim_byte)color;
					pixel++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	} else {
		switch (pixmap_type) {
		case SLIM_WWWPIXMAP_RGB32MASK:
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
			pixel0 += rowbytes * cy + 4 * ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 4 * line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					color = SLIM_PEEK_32_NE_AL(pixel);
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					SLIM_POKE_32_NE_AL(pixel, color);
					*mask = (slim_byte)alpha;
					pixel += 4;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB32:
		case SLIM_WWWPIXMAP_ARGB32:
		case SLIM_WWWPIXMAP_SPECIAL32:
			pixel0 += rowbytes * cy + 4 * ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 4 * line_start;
				for (x = line_start; x < line_end; x++) {
					color = SLIM_PEEK_32_NE_AL(pixel);
					dest_alpha = slim_color_alpha(color, pixmap_type);
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					SLIM_POKE_32_NE_AL(pixel, color);
					pixel += 4;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB12MASK:
			pixel0 += rowbytes * cy + 2 * ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					color = SLIM_PEEK_16_NE_AL(pixel);
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					SLIM_POKE_16_NE_AL(pixel, color);
					*mask = (slim_byte)alpha;
					pixel += 2;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16:
		case SLIM_WWWPIXMAP_ARGB16:
		case SLIM_WWWPIXMAP_RGAB16:
		case SLIM_WWWPIXMAP_RGB12:
		case SLIM_WWWPIXMAP_ARGB12:
			pixel0 += rowbytes * cy + 2 * ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				for (x = line_start; x < line_end; x++) {
					color = SLIM_PEEK_16_NE_AL(pixel);
					dest_alpha = slim_color_alpha(color, pixmap_type);
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					SLIM_POKE_16_NE_AL(pixel, color);
					pixel += 2;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
			pixel0 += rowbytes * cy + 2 * ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					color = SLIM_PEEK_16_RE_AL(pixel);
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					SLIM_POKE_16_RE_AL(pixel, color);
					*mask = (slim_byte)alpha;
					pixel += 2;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB16_RE:
		case SLIM_WWWPIXMAP_ARGB16_RE:
			pixel0 += rowbytes * cy + 2 * ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + 2 * line_start;
				for (x = line_start; x < line_end; x++) {
					color = SLIM_PEEK_16_RE_AL(pixel);
					dest_alpha = slim_color_alpha(color, pixmap_type);
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					SLIM_POKE_16_RE_AL(pixel, color);
					pixel += 2;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB8MASK:
			pixel0 += rowbytes * cy + ix;
			mask0 += maskrowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + line_start;
				mask = mask0 + line_start;
				for (x = line_start; x < line_end; x++) {
					color = *pixel;
					dest_alpha = *mask;
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, &alpha);
					*pixel = (slim_byte)color;
					*mask = (slim_byte)alpha;
					pixel++;
					mask++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
				mask0 += maskrowbytes;
			}
			break;
		case SLIM_WWWPIXMAP_RGB8:
		case SLIM_WWWPIXMAP_ARGB8:
			pixel0 += rowbytes * cy + ix;
			for (y = 0; y < cheight; y++) {
				if (line_start < (cx - ix)) {
					line_start = cx - ix;
				}
				if (line_end > (cx + cwidth - ix)) {
					line_end = cx + cwidth - ix;
				}
				pixel = pixel0 + line_start;
				for (x = line_start; x < line_end; x++) {
					color = *pixel;
					dest_alpha = slim_color_alpha(color, pixmap_type);
					color = slim_color_composite(dest_alpha, color, pixmap_type, src_alpha, in_color, SLIM_WWWPIXMAP_ARGB32, slim_nil);
					*pixel = (slim_byte)color;
					pixel++;
				}
				if (in_type == SLIM_OFFSCREEN_RIGHT_TOP_R || in_type == SLIM_OFFSCREEN_RIGHT_BOTTOM_R) {
					line_start_fp += dx_fp;
					line_start = SLIM_DECIMAL_FIXED_POINT_INT(line_start_fp + half_fp);
				} else {
					line_end_fp += dx_fp;
					line_end = SLIM_DECIMAL_FIXED_POINT_INT(line_end_fp + half_fp);
				}
				pixel0 += rowbytes;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	TWWWPixelMap_UnlockPixel(&iself->fPixelMap);
}

static void
iTPixelMapOffScreen_DrawDashedLine(iTPixelMapOffScreen *iself, slim_int in_position, TRect *in_line_r,
	slim_int in_side1_width, slim_int in_side2_width, TRect *in_clip_r, TColor in_color, slim_int in_style)
{
	TRect r, serial_r;
	slim_int line_len, interval, unit_len, head_len, tail_len, mid_len;
	slim_int serial_len, over_len, each_over_len, serial_pos, end_pos, remainder, clipped_len;

	if (TRect_IsEmpty(in_line_r) || !TRect_IntersectRect(in_line_r, in_clip_r, slim_nil)) {
		return;
	}
	switch (in_style) {
	case SLIM_STYLE_ENUM_DOTTED:
		line_len = SLIM_OFFSCREEN_DOTTED_LINE_LENGTH;
		interval = SLIM_OFFSCREEN_DOTTED_INTERVAL;
		break;
	case SLIM_STYLE_ENUM_DASHED:
		line_len = SLIM_OFFSCREEN_DASHED_LINE_LENGTH;
		interval = SLIM_OFFSCREEN_DASHED_INTERVAL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	switch (in_position) {
	case SLIM_STYLE_TOP:
	case SLIM_STYLE_BOTTOM:
		line_len *= in_line_r->fHeight;
		interval *= in_line_r->fHeight;
		unit_len = line_len + interval;
		head_len = line_len > in_side1_width ? line_len - in_side1_width : 0;
		tail_len = line_len > in_side2_width ? line_len - in_side2_width : 0;
		mid_len = in_line_r->fWidth - head_len - tail_len;

		/*
			******%%%%%%%%%%%%******
			******%%%%%%%%%%%%******
			******%%%%%%%%%%%%******
			******            ******
		*/
		if (mid_len <= 0) {
			if (TRect_IntersectRect(in_line_r, in_clip_r, &r)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
			}
			break;
		}

		/*
			******%%%%%%            ************            ************
			******%%%%%%            ************            ************
			******%%%%%%            ************            ************
			******
		*/
		TRect_SetXYWH(&r, in_line_r->fX, in_line_r->fY, head_len, in_line_r->fHeight);
		if (TRect_IntersectRect(&r, in_clip_r, &r)) {
			TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
		}
		/*
			************            ************            %%%%%%******            
			************            ************            %%%%%%******            
			************            ************            %%%%%%******            
			                                                      ******
		*/
		TRect_SetXYWH(&r, in_line_r->fX + head_len + mid_len, in_line_r->fY, tail_len, in_line_r->fHeight);
		if (TRect_IntersectRect(&r, in_clip_r, &r)) {
			TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
		}

		if (mid_len <= line_len) {
			break;
		}

		serial_len = SLIM_ROUNDUP(mid_len - interval, unit_len);
		over_len = serial_len + interval - mid_len;
		if (over_len > 0) {
			each_over_len = over_len / (serial_len / unit_len + 1);
			if (each_over_len > 0) {
				interval -= each_over_len;
				unit_len -= each_over_len;
				serial_len = SLIM_ROUNDUP(mid_len - interval, unit_len);
				over_len = serial_len + interval - mid_len;
			}
		}

		TRect_SetRect(&serial_r, in_line_r);
		TRect_InsetEdges(&serial_r, 0, tail_len + interval - over_len / 2, 0, head_len + interval - over_len / 2);
		serial_pos = serial_r.fX;
		if (TRect_IntersectRect(&serial_r, in_clip_r, &serial_r)) {
			remainder = (serial_r.fX - serial_pos) % unit_len;
			if (remainder == 0) {
				/*	                        +------------------------------------
					                        |    clipping area
					************            |***********            ************
					************            |***********            ************
					************            |***********            ************
					******                  |
				*/
				TRect_SetXYWH(&r, serial_r.fX, serial_r.fY, line_len, serial_r.fHeight);
			} else if (remainder >= line_len) {
				/*	                                         +-------------------
					                                         |
					************            ************     |      ************
					************            ************     |      ************
					************            ************     |      ************
					******                                   |
				*/
				TRect_SetXYWH(&r, serial_r.fX + unit_len - remainder, serial_r.fY, line_len, serial_r.fHeight);
			} else {
				/*	                             +-------------------------------
					                             |
					************            *****|%%%%%%            ************
					************            *****|%%%%%%            ************
					************            *****|%%%%%%            ************
					******                       |
				*/
				clipped_len = SLIM_MIN(line_len - remainder, serial_r.fWidth);
				if (TRect_SetXYWH(&r, serial_r.fX, serial_r.fY, clipped_len, serial_r.fHeight)) {
					TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
				}
				r.fX += clipped_len + interval;
				r.fWidth = line_len;
			}
			/*
				************            %%%%%%%%%%%%            %%%%%%%%%%%%
				************            %%%%%%%%%%%%            %%%%%%%%%%%%
				************            %%%%%%%%%%%%            %%%%%%%%%%%%
				******
			*/
			end_pos = serial_r.fX + serial_r.fWidth - line_len;
			while (r.fX <= end_pos) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
				r.fX += unit_len;
			}
			/*	-------------------------------+
				                               |
				 ************            %%%%%%|*****            ************
				 ************            %%%%%%|*****            ************
				 ************            %%%%%%|*****            ************
				                               |                       ******
			*/
			if (TRect_IntersectRect(&r, &serial_r, &r)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
			}
		}
		break;
	case SLIM_STYLE_LEFT:
	case SLIM_STYLE_RIGHT:
		line_len *= in_line_r->fWidth;
		interval *= in_line_r->fWidth;
		unit_len = line_len + interval;
		head_len = line_len > in_side1_width ? line_len - in_side1_width : 0;
		tail_len = line_len > in_side2_width ? line_len - in_side2_width : 0;
		mid_len = in_line_r->fHeight - head_len - tail_len;

		if (mid_len <= 0) {
			if (TRect_IntersectRect(in_line_r, in_clip_r, &r)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
			}
			break;
		}

		TRect_SetXYWH(&r, in_line_r->fX, in_line_r->fY, in_line_r->fWidth, head_len);
		if (TRect_IntersectRect(&r, in_clip_r, &r)) {
			TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
		}
		TRect_SetXYWH(&r, in_line_r->fX, in_line_r->fY + head_len + mid_len, in_line_r->fWidth, tail_len);
		if (TRect_IntersectRect(&r, in_clip_r, &r)) {
			TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
		}

		if (mid_len <= line_len) {
			break;
		}

		serial_len = SLIM_ROUNDUP(mid_len - interval, unit_len);
		over_len = serial_len + interval - mid_len;
		if (over_len > 0) {
			each_over_len = over_len / (serial_len / unit_len + 1);
			if (each_over_len > 0) {
				interval -= each_over_len;
				unit_len -= each_over_len;
				serial_len = SLIM_ROUNDUP(mid_len - interval, unit_len);
				over_len = serial_len + interval - mid_len;
			}
		}

		TRect_SetRect(&serial_r, in_line_r);
		TRect_InsetEdges(&serial_r, head_len + interval - over_len / 2, 0, tail_len + interval - over_len / 2, 0);
		serial_pos = serial_r.fY;
		if (TRect_IntersectRect(&serial_r, in_clip_r, &serial_r)) {
			remainder = (serial_r.fY - serial_pos) % unit_len;
			if (remainder == 0) {
				TRect_SetXYWH(&r, serial_r.fX, serial_r.fY, serial_r.fWidth, line_len);
			} else if (remainder >= line_len) {
				TRect_SetXYWH(&r, serial_r.fX, serial_r.fY + unit_len - remainder, serial_r.fWidth, line_len);
			} else {
				clipped_len = SLIM_MIN(line_len - remainder, serial_r.fHeight);
				if (TRect_SetXYWH(&r, serial_r.fX, serial_r.fY, serial_r.fWidth, clipped_len)) {
					TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
				}
				r.fY += clipped_len + interval;
				r.fHeight = line_len;
			}
			end_pos = serial_r.fY + serial_r.fHeight - line_len;
			while (r.fY <= end_pos) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
				r.fY += unit_len;
			}
			if (TRect_IntersectRect(&r, &serial_r, &r)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &r, in_color);
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_bool
PixelMapOffScreen_SliceTrapezoid(slim_int in_position, slim_int *in_x, slim_int *in_y,
	slim_int *out_outer_x, slim_int *out_outer_y, slim_int *out_inner_x, slim_int *out_inner_y, slim_int in_style)
{
	slim_int dx1, dy1, dx2, dy2, line_width;
	slim_decimal_fixed_point dx1_fp, dy1_fp, dx2_fp, dy2_fp, half_fp;

	slim_memcpy(out_outer_x, in_x, sizeof(slim_int) * 4);
	slim_memcpy(out_outer_y, in_y, sizeof(slim_int) * 4);
	slim_memcpy(out_inner_x, in_x, sizeof(slim_int) * 4);
	slim_memcpy(out_inner_y, in_y, sizeof(slim_int) * 4);

	switch (in_position) {
	case SLIM_STYLE_TOP:
		dx1 = in_x[SLIM_OFFSCREEN_LEFT_TOP] - in_x[SLIM_OFFSCREEN_LEFT_BOTTOM];
		dy1 = in_y[SLIM_OFFSCREEN_LEFT_TOP] - in_y[SLIM_OFFSCREEN_LEFT_BOTTOM];
		dx2 = in_x[SLIM_OFFSCREEN_RIGHT_TOP] - in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM];
		dy2 = in_y[SLIM_OFFSCREEN_RIGHT_TOP] - in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM];
		line_width = -dy1;
		break;
	case SLIM_STYLE_BOTTOM:
		dx1 = in_x[SLIM_OFFSCREEN_LEFT_BOTTOM] - in_x[SLIM_OFFSCREEN_LEFT_TOP];
		dy1 = in_y[SLIM_OFFSCREEN_LEFT_BOTTOM] - in_y[SLIM_OFFSCREEN_LEFT_TOP];
		dx2 = in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] - in_x[SLIM_OFFSCREEN_RIGHT_TOP];
		dy2 = in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] - in_y[SLIM_OFFSCREEN_RIGHT_TOP];
		line_width = dy1;
		break;
	case SLIM_STYLE_LEFT:
		dx1 = in_x[SLIM_OFFSCREEN_LEFT_TOP] - in_x[SLIM_OFFSCREEN_RIGHT_TOP];
		dy1 = in_y[SLIM_OFFSCREEN_LEFT_TOP] - in_y[SLIM_OFFSCREEN_RIGHT_TOP];
		dx2 = in_x[SLIM_OFFSCREEN_LEFT_BOTTOM] - in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM];
		dy2 = in_y[SLIM_OFFSCREEN_LEFT_BOTTOM] - in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM];
		line_width = -dx1;
		break;
	case SLIM_STYLE_RIGHT:
		dx1 = in_x[SLIM_OFFSCREEN_RIGHT_TOP] - in_x[SLIM_OFFSCREEN_LEFT_TOP];
		dy1 = in_y[SLIM_OFFSCREEN_RIGHT_TOP] - in_y[SLIM_OFFSCREEN_LEFT_TOP];
		dx2 = in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] - in_x[SLIM_OFFSCREEN_LEFT_BOTTOM];
		dy2 = in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] - in_y[SLIM_OFFSCREEN_LEFT_BOTTOM];
		line_width = dx1;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	switch (in_style) {
	case SLIM_STYLE_ENUM_DOUBLE:
		if (line_width < 3) {
			return slim_false;
		}
		half_fp = SLIM_DECIMAL_FIXED_POINT(1, 2);
		dx1_fp = SLIM_DECIMAL_FIXED_POINT(dx1, 3);
		dy1_fp = SLIM_DECIMAL_FIXED_POINT(dy1, 3);
		dx2_fp = SLIM_DECIMAL_FIXED_POINT(dx2, 3);
		dy2_fp = SLIM_DECIMAL_FIXED_POINT(dy2, 3);
		dx1 = dx1 - SLIM_DECIMAL_FIXED_POINT_INT(dx1_fp + (dx1 > 0 ? half_fp : -half_fp));
		dy1 = dy1 - SLIM_DECIMAL_FIXED_POINT_INT(dy1_fp + (dy1 > 0 ? half_fp : -half_fp));
		dx2 = dx2 - SLIM_DECIMAL_FIXED_POINT_INT(dx2_fp + (dx2 > 0 ? half_fp : -half_fp));
		dy2 = dy2 - SLIM_DECIMAL_FIXED_POINT_INT(dy2_fp + (dy2 > 0 ? half_fp : -half_fp));
		switch (in_position) {
		case SLIM_STYLE_TOP:
			out_outer_x[SLIM_OFFSCREEN_LEFT_BOTTOM] += dx1;
			out_outer_y[SLIM_OFFSCREEN_LEFT_BOTTOM] += dy1;
			out_outer_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] += dx2;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] += dy2;
			out_inner_x[SLIM_OFFSCREEN_LEFT_TOP] -= dx1;
			out_inner_y[SLIM_OFFSCREEN_LEFT_TOP] -= dy1;
			out_inner_x[SLIM_OFFSCREEN_RIGHT_TOP] -= dx2;
			out_inner_y[SLIM_OFFSCREEN_RIGHT_TOP] -= dy2;
			break;
		case SLIM_STYLE_BOTTOM:
			out_outer_x[SLIM_OFFSCREEN_LEFT_TOP] += dx1;
			out_outer_y[SLIM_OFFSCREEN_LEFT_TOP] += dy1;
			out_outer_x[SLIM_OFFSCREEN_RIGHT_TOP] += dx2;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_TOP] += dy2;
			out_inner_x[SLIM_OFFSCREEN_LEFT_BOTTOM] -= dx1;
			out_inner_y[SLIM_OFFSCREEN_LEFT_BOTTOM] -= dy1;
			out_inner_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] -= dx2;
			out_inner_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] -= dy2;
			break;
		case SLIM_STYLE_LEFT:
			out_outer_x[SLIM_OFFSCREEN_RIGHT_TOP] += dx1;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_TOP] += dy1;
			out_outer_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] += dx2;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] += dy2;
			out_inner_x[SLIM_OFFSCREEN_LEFT_TOP] -= dx1;
			out_inner_y[SLIM_OFFSCREEN_LEFT_TOP] -= dy1;
			out_inner_x[SLIM_OFFSCREEN_LEFT_BOTTOM] -= dx2;
			out_inner_y[SLIM_OFFSCREEN_LEFT_BOTTOM] -= dy2;
			break;
		case SLIM_STYLE_RIGHT:
			out_outer_x[SLIM_OFFSCREEN_LEFT_TOP] += dx1;
			out_outer_y[SLIM_OFFSCREEN_LEFT_TOP] += dy1;
			out_outer_x[SLIM_OFFSCREEN_LEFT_BOTTOM] += dx2;
			out_outer_y[SLIM_OFFSCREEN_LEFT_BOTTOM] += dy2;
			out_inner_x[SLIM_OFFSCREEN_RIGHT_TOP] -= dx1;
			out_inner_y[SLIM_OFFSCREEN_RIGHT_TOP] -= dy1;
			out_inner_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] -= dx2;
			out_inner_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] -= dy2;
			break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		default:
			SLIM_ASSERT(slim_false);
			return slim_false;
#endif
		}
		break;
	case SLIM_STYLE_ENUM_GROOVE:
	case SLIM_STYLE_ENUM_RIDGE:
		if (line_width < 2) {
			return slim_false;
		}
		dx1 = dx1 / 2;
		dy1 = dy1 / 2;
		dx2 = dx2 / 2;
		dy2 = dy2 / 2;
		switch (in_position) {
		case SLIM_STYLE_TOP:
			out_outer_x[SLIM_OFFSCREEN_LEFT_BOTTOM] = out_inner_x[SLIM_OFFSCREEN_LEFT_TOP] = in_x[SLIM_OFFSCREEN_LEFT_BOTTOM] + dx1;
			out_outer_y[SLIM_OFFSCREEN_LEFT_BOTTOM] = out_inner_y[SLIM_OFFSCREEN_LEFT_TOP] = in_y[SLIM_OFFSCREEN_LEFT_BOTTOM] + dy1;
			out_outer_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = out_inner_x[SLIM_OFFSCREEN_RIGHT_TOP] = in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] + dx2;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = out_inner_y[SLIM_OFFSCREEN_RIGHT_TOP] = in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] + dy2;
			break;
		case SLIM_STYLE_BOTTOM:
			out_outer_x[SLIM_OFFSCREEN_LEFT_TOP] = out_inner_x[SLIM_OFFSCREEN_LEFT_BOTTOM] = in_x[SLIM_OFFSCREEN_LEFT_TOP] + dx1;
			out_outer_y[SLIM_OFFSCREEN_LEFT_TOP] = out_inner_y[SLIM_OFFSCREEN_LEFT_BOTTOM] = in_y[SLIM_OFFSCREEN_LEFT_TOP] + dy1;
			out_outer_x[SLIM_OFFSCREEN_RIGHT_TOP] = out_inner_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = in_x[SLIM_OFFSCREEN_RIGHT_TOP] + dx2;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_TOP] = out_inner_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = in_y[SLIM_OFFSCREEN_RIGHT_TOP] + dy2;
			break;
		case SLIM_STYLE_LEFT:
			out_outer_x[SLIM_OFFSCREEN_RIGHT_TOP] = out_inner_x[SLIM_OFFSCREEN_LEFT_TOP] = in_x[SLIM_OFFSCREEN_RIGHT_TOP] + dx1;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_TOP] = out_inner_y[SLIM_OFFSCREEN_LEFT_TOP] = in_y[SLIM_OFFSCREEN_RIGHT_TOP] + dy1;
			out_outer_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = out_inner_x[SLIM_OFFSCREEN_LEFT_BOTTOM] = in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] + dx2;
			out_outer_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = out_inner_y[SLIM_OFFSCREEN_LEFT_BOTTOM] = in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] + dy2;
			break;
		case SLIM_STYLE_RIGHT:
			out_outer_x[SLIM_OFFSCREEN_LEFT_TOP] = out_inner_x[SLIM_OFFSCREEN_RIGHT_TOP] = in_x[SLIM_OFFSCREEN_LEFT_TOP] + dx1;
			out_outer_y[SLIM_OFFSCREEN_LEFT_TOP] = out_inner_y[SLIM_OFFSCREEN_RIGHT_TOP] = in_y[SLIM_OFFSCREEN_LEFT_TOP] + dy1;
			out_outer_x[SLIM_OFFSCREEN_LEFT_BOTTOM] = out_inner_x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = in_x[SLIM_OFFSCREEN_LEFT_BOTTOM] + dx2;
			out_outer_y[SLIM_OFFSCREEN_LEFT_BOTTOM] = out_inner_y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = in_y[SLIM_OFFSCREEN_LEFT_BOTTOM] + dy2;
			break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		default:
			SLIM_ASSERT(slim_false);
			return slim_false;
#endif
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static void
iTPixelMapOffScreen_FillTrapezoid(iTPixelMapOffScreen *iself, slim_int in_position, slim_int *in_x, slim_int *in_y,
	TRect *in_clip_r, TColor in_color, slim_int in_style)
{
	TRect tr1_r, tr2_r, mid_r;
	TColor color;
	slim_int tr1_type, tr2_type;
	slim_int outer_x[4], outer_y[4], inner_x[4], inner_y[4];

	color = in_color;
	switch (in_style) {
	case SLIM_STYLE_ENUM_NONE:
	case SLIM_STYLE_ENUM_HIDDEN:
		return;
	case SLIM_STYLE_ENUM_DOTTED:
	case SLIM_STYLE_ENUM_DASHED:
	case SLIM_STYLE_ENUM_SOLID:
		/* do nothing */
		break;
	case SLIM_STYLE_ENUM_DOUBLE:
		if (PixelMapOffScreen_SliceTrapezoid(in_position, in_x, in_y, outer_x, outer_y, inner_x, inner_y, in_style)) {
			iTPixelMapOffScreen_FillTrapezoid(iself, in_position, outer_x, outer_y, in_clip_r, color, SLIM_STYLE_ENUM_SOLID);
			iTPixelMapOffScreen_FillTrapezoid(iself, in_position, inner_x, inner_y, in_clip_r, color, SLIM_STYLE_ENUM_SOLID);
			return;
		}
		break;
	case SLIM_STYLE_ENUM_GROOVE:
		if (PixelMapOffScreen_SliceTrapezoid(in_position, in_x, in_y, outer_x, outer_y, inner_x, inner_y, in_style)) {
			iTPixelMapOffScreen_FillTrapezoid(iself, in_position, outer_x, outer_y, in_clip_r, color, SLIM_STYLE_ENUM_INSET);
			iTPixelMapOffScreen_FillTrapezoid(iself, in_position, inner_x, inner_y, in_clip_r, color, SLIM_STYLE_ENUM_OUTSET);
			return;
		}
		break;
	case SLIM_STYLE_ENUM_RIDGE:
		if (PixelMapOffScreen_SliceTrapezoid(in_position, in_x, in_y, outer_x, outer_y, inner_x, inner_y, in_style)) {
			iTPixelMapOffScreen_FillTrapezoid(iself, in_position, outer_x, outer_y, in_clip_r, color, SLIM_STYLE_ENUM_OUTSET);
			iTPixelMapOffScreen_FillTrapezoid(iself, in_position, inner_x, inner_y, in_clip_r, color, SLIM_STYLE_ENUM_INSET);
			return;
		}
		break;
	case SLIM_STYLE_ENUM_INSET:
	case SLIM_STYLE_ENUM_OUTSET:
		{
			/* heuristic */
			slim_int h, s, v;
			TColor_ToHSV(color, &h, &s, &v);
			if ((in_style == SLIM_STYLE_ENUM_OUTSET && (in_position == SLIM_STYLE_TOP || in_position == SLIM_STYLE_LEFT)) ||
				(in_style == SLIM_STYLE_ENUM_INSET && (in_position == SLIM_STYLE_RIGHT || in_position == SLIM_STYLE_BOTTOM))) {
				v = (v + 255) / 2;
				s = (s + 0) / 4;
			} else {
				v = (v + 0) / 2;
			}
			color = (color & 0xFF000000) | (Color_FromHSV(h, s, v) & 0x00FFFFFF);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}

	switch (in_position) {
	case SLIM_STYLE_TOP:
		tr1_type = SLIM_OFFSCREEN_RIGHT_TOP_R;
		tr2_type = SLIM_OFFSCREEN_LEFT_TOP_R;
		TRect_SetXYXY(&tr1_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_LEFT_TOP], in_x[SLIM_OFFSCREEN_LEFT_BOTTOM], in_y[SLIM_OFFSCREEN_LEFT_BOTTOM]);
		TRect_SetXYXY(&mid_r, in_x[SLIM_OFFSCREEN_LEFT_BOTTOM], in_y[SLIM_OFFSCREEN_LEFT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM]);
		TRect_SetXYXY(&tr2_r, in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_RIGHT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM]);
		break;
	case SLIM_STYLE_BOTTOM:
		tr1_type = SLIM_OFFSCREEN_RIGHT_BOTTOM_R;
		tr2_type = SLIM_OFFSCREEN_LEFT_BOTTOM_R;
		TRect_SetXYXY(&tr1_r, in_x[SLIM_OFFSCREEN_LEFT_BOTTOM], in_y[SLIM_OFFSCREEN_LEFT_TOP], in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_LEFT_BOTTOM]);
		TRect_SetXYXY(&mid_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_LEFT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM]);
		TRect_SetXYXY(&tr2_r, in_x[SLIM_OFFSCREEN_RIGHT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM]);
		break;
	case SLIM_STYLE_LEFT:
		tr1_type = SLIM_OFFSCREEN_LEFT_BOTTOM_R;
		tr2_type = SLIM_OFFSCREEN_LEFT_TOP_R;
		TRect_SetXYXY(&tr1_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_LEFT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_TOP]);
		TRect_SetXYXY(&mid_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM]);
		TRect_SetXYXY(&tr2_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_LEFT_BOTTOM]);
		break;
	case SLIM_STYLE_RIGHT:
		tr1_type = SLIM_OFFSCREEN_RIGHT_BOTTOM_R;
		tr2_type = SLIM_OFFSCREEN_RIGHT_TOP_R;
		TRect_SetXYXY(&tr1_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_RIGHT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_TOP], in_y[SLIM_OFFSCREEN_LEFT_TOP]);
		TRect_SetXYXY(&mid_r, in_x[SLIM_OFFSCREEN_LEFT_TOP], in_y[SLIM_OFFSCREEN_LEFT_TOP], in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_LEFT_BOTTOM]);
		TRect_SetXYXY(&tr2_r, in_x[SLIM_OFFSCREEN_LEFT_BOTTOM], in_y[SLIM_OFFSCREEN_LEFT_BOTTOM], in_x[SLIM_OFFSCREEN_RIGHT_BOTTOM], in_y[SLIM_OFFSCREEN_RIGHT_BOTTOM]);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}

	iTPixelMapOffScreen_FillTriangle(iself, &tr1_r, in_clip_r, color, tr1_type);
	if (in_style == SLIM_STYLE_ENUM_DOTTED || in_style == SLIM_STYLE_ENUM_DASHED) {
		if (in_position == SLIM_STYLE_TOP || in_position == SLIM_STYLE_BOTTOM) {
			iTPixelMapOffScreen_DrawDashedLine(iself, in_position, &mid_r, tr1_r.fWidth, tr2_r.fWidth, in_clip_r, color, in_style);
		} else {
			iTPixelMapOffScreen_DrawDashedLine(iself, in_position, &mid_r, tr1_r.fHeight, tr2_r.fHeight, in_clip_r, color, in_style);
		}
	} else if (TRect_IntersectRect(&mid_r, in_clip_r, &mid_r)) {
		TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &mid_r, color);
	}
	iTPixelMapOffScreen_FillTriangle(iself, &tr2_r, in_clip_r, color, tr2_type);
}

/*
 * If top or bottom is "dotted" or "dashed", this function returns false.
 * Because the triangle is combined with the horizontal line in simple corner draw,
 * so the start of horizontal dashed line would be misaligned.
 */
static slim_bool
PixelMapOffScreen_IsSimpleCornerDraw(TColor *in_color, slim_int *in_style, slim_int in_corner)
{
	slim_bool ret = slim_false;

	switch (in_corner) {
	case SLIM_OFFSCREEN_LEFT_TOP:
		if (in_color[SLIM_STYLE_LEFT] == in_color[SLIM_STYLE_TOP]) {
			if ((in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_DOTTED || in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_DASHED ||
				in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_SOLID) && in_style[SLIM_STYLE_TOP] == SLIM_STYLE_ENUM_SOLID) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_INSET && in_style[SLIM_STYLE_TOP] == SLIM_STYLE_ENUM_INSET) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_OUTSET && in_style[SLIM_STYLE_TOP] == SLIM_STYLE_ENUM_OUTSET) {
				ret = slim_true;
			}
		}
		break;
	case SLIM_OFFSCREEN_RIGHT_TOP:
		if (in_color[SLIM_STYLE_RIGHT] == in_color[SLIM_STYLE_TOP]) {
			if ((in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_DOTTED || in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_DASHED ||
				in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_SOLID) && in_style[SLIM_STYLE_TOP] == SLIM_STYLE_ENUM_SOLID) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_INSET && in_style[SLIM_STYLE_TOP] == SLIM_STYLE_ENUM_OUTSET) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_OUTSET && in_style[SLIM_STYLE_TOP] == SLIM_STYLE_ENUM_INSET) {
				ret = slim_true;
			}
		}
		break;
	case SLIM_OFFSCREEN_RIGHT_BOTTOM:
		if (in_color[SLIM_STYLE_RIGHT] == in_color[SLIM_STYLE_BOTTOM]) {
			if ((in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_DOTTED || in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_DASHED ||
				in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_SOLID) && in_style[SLIM_STYLE_BOTTOM] == SLIM_STYLE_ENUM_SOLID) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_INSET && in_style[SLIM_STYLE_BOTTOM] == SLIM_STYLE_ENUM_INSET) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_RIGHT] == SLIM_STYLE_ENUM_OUTSET && in_style[SLIM_STYLE_BOTTOM] == SLIM_STYLE_ENUM_OUTSET) {
				ret = slim_true;
			}
		}
		break;
	case SLIM_OFFSCREEN_LEFT_BOTTOM:
		if (in_color[SLIM_STYLE_LEFT] == in_color[SLIM_STYLE_BOTTOM]) {
			if ((in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_DOTTED || in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_DASHED ||
				in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_SOLID) && in_style[SLIM_STYLE_BOTTOM] == SLIM_STYLE_ENUM_SOLID) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_INSET && in_style[SLIM_STYLE_BOTTOM] == SLIM_STYLE_ENUM_OUTSET) {
				ret = slim_true;
			} else if (in_style[SLIM_STYLE_LEFT] == SLIM_STYLE_ENUM_OUTSET && in_style[SLIM_STYLE_BOTTOM] == SLIM_STYLE_ENUM_INSET) {
				ret = slim_true;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ret;
}

static void
TPixelMapOffScreen_DrawBorder(TOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type)
{
	iTPixelMapOffScreen *iself;
	TRect outer_r, inner_r, clip_r;
	slim_int x[4], y[4];
	slim_int v_outer_right, v_outer_bottom, v_inner_right, v_inner_bottom;
	slim_int r_outer_right, r_outer_bottom, r_inner_right, r_inner_bottom;

	if (TRect_IsEqual(in_outer_r, in_inner_r)) {
		return;
	}
	TOffScreen_CalcRealRect(self, in_outer_r, &outer_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	TOffScreen_CalcRealRect(self, in_inner_r, &inner_r, SLIM_OFFSCREEN_REDUCE_EDGE);
	v_outer_right = in_outer_r->fX + in_outer_r->fWidth;
	v_outer_bottom = in_outer_r->fY + in_outer_r->fHeight;
	v_inner_right = in_inner_r->fX + in_inner_r->fWidth;
	v_inner_bottom = in_inner_r->fY + in_inner_r->fHeight;
	r_outer_right = outer_r.fX + outer_r.fWidth;
	r_outer_bottom = outer_r.fY + outer_r.fHeight;
	r_inner_right = inner_r.fX + inner_r.fWidth;
	r_inner_bottom = inner_r.fY + inner_r.fHeight;
	TRect_InsetEdges(&inner_r,
		(in_outer_r->fY < in_inner_r->fY && outer_r.fY == inner_r.fY) ? 1 : 0,
		(v_outer_right > v_inner_right && r_outer_right == r_inner_right) ? 1 : 0,
		(v_outer_bottom > v_inner_bottom && r_outer_bottom == r_inner_bottom) ? 1 : 0,
		(in_outer_r->fX < in_inner_r->fX && outer_r.fX == inner_r.fX) ? 1 : 0);
	if (inner_r.fWidth < 0) {
		inner_r.fWidth = 0;
	}
	if (inner_r.fHeight < 0) {
		inner_r.fHeight = 0;
	}
	r_inner_right = inner_r.fX + inner_r.fWidth;
	r_inner_bottom = inner_r.fY + inner_r.fHeight;
	TOffScreen_GetRealClipRect(self, &clip_r);
	iself = TPixelMapOffScreen_Lock(self);
	/* top */
	if (outer_r.fY < inner_r.fY) {
		x[SLIM_OFFSCREEN_LEFT_TOP] = outer_r.fX;
		y[SLIM_OFFSCREEN_LEFT_TOP] = outer_r.fY;
		x[SLIM_OFFSCREEN_RIGHT_TOP] = r_outer_right;
		y[SLIM_OFFSCREEN_RIGHT_TOP] = outer_r.fY;
		x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = r_inner_right;
		y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = inner_r.fY;
		x[SLIM_OFFSCREEN_LEFT_BOTTOM] = inner_r.fX;
		y[SLIM_OFFSCREEN_LEFT_BOTTOM] = inner_r.fY;
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_LEFT_TOP)) {
			x[SLIM_OFFSCREEN_LEFT_BOTTOM] = x[SLIM_OFFSCREEN_LEFT_TOP];
		}
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_RIGHT_TOP)) {
			x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = x[SLIM_OFFSCREEN_RIGHT_TOP];
		}
		iTPixelMapOffScreen_FillTrapezoid(iself, SLIM_STYLE_TOP, x, y, &clip_r, in_color[SLIM_STYLE_TOP], in_type[SLIM_STYLE_TOP]);
	}
	/* bottom */
	if (r_outer_bottom > r_inner_bottom) {
		x[SLIM_OFFSCREEN_LEFT_TOP] = inner_r.fX;
		y[SLIM_OFFSCREEN_LEFT_TOP] = r_inner_bottom;
		x[SLIM_OFFSCREEN_RIGHT_TOP] = r_inner_right;
		y[SLIM_OFFSCREEN_RIGHT_TOP] = r_inner_bottom;
		x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = r_outer_right;
		y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = r_outer_bottom;
		x[SLIM_OFFSCREEN_LEFT_BOTTOM] = outer_r.fX;
		y[SLIM_OFFSCREEN_LEFT_BOTTOM] = r_outer_bottom;
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_LEFT_BOTTOM)) {
			x[SLIM_OFFSCREEN_LEFT_TOP] = x[SLIM_OFFSCREEN_LEFT_BOTTOM];
		}
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_RIGHT_BOTTOM)) {
			x[SLIM_OFFSCREEN_RIGHT_TOP] = x[SLIM_OFFSCREEN_RIGHT_BOTTOM];
		}
		iTPixelMapOffScreen_FillTrapezoid(iself, SLIM_STYLE_BOTTOM, x, y, &clip_r, in_color[SLIM_STYLE_BOTTOM], in_type[SLIM_STYLE_BOTTOM]);
	}
	/* left */
	if (outer_r.fX < inner_r.fX) {
		x[SLIM_OFFSCREEN_LEFT_TOP] = outer_r.fX;
		y[SLIM_OFFSCREEN_LEFT_TOP] = outer_r.fY;
		x[SLIM_OFFSCREEN_RIGHT_TOP] = inner_r.fX;
		y[SLIM_OFFSCREEN_RIGHT_TOP] = inner_r.fY;
		x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = inner_r.fX;
		y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = r_inner_bottom;
		x[SLIM_OFFSCREEN_LEFT_BOTTOM] = outer_r.fX;
		y[SLIM_OFFSCREEN_LEFT_BOTTOM] = r_outer_bottom;
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_LEFT_TOP)) {
			y[SLIM_OFFSCREEN_LEFT_TOP] = y[SLIM_OFFSCREEN_RIGHT_TOP];
		}
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_LEFT_BOTTOM)) {
			y[SLIM_OFFSCREEN_LEFT_BOTTOM] = y[SLIM_OFFSCREEN_RIGHT_BOTTOM];
		}
		iTPixelMapOffScreen_FillTrapezoid(iself, SLIM_STYLE_LEFT, x, y, &clip_r, in_color[SLIM_STYLE_LEFT], in_type[SLIM_STYLE_LEFT]);
	}
	/* right */
	if (r_outer_right > r_inner_right) {
		x[SLIM_OFFSCREEN_LEFT_TOP] = r_inner_right;
		y[SLIM_OFFSCREEN_LEFT_TOP] = inner_r.fY;
		x[SLIM_OFFSCREEN_RIGHT_TOP] = r_outer_right;
		y[SLIM_OFFSCREEN_RIGHT_TOP] = outer_r.fY;
		x[SLIM_OFFSCREEN_RIGHT_BOTTOM] = r_outer_right;
		y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = r_outer_bottom;
		x[SLIM_OFFSCREEN_LEFT_BOTTOM] = r_inner_right;
		y[SLIM_OFFSCREEN_LEFT_BOTTOM] = r_inner_bottom;
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_RIGHT_TOP)) {
			y[SLIM_OFFSCREEN_RIGHT_TOP] = y[SLIM_OFFSCREEN_LEFT_TOP];
		}
		if (PixelMapOffScreen_IsSimpleCornerDraw(in_color, in_type, SLIM_OFFSCREEN_RIGHT_BOTTOM)) {
			y[SLIM_OFFSCREEN_RIGHT_BOTTOM] = y[SLIM_OFFSCREEN_LEFT_BOTTOM];
		}
		iTPixelMapOffScreen_FillTrapezoid(iself, SLIM_STYLE_RIGHT, x, y, &clip_r, in_color[SLIM_STYLE_RIGHT], in_type[SLIM_STYLE_RIGHT]);
	}
	TPixelMapOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_DrawText(TOffScreen self, TWWWPixelMapClassPool *in_pool, TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, 
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode)
{
	iTPixelMapOffScreen *iself;
	TOffScreenClass *offsccls;
	TRect r, clip_r;

	offsccls = TOffScreen_OffScreenClass(self);
	if (TOffScreenClass_DrawTextToOffScreenProc(offsccls) == slim_nil) {
		SLIM_ASSERT(slim_false);
		return;
	}
	TRect_SetXYWH(&r, in_x, in_y, in_width, in_height);
	TOffScreen_CalcRealRect(self, &r, &r, SLIM_OFFSCREEN_REDUCE_EDGE);
	TOffScreen_GetRealClipRect(self, &clip_r);
	iself = TPixelMapOffScreen_Lock(self);
	(*TOffScreenClass_DrawTextToOffScreenProc(offsccls))(in_pane, &iself->fPixelMap, in_font, in_s, in_len, in_charset, r.fX, r.fY, r.fWidth, r.fHeight, in_color, in_mode, &clip_r);
	TPixelMapOffScreen_Unlock(self);
}

#define SLIM_OFFSCREEN_SQRTTABLE_SIZE (256)
#define SLIM_OFFSCREEN_SQRTTABLE_DIV (1024)

/* Ugh!: This data is also in Plate, they should be unified... */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_OffScreen_SqrtTable[SLIM_OFFSCREEN_SQRTTABLE_SIZE] = {
    0,  1024,  1448,  1774,  2048,  2290,  2508,  2709,  2896,  3072,  3238,  3396,  3547,  3692,  3831,  3966,
 4096,  4222,  4344,  4464,  4579,  4693,  4803,  4911,  5017,  5120,  5221,  5321,  5418,  5514,  5609,  5701,
 5793,  5882,  5971,  6058,  6144,  6229,  6312,  6395,  6476,  6557,  6636,  6715,  6792,  6869,  6945,  7020,
 7094,  7168,  7241,  7313,  7384,  7455,  7525,  7594,  7663,  7731,  7799,  7865,  7932,  7998,  8063,  8128,
 8192,  8256,  8319,  8382,  8444,  8506,  8567,  8628,  8689,  8749,  8809,  8868,  8927,  8986,  9044,  9102,
 9159,  9216,  9273,  9329,  9385,  9441,  9496,  9551,  9606,  9660,  9715,  9768,  9822,  9875,  9928,  9981,
10033, 10085, 10137, 10189, 10240, 10291, 10342, 10392, 10443, 10493, 10543, 10592, 10642, 10691, 10740, 10789,
10837, 10885, 10933, 10981, 11029, 11076, 11123, 11171, 11217, 11264, 11310, 11357, 11403, 11449, 11494, 11540,
11585, 11630, 11675, 11720, 11765, 11809, 11854, 11898, 11942, 11986, 12029, 12073, 12116, 12159, 12202, 12245,
12288, 12331, 12373, 12415, 12457, 12500, 12541, 12583, 12625, 12666, 12708, 12749, 12790, 12831, 12871, 12912,
12953, 12993, 13033, 13074, 13114, 13154, 13193, 13233, 13273, 13312, 13351, 13391, 13430, 13469, 13507, 13546,
13585, 13623, 13662, 13700, 13738, 13777, 13815, 13852, 13890, 13928, 13965, 14003, 14040, 14078, 14115, 14152,
14189, 14226, 14263, 14299, 14336, 14373, 14409, 14445, 14482, 14518, 14554, 14590, 14626, 14661, 14697, 14733,
14768, 14804, 14839, 14874, 14910, 14945, 14980, 15015, 15050, 15084, 15119, 15154, 15188, 15223, 15257, 15292,
15326, 15360, 15394, 15428, 15462, 15496, 15530, 15563, 15597, 15631, 15664, 15698, 15731, 15764, 15798, 15831,
15864, 15897, 15930, 15963, 15995, 16028, 16061, 16093, 16126, 16158, 16191, 16223, 16255, 16288, 16320, 16351
};

static slim_int
PixelMapOffScreen_CalcSqrt(slim_int in_number)
{
	slim_int s, t, i;

	if (in_number < 0) {
		SLIM_ASSERT(slim_false);
		return 0;
	}
	if (in_number <= 1) {
		return in_number;
	}

	/* Newton-Raphson method */
	s = 1;
	t = in_number;
	i = 0;
	while (s < t) {
		s <<= 1;
		t >>= 1;
	}
	do {
		t = s;
		s = (s + in_number / s) >> 1;
		i++;
	} while (s < t && i < 10);

  return t;
}

static slim_int
PixelMapOffScreen_Sqrt(slim_int in_number)
{
	if (in_number < SLIM_OFFSCREEN_SQRTTABLE_SIZE) {
		return (slim_int)cSlim_OffScreen_SqrtTable[in_number] / SLIM_OFFSCREEN_SQRTTABLE_DIV;
	}
	return PixelMapOffScreen_CalcSqrt(in_number);
}

static void
TPixelMapOffScreen_DrawCircle(TOffScreen self, slim_int in_center_x, slim_int in_center_y, slim_int in_radius, slim_bool in_fill, TColor in_color)
{
	iTPixelMapOffScreen *iself;
	TRect rect, clip_r;
	slim_int line_length;
	slim_int radius_x_radius;
	slim_int scanline_y;
	slim_int num;

	if (in_radius <= 0) {
		return;
	}
	radius_x_radius = in_radius * in_radius;
	TOffScreen_GetRealClipRect(self, &clip_r);
	iself = TPixelMapOffScreen_Lock(self);

	/* first */
	num = radius_x_radius - ((in_radius-1) * (in_radius-1));
	line_length = PixelMapOffScreen_Sqrt(num);
	line_length -= 1;
	if (line_length < 0){
		line_length = 0;
	}
	TRect_SetXYWH(&rect,
				  in_center_x - line_length, in_center_y - in_radius,
				  line_length * 2, 1);
	if (TRect_IntersectRect(&rect, &clip_r, &rect)) {
		TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &rect, in_color);
	}

	/* center */
	for (scanline_y = -in_radius + 1; scanline_y < in_radius; scanline_y++) {
		num = radius_x_radius - (scanline_y * scanline_y);
		line_length = PixelMapOffScreen_Sqrt(num);
		if (in_fill){
			TRect_SetXYWH(&rect,
						  in_center_x - line_length, in_center_y + scanline_y,
						  line_length * 2, 1);
			if (TRect_IntersectRect(&rect, &clip_r, &rect)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &rect, in_color);
			}
		}else{
			TRect_SetXYWH(&rect,
						  in_center_x - line_length, in_center_y + scanline_y,
						  1, 1);
			if (TRect_IntersectRect(&rect, &clip_r, &rect)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &rect, in_color);
			}
			TRect_SetXYWH(&rect,
						  in_center_x + line_length - 1, in_center_y + scanline_y,
						  1, 1);
			if (TRect_IntersectRect(&rect, &clip_r, &rect)) {
				TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &rect, in_color);
			}
		}
	}

	/* last */
	num = radius_x_radius - ((in_radius-1) * (in_radius-1));
	line_length = PixelMapOffScreen_Sqrt(num);
	line_length -= 1;
	if (line_length < 0){
		line_length = 0;
	}
	TRect_SetXYWH(&rect,
				  in_center_x - line_length, in_center_y + in_radius,
				  line_length * 2, 1);
	if (TRect_IntersectRect(&rect, &clip_r, &rect)) {
		TWWWPixelMap_AlphaBlendRect(&iself->fPixelMap, &rect, in_color);
	}

	TPixelMapOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_DrawSymbolMarker(TOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	TRect r;
	slim_int radius;

	switch (in_symbol) {
	case SLIM_STYLE_ENUM_DISC:
		TOffScreen_CalcRealRect(self, in_r, &r, SLIM_OFFSCREEN_REDUCE_EDGE);
		radius = SLIM_MIN(r.fWidth, r.fHeight) / 2;
		TPixelMapOffScreen_DrawCircle(self, r.fX + r.fWidth / 2, r.fY + r.fHeight / 2, radius, slim_true, in_color);
		break;
	case SLIM_STYLE_ENUM_CIRCLE:
		TOffScreen_CalcRealRect(self, in_r, &r, SLIM_OFFSCREEN_REDUCE_EDGE);
		radius = SLIM_MIN(r.fWidth, r.fHeight) / 2;
		TPixelMapOffScreen_DrawCircle(self, r.fX + r.fWidth / 2, r.fY + r.fHeight / 2, radius, slim_false, in_color);
		break;
	case SLIM_STYLE_ENUM_SQUARE:
	default:
		TPixelMapOffScreen_FillRect(self, in_r, in_color, SLIM_OFFSCREEN_REDUCE_EDGE);
		break;
	}
}

static void
TPixelMapOffScreen_Clear(TOffScreen self, TColor in_color)
{
	iTPixelMapOffScreen *iself;
	TWWWPixelMap *pixmap;
	TRect r;
	slim_word color;
	slim_byte *mask;
	slim_int alpha;

	iself = TPixelMapOffScreen_Lock(self);
	pixmap = &iself->fPixelMap;
	TRect_SetXYWH(&r, 0, 0, pixmap->fWidth, pixmap->fHeight);
	alpha = SLIM_COLOR_PEEK_ALPHA(in_color);
	if (alpha == SLIM_COLOR_ALPHA_TRANSPARENT) {
		TWWWPixelMap_FillRectTransp(pixmap, &r);
	} else {
		color = slim_color_reduce(in_color, pixmap->fPixelMapType);
		TWWWPixelMap_FillRect(pixmap, &r, color);
		if (alpha != SLIM_COLOR_ALPHA_OPAQUE) {
			TWWWPixelMap_LockPixel(pixmap, (void **)&mask, slim_nil);
			if (mask != slim_nil) {
				slim_memset(mask, alpha, pixmap->fMaskRowBytes * pixmap->fHeight);
			}
			TWWWPixelMap_UnlockPixel(pixmap);
		}
	}
	TPixelMapOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_LockAll(TOffScreen self, TOffScreenCookie *out_cookie)
{
	TWWWPixelMap *pixmap;
	slim_byte *mask;

	out_cookie->fIOffScreen = TOffScreen_Lock(self);
	pixmap = &((iTPixelMapOffScreen *)out_cookie->fIOffScreen)->fPixelMap;
	out_cookie->fColorType = pixmap->fPixelMapType;
	out_cookie->fBytesPerPixel = TWWWPixelMap_BytesPerPixel(pixmap);
	out_cookie->fBytesPerLine = pixmap->fRowBytes;
	out_cookie->fMaskBytesPerLine = pixmap->fMaskRowBytes;
	out_cookie->fLinesPerBlock = pixmap->fHeight;
	TRect_SetXYWH(&out_cookie->fRect, 0, 0, out_cookie->fIOffScreen->fRealWidth, out_cookie->fIOffScreen->fRealHeight);
	out_cookie->fNextLine = 0;
	out_cookie->fLocking = 0;
	out_cookie->fLocked = TWWWPixelMap_LockPixel(pixmap, (void **)&mask, slim_nil);
	out_cookie->fLockedMask = mask;
}

static void
TPixelMapOffScreen_UnlockAll(TOffScreen self, TOffScreenCookie *in_cookie)
{
	TWWWPixelMap *pixmap = &((iTPixelMapOffScreen *)in_cookie->fIOffScreen)->fPixelMap;

	TWWWPixelMap_UnlockPixel(pixmap);
	TOffScreen_Unlock(self);
}

static void
TPixelMapOffScreen_LockRect(TOffScreen self, TRect *in_r, TOffScreenCookie *out_cookie)
{
	TWWWPixelMap *pixmap;
	slim_byte *mask;

	out_cookie->fIOffScreen = TOffScreen_Lock(self);
	pixmap = &((iTPixelMapOffScreen *)out_cookie->fIOffScreen)->fPixelMap;
	out_cookie->fColorType = pixmap->fPixelMapType;
	out_cookie->fBytesPerPixel = TWWWPixelMap_BytesPerPixel(pixmap);
	out_cookie->fBytesPerLine = pixmap->fRowBytes;
	out_cookie->fMaskBytesPerLine = pixmap->fMaskRowBytes;
	out_cookie->fLinesPerBlock = pixmap->fHeight;
	TRect_SetRect(&out_cookie->fRect, in_r);
	out_cookie->fNextLine = in_r->fY;
	out_cookie->fLocking = 0;
	out_cookie->fLocked = TWWWPixelMap_LockPixel(pixmap, (void **)&mask, slim_nil);
	out_cookie->fLockedMask = mask;
}

static void
TPixelMapOffScreen_UnlockRect(TOffScreen self, TOffScreenCookie *in_cookie)
{
	TWWWPixelMap *pixmap = &((iTPixelMapOffScreen *)in_cookie->fIOffScreen)->fPixelMap;

	TWWWPixelMap_UnlockPixel(pixmap);
	TOffScreen_Unlock(self);
}

static void *
TPixelMapOffScreenCookie_GetPixel(TOffScreenCookie *self, slim_int in_x, slim_int in_y)
{
	slim_int x, y;

	x = in_x + self->fRect.fX;
	y = in_y + self->fRect.fY;
	return self->fLocked + x * self->fBytesPerPixel + y * self->fBytesPerLine;
}

static void *
TPixelMapOffScreenCookie_GetNextLine(TOffScreenCookie *self)
{
	slim_int line;

	if (self->fNextLine >= self->fRect.fY + self->fRect.fHeight){
		return slim_nil;
	}
	line = self->fNextLine;
	self->fNextLine++;
	return self->fLocked + self->fRect.fX * self->fBytesPerPixel + line * self->fBytesPerLine;
}

static void *
TPixelMapOffScreenCookie_GetNextBlock(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset)
{
	slim_int line;

	if (self->fNextLine >= self->fRect.fY + self->fRect.fHeight){
		return slim_nil;
	}
	line = self->fNextLine;
	*out_lines = self->fLinesPerBlock - line;
	self->fNextLine += *out_lines;

	*out_offset = self->fBytesPerLine / self->fBytesPerPixel;
	/* Ugh!: this may work in most cases... */

	return self->fLocked + self->fRect.fX * self->fBytesPerPixel + line * self->fBytesPerLine;
}

static void *
TPixelMapOffScreenCookie_GetPixelAndMask(TOffScreenCookie *self, slim_int in_x, slim_int in_y, void **out_mask)
{
	slim_int x, y;

	x = in_x + self->fRect.fX;
	y = in_y + self->fRect.fY;
	if (out_mask != slim_nil) {
		if (self->fLockedMask != slim_nil) {
			*out_mask = self->fLockedMask + x + y * self->fMaskBytesPerLine;
		} else {
			*out_mask = slim_nil;
		}
	}
	return self->fLocked + x * self->fBytesPerPixel + y * self->fBytesPerLine;
}

static void *
TPixelMapOffScreenCookie_GetNextLineAndMask(TOffScreenCookie *self, void **out_mask)
{
	slim_int line;

	if (self->fNextLine >= self->fRect.fY + self->fRect.fHeight){
		return slim_nil;
	}
	line = self->fNextLine;
	self->fNextLine++;
	if (out_mask != slim_nil) {
		if (self->fLockedMask != slim_nil) {
			*out_mask = self->fLockedMask + self->fRect.fX + line * self->fMaskBytesPerLine;
		} else {
			*out_mask = slim_nil;
		}
	}
	return self->fLocked + self->fRect.fX * self->fBytesPerPixel + line * self->fBytesPerLine;
}

static void *
TPixelMapOffScreenCookie_GetNextBlockAndMask(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset, void **out_mask, slim_int *out_mask_offset)
{
	slim_int line;

	if (self->fNextLine >= self->fRect.fY + self->fRect.fHeight){
		return slim_nil;
	}
	line = self->fNextLine;
	*out_lines = self->fLinesPerBlock - line;
	self->fNextLine += *out_lines;

	*out_offset = self->fBytesPerLine / self->fBytesPerPixel;
	/* Ugh!: this may work in most cases... */

	if (out_mask != slim_nil) {
		if (self->fLockedMask != slim_nil) {
			*out_mask = self->fLockedMask + self->fRect.fX + line * self->fMaskBytesPerLine;
		} else {
			*out_mask = slim_nil;
		}
	}
	if (out_mask_offset != slim_nil) {
		*out_mask_offset = self->fMaskBytesPerLine;
	}
	return self->fLocked + self->fRect.fX * self->fBytesPerPixel + line * self->fBytesPerLine;
}

slim_bool
TPixelMapOffScreenClass_Initialize(TPixelMapOffScreenClass *self, slim_int in_color_type)
{
	TOffScreenClassInterface cls_interface;

	WWWPixelMap_Initialize(&self->fPixelMapClassPool);
	slim_memset(&cls_interface, 0, sizeof(TOffScreenClassInterface));
	cls_interface.fNewProc = PixelMapOffScreen_New;
	cls_interface.fDeleteProc = TPixelMapOffScreen_Delete;
	cls_interface.fFillRectProc = TPixelMapOffScreen_FillRect;
	cls_interface.fBitBltToPixelMapProc = TPixelMapOffScreen_BitBltToPixelMap;
	cls_interface.fBitBltFromPixelMapProc = TPixelMapOffScreen_BitBltFromPixelMap;
	cls_interface.fBitBltProc = TPixelMapOffScreen_BitBlt;
	cls_interface.fAlphaBlendProc = TPixelMapOffScreen_AlphaBlend;
	cls_interface.fDrawFocusOutlineProc = TPixelMapOffScreen_DrawFocusOutline;
	cls_interface.fDrawBorderProc = TPixelMapOffScreen_DrawBorder;
	cls_interface.fDrawTextProc = TPixelMapOffScreen_DrawText;
	cls_interface.fDrawSymbolMarkerProc = TPixelMapOffScreen_DrawSymbolMarker;
	cls_interface.fClearProc = TPixelMapOffScreen_Clear;
	cls_interface.fLockAllProc = TPixelMapOffScreen_LockAll;
	cls_interface.fUnlockAllProc = TPixelMapOffScreen_UnlockAll;
	cls_interface.fLockRectProc = TPixelMapOffScreen_LockRect;
	cls_interface.fUnlockRectProc = TPixelMapOffScreen_UnlockRect;
	cls_interface.fGetPixelProc = TPixelMapOffScreenCookie_GetPixel;
	cls_interface.fGetNextLineProc = TPixelMapOffScreenCookie_GetNextLine;
	cls_interface.fGetNextBlockProc = TPixelMapOffScreenCookie_GetNextBlock;
	cls_interface.fGetPixelAndMaskProc = TPixelMapOffScreenCookie_GetPixelAndMask;
	cls_interface.fGetNextLineAndMaskProc = TPixelMapOffScreenCookie_GetNextLineAndMask;
	cls_interface.fGetNextBlockAndMaskProc = TPixelMapOffScreenCookie_GetNextBlockAndMask;
	return TOffScreenClass_Initialize(&self->fBase, in_color_type, &cls_interface);
}

void
TPixelMapOffScreenClass_Finalize(TPixelMapOffScreenClass *self)
{
	WWWPixelMap_Finalize(&self->fPixelMapClassPool);
	TOffScreenClass_Finalize(&self->fBase);
}

#endif /* SLIM_CONFIG_USE_OFFSCREEN */
