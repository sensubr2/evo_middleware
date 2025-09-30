/*
	slim_wwwpixmap_c12.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS

/* RGB12MASK, RGB12 */

static slim_bool
TWWWPixelMap_Optimize_RGB12MASK(TWWWPixelMap *self, slim_int in_to_type)
{
	TColor c;
	slim_byte *pixel, *p, *mask, *pixels, *mask_p;
	slim_int n, x, y;

	SLIM_ASSERT(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED);
	SLIM_ASSERT(!(self->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
	SLIM_ASSERT(self->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 && in_to_type == SLIM_WWWPIXMAP_RGB12MASK);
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
				SLIM_POKE_16_NE_AL(p, ((SLIM_COLOR_PEEK_RED(c) >> 4) << 8) | ((SLIM_COLOR_PEEK_GREEN(c) >> 4) << 4)
					| ((SLIM_COLOR_PEEK_BLUE(c) >> 4) << 0));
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
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

void
WWWPixelMap_RGB12MASK_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB12MASK;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16MASK;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16MASK;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB12MASK;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16MASK;
	in_class->fCopyAreaProc = slim_nil;
}

static slim_bool
TWWWPixelMap_Optimize_RGB12(TWWWPixelMap *self, slim_int in_to_type)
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
				SLIM_POKE_16_NE_AL(p, ((SLIM_COLOR_PEEK_RED(c) >> 4) << 8) | ((SLIM_COLOR_PEEK_GREEN(c) >> 4) << 4)
					| ((SLIM_COLOR_PEEK_BLUE(c) >> 4) << 0));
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
	case SLIM_WWWPIXMAP_INDEX8:
		TWWWPixelMap_Optimize_RGB16MASK(self, in_to_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

void
WWWPixelMap_RGB12_Init(TWWWPixelMapClass *in_class)
{
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB12;
	in_class->fBytesPerPixel = 2;
	in_class->fAllocPixelsProc = slim_nil;
	in_class->fFreePixelsProc = slim_nil;
	in_class->fFillRectTranspProc = TWWWPixelMap_FillRectTransp_RGB16MASK;
	in_class->fFillRectProc = TWWWPixelMap_FillRect_RGB16MASK;
	in_class->fCopyAllToSameTypeProc = slim_nil;
	in_class->fCopyPartialToSameTypeProc = slim_nil;
	in_class->fResizeProc = TWWWPixelMap_Resize_RGB16;
	in_class->fBitBltToSameTypeProc = TWWWPixelMap_BitBltToSameType_RGB16;
	in_class->fOptimizeProc = TWWWPixelMap_Optimize_RGB12;
	in_class->fStretchBltToSameTypeProc = TWWWPixelMap_StretchBltToSameType_RGB16;
	in_class->fCopyAreaProc = TWWWPixelMap_CopyArea_RGB16;
}

#endif
