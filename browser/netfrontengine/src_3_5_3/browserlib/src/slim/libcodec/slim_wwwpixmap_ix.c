/*
	slim_wwwpixmap_ix.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS

#ifndef SLIM_COLOR_CLUTINDEX_TRANSPARENT
#define SLIM_COLOR_CLUTINDEX_TRANSPARENT ((slim_byte)8)
#endif

/* CLUTINDEX */

static void
TWWWPixelMap_FillRectTransp_CLUTINDEX(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel;
	slim_int x, y, rowbytes;

	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 1;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0 + y * rowbytes;
		for (x = 0; x < in_r->fWidth; x++){
			*pixel = (slim_byte)SLIM_COLOR_CLUTINDEX_TRANSPARENT;
			pixel += 1;
		}
	}
	TWWWPixelMap_UnlockPixel(self);
}

void
TWWWPixelMap_BitBltToSameType_CLUTINDEX(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y,
							  TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	slim_byte *dest_pixel0, *src_pixel0;
	slim_byte *dest_pixel, *src_pixel;
	slim_int x, y, src_rowbytes, dest_rowbytes;
	TColor color;

	src_pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_CLUTINDEX);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	src_pixel0 += src_rowbytes * in_src_y + in_src_x * 1;
	dest_pixel0 += dest_rowbytes * in_dest_r->fY + in_dest_r->fX * 1;
	for (y = 0; y < in_dest_r->fHeight; y++){
		src_pixel = src_pixel0 + src_rowbytes * y;
		dest_pixel = dest_pixel0 + dest_rowbytes * y;
		for (x = 0; x < in_dest_r->fWidth; x++){
			color = *src_pixel;
			if (color != SLIM_COLOR_CLUTINDEX_TRANSPARENT)
				*dest_pixel = (slim_byte)color;
			src_pixel += 1;
			dest_pixel += 1;
		}
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
}

/* No resize operation. Just copy. */
static slim_bool
TWWWPixelMap_Resize_CLUTINDEX(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r,
							  TWWWPixelMap *out_pixmap)
{
	slim_byte *dest_pixel0, *src_pixel0;
	slim_byte *dest_pixel, *src_pixel;
	slim_int y, src_rowbytes, dest_rowbytes, minRight, minBottom;
	TRect r;

	SLIM_ASSERT(self->fPixelMapType == out_pixmap->fPixelMapType);

	TWWWPixelMap_SetSize(out_pixmap, in_width, in_height);
	if (!TWWWPixelMap_AllocPixels(out_pixmap))
		return slim_false;

	TRect_SetXYWH(&r, 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	TWWWPixelMap_FillRectTransp_CLUTINDEX(out_pixmap, &r);

	src_pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	dest_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_CLUTINDEX);
	src_rowbytes = self->fRowBytes;
	dest_rowbytes = out_pixmap->fRowBytes;
	minRight = SLIM_MIN(self->fWidth, in_dest_r->fX + in_dest_r->fWidth);
	minBottom = SLIM_MIN(self->fHeight, in_dest_r->fY + in_dest_r->fHeight);
	if (minRight > in_dest_r->fX) {
		src_pixel = src_pixel0 + src_rowbytes * in_dest_r->fY + in_dest_r->fX;
		dest_pixel = dest_pixel0;
		for (y = in_dest_r->fY; y < minBottom; y++){
			slim_memcpy(dest_pixel, src_pixel, minRight - in_dest_r->fX);
			src_pixel += src_rowbytes;
			dest_pixel += dest_rowbytes;
		}
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(self);
	return slim_true;
}

static slim_bool
TWWWPixelMap_Optimize_CLUTINDEX(TWWWPixelMap *self, slim_int in_to_type)
{
	return slim_true;
}

void
WWWPixelMap_CLUTINDEX_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_CLUTINDEX;
	in_class->fBytesPerPixel = 1;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_CLUTINDEX;
	in_class->fFillRectProc = slim_nil;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_CLUTINDEX;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_CLUTINDEX;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_CLUTINDEX;
	in_class->fStretchBltToSameTypeProc = slim_nil;
	in_class->fCopyAreaProc = slim_nil;
}

void
WWWPixelMap_INDEX8_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_INDEX8;
	in_class->fBytesPerPixel = 1;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = slim_nil;
	in_class->fFillRectProc = slim_nil;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = slim_nil;
	in_class->fBitBltToSameTypeProc = slim_nil;
	in_class->fOptimizeProc = slim_nil;
	in_class->fStretchBltToSameTypeProc = slim_nil;
	in_class->fCopyAreaProc = slim_nil;
}

#endif
