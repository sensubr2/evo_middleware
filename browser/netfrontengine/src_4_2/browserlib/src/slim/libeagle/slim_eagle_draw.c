/*
	slim_eagle_draw.c
	Copyright(c) 2007-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libeagle.h>

#ifdef SLIM_CONFIG_USE_EAGLE

#define SLIM_EAGLE_SCAN_DIV (4)

/* 
 * compute intersection between ray and circle.
 */
#ifdef SLIM_CONFIG_DEBUG
static slim_bool
FXPTuple_IsRayGoalLengthLE(TFXPTuple* in_org, TFXPTuple* in_dir, slim_fxp in_len)
{
	TFXPTuple p;
	slim_fxp len;
	TFXPTuple_SetAdd(&p, in_dir, in_org);
	TFXPTuple_Length(&p, &len);
	return SLIM_FXP_LE(len, in_len);
}
#endif

static void
slim_eagle_compute_circle_ray_it(TFXPTuple* in_ray_org, TFXPTuple* in_ray_dir, slim_fxp in_radius, TFXPTuple* out_it)
{
	TFXPTuple d, cur;
	slim_fxp err, dist, err_abs;
	slim_int sign, last_sign;

	SLIM_ASSERT(FXPTuple_IsRayGoalLengthLE(in_ray_org, in_ray_dir, in_radius));

	SLIM_FXP_SET(err, cSlim_fxp_max);
	d   = *in_ray_dir;
	TFXPTuple_SetAdd(&cur, in_ray_dir, in_ray_org);
	last_sign = sign = 0;

	for (;;) {

		/* Note: Distance() make all slow! we can try other way... */
		TFXPTuple_Length(&cur, &dist);
		last_sign = sign;
		SLIM_FXP_SUB(err, dist, in_radius);

		if (SLIM_FXP_LT(cSlim_fxp_zero, err)) {
			SLIM_FXP_SET(err_abs, err);
			sign =  1;
		} else {
			SLIM_FXP_NEG(err_abs, err);
			sign = -1;
		}

		if (SLIM_FXP_LT(err_abs, cSlim_fxp_epsilon)) {
			break;
		}

		if (sign != last_sign && 0 != last_sign) {
			/* negate and shrink if cur runs over */
			TFXPTuple_SetNegate(&d, &d);
			SLIM_FXP_IDIV(d.fX, d.fX, 2);
			SLIM_FXP_IDIV(d.fY, d.fY, 2);
		}

		SLIM_ASSERT(!TFXPTuple_EqualsInt(&d, 0, 0));
		TFXPTuple_SetAdd(&cur, &cur, &d);
	}

	*out_it = cur;
}


void
slim_eagle_compute_ring_radius(TFXPTuple* in_df, TFXPTuple* in_p, slim_fxp in_cr, slim_fxp* out_ring_radius)
{
	TFXPTuple dir, cit;
	slim_fxp  len, cdist, pdist;

	TFXPTuple_Length(in_p, &len);
	if (SLIM_FXP_LT(in_cr, len)) {
		/* in_p places outside of the circle */
		*out_ring_radius = len;
		return;
	}

	TFXPTuple_SetSub(&dir, in_p, in_df);	
	if(TFXPTuple_EqualsInt(&dir, 0, 0)) {
		*out_ring_radius = cSlim_fxp_zero;
		return;
	}

	slim_eagle_compute_circle_ray_it(in_df, &dir, in_cr, &cit);
	FXPTuple_Distance(&cit, in_df, &cdist);
	FXPTuple_Distance(in_p, in_df, &pdist);
	SLIM_FXP_MULDIV_SAFE(*out_ring_radius, pdist, in_cr, cdist);
}


/* color to pixel */

/* rgb = 444 */
slim_half 
slim_eagle_c2p_rgb12(TColor in_c)
{
	slim_word c;

	/* TODO: care alpha value for argb12 compatiblity */
	c  = (SLIM_COLOR_PEEK_RED(in_c)   >> 4) << 8;
	c |= (SLIM_COLOR_PEEK_GREEN(in_c) >> 4) << 4;
	c |= (SLIM_COLOR_PEEK_BLUE(in_c)  >> 4) << 0;

	return (slim_half)c;
}

/* rgb = 565 */
slim_half 
slim_eagle_c2p_rgb16(TColor in_c)
{
	slim_word c;

	c  = (SLIM_COLOR_PEEK_RED(in_c)   >> 3) << 11;
	c |= (SLIM_COLOR_PEEK_GREEN(in_c) >> 2) <<  5;
	c |= (SLIM_COLOR_PEEK_BLUE(in_c)  >> 3) <<  0;

	return (slim_half)c;
}

/* rgb = 1555 */
slim_half 
slim_eagle_c2p_argb16(TColor in_c)
{
	slim_word c;

	c  = (SLIM_COLOR_PEEK_TRANSPARENT(in_c) ? 0x01 : 0x0) << 15;
	c |= (SLIM_COLOR_PEEK_RED(in_c)   >> 3) << 10;
	c |= (SLIM_COLOR_PEEK_GREEN(in_c) >> 3) <<  5;
	c |= (SLIM_COLOR_PEEK_BLUE(in_c)  >> 3) <<  0;

	return (slim_half)c;
}

/* for utility : used in application */
SLIM_API slim_word
slim_eagle_reduce_color(TColor in_c, slim_int in_pmtype)
{
	switch (in_pmtype) {
	case SLIM_WWWPIXMAP_RGB32:
		return slim_eagle_c2p_argb32(in_c);
	case SLIM_WWWPIXMAP_ARGB32:
		return slim_eagle_c2p_rgb32(in_c);
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_ARGB12:
		return slim_eagle_c2p_rgb12(in_c);
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGAB16:
		return slim_eagle_c2p_rgb16(in_c);
	case SLIM_WWWPIXMAP_ARGB16:
		return slim_eagle_c2p_argb16(in_c);
	case SLIM_WWWPIXMAP_SPECIAL16:
		return slim_eagle_c2p_special16(in_c);
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}

SLIM_API void
slim_eagle_optimize_pixmap_special16s(slim_int in_src_type, slim_int in_width, slim_int in_height, slim_byte *in_pixels, slim_byte *in_masks, slim_byte *in_palette, slim_int in_dest_type)
{
	TColor c;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_byte *pixel, *p, *mask, *m;
#else
	slim_byte *pixel, *p, *m;
#endif
	slim_int x, y;
	slim_word rc, a; /* reduced color, alpha */

	SLIM_ASSERT(SLIM_WWWPIXMAP_SPECIAL16     == in_dest_type ||
				SLIM_WWWPIXMAP_SPECIAL16MASK == in_dest_type);

#ifndef SLIM_CONFIG_COLOR_RGB
	SLIM_ASSERT(slim_false);
#endif

	p = pixel = in_pixels;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	m = mask  = in_masks;
#else
	m = in_masks;
#endif

	switch(in_src_type) {
	case SLIM_WWWPIXMAP_ARGB32:
		for (y = 0; y < in_height; y++){
			for (x = 0; x < in_width; x++){
				c  = SLIM_PEEK_32_NE_AL(pixel);
				rc = slim_eagle_c2p_special16(c);
				SLIM_POKE_16_NE_AL(p, rc);
				pixel += 4;
				p     += 2;
				if (m) {
					a = SLIM_COLOR_PEEK_ALPHA(c);
					SLIM_ASSERT(0 <= a && a < 256);
					*m = (slim_byte)a;
					m++;
				}
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
			if (m) {
				m = SLIM_ROUNDUP_A_P2(m, SLIM_WWWPIXMAP_MASKLINEALIGN);
			}
		}
		break;
	case SLIM_WWWPIXMAP_RGB32:
		for (y = 0; y < in_height; y++){
			for (x = 0; x < in_width; x++){
				c  = SLIM_PEEK_32_NE_AL(pixel);
				rc = slim_eagle_c2p_special16(c);
				SLIM_POKE_16_NE_AL(p, rc);
				pixel += 4;
				p     += 2;
				if (in_masks) {
					*m = (slim_byte)SLIM_COLOR_ALPHA_OPAQUE;
					m++;
				}
			}
			p = SLIM_ROUNDUP_A_P2(p, SLIM_WWWPIXMAP_SCANLINEALIGN);
			if (m) {
				m = SLIM_ROUNDUP_A_P2(m, SLIM_WWWPIXMAP_MASKLINEALIGN);
			}
		}
		break;
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX8:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_WWWPIXMAP_ARGB16_RE:
		SLIM_ASSERT(slim_false);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

}

#if 0
#define SLIM_EAGLE_CONFIG_DEBUG_VISUAL
#endif


static slim_int
slim_eagle_find_pixel_size(slim_int in_type)
{
	switch (in_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32MASK:
		return 4;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_ARGB12:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_SPECIAL16:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
		return 2;
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}

slim_bool
WWWPixelMap_EAGLE_IsTypeCompatible(slim_int in_dst, slim_int in_src)
{
	switch (in_dst) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
		switch (in_src) {
		case SLIM_WWWPIXMAP_RGB32:
		case SLIM_WWWPIXMAP_ARGB32:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		switch (in_src) {
		case SLIM_WWWPIXMAP_RGB12MASK:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGAB16:
		switch (in_src) {
		case SLIM_WWWPIXMAP_RGB16:
		case SLIM_WWWPIXMAP_RGB16MASK:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_WWWPIXMAP_ARGB16:
		switch (in_src) {
		case SLIM_WWWPIXMAP_ARGB16:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_WWWPIXMAP_SPECIAL16:
		switch (in_src) {
		case SLIM_WWWPIXMAP_SPECIAL16:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
			return slim_true;
		default:
			return slim_false;
		}
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

}

/*
 * code is stolen from (A)RGB16
 */
static void
TWWWPixelMap_FillRect_RGB12MASK(TWWWPixelMap *self, TRect *in_r, TColor in_color)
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
TWWWPixelMap_FillRectTransp_RGB12MASK(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel, *mask0, *mask;
	slim_int x, y, rowbytes, maskrowbytes;
	slim_half black;

	black  = (slim_half)slim_eagle_reduce_color(SLIM_COLOR_BLACK, SLIM_WWWPIXMAP_RGB12);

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
				SLIM_POKE_16_NE_AL(pixel, black);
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
				SLIM_POKE_16_NE_AL(pixel, black);
				pixel += 2;
			}
			pixel0 += rowbytes;
		}
	}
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
			SLIM_POKE_16_NE_AL(pixel, 0xf000);
			pixel += 2;
		}
		pixel0 += rowbytes;
	}
	TWWWPixelMap_UnlockPixel(self);
}

/* 
 * code is stolen from TWWWPixelMap_FillRect_ARGB16.
 * ugh! violate name-32-letter-uniqueness restriction 
 * but libcodec code seems to have same problem...
 */
static void
TWWWPixelMap_FillRectTransp_SPECIAL16_EAGLE(TWWWPixelMap *self, TRect *in_r)
{
	slim_byte *pixel0, *pixel;
	slim_int   x, y, rowbytes;
	slim_half  transp;

	transp = slim_eagle_c2p_special16(SLIM_COLOR_TRANSPARENT);
	pixel0 = TWWWPixelMap_LockPixel(self, slim_nil, slim_nil);
	rowbytes = self->fRowBytes;
	pixel0 += rowbytes * in_r->fY + in_r->fX * 2;
	for (y = 0; y < in_r->fHeight; y++){
		pixel = pixel0;
		for (x = 0; x < in_r->fWidth; x++){
			SLIM_POKE_16_NE_AL(pixel, transp);
			pixel += 2;
		}
		pixel0 += rowbytes;
	}
	TWWWPixelMap_UnlockPixel(self);
}

typedef void (*WWWPixelMap_EAGLEFillRectProc)(TWWWPixelMap *, TRect *, TColor);
typedef void (*WWWPixelMap_EAGLEFillRectTranspProc)(TWWWPixelMap *, TRect *);

static WWWPixelMap_EAGLEFillRectProc
WWWPixelMap_EAGLEFindFillRectProc(TWWWPixelMapClass* in_cls)
{
	/* 
	 * workaround: some verson of nf does not have this proc in (A)RGB12 
	 */
	switch (in_cls->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_ARGB12:
		return &TWWWPixelMap_FillRect_RGB12MASK;
	default:
		return in_cls->fFillRectProc;
	}
}

static WWWPixelMap_EAGLEFillRectTranspProc
WWWPixelMap_EAGLEFindFillRectTranspProc(TWWWPixelMapClass* in_cls)
{
	/* 
	 * workaround:
	 * - some verson of nf does not have this proc in (A)RGB12.
	 * - libcodec impl for special16 is differ from what is we expect.
	 */
	switch (in_cls->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB12MASK:
		return &TWWWPixelMap_FillRectTransp_RGB12MASK;
	case SLIM_WWWPIXMAP_ARGB12:
		return &TWWWPixelMap_FillRectTransp_ARGB12;
	case SLIM_WWWPIXMAP_SPECIAL16:
		return &TWWWPixelMap_FillRectTransp_SPECIAL16_EAGLE;
	default:
		return in_cls->fFillRectTranspProc;
	}
}

SLIM_API void
TWWWPixelMap_EAGLEFillRect(TWWWPixelMap* in_pixelmap, TRect* in_rect, TColor in_color)
{
	WWWPixelMap_EAGLEFillRectProc proc;
	proc = WWWPixelMap_EAGLEFindFillRectProc(in_pixelmap->fPixelMapClass);
	(*proc)(in_pixelmap, in_rect, slim_eagle_reduce_color(in_color, in_pixelmap->fPixelMapType));
}

SLIM_API void
TWWWPixelMap_EAGLEFillRectTransp(TWWWPixelMap* in_pixelmap, TRect* in_rect)
{
	WWWPixelMap_EAGLEFillRectTranspProc proc;
	proc = WWWPixelMap_EAGLEFindFillRectTranspProc(in_pixelmap->fPixelMapClass);
	(*proc)(in_pixelmap, in_rect);
}

slim_int
WWWPixelMap_EAGLE_ImageType(slim_int in_screen)
{
	switch (in_screen) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
		return SLIM_WWWPIXMAP_ARGB32;
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		return SLIM_WWWPIXMAP_RGB12MASK;
	case SLIM_WWWPIXMAP_RGB16:
		return SLIM_WWWPIXMAP_RGB16MASK;
	case SLIM_WWWPIXMAP_ARGB16:
		return SLIM_WWWPIXMAP_ARGB16; /* ugh!: limited alpha range */
	case SLIM_WWWPIXMAP_SPECIAL16:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
		return SLIM_WWWPIXMAP_SPECIAL16MASK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_WWWPIXMAP_ARGB32;
	}
}

/*
 * TPixelMapView implementation
 */

slim_byte*
TPixelMapView_SeekX_Checked(TPixelMapView* self, slim_int in_x, slim_int in_y)
{
	SLIM_ASSERT(TRect_IsPointIn(&(self->fLockedRect), in_x, in_y));
	return TPixelMapView_SeekX_Direct(self, in_x, in_y);
}


slim_bool
TPixelMapView_IsSafe(TPixelMapView* self, slim_byte* in_addr)
{
	return (self->fSafeHead <= in_addr && in_addr < self->fSafeTail);
}

/*
 * src_rect  : rect in pixmap.
 * view_rect : rect in src_rect. lock_rect is rect that we are going to access.
 */
void
TPixelMapView_Set(TPixelMapView* self, slim_int in_type, slim_int in_width, slim_int in_height, slim_int in_rowbytes, slim_byte* in_head, TRect* in_src_rect, TRect* in_view_rect)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_byte *tail;
#endif
	slim_byte *src_head,  *src_tail;
	slim_byte *view_head, *view_tail;
	slim_int rowbytes, pixbytes;

	SLIM_ASSERT(0 <= in_view_rect->fWidth);
	SLIM_ASSERT(0 <= in_view_rect->fHeight);

	rowbytes = in_rowbytes;
	pixbytes = slim_eagle_find_pixel_size(in_type);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	tail     = in_head + in_height*in_rowbytes;
#endif
	src_head  = in_head + in_src_rect->fY*in_rowbytes + in_src_rect->fX*pixbytes;
	src_tail  = src_head + (in_src_rect->fHeight - 1)*in_rowbytes + in_src_rect->fWidth*pixbytes;
	view_head = src_head + in_view_rect->fY*rowbytes + in_view_rect->fX*pixbytes;
	view_tail = view_head + (in_view_rect->fHeight - 1)*rowbytes + in_view_rect->fWidth*pixbytes;

	self->fType       = in_type;
	self->fPixelBytes = pixbytes;
	self->fRowBytes   = rowbytes;
	self->fLockedRect = (*in_view_rect);
	self->fSafeHead = view_head;
	self->fSafeTail = view_tail;
	self->fHead     = src_head;
	self->fTail     = src_tail;
}

void
TPixelMapView_LockPixelMapX(TPixelMapView* self, TWWWPixelMap* in_pixmap, TRect* in_map_rect, TRect* in_lock_rect)
{
	slim_byte *pixmap_head;

	pixmap_head = TWWWPixelMap_LockPixel(in_pixmap, slim_nil, slim_nil);

	TPixelMapView_Set(self, in_pixmap->fPixelMapType, in_pixmap->fWidth, in_pixmap->fHeight, in_pixmap->fRowBytes, pixmap_head, in_map_rect, in_lock_rect);
}

void
TPixelMapView_UnlockPixelMap(TPixelMapView* self, TWWWPixelMap* in_pixmap)
{
	TWWWPixelMap_UnlockPixel(in_pixmap);
	self->fHead = slim_nil;
}

void
TPixelMapView_LockPixelMapWhole(TPixelMapView* self, TWWWPixelMap* in_pixmap)
{
	TRect rect;
	TRect_SetXYWH(&rect, 0, 0, in_pixmap->fWidth, in_pixmap->fHeight); 
	TPixelMapView_LockPixelMapX(self, in_pixmap, &rect, &rect);
}

void
TPixelMapView_CopyPartialToSameType(TPixelMapView *self, slim_int in_x, slim_int in_y, TPixelMapView *out_pixmap)
{
	slim_int  y, min_locked_h, min_rowbytes;
	slim_byte *src_pixel, *dest_pixel;

	src_pixel = TPixelMapView_Seek(self, in_x, in_y);
	dest_pixel = out_pixmap->fHead;

	min_locked_h = SLIM_MIN(out_pixmap->fLockedRect.fHeight, self->fLockedRect.fHeight - (in_y - self->fLockedRect.fY));
	min_rowbytes = SLIM_MIN(out_pixmap->fRowBytes, self->fRowBytes - (in_x - self->fLockedRect.fX) * self->fPixelBytes);

	for (y = 0; y < min_locked_h; y++) {
		slim_memcpy(dest_pixel, src_pixel, min_rowbytes);
		src_pixel += self->fRowBytes;
		dest_pixel += out_pixmap->fRowBytes;	
	}
}

/*
 * TScreenBoundPixelMap implementation
 */
void
TScreenBoundPixelMap_Initialize(TScreenBoundPixelMap *self, TWWWPixelMapClassPool *in_pool, slim_int in_x, slim_int in_y)
{
	TWWWPixelMap_Initialize(&(self->fBase), in_pool);
	self->fX = in_x;
	self->fY = in_y;
}

/*
 * Gradient related objects
 */
slim_int
GradientTable_ComputePixelLength(TGradientStop* in_stops, slim_int in_stop_len)
{

	slim_int n, i;

	SLIM_ASSERT(0 < in_stop_len);
	
	n = 0;
	for (i=0; i<in_stop_len-1; ++i) {
		slim_int r0, g0, b0, a0, r1, g1, b1, a1, dr, dg, db, da, d;

		r0 = SLIM_COLOR_PEEK_RED(in_stops[i+0].fColor);
		g0 = SLIM_COLOR_PEEK_GREEN(in_stops[i+0].fColor);
		b0 = SLIM_COLOR_PEEK_BLUE(in_stops[i+0].fColor);
		a0 = SLIM_COLOR_PEEK_ALPHA(in_stops[i+0].fColor);
		r1 = SLIM_COLOR_PEEK_RED(in_stops[i+1].fColor);
		g1 = SLIM_COLOR_PEEK_GREEN(in_stops[i+1].fColor);
		b1 = SLIM_COLOR_PEEK_BLUE(in_stops[i+1].fColor);
		a1 = SLIM_COLOR_PEEK_ALPHA(in_stops[i+1].fColor);

		dr = SLIM_ABS(r0 - r1);
		dg = SLIM_ABS(g0 - g1);
		db = SLIM_ABS(b0 - b1);
		da = SLIM_ABS(a0 - a1);
		d  = SLIM_MAX(SLIM_MAX(dr, dg), SLIM_MAX(db, da)); 
		n += d;
	}

	return n;
}

#define SLIM_FXP_H_COLORVAL(x) SLIM_CLAMP(SLIM_FXP_H_INT(x), 0, 255)

static TColor
slim_eagle_compose_color_fxp_h(TColor in_c0, TColor in_c1, slim_fxp_h in_cur, slim_fxp_h in_range)
{
	slim_fxp_h r0, g0, b0, a0, r1, g1, b1, a1, a, r, g, b;
	slim_fxp_h s, t;

	if (SLIM_FXP_H_EQL(in_cur, cSlim_fxp_h_zero)) {
		return in_c0;
	} else if (SLIM_FXP_H_EQL(in_cur, in_range)) {
		return in_c1;
	} else if (in_c0 == in_c1) {
		return in_c0;
	}


	s = in_cur;
	SLIM_FXP_H_SUB(t, in_range, in_cur);

	SLIM_FXP_H_SET_INT(r0, SLIM_COLOR_PEEK_RED(in_c0));
	SLIM_FXP_H_SET_INT(g0, SLIM_COLOR_PEEK_GREEN(in_c0));
	SLIM_FXP_H_SET_INT(b0, SLIM_COLOR_PEEK_BLUE(in_c0));
	SLIM_FXP_H_SET_INT(a0, SLIM_COLOR_PEEK_ALPHA(in_c0));
	SLIM_FXP_H_SET_INT(r1, SLIM_COLOR_PEEK_RED(in_c1));
	SLIM_FXP_H_SET_INT(g1, SLIM_COLOR_PEEK_GREEN(in_c1));
	SLIM_FXP_H_SET_INT(b1, SLIM_COLOR_PEEK_BLUE(in_c1));
	SLIM_FXP_H_SET_INT(a1, SLIM_COLOR_PEEK_ALPHA(in_c1));

	SLIM_FXP_H_DIVMUL(a0, a0, in_range, t);
	SLIM_FXP_H_DIVMUL(r0, r0, in_range, t);
	SLIM_FXP_H_DIVMUL(g0, g0, in_range, t);
	SLIM_FXP_H_DIVMUL(b0, b0, in_range, t);
	SLIM_FXP_H_DIVMUL(a1, a1, in_range, s);
	SLIM_FXP_H_DIVMUL(r1, r1, in_range, s);
	SLIM_FXP_H_DIVMUL(g1, g1, in_range, s);
	SLIM_FXP_H_DIVMUL(b1, b1, in_range, s);
	SLIM_FXP_H_ADD(a, a0, a1);
	SLIM_FXP_H_ADD(r, r0, r1);
	SLIM_FXP_H_ADD(g, g0, g1);
	SLIM_FXP_H_ADD(b, b0, b1);

	return SLIM_COLOR_ARGB(SLIM_FXP_H_COLORVAL(a), SLIM_FXP_H_COLORVAL(r), SLIM_FXP_H_COLORVAL(g), SLIM_FXP_H_COLORVAL(b));
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TGradientStop_IsValid(TGradientStop* self)
{
	return (SLIM_FXP_H_NORMALIZED(self->fOffset));
}
#endif

static void
GradientTable_WritePixels(slim_byte* in_pixels, slim_int in_pixel_len, TGradientStop* in_stops, slim_int in_stop_len, slim_bool* out_transp)
{
	slim_int   i, j, pixel_size;
	slim_fxp_h hlen, delta, cur, term;
	slim_byte* p;
	TColor     c;
	slim_word  a;

#if 1
	slim_memset(in_pixels, 0, in_pixel_len);
#endif

	*out_transp = slim_false;
	pixel_size = 4; /* assume rgb32 */

	SLIM_ASSERT(0 < in_pixel_len);
	SLIM_ASSERT(0 < in_stop_len);

	SLIM_ASSERT(TGradientStop_IsValid(&in_stops[0]));

	if (1 == in_stop_len) {
		p = in_pixels;
		for (i=0; i<in_pixel_len; ++i) {
		    /* TODO: fill with single color */
			p += pixel_size;
		}
	}

	SLIM_FXP_H_SET_INT(hlen, in_pixel_len);
	SLIM_FXP_H_DIV(delta, cSlim_fxp_h_one, hlen);

	j = 0;
	i = 0;

	/* leading color */
	cur  = cSlim_fxp_h_zero;
    c    = in_stops[0].fColor;
	term = in_stops[0].fOffset;
	while (i<in_pixel_len && SLIM_FXP_H_LT(cur, term)) {
		p = in_pixels + i*pixel_size;
		SLIM_POKE_32_NE_AL(p, c);
		i++;
		SLIM_FXP_H_ADD(cur, cur, delta);
	}

	a = SLIM_COLOR_PEEK_ALPHA(c);
	*out_transp |= (SLIM_EAGLE_OPACITY_OPAQUE != a);

	while (i<in_pixel_len) {
		slim_fxp_h os, ot;
		TColor cs, ct;

		SLIM_ASSERT(TGradientStop_IsValid(&in_stops[j+0]));
		SLIM_ASSERT(TGradientStop_IsValid(&in_stops[j+1]));

		os = in_stops[j+0].fOffset;
		ot = in_stops[j+1].fOffset;
		cs = in_stops[j+0].fColor;
		ct = in_stops[j+1].fColor;

		a = SLIM_COLOR_PEEK_ALPHA(ct);
		*out_transp |= (SLIM_EAGLE_OPACITY_OPAQUE != a);
		a = SLIM_COLOR_PEEK_ALPHA(cs);
		*out_transp |= (SLIM_EAGLE_OPACITY_OPAQUE != a);

		SLIM_FXP_H_SUB(term, ot, os);
		cur = cSlim_fxp_h_zero;
	
		while (SLIM_FXP_H_LT(cur, term)) {
			p = in_pixels + i*pixel_size;
			c = slim_eagle_compose_color_fxp_h(cs, ct, cur, term);
			SLIM_POKE_32_NE_AL(p, c);

			i++;
			SLIM_FXP_H_ADD(cur, cur, delta);

			if (in_pixel_len <= i) {
				goto finish_loop;
			}
		}

		j++;
		if (in_stop_len-1 == j) {
			break;
		}

	}

	/* following color */
	while (i < in_pixel_len) {
		p = in_pixels + i*pixel_size;
		c = in_stops[in_stop_len-1].fColor;
		SLIM_POKE_32_NE_AL(p, c);
		i++;
	}

 finish_loop:
	return;
}

slim_bool
TGradientTable_Initialize(TGradientTable* self, TTree* in_allocator)
{
	slim_bool ok;

	self->fAllocator = in_allocator;
	self->fList = TTree_NewItem(in_allocator, 1);

	ok = slim_pix_nil != self->fList;
	SLIM_EAGLE_TRACE_IF(!ok);

	return ok;
}

static void
TGradientTable_TidyItem(TGradientTable* self, TGradientTableItem* in_item)
{
	TWWWPixelMap_Finalize(&(in_item->fTable));
	TTree_Remove(self->fAllocator, in_item->fStopItem);
	in_item->fStopItem = slim_nil; /* for safe */
}

static void
TGradientTable_Remove(TGradientTable* self, slim_pix in_item)
{
	TGradientTableItem* item;

	item = TGradientTable_LockItem(self, in_item);
	TGradientTable_TidyItem(self, item);
	TGradientTable_UnlockItem(self, in_item);

	TTree_Remove(self->fAllocator, in_item);
}


void
TGradientTable_Clear(TGradientTable* self)
{
	slim_pix pix;

	pix = TTree_FirstChild(self->fAllocator, self->fList);
	while (pix != slim_pix_nil) {
		TGradientTable_Remove(self, pix);
		pix = TTree_FirstChild(self->fAllocator, self->fList);
	}

}

slim_int
TGradientTable_Items(TGradientTable* self)
{
	slim_int ret;
	slim_pix pix;

	ret = 0;
	pix = TTree_FirstChild(self->fAllocator, self->fList);
	while (pix != slim_pix_nil) {
		ret++;
		pix = TTree_Next(self->fAllocator, pix);
	}

	return ret;
}

void
TGradientTable_Finalize(TGradientTable* self)
{
	TGradientTable_Clear(self);
	TTree_Remove(self->fAllocator, self->fList);
}

static slim_pix
TGradientTable_NewStopItem(TGradientTable* self, TGradientStop* in_stops, slim_int in_stop_len)
{
	slim_pix ret;
	slim_int itemsize, arraysize;
	TGradientStopItem* item;

	arraysize = in_stop_len*sizeof(TGradientStop);
	itemsize  = SLIM_OFFSETOF(TGradientStopItem, fStops) + arraysize;
	ret  = TTree_NewItem(self->fAllocator, itemsize);
	if (ret == slim_pix_nil) {
		return slim_pix_nil;
	}

	item = TTree_LocateItem(self->fAllocator, ret);
	item->fLength = in_stop_len;
	slim_memcpy(item->fStops, in_stops, arraysize);
	TTree_UnlocateItem(self->fAllocator, ret);

	return ret;
}


static slim_pix
TGradientTable_FindItem(TGradientTable* self, TGradientStop* in_stops, slim_int in_stop_len, slim_int in_grad_type, slim_int in_pixel_type)
{
	slim_pix pix;

	pix  = TTree_FirstChild(self->fAllocator, self->fList);
	while (pix != slim_pix_nil) {
		slim_bool found;
		TGradientTableItem* table_item;
		TGradientStopItem*  stop_item;

		found = slim_false;
		table_item = TTree_LocateItem(self->fAllocator, pix);
		stop_item  = TTree_LocateItem(self->fAllocator, table_item->fStopItem);

		found = WWWPixelMap_EAGLE_IsTypeCompatible(in_pixel_type, table_item->fTable.fPixelMapType) && (in_stop_len == stop_item->fLength) && (0 == slim_memcmp(stop_item->fStops, in_stops, in_stop_len*sizeof(TGradientStop)));
				 
		TTree_UnlocateItem(self->fAllocator, table_item->fStopItem);
		TTree_UnlocateItem(self->fAllocator, pix);

		if (found) {
			return pix;
		}

		pix = TTree_Next(self->fAllocator, pix);
	}

	return slim_pix_nil;
}

static slim_bool
TGradientTable_InitItem(TGradientTable* self, TGradientTableItem* in_item, TGradientStop* in_stops, slim_int in_stop_len, slim_int in_grad_type, slim_int in_pixel_type)
{
	slim_bool ok, has_transp;
	slim_int  len;
	slim_int  table_type;
	slim_byte* p;
	TWWWPixelMap* table;

	SLIM_ASSERT(self->fPixelMapClasses);

	table = &(in_item->fTable);
	len = GradientTable_ComputePixelLength(in_stops, in_stop_len);
	len = SLIM_MAX(1, len);
	len = SLIM_MIN(len, 512); /* TODO: be customizable */

	TWWWPixelMap_Initialize(table, self->fPixelMapClasses);
	TWWWPixelMap_SetType(table, SLIM_WWWPIXMAP_ARGB32);
	TWWWPixelMap_SetSize(table, len, 1);
	ok = TWWWPixelMap_AllocPixels(table);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		TWWWPixelMap_Finalize(&(in_item->fTable));
		return slim_false;
	}

	p = TWWWPixelMap_LockPixel(table, slim_nil, slim_nil);
	GradientTable_WritePixels(p, len, in_stops, in_stop_len, &has_transp);
	TWWWPixelMap_UnlockPixel(table);
	table->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	table->fPixelMapFlag |= has_transp ? SLIM_WWWPIXMAP_FLAG_TRANSPARENT : 0;

	if (!WWWPixelMap_EAGLE_IsTypeCompatible(in_pixel_type, table->fPixelMapType)) {
		table_type = WWWPixelMap_EAGLE_ImageType(in_pixel_type);
		ok = TWWWPixelMap_Optimize(table, table_type);
		SLIM_ASSERT(WWWPixelMap_EAGLE_IsTypeCompatible(in_pixel_type, table->fPixelMapType));
		if (!ok) {
			TWWWPixelMap_Finalize(table);
			SLIM_EAGLE_TRACE();
			return slim_false;
		}
	}

	in_item->fStopItem = TGradientTable_NewStopItem(self, in_stops, in_stop_len);
	if (!in_item->fStopItem) {
		TWWWPixelMap_Finalize(table);
		SLIM_EAGLE_TRACE();
		return slim_false;
	}
	
	return slim_true;
}

slim_pix
TGradientTable_NewItem(TGradientTable* self, TGradientStop* in_stops, slim_int in_stop_len, slim_int in_grad_type, slim_int in_pixel_type)
{
	slim_pix  ret;
	slim_bool ok;
	TGradientTableItem* item;

	SLIM_ASSERT(0 < in_stop_len);

	ret = TGradientTable_FindItem(self, in_stops, in_stop_len, in_grad_type, in_pixel_type);
	if (ret) {
		return ret;
	}
	
	ret = TTree_ZeroNewItem(self->fAllocator, sizeof(TGradientTableItem));
	if (!ret) {
		SLIM_EAGLE_TRACE();
		return slim_pix_nil;
	}

	item = TGradientTable_LockItem(self, ret);
	ok   = TGradientTable_InitItem(self, item, in_stops, in_stop_len, in_grad_type, in_pixel_type);
	TGradientTable_UnlockItem(self, ret);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		TTree_Remove(self->fAllocator, ret);
		return slim_pix_nil;
	}

	TTree_ChainChildLast(self->fAllocator, self->fList, ret);

	return ret;
}


static void
TFXPTransform_InveretAxis(TFXPTransform* in_tm, TFXPTuple* in_dx, TFXPTuple* in_dy, TFXPTuple* out_dx, TFXPTuple* out_dy)
{
	TFXPTuple s[2], t[2];

	s[0] = *in_dx;
	s[1] = *in_dy;
	TFXPTransform_InvertVector(in_tm, s, t, 2);
	*out_dx = t[0];
	*out_dy = t[1];

}

/*
 * in_dx and in_dy has no clear meaning, they are passed as 
 * computational progresses. bad API, just for saving computation.
 */
static void
TFXPTransform_InveretOrigin(TFXPTransform* in_tm, TFXPTuple* in_dx, TFXPTuple* in_dy, TFXPTuple* out_origin)
{
	slim_fxp x, y, a, b;

	TFXPTransform_GetFXP(in_tm, 0, 2, &x);
	SLIM_FXP_NEG(x, x);
	TFXPTransform_GetFXP(in_tm, 1, 2, &y);
	SLIM_FXP_NEG(y, y);

	SLIM_FXP_MUL_SAFE(a, in_dx->fX, x);
	SLIM_FXP_MUL_SAFE(b, in_dy->fX, y);
	SLIM_FXP_ADD(out_origin->fX, a, b);
	SLIM_FXP_MUL_SAFE(a, in_dx->fY, x);
	SLIM_FXP_MUL_SAFE(b, in_dy->fY, y);
	SLIM_FXP_ADD(out_origin->fY, a, b);
}

static void
TFXPTransform_UpdateScaleForDrawImage(TFXPTransform* self, slim_fxp in_width, slim_fxp in_height, TFXPTransform* out_tm)
{
	slim_fxp var[2][3];
	slim_fxp tw, th;

	TFXPTransform_GetFXP(self, 0, 0, &var[0][0]);
	TFXPTransform_GetFXP(self, 0, 1, &var[0][1]);
	TFXPTransform_GetFXP(self, 0, 2, &var[0][2]);
	TFXPTransform_GetFXP(self, 1, 0, &var[1][0]);
	TFXPTransform_GetFXP(self, 1, 1, &var[1][1]);
	TFXPTransform_GetFXP(self, 1, 2, &var[1][2]);

	if (SLIM_FXP_EQL(var[0][1], cSlim_fxp_zero) && SLIM_FXP_EQL(var[1][0], cSlim_fxp_zero)) {
		if (SLIM_FXP_EQL(var[0][0], cSlim_fxp_one)) {
			SLIM_FXP_SET(tw, cSlim_fxp_one);
		} else {
			SLIM_FXP_MUL(tw, var[0][0], in_width);
			SLIM_FXP_SUB(tw, tw, cSlim_fxp_one);
			SLIM_FXP_DIV(tw, tw, in_width);
		}
		if (SLIM_FXP_EQL(var[1][1], cSlim_fxp_one)) {
			SLIM_FXP_SET(th, cSlim_fxp_one);
		} else {
			SLIM_FXP_MUL(th, var[1][1], in_height);
			SLIM_FXP_SUB(th, th, cSlim_fxp_one);
			SLIM_FXP_DIV(th, th, in_height);
		}
		TFXPTransform_SetMatrix(out_tm, tw, cSlim_fxp_zero, var[0][2], cSlim_fxp_zero, th, var[1][2]);
	} else {
		TFXPTransform_SetMatrix(out_tm, var[0][0], var[0][1], var[0][2], var[1][0], var[1][1], var[1][2]);
	}	

}

static void
ImageCursor_ComputeCursorForImage(TFXPTransform* in_tm, TFXPRect* in_dst_size, slim_int in_pm_width, slim_int in_pm_height, TFXPTuple* out_origin, TFXPTuple* out_dx, TFXPTuple* out_dy)
{
	slim_fxp pm_w, pm_h;
	TFXPTransform tm, local_tm;
	TFXPTuple local_dx, local_dy;

	SLIM_ASSERT(!SLIM_FXP_EQL_INT(in_dst_size->fWidth, 0));
	SLIM_ASSERT(!SLIM_FXP_EQL_INT(in_dst_size->fHeight, 0));

	/*
	 * compute screen space 1-pixel origin/width/height at image space
	 */
	SLIM_FXP_SET_INT(pm_w, in_pm_width);
	SLIM_FXP_SET_INT(pm_h, in_pm_height);
	SLIM_FXP_DIV(local_dx.fX, pm_w, in_dst_size->fWidth);
	SLIM_FXP_SET_INT(local_dx.fY, 0);
	SLIM_FXP_SET_INT(local_dy.fX, 0);
	SLIM_FXP_DIV(local_dy.fY, pm_h, in_dst_size->fHeight);
	TFXPTransform_SetTranslate(&tm, in_dst_size->fX, in_dst_size->fY);
	TFXPTransform_SetAccumulate(&tm, in_tm, &tm);
	TFXPTransform_UpdateScaleForDrawImage(&tm, in_dst_size->fWidth, in_dst_size->fHeight, &local_tm);

	TFXPTransform_InveretAxis(&local_tm, &local_dx, &local_dy, out_dx, out_dy);
	TFXPTransform_InveretOrigin(&tm, out_dx, out_dy, out_origin);
}

static void
ImageCursor_GradTransform(TFXPTuple* in_origin, TFXPTuple* in_dir, slim_int in_pixels, TFXPTransform* out_tm)
{
	slim_fxp_h ox, oy, dx_x, dx_y, dy_x, dy_y, scale;

	SLIM_FXP_H_SET_FXP(ox, in_origin->fX);
	SLIM_FXP_H_SET_FXP(oy, in_origin->fY);
	SLIM_FXP_H_SET_FXP(dx_x, in_dir->fX);
	SLIM_FXP_H_SET_FXP(dx_y, in_dir->fY);
	SLIM_FXP_H_SET_FXP(dy_x, in_dir->fY);
	SLIM_FXP_H_NEG(dy_x, dy_x); /* -dy */
	SLIM_FXP_H_SET_FXP(dy_y, in_dir->fX);
	SLIM_FXP_H_SET_INT(scale, in_pixels);
	SLIM_FXP_H_DIV(out_tm->fValues[0], dx_x, scale);
	SLIM_FXP_H_DIV(out_tm->fValues[3], dx_y, scale);
	SLIM_FXP_H_DIV(out_tm->fValues[1], dy_x, scale);
	SLIM_FXP_H_DIV(out_tm->fValues[4], dy_y, scale);
	out_tm->fValues[2] = ox;
	out_tm->fValues[5] = oy;

}

static void
ImageCursor_ComputeCursorForLGrad(TFXPTransform* in_tm, TFXPTuple* in_origin, TFXPTuple* in_dir, slim_int in_pixels, TFXPTuple* out_origin, TFXPTuple* out_dx, TFXPTuple* out_dy)
{
	TFXPTransform tm;
	TFXPTuple local_dx, local_dy;

	ImageCursor_GradTransform(in_origin, in_dir, in_pixels,  &tm);
	TFXPTransform_SetAccumulate(&tm, in_tm, &tm);

	/*
	 * compute screen space 1-pixel origin/width/height at image space
	 */
	SLIM_FXP_SET_INT(local_dx.fX, 1);
	SLIM_FXP_SET_INT(local_dx.fY, 0);
	SLIM_FXP_SET_INT(local_dy.fX, 0);
	SLIM_FXP_SET_INT(local_dy.fY, 1);
	TFXPTransform_InveretAxis(&tm, &local_dx, &local_dy, out_dx, out_dy);
	TFXPTransform_InveretOrigin(&tm, out_dx, out_dy, out_origin);
}

static void
ImageCursor_ComputeCursorForRGrad(TFXPTransform* in_tm, TFXPTuple* in_origin, slim_fxp in_radius, TFXPTuple* in_focal, slim_int in_pixels, TFXPTuple* out_origin, TFXPTuple* out_focal_dir, TFXPTuple* out_dx, TFXPTuple* out_dy, slim_bool* out_focal_given, slim_int in_num)
{
	TFXPTransform tm_f, tm_o;
	TFXPTuple dir, local_dx, local_dy, focal;
	slim_bool given;

	given = !TFXPTuple_Equals(in_origin, in_focal);
	if (in_num == -1) {
		/* svg */
		*out_focal_given = given;
	} else if (in_num == 1 && given) {
		/* no focal for single color */
		*out_focal_given = slim_false;
	} else {
		*out_focal_given = given;
	}

	if (*out_focal_given) {
		TFXPTuple local_fdir;
		slim_fxp dist;
		FXPTuple_Distance(in_focal, in_origin, &dist);
		if (SLIM_FXP_LE(in_radius, dist)) {
			/*
			 * falldown :
			 * see http://www.w3.org/TR/SVG11/pservers.html#RadialGradients
			 * "If the point defined by fx and fy lies outside the circle ..."
			 *
			 * Note: that we rewrite "in_focal" here! 
			 */
			TFXPTuple_SetSub(&local_fdir, in_focal, in_origin);
			TFXPTuple_SetNormalized(&local_fdir, &local_fdir);
			TFXPTuple_SetScaled(&local_fdir, &local_fdir, in_radius);
			TFXPTuple_SetAdd(in_focal, in_origin, &local_fdir);
		}
	}

	TFXPTuple_Set(&dir, in_radius, cSlim_fxp_zero);
	ImageCursor_GradTransform(in_focal,  &dir, in_pixels, &tm_f);
	TFXPTransform_SetAccumulate(&tm_f, in_tm, &tm_f);
	ImageCursor_GradTransform(in_origin, &dir, in_pixels, &tm_o);
	TFXPTransform_SetAccumulate(&tm_o, in_tm, &tm_o);

	/*
	 * compute screen space 1-pixel origin/width/height at image space
	 */
	SLIM_FXP_SET_INT(local_dx.fX, 1);
	SLIM_FXP_SET_INT(local_dx.fY, 0);
	SLIM_FXP_SET_INT(local_dy.fX, 0);
	SLIM_FXP_SET_INT(local_dy.fY, 1);

	TFXPTransform_InveretAxis(&tm_f, &local_dx, &local_dy, out_dx, out_dy);
	TFXPTransform_InveretOrigin(&tm_o, out_dx, out_dy, out_origin);
	TFXPTransform_InveretOrigin(&tm_f, out_dx, out_dy, &focal);
	TFXPTuple_SetSub(out_focal_dir, out_origin, &focal);

}

static void
TImageCursor_LockWWWPixelMap(TImageCursor* self, TWWWPixelMap* in_source, slim_bool in_has_mask)
{
	slim_byte* pixel;
	slim_byte* mask;

	self->fSource = in_source;
	self->fWidth  = in_source->fWidth;
	self->fHeight = in_source->fHeight;

	pixel = TWWWPixelMap_LockPixel(in_source, (void*)&mask, slim_nil);
	self->fPixels   = pixel;
	self->fRowBytes = in_source->fRowBytes;

	if (in_has_mask) {
		switch (in_source->fPixelMapType) {
		case SLIM_WWWPIXMAP_RGB12MASK:
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
			SLIM_ASSERT(mask);
			self->fMasks = mask;
			self->fMaskRowBytes = in_source->fMaskRowBytes;
			break;
		case SLIM_WWWPIXMAP_SPECIAL8:
		case SLIM_WWWPIXMAP_ARGB32:
		case SLIM_WWWPIXMAP_ARGB16:
			self->fMasks = pixel;
			self->fMaskRowBytes = in_source->fRowBytes;
			break;
		default:
			SLIM_ASSERT(slim_false);
			self->fMaskRowBytes = -1;
			break;
		}
	} else {
		self->fMasks        = slim_nil;
		self->fMaskRowBytes = -1;
	}

}

static void
TImageCursor_InitForImage(TImageCursor* self, TWWWPixelMap* in_source, TFXPTransform* in_tm, TFXPRect* in_rect, slim_bool has_mask)
{
	TImageCursor_LockWWWPixelMap(self, in_source, has_mask);
	ImageCursor_ComputeCursorForImage(in_tm, in_rect, in_source->fWidth, in_source->fHeight, &(self->fOrigin), &(self->fDX), &(self->fDY));
}

static void
TImageCursor_InitWithNil(TImageCursor* self)
{
	self->fSource = slim_nil;
	self->fPixels = self->fMasks = slim_nil;
	self->fWidth = self->fHeight = self->fRowBytes = self->fMaskRowBytes = -1;
}

static void
TImageCursor_InitForLGrad(TImageCursor* self, TWWWPixelMap* in_source, TFXPTransform* in_tm, TFXPTuple* in_origin, TFXPTuple* in_dir, slim_bool in_mask)
{
	TImageCursor_LockWWWPixelMap(self, in_source, in_mask);
	ImageCursor_ComputeCursorForLGrad(in_tm, in_origin, in_dir, in_source->fWidth, &(self->fOrigin), &(self->fDX), &(self->fDY));
}

static void
TImageCursor_InitForRGrad(TImageCursor* self, TWWWPixelMap* in_source, TFXPTransform* in_tm, TFXPTuple* in_origin, slim_fxp in_radius, TFXPTuple* in_focal, slim_bool in_mask, slim_int in_num)
{
	TImageCursor_LockWWWPixelMap(self, in_source, in_mask);
	ImageCursor_ComputeCursorForRGrad(in_tm, in_origin, in_radius, in_focal, in_source->fWidth, &(self->fOrigin), &(self->fFocalDir), &(self->fDX), &(self->fDY), &(self->fFocalGiven), in_num);
}


static void
TImageCursor_Tidy(TImageCursor* self)
{
	if (self->fSource) {
		TWWWPixelMap_UnlockPixel(self->fSource);
	}
}

/*
 * TPixelWriter implementation
 *
 * WL : WriteLine
 * WP : WritePixels
 */

#include "slim_eagle_draw_write.inl"

static TPixelWriterClass*
PixelWriter_FindClass(slim_int in_paint_type, slim_int in_pixel_type)
{
	TPixelWriterClass* ret;

	ret = slim_nil;

	switch (in_pixel_type) {

#ifdef SLIM_CONFIG_EAGLE_USE_RGB12
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		switch (in_paint_type) {
		case SLIM_DRAW_PAINT_TYPE_SOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Solid_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_IMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Image_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_LGrad_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_RGrad_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskSolid_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKIMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskImage_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKLGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskLGrad_RGB12;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKRGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskRGrad_RGB12;
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
		break;
#endif/*SLIM_CONFIG_EAGLE_USE_RGB12*/

#ifdef SLIM_CONFIG_EAGLE_USE_RGB16
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGAB16:
		switch (in_paint_type) {
		case SLIM_DRAW_PAINT_TYPE_SOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Solid_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_IMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Image_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_LGrad_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_RGrad_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskSolid_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKIMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskImage_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKLGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskLGrad_RGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKRGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskRGrad_RGB16;
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
		break;
#endif/*SLIM_CONFIG_EAGLE_USE_RGB16*/

#ifdef SLIM_CONFIG_EAGLE_USE_ARGB16
	case SLIM_WWWPIXMAP_ARGB16:
		switch (in_paint_type) {
		case SLIM_DRAW_PAINT_TYPE_SOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Solid_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_IMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Image_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_LGrad_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_RGrad_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskSolid_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKIMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskImage_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKLGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskLGrad_ARGB16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKRGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskRGrad_ARGB16;
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
		break;
#endif/*SLIM_CONFIG_EAGLE_USE_ARGB16*/

#ifdef SLIM_CONFIG_EAGLE_USE_SPECIAL16
	case SLIM_WWWPIXMAP_SPECIAL16:
		switch (in_paint_type) {
		case SLIM_DRAW_PAINT_TYPE_SOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Solid_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_IMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Image_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_LGrad_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_RGrad_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskSolid_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKIMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskImage_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKLGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskLGrad_SPECIAL16;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKRGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskRGrad_SPECIAL16;
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
		break;
#endif/*SLIM_CONFIG_EAGLE_USE_SPECIAL16*/

#ifdef SLIM_CONFIG_EAGLE_USE_RGB32
	case SLIM_WWWPIXMAP_RGB32:
		switch (in_paint_type) {
		case SLIM_DRAW_PAINT_TYPE_SOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Solid_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_IMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Image_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_LGrad_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_RGrad_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskSolid_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKIMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskImage_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKLGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskLGrad_RGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKRGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskRGrad_RGB32;
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
		break;
#endif/*SLIM_CONFIG_EAGLE_USE_RGB32*/

#ifdef SLIM_CONFIG_EAGLE_USE_ARGB32
	case SLIM_WWWPIXMAP_ARGB32:
		switch (in_paint_type) {
		case SLIM_DRAW_PAINT_TYPE_SOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Solid_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_IMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_Image_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_LGrad_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_RGrad_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskSolid_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKIMAGE:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskImage_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKLGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskLGrad_ARGB32;
			break;
		case SLIM_DRAW_PAINT_TYPE_MASKRGRAD:
			ret = (TPixelWriterClass*)&cSlim_PixelWriterClass_MaskRGrad_ARGB32;
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
		break;
#endif/*SLIM_CONFIG_EAGLE_USE_ARGB32*/

	default:
		SLIM_EAGLE_TRACE();
		break;
	}

	SLIM_ASSERT(!ret || in_paint_type == ret->fPaintType);

	return ret;
}

static slim_bool
TPixelWriter_Init(TPixelWriter* self, TPixelMapView* in_target, slim_int in_paint_type, slim_int in_pixel_type)
{

	self->fClass  = PixelWriter_FindClass(in_paint_type, in_pixel_type);
	if (!self->fClass) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	self->fTarget = in_target;
	return slim_true;
}

static void
TPixelWriter_Tidy(TPixelWriter* self)
{
	self->fTarget = slim_nil; /* for safe */
}

/* TPixelWriter API:module private API */
slim_bool
TPixelWriter_Solid_Init(TPixelWriter_Solid* self, TPixelMapView* in_target, slim_int in_color, TWWWPixelMap* in_mask, TFXPTransform* in_tm, TFXPRect* in_rect)
{
	slim_bool ok;
	slim_bool has_transp;
	slim_int  type;

	has_transp = (slim_nil != in_mask);
	type = has_transp ? SLIM_DRAW_PAINT_TYPE_MASKSOLID : SLIM_DRAW_PAINT_TYPE_SOLID;
	ok = TPixelWriter_Init(&(self->fBase), in_target, type, in_target->fType);

	if (!ok) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	self->fColor = in_color;

	if (has_transp) {
		TImageCursor_InitForImage(&(self->fCursor), in_mask, in_tm, in_rect, slim_true);
	} else {
		TImageCursor_InitWithNil(&(self->fCursor));
	}

	return slim_true;
}

void
TPixelWriter_Solid_Tidy(TPixelWriter_Solid* self)
{
	TImageCursor_Tidy(&(self->fCursor));
	TPixelWriter_Tidy(&(self->fBase));
}


static slim_bool
slim_eagle_pixmap_has_transparent(TWWWPixelMap* in_pixmap)
{
	if (in_pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_TRANSPARENT) {
		return slim_true;
	}

	/* ugh! 
	 * although it should be enough to check FLAG_TRANSPARENT
	 * for this purpose, the PNG decoder does not do his job.
	 * this is workaround....
	 */
	return !TWWWPixelMap_IsAllOpaque(in_pixmap);
}


slim_bool
TPixelWriter_Image_Init(TPixelWriter_Image* self, TPixelMapView* in_target, TWWWPixelMap* in_source, TFXPTransform* in_tm, TFXPRect* in_rect)
{
	slim_bool ok;
	slim_bool has_transp;
	slim_int  type;
	
	has_transp = slim_eagle_pixmap_has_transparent(in_source);
	type = has_transp ? SLIM_DRAW_PAINT_TYPE_MASKIMAGE : SLIM_DRAW_PAINT_TYPE_IMAGE;
	ok = TPixelWriter_Init(&(self->fBase), in_target, type, in_target->fType);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	SLIM_ASSERT(WWWPixelMap_EAGLE_IsTypeCompatible(self->fBase.fClass->fPixelType, in_source->fPixelMapType));
	TImageCursor_InitForImage(&(self->fCursor), in_source, in_tm, in_rect, has_transp);

	return slim_true;
}

void
TPixelWriter_Image_Tidy(TPixelWriter_Image* self)
{
	TImageCursor_Tidy(&(self->fCursor));
	TPixelWriter_Tidy(&(self->fBase));
}

slim_bool
TPixelWriter_LGrad_Init(TPixelWriter_LGrad* self, TPixelMapView* in_target, slim_int in_spread, TWWWPixelMap* in_table, TFXPTuple* in_origin, TFXPTuple* in_dir, TFXPTransform* in_tm, TColor in_first_stop_color, TColor in_last_stop_color)
{
	slim_bool ok;
	slim_bool has_transp;
	slim_int  type;

	has_transp = slim_eagle_pixmap_has_transparent(in_table);
	type = has_transp ? SLIM_DRAW_PAINT_TYPE_MASKLGRAD : SLIM_DRAW_PAINT_TYPE_LGRAD;
	ok = TPixelWriter_Init(&(self->fBase), in_target, type, in_target->fType);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	if (1 < in_table->fWidth) {
		self->fSpread = in_spread;
	} else {
		/*
		 * when width=1, spread time does not make sense. 
		 * we set it "PAD" to avoid some critical condition
		 */
		self->fSpread = SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD;
	}
	self->fFirstStopColor = in_first_stop_color;
	self->fLastStopColor = in_last_stop_color;

	TImageCursor_InitForLGrad(&(self->fCursor), in_table, in_tm, in_origin, in_dir, has_transp);

	return slim_true;
}

void
TPixelWriter_LGrad_Tidy(TPixelWriter_LGrad* self)
{
	TImageCursor_Tidy(&(self->fCursor));
	TPixelWriter_Tidy(&(self->fBase));
}

static slim_bool
TPixelWriter_RGrad_Init(TPixelWriter_RGrad* self, TPixelMapView* in_target, slim_int in_spread, TWWWPixelMap* in_table, TFXPTuple* in_origin, slim_fxp in_radius, TFXPTuple* in_focal, TFXPTransform* in_tm, TColor in_first_stop_color, TColor in_last_stop_color, slim_int in_num)
{
	slim_bool ok;
	slim_bool has_transp;
	slim_int  type;

	has_transp = slim_eagle_pixmap_has_transparent(in_table);
	type = has_transp ? SLIM_DRAW_PAINT_TYPE_MASKRGRAD : SLIM_DRAW_PAINT_TYPE_RGRAD;
	ok = TPixelWriter_Init(&(self->fBase), in_target, type, in_target->fType);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	if (1 < in_table->fWidth) {
		self->fSpread = in_spread;
	} else {
		/*
		 * when width=1, spread time does not make sense. 
		 * we set it "PAD" to avoid some critical condition
		 */
		self->fSpread = SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD;
	}
	self->fFirstStopColor = in_first_stop_color;
	self->fLastStopColor = in_last_stop_color;

	/* TODO: remove focal param */
	TImageCursor_InitForRGrad(&(self->fCursor), in_table, in_tm, in_origin, in_radius, in_focal, has_transp, in_num);

	return slim_true;
}

static void
TPixelWriter_RGrad_Tidy(TPixelWriter_RGrad* self)
{
	TImageCursor_Tidy(&(self->fCursor));
	TPixelWriter_Tidy(&(self->fBase));
}


/*
 *
 * TMonoSegment implementation
 *
 */
void
TMonoSegment_Set(TMonoSegment* self, TFXPTuple* in_head, TFXPTuple* in_tail)
{
	slim_fxp head_y, tail_y;


	SLIM_FXP_SET(head_y, in_head->fY);
	SLIM_FXP_SET(tail_y, in_tail->fY);

	if (SLIM_FXP_LE(head_y, tail_y)) {
		self->fHead = in_head;
		self->fTail = in_tail;
		self->fDirection = SLIM_DRAW_DIRECTION_DOWN;
		SLIM_FXP_SET(self->fMinY, head_y);
		SLIM_FXP_SET(self->fMaxY, tail_y);
	} else {
		self->fHead = in_tail;
		self->fTail = in_head;
		self->fDirection = SLIM_DRAW_DIRECTION_UP;
		SLIM_FXP_SET(self->fMinY, tail_y);
		SLIM_FXP_SET(self->fMaxY, head_y);
	}

	self->fIX = self->fHead->fX; /* for safe */
	TMonoSegment_ClearState(self);
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TMonoSegment_IsValid(TMonoSegment* self, slim_fxp in_iy)
{
	/* assumption : min <= iy < max */
	if (!SLIM_FXP_LE(self->fMinY, in_iy)) { 
		return slim_false; 
	}

	if (!SLIM_FXP_LT(in_iy, self->fMaxY)) {
		return slim_false;
	}

	if (SLIM_DRAW_DIRECTION_UP   != self->fDirection &&
		SLIM_DRAW_DIRECTION_DOWN != self->fDirection) {
		return slim_false;
	}

	return slim_true;
}
#endif

void
TMonoSegment_Update(TMonoSegment* self, slim_fxp in_iy)
{
	slim_int   dir;
	TFXPTuple* cur;
	slim_fxp   new_ix;
	slim_fxp   dx, dy;
	slim_bool  change_vector;
	slim_fxp   next_iy;
	slim_fxp   dx2, dy2;


	SLIM_ASSERT(TMonoSegment_IsValid(self, in_iy));
	SLIM_ASSERT(1 == SLIM_ABS(self->fDirection));

	dir = self->fDirection;
	cur = self->fCur;

	/*
	 * first phase : seek current span
	 */
	while (SLIM_FXP_LE((cur+dir)->fY, in_iy) && ((cur+dir) != self->fTail)) { 
		cur += dir;
	}

	/* range constraint */
	SLIM_ASSERT((self->fHead <= cur && cur < self->fTail) ||
				(self->fHead >= cur && cur > self->fTail));
	SLIM_ASSERT(!SLIM_FXP_LE((cur+dir)->fY, in_iy));
	SLIM_ASSERT( SLIM_FXP_LE((cur+  0)->fY, in_iy));

	if (self->fCur != cur || self->fHead == cur) {
		/* 
		 * update fCurGurad when current change current span
		 */
		TFXPTuple_SetSub(&(self->fCurGrad), (cur+dir), cur);

		/* calculate delta IX */
		SLIM_ASSERT(SLIM_FXP_LE(cSlim_fxp_zero, self->fCurGrad.fY));
		if (SLIM_FXP_EQL(cSlim_fxp_zero, self->fCurGrad.fY)) {
			SLIM_FXP_SET(self->fDeltaIX, cSlim_fxp_zero);
		} else {
			/* 
			 * we want gradation.fX at gradation.fY == 1.0 scaled (y-coord normalized x).
			 *  scaled x = x', scaled y = y'.
			 *  x' = y' / y * x  : y' == 1.0
			 *  x' = 1.0 / y * x
			 *  x' = x / y
			 */
			SLIM_ASSERT(SLIM_FXP_SAFE_TO_DIV(self->fCurGrad.fY));
			SLIM_FXP_DIV(self->fDeltaIX, self->fCurGrad.fX, self->fCurGrad.fY);
		}
		self->fLastIX = cur->fX;
		if (self->fHead == cur) {
			self->fLastIY = in_iy;
		}
		self->fCachedGrad.fY = cSlim_fxp_one;
		self->fCachedGrad.fX = self->fDeltaIX;
		change_vector = slim_true;
	} else {
		change_vector = slim_false;
	}

	/* calculate dy */
	if (change_vector) {
		SLIM_FXP_SUB(dy, in_iy, cur->fY);
	} else {
		SLIM_FXP_SUB(dy, in_iy, self->fLastIY);
	}
	SLIM_ASSERT(SLIM_FXP_GE(dy, cSlim_fxp_zero));

	if (SLIM_FXP_EQL(dy, self->fCachedGrad.fY) && !change_vector) {		/* cache hit */
		SLIM_FXP_ADD(new_ix, self->fIX, self->fCachedGrad.fX);
	} else {					/* cache miss */
		/* calculate new_ix */
		SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(self->fDeltaIX, dy));
		SLIM_FXP_MUL(dx, self->fDeltaIX, dy);
		if (change_vector) {
			SLIM_FXP_ADD(new_ix, self->fLastIX, dx);

			/* calculate cache expectable */
			SLIM_FXP_SUB(dy2, in_iy, self->fLastIY); /* if (cur == self->fHead) then dy2 be 0 */
			SLIM_FXP_ADD(next_iy, in_iy, dy2);
			if (SLIM_FXP_GE((cur+dir)->fY, next_iy)) {
				SLIM_FXP_MUL_SAFE(dx2, self->fDeltaIX, dy2);
				dx = dx2;
				dy = dy2;
			}
		} else {
			SLIM_FXP_ADD(new_ix, self->fIX, dx);
		}
		TFXPTuple_Set(&(self->fCachedGrad), dx, dy);
	}

	self->fCur = cur;
	self->fLastIX = self->fIX;	/* store last ix for antialiasing */
	self->fLastIY = in_iy;		/* store last ix for cache */
	self->fIX = new_ix;
}


/* assume that in_points address is immutable during segment lifetime. */
slim_bool
MonoSegment_ArrayAppend(TLinearArray* in_segs, TFXPTuple* in_points, slim_int in_len)
{
	slim_bool ok;
	slim_int  i;
	slim_fxp  last_y, last_dy;
	slim_int begin, reserve, nsegs;
	TMonoSegment* buf; 

	SLIM_ASSERT(TLinearArray_ItemSize(in_segs) == sizeof(TMonoSegment));
	SLIM_ASSERT(3 <= in_len); /* valid polygon need at least 3 edges */

	/* set mirror to last_y : harmless assumption */
	SLIM_FXP_SUB(last_dy, in_points[1].fY, in_points[0].fY);
	SLIM_FXP_SUB(last_y, in_points[0].fY, last_dy);

	nsegs   = 0;
	begin   = TLinearArray_Length(in_segs);
	reserve = begin + in_len;
	ok = TLinearArray_SetLength(in_segs, reserve);
	if (!ok) {
		return slim_false;
	}

	buf = TLinearArray_LocateBuffer(in_segs);
	buf += begin;

	i = 0;
	while (i<in_len) {
		TFXPTuple* seg_head;
		slim_int   seg_len;

		seg_head = in_points + i;
		seg_len  = -1; /* this is a trick */

		while (i < in_len) {
			slim_fxp  dy;
			slim_bool change_dir;

			SLIM_FXP_SUB(dy, in_points[i].fY, last_y);
			change_dir = (SLIM_FXP_GEZ(dy) != SLIM_FXP_GEZ(last_dy));
			SLIM_FXP_SET(last_y,  in_points[i].fY);
			SLIM_FXP_SET(last_dy, dy);

			if (change_dir) {
				/* make first step on next loop consistent : both share in_points[i] */
				i--;
				SLIM_FXP_SUB(last_y, in_points[i].fY, last_dy);
				break;
			}

			i++;
			seg_len++;
		}

		/* 
		 * zap duplicates 
		 */
		while (1 < seg_len) {
			if (SLIM_FXP_EQL(seg_head[0].fY, seg_head[1].fY)) {
				seg_head++; seg_len--;
			} else {
				break;
			}
		}

		while (1 < seg_len) {
			if (SLIM_FXP_EQL(seg_head[seg_len-1].fY, seg_head[seg_len].fY)) {
				seg_len--;
			} else {
				break;
			}
		}

		/* 
		 * append the segment
		 */
		TMonoSegment_Set(&buf[nsegs], seg_head, seg_head+seg_len);
		nsegs++;
	}

	TLinearArray_UnlocateBuffer(in_segs);
	ok = TLinearArray_SetLength(in_segs, begin + nsegs);
	if (!ok) {
		return slim_false;
	}

	return slim_true;
}

/* assume in_seg are locked during out_seg_ptrs lifetime */
slim_bool
MonoSegment_PtrArrayAppend(TLinearArray* inout_seg_ptrs, TMonoSegment* in_seg, slim_int in_seg_len)
{
	int i;

	SLIM_ASSERT(sizeof(TMonoSegment*) == TLinearArray_ItemSize(inout_seg_ptrs));
	SLIM_ASSERT(0 == TLinearArray_Length(inout_seg_ptrs));

	for (i=0; i<in_seg_len; ++i) {
		slim_bool ok;
		TMonoSegment* seg;

		seg = &in_seg[i];
		ok = TLinearArray_Append(inout_seg_ptrs, &seg);
		if (!ok) {
			SLIM_EAGLE_TRACE();
			return slim_false;
		}
	}

	return slim_true;
}

slim_fxp
MonoSegment_PtrArrayMaxY(TLinearArray* in_segs)
{
	slim_int i, len;
	slim_fxp max, fxp;
	TMonoSegment **head;

	len  = TLinearArray_Length(in_segs);
	SLIM_FXP_SET_INT(max, 0);

	head = TLinearArray_LockBuffer(in_segs);
	for (i=0; i<len; ++i) {
		fxp = head[i]->fMinY;
		if (SLIM_FXP_LT(max, fxp)) {
			max = fxp;
		}
	}
	TLinearArray_UnlockBuffer(in_segs);

	return max;
}

slim_fxp
MonoSegment_PtrArrayMinY(TLinearArray* in_segs)
{
	slim_int i, len;
	slim_fxp min, fxp;
	TMonoSegment **head;

	len  = TLinearArray_Length(in_segs);
	SLIM_FXP_SET_INT(min, 0);

	head = TLinearArray_LockBuffer(in_segs);
	for (i=0; i<len; ++i) {
		fxp = head[i]->fMinY;
		if (SLIM_FXP_GT(min, fxp)) {
			min = fxp;
		}
	}
	TLinearArray_UnlockBuffer(in_segs);

	return min;
}

slim_bool
MonoSegment_SortPtrsX(TMonoSegment **in_seg, slim_int in_len, slim_int in_offset)
{
	slim_int h, i, j, border, val1, val2;
	TMonoSegment *t;

	/* shell sort:
     * http://en.wikipedia.org/wiki/Shell_sort
	 */

	border = in_len / 9;
	for (h = 1; h < border; h = h * 3 + 1);

	for (; h > 0; h /= 3) {
		for (i = h; i < in_len; i++) {
			j = i;
			SLIM_ASSERT(j >= h);
			val1 = SLIM_PEEK_32_NE_UA(((slim_byte*)in_seg[j-h]) + in_offset);
			val2 = SLIM_PEEK_32_NE_UA(((slim_byte*)in_seg[j]) + in_offset);
			while ((j >= h) && (val1 > val2)) {
				t = in_seg[j];
				in_seg[j] = in_seg[j-h];
				in_seg[j-h] = t;
				j -= h;
				if (j >= h) {
					val1 = SLIM_PEEK_32_NE_UA(((slim_byte*)in_seg[j-h]) + in_offset);
					val2 = SLIM_PEEK_32_NE_UA(((slim_byte*)in_seg[j]) + in_offset);
				}
			}
		}
	}

	return slim_true;
}

/*
 *
 * TActiveSegList implementation
 *
 */
void
TActiveSegList_Set(TActiveSegList* self, TMonoSegment** in_head, slim_int in_len)
{
	self->fSegHead  = in_head;
	self->fSegLen   = in_len;
	self->fASLen    = 0;
	self->fLast     = 0;
}

void
TActiveSegList_UpdateSegments(TActiveSegList* self, slim_fxp in_y)
{
	slim_int i;

	for (i=0; i<self->fASLen; ++i) {
		TMonoSegment_Update(self->fAS1[i], in_y);
	}

	MonoSegment_SortPtrsByIX(self->fAS1, self->fASLen);
}

slim_bool
TActiveSegList_UpdateList(TActiveSegList* self, slim_fxp in_y, slim_fxp* out_next)
{
	slim_int  i, j, len;
	slim_fxp  next_given, next_remove;

	next_remove = next_given = cSlim_fxp_max;

	/* remove passed segment */
	while (0 < self->fASLen && SLIM_FXP_LE(self->fAS0[0]->fMaxY, in_y)) {
		len = self->fASLen-1;
		for (i=0; i<len; ++i) {
			self->fAS0[i] = self->fAS0[i+1];
		}/*for*/
		self->fASLen = len;
	}

	/* insert new segments if available */
	while (self->fLast < self->fSegLen) {
		TMonoSegment* seg;

		if (SLIM_DRAW_ASL_MAXLEN <= self->fASLen) {
			SLIM_EAGLE_TRACE();
			SLIM_DP(("TActiveSegList_UpdateList: List is Full"));
			return slim_false;
		}

		seg = self->fSegHead[self->fLast];

		if (SLIM_FXP_LE(seg->fMinY, in_y)) {
			self->fLast++;

			if (SLIM_FXP_LT(in_y, seg->fMaxY)) {
				TMonoSegment_ClearState(seg);
				TMonoSegment_Update(seg, in_y);

				/* insert seg into fAS0 w/ keep it ordered */
				for (i=0; i<self->fASLen; ++i) {
					if (SLIM_FXP_LT(seg->fMaxY, self->fAS0[i]->fMaxY)) {
						j = self->fASLen;
						/* make room for seg at as0[i] */
						while (i < j) {
							self->fAS0[j] = self->fAS0[j-1];
							j--;
						}
						self->fAS0[i] = seg;
						goto finish_give_new;
					}
				}

				self->fAS0[self->fASLen] = seg;

			finish_give_new:
				self->fASLen++;
			}

		} else {
			break;
		}

	}

	for (i=0; i<self->fASLen; ++i) {
		self->fAS1[i] = self->fAS0[i];
	}

	if (0 < self->fASLen) {
		next_remove = self->fAS0[0]->fMaxY;
	}

	if (self->fLast < self->fSegLen) {
		next_given  = self->fSegHead[self->fLast]->fMinY;
	}

	SLIM_FXP_MIN(*out_next, next_remove, next_given);

	return (self->fLast <= self->fSegLen);
}

slim_bool
TActiveSegList_PrepareScan(TActiveSegList* self, slim_fxp in_start_y, slim_fxp in_step)
{
	slim_fxp prev_line;
	slim_fxp dummy_next;

	SLIM_FXP_SUB(prev_line, in_start_y, in_step);
	return TActiveSegList_UpdateList(self, prev_line, &dummy_next);
}

/*
 * TRasterizeLineBuffer implementation
 * TRasterizeLineBuffer:private API 
 */
static slim_bool
TRasterizeLineBuffer_Initialize(TRasterizeLineBuffer *self)
{
	slim_bool ok;
	ok = TLinearArray_Initialize(&(self->fArray), sizeof(slim_opacity));
	SLIM_EAGLE_TRACE_IF(!ok);
	self->fOffset = 0;
#ifdef SLIM_CONFIG_DEBUG
	self->fSetCount = 0;
#endif
	return ok;
}

static void
TRasterizeLineBuffer_Finalize(TRasterizeLineBuffer *self)
{
	TLinearArray_Finalize(&(self->fArray));
}

static slim_bool
TRasterizeLineBuffer_SetOffLen(TRasterizeLineBuffer *self, slim_int in_off, slim_int in_len)
{
	slim_bool ok;

	ok = slim_true;
	if (TLinearArray_Length(&(self->fArray)) < in_len) {
		ok = TLinearArray_SetLength(&(self->fArray), in_len);
		SLIM_EAGLE_TRACE_IF(!ok);
	}
	self->fOffset = in_off;
	return ok;
}

static void
TRasterizeLineBuffer_Clear(TRasterizeLineBuffer *self)
{
	slim_opacity *buf;
	slim_int len;

	buf = TLinearArray_LocateBuffer(&(self->fArray));
	len = TLinearArray_Length(&(self->fArray));
	slim_memset(buf, 0, sizeof(slim_opacity *) * len);
	TLinearArray_UnlocateBuffer(&(self->fArray));
#ifdef SLIM_CONFIG_DEBUG
	self->fSetCount = 0;
#endif
}

static void
TRasterizeLineBuffer_SetPixels(TRasterizeLineBuffer *self, slim_int in_x, slim_int in_len, slim_opacity *in_a)
{
	slim_int x;
	slim_int from, to;
	slim_opacity *buf;

	from = in_x - self->fOffset;
	to = in_x + in_len - self->fOffset;
	SLIM_ASSERT(to > 0);
	SLIM_ASSERT(from >= 0);
	buf = TLinearArray_LocateBuffer(&(self->fArray));
	buf += from;
	for (x = from; x < to; x++) { 
		*buf++ = *in_a++;
	}
	TLinearArray_UnlocateBuffer(&(self->fArray));
}

static void
TRasterizeLineBuffer_SetLine(TRasterizeLineBuffer *self, slim_int in_x, slim_int in_len, slim_opacity in_a)
{
	slim_int x;
	slim_int from, to;
	slim_opacity *buf;

	from = in_x - self->fOffset;
	to = in_x + in_len - self->fOffset;
	SLIM_ASSERT(to > 0);
	SLIM_ASSERT(from >= 0);
	buf = TLinearArray_LocateBuffer(&(self->fArray));
	buf += from;
	for (x = from; x < to; x++) { 
		*buf++ = in_a;
	}
	TLinearArray_UnlocateBuffer(&(self->fArray));
}

/*
 *
 * TRasterizeCookie implementation
 *
 */
#define SLIM_DRAW_COOKIE_INITIAL_SCREEN_WIDTH (240) /* TODO: move to config file */

slim_bool
TRasterizeCookie_Initialize(TRasterizeCookie* self)
{
	slim_bool ok;

	ok = TLinearArray_Initialize(&(self->fSegs), sizeof(TMonoSegment));
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}
	
	ok = TLinearArray_Initialize(&(self->fSegPtrs), sizeof(TMonoSegment*));
	if (!ok) {
		TLinearArray_Finalize(&(self->fSegs));
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	self->fLineWidth  = SLIM_DRAW_COOKIE_INITIAL_SCREEN_WIDTH;
	self->fLinePixels = slim_memory_alloc(sizeof(slim_opacity*)*(self->fLineWidth));
	if (!(self->fLinePixels)) {
		TLinearArray_Finalize(&(self->fSegs));
		TLinearArray_Finalize(&(self->fSegPtrs));
		SLIM_EAGLE_TRACE();
		return slim_false;
	}
	self->fScreenWidth = SLIM_DRAW_COOKIE_INITIAL_SCREEN_WIDTH;
	ok = TRasterizeLineBuffer_Initialize(&(self->fLineBuffer));
	if (!ok) {
		slim_memory_free(self->fLinePixels);
		self->fLinePixels = slim_nil;
		TLinearArray_Finalize(&(self->fSegs));
		TLinearArray_Finalize(&(self->fSegPtrs));
		SLIM_EAGLE_TRACE();
		return slim_false;
	}
	self->fScanBuffer = slim_memory_alloc(sizeof(slim_int)*(self->fScreenWidth));
	if (!self->fScanBuffer) {
		slim_memory_free(self->fLinePixels);
		TRasterizeLineBuffer_Finalize(&(self->fLineBuffer));
		self->fLinePixels = slim_nil;
		TLinearArray_Finalize(&(self->fSegs));
		TLinearArray_Finalize(&(self->fSegPtrs));
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	return slim_true;
}

void
TRasterizeCookie_Finalize(TRasterizeCookie* self)
{
	if (self->fLinePixels) { /* can be nil when Start() is failed */
		slim_memory_free(self->fLinePixels);
		self->fLinePixels  = slim_nil;
	}
	TRasterizeLineBuffer_Finalize(&(self->fLineBuffer));
	if (self->fScanBuffer) {
		slim_memory_free(self->fScanBuffer);
		self->fScanBuffer = slim_nil;
	}

	TLinearArray_Finalize(&(self->fSegPtrs));
	TLinearArray_Finalize(&(self->fSegs));
}

slim_bool
TRasterizeCookie_SetClip(TRasterizeCookie* self, TRect* in_clip)
{

	if (self->fLineWidth < in_clip->fWidth) {
		self->fLinePixels = slim_memory_realloc(self->fLinePixels, sizeof(slim_opacity*)*(in_clip->fWidth));
		if (!self->fLinePixels) {
			SLIM_EAGLE_TRACE();
			return slim_false;
		}
		self->fLineWidth  = in_clip->fWidth;
	}

	return slim_true;
}

slim_bool
TRasterizeCookie_SetScreenWidth(TRasterizeCookie* self, slim_int in_width)
{
	self->fScanBuffer = slim_memory_realloc(self->fScanBuffer, sizeof(slim_int) * in_width);
	if (!self->fScanBuffer) {
		TRasterizeLineBuffer_Finalize(&(self->fLineBuffer));
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	self->fScreenWidth = in_width;

	return slim_true;
}

void
TRasterizeCookie_Clear(TRasterizeCookie* self)
{
	TLinearArray_MakeEmpty(&(self->fSegs));
	TLinearArray_MakeEmpty(&(self->fSegPtrs));
}

slim_bool
TRasterizeCookie_PushPolygon(TRasterizeCookie* self, TFXPTuple* in_p, slim_int in_p_len)
{
	slim_bool ok;
	ok = MonoSegment_ArrayAppend(&(self->fSegs), in_p, in_p_len);
	return ok;
}

slim_bool
TRasterizeCookie_Start(TRasterizeCookie* self)
{
	slim_bool ok;
	slim_int  i, len;
	TMonoSegment*   head;
	TMonoSegment** phead;

	SLIM_ASSERT(0 == TLinearArray_Length(&(self->fSegPtrs)));
	
	len  = TLinearArray_Length(&(self->fSegs));
	ok = TLinearArray_SetLength(&(self->fSegPtrs), len);
	if (!ok) {
		return slim_false;
	}

	/* WARN: Keep locked! should be unlocked at End() */
	head  = TLinearArray_LockBuffer(&(self->fSegs));

	phead = TLinearArray_LocateBuffer(&(self->fSegPtrs));
	for (i=0; i<len; ++i) {
		phead[i] = &head[i];
	}
	ok = MonoSegment_SortPtrsByMinY(phead, len);
	TLinearArray_UnlocateBuffer(&(self->fSegPtrs));

	return ok;
}
 
void
TRasterizeCookie_End(TRasterizeCookie* self)
{
	/* locked at Start() */
	TLinearArray_UnlockBuffer(&(self->fSegs));
	TLinearArray_MakeEmpty(&(self->fSegPtrs));
}

void
TRasterizeCookie_ClearLineBuffer(TRasterizeCookie* self)
{
	TRasterizeLineBuffer_Clear(&(self->fLineBuffer));
}

void
TRasterizeCookie_ClearScanBuffer(TRasterizeCookie* self)
{
	slim_memset(self->fScanBuffer, 0, sizeof(slim_word) * (self->fScreenWidth));
}

static void
Painter_WriteLine_Middle(TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len, slim_int in_obj_x, slim_int in_obj_y)
{
	TPixelWriter_WriteLine(in_writer, in_x - in_obj_x, in_y - in_obj_y, in_a, in_len);
}

static void
Painter_WriteLine_Smooth(TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len, slim_int in_obj_x, slim_int in_obj_y)
{
	TRasterizeLineBuffer_SetLine(&(in_cookie->fLineBuffer), in_x, in_len, in_a);
}

static void
Painter_WritePixels_Middle(TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_int in_x, slim_int in_y, slim_opacity *in_a, slim_int in_len, slim_int in_obj_x, slim_int in_obj_y)
{
	TPixelWriter_WritePixels(in_writer, in_x - in_obj_x, in_y - in_obj_y, in_a, in_len);
}

static void
Painter_WritePixels_Smooth(TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_int in_x, slim_int in_y, slim_opacity *in_a, slim_int in_len, slim_int in_obj_x, slim_int in_obj_y)
{
	TRasterizeLineBuffer_SetPixels(&(in_cookie->fLineBuffer), in_x, in_len, in_a);
}

#define SLIM_FXP_MIN_MAX(a, b, min, max) if (SLIM_FXP_LT((a),(b))) { (min) = (a); (max) = (b); } else { (min) = (b); (max) = (a); }

#define SLIM_EAGLE_MOD(n, m) (0 <= (n) ? ((n)%(m)) : ((m) - (-n)%(m)))

static void
Painter_Rasterize_SmoothLine_Slope(TRasterizeCookie* in_cookie, TPixelWriter* in_writer, slim_opacity* in_abuf, slim_opacity in_opacity, slim_int in_scanline, slim_fxp in_min, slim_fxp in_max, slim_bool in_incr, slim_int in_obj_x, slim_int in_obj_y, Painter_WritePixelsProc in_pixels_proc, Painter_WriteLineProc in_line_proc)
{

	slim_word a;
	slim_fxp  w, t;
	slim_fxp  grad;
	slim_bool multiline;
	slim_int  imin, imax, i, len, bw;

	
	SLIM_FXP_SUB(w, in_max, in_min);	
	SLIM_ASSERT(SLIM_FXP_LE(cSlim_fxp_zero, w));

	if (SLIM_FXP_EQL(cSlim_fxp_zero, w)) {
		if (SLIM_FXP_IS_INT(in_max)) {
			return;
		}
	}

	SLIM_FXP_FLOOR(t, in_max);
	multiline = SLIM_FXP_LT(in_min, t);
	
	if (multiline) {
		imin = SLIM_FXP_IFLOOR(in_min);
		imax = SLIM_FXP_ICEIL(in_max);
		len  = imax - imin;
		SLIM_ASSERT(1 <= len);

		if (1 == len) {

			if (SLIM_FXP_IS_INT(in_min)) {
				a = SLIM_EAGLE_OPACITY_OPAQUE;
			} else {
				a = (SLIM_FXP_PREC - SLIM_EAGLE_MOD(in_min.n, SLIM_FXP_PREC))/2;
			}

			if (!in_incr) {
				a = SLIM_EAGLE_OPACITY_OPAQUE - a;
			}

			a = (in_opacity*a)/SLIM_EAGLE_OPACITY_OPAQUE;

			SLIM_ASSERT(in_line_proc != slim_nil);
			(*in_line_proc)(in_cookie, in_writer, imin, in_scanline, a, 1, in_obj_x, in_obj_y);
	
		} else {
			slim_word b;

			SLIM_FXP_DIV(grad, cSlim_fxp_one, w);

			/* first pixel */
			bw = SLIM_FXP_PREC - SLIM_EAGLE_MOD(in_min.n, SLIM_FXP_PREC);
			b  = (bw*bw*grad.n)/(SLIM_FXP_PREC*SLIM_FXP_PREC);
			a  = b/2;

			if (!in_incr) {
				a = SLIM_EAGLE_OPACITY_OPAQUE - a;
			}

			a = (in_opacity*a)/SLIM_EAGLE_OPACITY_OPAQUE;
			in_abuf[0] = a;

			for (i=1; i<len-1; ++i) {
				/* middle pixels */
				a = b + grad.n/2;
				b = b + grad.n;

				if (!in_incr) {
					a = SLIM_EAGLE_OPACITY_OPAQUE - a;
				}

				a = (in_opacity*a)/SLIM_EAGLE_OPACITY_OPAQUE;
				in_abuf[i] = a;
			}

			if (1 < len) {
				/* last  pixel */
				if (in_max.n%SLIM_FXP_PREC) {
					bw = SLIM_EAGLE_MOD(in_max.n, SLIM_FXP_PREC);
				} else {
					bw = SLIM_FXP_PREC;
				}

				a  = ((bw*bw*grad.n)/(SLIM_FXP_PREC*SLIM_FXP_PREC))/2;

				if (in_incr) {
					a = SLIM_EAGLE_OPACITY_OPAQUE - a;
				}

				a = (in_opacity*a)/SLIM_EAGLE_OPACITY_OPAQUE;
				in_abuf[len-1] = a;
			} else {
				len--;
			}

			SLIM_ASSERT(in_pixels_proc != slim_nil);
			(*in_pixels_proc)(in_cookie, in_writer, imin, in_scanline, in_abuf, len, in_obj_x, in_obj_y);
		}

	} else {
		SLIM_FXP_ADD(w, in_max, in_min);
		SLIM_FXP_IDIV(w, w, 2);
		if (w.n%SLIM_FXP_PREC) {
			imin = SLIM_FXP_IFLOOR(in_min);
			a = SLIM_EAGLE_MOD(w.n, SLIM_FXP_PREC);
			
			if (in_incr) {
				a = SLIM_EAGLE_OPACITY_OPAQUE - a;
			}

			a = (in_opacity*a)/SLIM_EAGLE_OPACITY_OPAQUE;
			SLIM_ASSERT(in_line_proc != slim_nil);
			(in_line_proc)(in_cookie, in_writer, imin, in_scanline, a, 1, in_obj_x, in_obj_y);
		}

	}

}

static void
Painter_Rasterize_SmoothLine(TRasterizeCookie* in_cookie, TPixelWriter* in_writer, slim_opacity in_opacity, slim_int in_scanline, TMonoSegment* in_seg0, TMonoSegment* in_seg1, slim_fxp in_cl, slim_fxp in_cr, slim_int in_obj_x, slim_int in_obj_y, Painter_WritePixelsProc in_pixels_proc, Painter_WriteLineProc in_line_proc)
{
	slim_fxp  t, lmin, lmax, rmin, rmax;
	slim_bool sep;
    slim_int  imin, imax, len;
	slim_opacity* alpha;

	alpha = in_cookie->fLinePixels;

	if (SLIM_FXP_LT(in_seg0->fLastIX, in_seg1->fLastIX)) {
		/* ordinal case */
		SLIM_FXP_MIN_MAX(in_seg0->fLastIX, in_seg0->fIX, lmin, lmax);
		SLIM_FXP_MIN_MAX(in_seg1->fLastIX, in_seg1->fIX, rmin, rmax);
	} else {
		/* crossing case */
		SLIM_FXP_MIN_MAX(in_seg1->fLastIX, in_seg0->fIX, lmin, lmax);
		SLIM_FXP_MIN_MAX(in_seg0->fLastIX, in_seg1->fIX, rmin, rmax);
		in_opacity /= 2;
	}

	SLIM_FXP_CLAMP(lmin, lmin, in_cl, in_cr);
	SLIM_FXP_CLAMP(lmax, lmax, in_cl, in_cr);
	SLIM_FXP_CLAMP(rmin, rmin, in_cl, in_cr);
	SLIM_FXP_CLAMP(rmax, rmax, in_cl, in_cr);

	SLIM_FXP_FLOOR(t, rmin);
	sep = SLIM_FXP_LT(lmax, t);

	if (!sep) {

		if (SLIM_FXP_LT(rmin, lmax)) {
			slim_fxp w0, w1, ig0, ig1, de, nu;
			
			SLIM_FXP_SUB( w0, in_seg0->fLastIX, in_seg1->fLastIX);
			SLIM_FXP_SUB( w1, in_seg0->fIX,     in_seg1->fIX);
			SLIM_FXP_SUB(ig0, in_seg0->fIX,     in_seg0->fLastIX);
			SLIM_FXP_SUB(ig1, in_seg1->fIX,     in_seg1->fLastIX);
			SLIM_FXP_ABS(w0, w0);
			SLIM_FXP_ABS(w1, w1);
			SLIM_FXP_ABS(ig0, ig0);
			SLIM_FXP_ABS(ig1, ig1);

			SLIM_FXP_ADD(nu, w0, w1);
			de = nu;
			SLIM_FXP_ADD(de, de, ig0);
			SLIM_FXP_ADD(de, de, ig1);
			in_opacity = (in_opacity*nu.n)/de.n;

			t    = lmax;
			lmax = rmin;
			rmin = t;
		}
	}

	Painter_Rasterize_SmoothLine_Slope(in_cookie, in_writer, alpha, in_opacity, in_scanline, lmin, lmax, slim_true, in_obj_x, in_obj_y, in_pixels_proc, in_line_proc);

	imin = SLIM_FXP_ICEIL(lmax);
	imax = SLIM_FXP_IFLOOR(rmin);
	len  = imax - imin;
	if (0 < len) {
		SLIM_ASSERT(in_line_proc != slim_nil);
		(*in_line_proc)(in_cookie, in_writer, imin, in_scanline, in_opacity, len, in_obj_x, in_obj_y);
	}

	Painter_Rasterize_SmoothLine_Slope(in_cookie, in_writer, alpha, in_opacity, in_scanline, rmin, rmax, slim_false, in_obj_x, in_obj_y, in_pixels_proc, in_line_proc);

}


static void
Painter_Rasterize_SimpleLine(TPixelWriter* in_writer, slim_opacity in_opacity, slim_int in_scanline, TMonoSegment* in_seg0, TMonoSegment* in_seg1, slim_fxp in_cl, slim_fxp in_cr, slim_int in_obj_x, slim_int in_obj_y)
{
	slim_fxp ix0, ix1;
	slim_int from, to;


	SLIM_FXP_MAX(ix0, in_cl, in_seg0->fIX);
	SLIM_FXP_MIN(ix1, in_cr, in_seg1->fIX);
	from = SLIM_FXP_INT(ix0);
	to   = SLIM_FXP_INT(ix1);

	if (from < to) {
		TPixelWriter_WriteLine(in_writer, from - in_obj_x, in_scanline - in_obj_y, in_opacity, to - from); 
	}
}

/*
 * rasterizer
 */
slim_int
TPainter_RasterizeSimple(TPainter *self, TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_opacity in_opacity, TRect *in_clip, slim_word in_wc_mask, slim_int in_obj_x, slim_int in_obj_y)
{
	TActiveSegList *as_list;
	TMonoSegment **seg;
	slim_bool ok;
	slim_fxp scanline, clip_bottom, step, next, cl, cr, min_bottom;
	slim_int err, icl, icr, len, nspan, isl, i, j;
	slim_word wc;

	err = SLIM_E_OK;
	SLIM_FXP_SET_FRAC(step, 1, 1);
	SLIM_FXP_SET_INT(scanline, in_clip->fY);
	SLIM_FXP_SET_INT(clip_bottom, in_clip->fY  + in_clip->fHeight);
	icl = in_clip->fX;
	icr = in_clip->fX + in_clip->fWidth;
	SLIM_FXP_SET_INT(cl, icl);
	SLIM_FXP_SET_INT(cr, icr);

	next = cSlim_fxp_min;
	seg = TLinearArray_LockBuffer(&(in_cookie->fSegPtrs));
	len = TLinearArray_Length(&(in_cookie->fSegPtrs));
	as_list = &(in_cookie->fActiveSegs);

	TActiveSegList_Set(as_list, seg, len);

	/* prepare fLastIX for the first scan */
	ok = TActiveSegList_PrepareScan(as_list, scanline, step);
	if (!ok) { 
		SLIM_EAGLE_TRACE();
		err = SLIM_E_OK; /* eliminate : no way to recover. */
		goto finish;
	}

	while (SLIM_FXP_LT(scanline, clip_bottom)) {
		if (SLIM_FXP_LE(next, scanline)) {
			ok = TActiveSegList_UpdateList(as_list, scanline, &next);
			if (!ok) { 
				SLIM_EAGLE_TRACE();
				err = SLIM_E_OK; /* eliminate : no way to recover. */
				goto finish;
			}
		}
		if (0 < as_list->fSegLen && 0 < as_list->fASLen) {
			/* compute bottom of inner loop */
			min_bottom = as_list->fAS0[0]->fMaxY;
			if (as_list->fLast < as_list->fSegLen &&
				SLIM_FXP_LT(as_list->fSegHead[as_list->fLast]->fMinY, min_bottom)) {
				SLIM_FXP_SET(min_bottom, as_list->fSegHead[as_list->fLast]->fMinY);
			}

			if (SLIM_FXP_LT(clip_bottom, min_bottom)) { 
				SLIM_FXP_SET(min_bottom, clip_bottom);
			}

			do {
				TActiveSegList_UpdateSegments(as_list, scanline);
				isl = SLIM_FXP_IFLOOR(scanline);
				nspan = as_list->fASLen-1;

				switch (nspan) {
				case 0:
					break;
				case 1:
					/* special case: single span (just for speedup) */
					Painter_Rasterize_SimpleLine(in_writer, in_opacity, isl, as_list->fAS1[0], as_list->fAS1[1], cl, cr, in_obj_x, in_obj_y);
					break;
				default:
					/* general case */
					wc = 0;
					j  = 0;
					for (i=0; i<nspan; ++i) {
						wc += as_list->fAS1[i]->fDirection;
#if 0
						SLIM_DP( ("wc=%d, mask=%d, mod=%d", wc, in_wc_mask, wc&in_wc_mask) );
#endif
						if (wc&in_wc_mask) {
							if ((wc + as_list->fAS1[i+1]->fDirection)&in_wc_mask) {
								/* concatinate continuous range */
								j--;
							} else {
								Painter_Rasterize_SimpleLine(in_writer, in_opacity, isl, as_list->fAS1[i+j], as_list->fAS1[i+1], cl, cr, in_obj_x, in_obj_y);
								j = 0;
							}
						}
					}
					break;
				}
				SLIM_FXP_ADD(scanline, scanline, step);
			} while (SLIM_FXP_LT(scanline, min_bottom));
		} else {
			SLIM_FXP_ADD(scanline, scanline, step);
		}
	}

 finish:
	TLinearArray_UnlockBuffer(&(in_cookie->fSegPtrs));

	return err;
}

slim_int
TPainter_RasterizeMiddle(TPainter *self, TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_opacity in_opacity, TRect *in_clip, slim_word in_wc_mask, slim_int in_obj_x, slim_int in_obj_y)
{
	TActiveSegList *as_list;
	TMonoSegment **seg;
	slim_bool ok;
	slim_fxp scanline, clip_bottom, step, next, cl, cr, min_bottom;
	slim_int err, icl, icr, len, nspan, isl, i, j;
	slim_word wc;
	Painter_WritePixelsProc pixels_proc;
	Painter_WriteLineProc line_proc;

	err = SLIM_E_OK;
	SLIM_FXP_SET_FRAC(step, 1, 1);
	SLIM_FXP_SET_INT(scanline, in_clip->fY);
	SLIM_FXP_SET_INT(clip_bottom, in_clip->fY  + in_clip->fHeight);
	icl = in_clip->fX;
	icr = in_clip->fX + in_clip->fWidth;
	SLIM_FXP_SET_INT(cl, icl);
	SLIM_FXP_SET_INT(cr, icr);

	next = cSlim_fxp_min;
	seg = TLinearArray_LockBuffer(&(in_cookie->fSegPtrs));
	len = TLinearArray_Length(&(in_cookie->fSegPtrs));
	as_list = &(in_cookie->fActiveSegs);

	pixels_proc = self->fClass->fPainterWritePixelsProc;
	line_proc = self->fClass->fPainterWriteLineProc;

	TActiveSegList_Set(as_list, seg, len);

	/* prepare fLastIX for the first scan */
	ok = TActiveSegList_PrepareScan(as_list, scanline, step);
	if (!ok) { 
		SLIM_EAGLE_TRACE();
		err = SLIM_E_OK; /* eliminate : no way to recover. */
		goto finish;
	}

	while (SLIM_FXP_LT(scanline, clip_bottom)) {
		if (SLIM_FXP_LE(next, scanline)) {
			ok = TActiveSegList_UpdateList(as_list, scanline, &next);
			if (!ok) { 
				SLIM_EAGLE_TRACE();
				err = SLIM_E_OK; /* eliminate : no way to recover. */
				goto finish;
			}
		}
		if (0 < as_list->fSegLen && 0 < as_list->fASLen) {
			/* compute bottom of inner loop */
			min_bottom = as_list->fAS0[0]->fMaxY;
			if (as_list->fLast < as_list->fSegLen &&
				SLIM_FXP_LT(as_list->fSegHead[as_list->fLast]->fMinY, min_bottom)) {
				SLIM_FXP_SET(min_bottom, as_list->fSegHead[as_list->fLast]->fMinY);
			}

			if (SLIM_FXP_LT(clip_bottom, min_bottom)) { 
				SLIM_FXP_SET(min_bottom, clip_bottom);
			}

			do {
				TActiveSegList_UpdateSegments(as_list, scanline);
				isl = SLIM_FXP_IFLOOR(scanline);
				nspan = as_list->fASLen-1;

				switch (nspan) {
				case 0:
					break;
				case 1:
					/* special case: single span (just for speedup) */
					Painter_Rasterize_SmoothLine(in_cookie, in_writer, in_opacity, isl, as_list->fAS1[0], as_list->fAS1[1], cl, cr, in_obj_x, in_obj_y, pixels_proc, line_proc);
					break;
				default:
					/* general case */
					wc = 0;
					j  = 0;
					for (i=0; i<nspan; ++i) {
						wc += as_list->fAS1[i]->fDirection;
#if 0
						SLIM_DP( ("wc=%d, mask=%d, mod=%d", wc, in_wc_mask, wc&in_wc_mask) );
#endif
						if (wc&in_wc_mask) {
							if ((wc + as_list->fAS1[i+1]->fDirection)&in_wc_mask) {
								/* concatinate continuous range */
								j--;
							} else {
								Painter_Rasterize_SmoothLine(in_cookie, in_writer, in_opacity, isl, as_list->fAS1[i+j], as_list->fAS1[i+1], cl, cr, in_obj_x, in_obj_y, pixels_proc, line_proc);
								j = 0;
							}
						}
					}
					break;
				}
				SLIM_FXP_ADD(scanline, scanline, step);
			} while (SLIM_FXP_LT(scanline, min_bottom));
		} else {
			SLIM_FXP_ADD(scanline, scanline, step);
		}
	}

 finish:
	TLinearArray_UnlockBuffer(&(in_cookie->fSegPtrs));

	return err;
}

slim_int
TPainter_RasterizeSmooth(TPainter *self, TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_opacity in_opacity, TRect *in_clip, slim_word in_wc_mask, slim_int in_obj_x, slim_int in_obj_y)
{
	TActiveSegList *as_list;
	TMonoSegment **seg;
	slim_fxp scanline, clip_bottom, step, next, cl, cr, min_bottom;
	slim_int err, icl, icr, len, ix, dx, nspan, isl, i, j;
	slim_bool ok;
	slim_word wc;
	slim_opacity op;
	slim_opacity *buf;
	Painter_WritePixelsProc pixels_proc;
	Painter_WriteLineProc line_proc;

	err = SLIM_E_OK;
	SLIM_FXP_SET_FRAC(step, 1, SLIM_EAGLE_SCAN_DIV);
	SLIM_FXP_SET_INT(scanline, in_clip->fY);
	SLIM_FXP_SET_INT(clip_bottom, in_clip->fY  + in_clip->fHeight);
	icl = in_clip->fX;
	icr = in_clip->fX + in_clip->fWidth;
	SLIM_FXP_SET_INT(cl, icl);
	SLIM_FXP_SET_INT(cr, icr);
	dx = in_clip->fX;

	next = cSlim_fxp_min;
	seg = TLinearArray_LockBuffer(&(in_cookie->fSegPtrs));
	len = TLinearArray_Length(&(in_cookie->fSegPtrs));
	as_list = &(in_cookie->fActiveSegs);

	pixels_proc = self->fClass->fPainterWritePixelsProc;
	line_proc = self->fClass->fPainterWriteLineProc;

	TActiveSegList_Set(as_list, seg, len);

	TRasterizeLineBuffer_SetOffLen(&(in_cookie->fLineBuffer), in_clip->fX, in_clip->fWidth);

	/* prepare fLastIX for the first scan */
	ok = TActiveSegList_PrepareScan(as_list, scanline, step);
	if (!ok) { 
		SLIM_EAGLE_TRACE();
		err = SLIM_E_OK; /* eliminate : no way to recover. */
		goto finish;
	}

	TRasterizeCookie_ClearScanBuffer(in_cookie);

	while (SLIM_FXP_LT(scanline, clip_bottom)) {
		if (SLIM_FXP_LE(next, scanline)) {
			ok = TActiveSegList_UpdateList(as_list, scanline, &next);
			if (!ok) { 
				SLIM_EAGLE_TRACE();
				err = SLIM_E_OK; /* eliminate : no way to recover. */
				goto finish;
			}
		}
		if (0 < as_list->fSegLen && 0 < as_list->fASLen) {
			/* compute bottom of inner loop */
			min_bottom = as_list->fAS0[0]->fMaxY;
			if (as_list->fLast < as_list->fSegLen &&
				SLIM_FXP_LT(as_list->fSegHead[as_list->fLast]->fMinY, min_bottom)) {
				SLIM_FXP_SET(min_bottom, as_list->fSegHead[as_list->fLast]->fMinY);
			}

			if (SLIM_FXP_LT(clip_bottom, min_bottom)) { 
				SLIM_FXP_SET(min_bottom, clip_bottom);
			}

			do {
				TActiveSegList_UpdateSegments(as_list, scanline);
				isl = SLIM_FXP_IFLOOR(scanline);
				nspan = as_list->fASLen-1;

				TRasterizeCookie_ClearLineBuffer(in_cookie);
				switch (nspan) {
				case 0:
					break;
				case 1:
					/* special case: single span (just for speedup) */
					Painter_Rasterize_SmoothLine(in_cookie, in_writer, in_opacity, isl, as_list->fAS1[0], as_list->fAS1[1], cl, cr, in_obj_x, in_obj_y, pixels_proc, line_proc);
					break;
				default:
					/* general case */
					wc = 0;
					j  = 0;
					for (i=0; i<nspan; ++i) {
						wc += as_list->fAS1[i]->fDirection;
#if 0
						SLIM_DP( ("wc=%d, mask=%d, mod=%d", wc, in_wc_mask, wc&in_wc_mask) );
#endif
						if (wc&in_wc_mask) {
							if ((wc + as_list->fAS1[i+1]->fDirection)&in_wc_mask) {
								/* concatinate continuous range */
								j--;
							} else {
								Painter_Rasterize_SmoothLine(in_cookie, in_writer, in_opacity, isl, as_list->fAS1[i+j], as_list->fAS1[i+1], cl, cr, in_obj_x, in_obj_y, pixels_proc, line_proc);
								j = 0;
							}
						}
					}
					break;
				}

#ifdef SLIM_CONFIG_DEBUG
				in_cookie->fLineBuffer.fSetCount++;
				SLIM_ASSERT(in_cookie->fLineBuffer.fSetCount <= SLIM_EAGLE_SCAN_DIV);
#endif

				SLIM_FXP_ADD(scanline, scanline, step);
				buf = TRasterizeLineBuffer_LocateBuffer(&(in_cookie->fLineBuffer));
				buf += (icl - dx);
				for (ix = icl; ix < icr; ix++) {
					SLIM_ASSERT(in_cookie->fScanBuffer[ix - dx] >= 0);
					op = *buf++;
					SLIM_ASSERT(op >= 0 && op <= SLIM_EAGLE_OPACITY_OPAQUE);
					in_cookie->fScanBuffer[ix - dx] += op;
				}
				TRasterizeLineBuffer_UnlocateBuffer(&(in_cookie->fLineBuffer));
				if (SLIM_FXP_IS_INT(scanline) || SLIM_FXP_GE(scanline, min_bottom)) {
					if (SLIM_FXP_GE(scanline, min_bottom) && !SLIM_FXP_IS_INT(scanline)) {
						ok = TActiveSegList_UpdateList(as_list, scanline, &next);
						if (!ok) {
							SLIM_EAGLE_TRACE();
							err = SLIM_E_GENERIC;
							goto finish;
						}
						if (as_list->fASLen > 0) {
							continue; /* bottom sub-pixels will be rendered with top sub-pixels of next segments */
						}
					}
					for (ix = icl; ix < icr; ix++) {
						SLIM_ASSERT((ix - dx) >= 0);
						SLIM_ASSERT((ix - dx) < in_cookie->fScreenWidth);
						SLIM_ASSERT(in_cookie->fScanBuffer[ix - dx] >= 0);
						op = (slim_opacity)(in_cookie->fScanBuffer[ix - dx] / SLIM_EAGLE_SCAN_DIV);
						SLIM_ASSERT(op >= 0 && op <= SLIM_EAGLE_OPACITY_OPAQUE);
						if (op > 0) {
							TPixelWriter_WriteLine(in_writer, ix - in_obj_x, isl - in_obj_y, op, 1);
						}
					}
					TRasterizeCookie_ClearScanBuffer(in_cookie);
				}
			} while (SLIM_FXP_LT(scanline, min_bottom));
		} else {
			SLIM_FXP_ADD(scanline, scanline, step);
		}
	}

 finish:
	TLinearArray_UnlockBuffer(&(in_cookie->fSegPtrs));

	return err;
}

slim_bool 
Painter_Initialize(TPainterClass* in_cls, TTree* in_allocator)
{
	slim_bool ok;

	slim_memset(in_cls, 0, sizeof(TPainterClass));

	ok = TRasterizeCookie_Initialize(&(in_cls->fRstCookie));
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	ok = TGradientTable_Initialize(&(in_cls->fGradTable), in_allocator);
	if (!ok) {
		TRasterizeCookie_Finalize(&(in_cls->fRstCookie));
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	return slim_true;	
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
Painter_IsReady(TPainterClass* in_cls)
{
	return (slim_nil != TGradientTable_PixelMapClasses(&(in_cls->fGradTable)));
}
#endif


void
Painter_Finalize(TPainterClass* in_cls)
{
	TGradientTable_Finalize(&(in_cls->fGradTable));
	TRasterizeCookie_Finalize(&(in_cls->fRstCookie));
}

void
Painter_ClearCookie(TPainterClass* in_cls)
{
	TRasterizeCookie_Clear(&(in_cls->fRstCookie));
}

void
Painter_ClearGradientTable(TPainterClass* in_cls)
{
	TGradientTable_Clear(&(in_cls->fGradTable));
}

void
Painter_SetPixelMapClasses(TPainterClass* in_cls, TWWWPixelMapClassPool* in_clses)
{
	TGradientTable_SetPixelMapClasses(&(in_cls->fGradTable), in_clses);
}

slim_bool
TPainter_Initialize(TPainterClass* in_cls, TPainter* self)
{
	SLIM_ASSERT(Painter_IsReady(in_cls));
	self->fClass = in_cls;
	TRasterizeCookie_Clear(&(self->fClass->fRstCookie));
	self->fGradItem = slim_pix_nil;
	return slim_true;
}

void
TPainter_Finalize(TPainter* self)
{
	SLIM_ASSERT(slim_pix_nil == self->fGradItem);
	/* do nothing at currnet */
}

slim_bool
TPainter_PushPolygon(TPainter* self, TFXPTuple* in_p, slim_int in_len)
{
	return TRasterizeCookie_PushPolygon(&(self->fClass->fRstCookie), in_p, in_len);
}

slim_bool
TPainter_StartPaint(TPainter* self)
{
	return TRasterizeCookie_Start(&(self->fClass->fRstCookie));
}

void
TPainter_EndPaint(TPainter* self)
{
	TRasterizeCookie_End(&(self->fClass->fRstCookie));
}


static slim_bool
TPainter_InitPixelWriter(TPainter* self, TPaintSpecifier* in_spec, TPixelMapView* in_target)
{
	slim_bool ok;
	TGradientTable*  gtable;
	TGradientTableItem* table_item;

	switch (in_spec->uBase.fPaintType) {
	case SLIM_DRAW_PAINT_TYPE_SOLID:
		ok = TPixelWriter_Solid_Init(&(self->fPixelWriter.uSolid), in_target, in_spec->uSolid.fColor, slim_nil, slim_nil, slim_nil);
		break;
	case SLIM_DRAW_PAINT_TYPE_IMAGE:
		ok = TPixelWriter_Image_Init(&(self->fPixelWriter.uImage), in_target, in_spec->uImage.fSource, &(in_spec->uImage.fTransform), &(in_spec->uImage.fRect));
		break;
	case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
		ok = TPixelWriter_Solid_Init(&(self->fPixelWriter.uSolid), in_target, in_spec->uMaskSolid.fColor, in_spec->uMaskSolid.fSource, &(in_spec->uMaskSolid.fTransform), &(in_spec->uMaskSolid.fRect));
		break;
	case SLIM_DRAW_PAINT_TYPE_LGRAD:
	case SLIM_DRAW_PAINT_TYPE_RGRAD:
		gtable = &(self->fClass->fGradTable);
		self->fGradItem = TGradientTable_NewItem(gtable, in_spec->uLGrad.fStops, in_spec->uLGrad.fStopLen, in_spec->uLGrad.fSpread, in_target->fType);
		if (!self->fGradItem) {
			ok = slim_false;
			break;
		}

		/* will be unlocked at TidyPixelWriter() */
		table_item = TGradientTable_LockItem(gtable, self->fGradItem);
		
		switch (in_spec->uBase.fPaintType) {
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			SLIM_ASSERT(in_spec->uLGrad.fStopLen > 0);
			ok = TPixelWriter_LGrad_Init(&(self->fPixelWriter.uLGrad), in_target, in_spec->uLGrad.fSpread, &(table_item->fTable), &(in_spec->uLGrad.fOrigin), &(in_spec->uLGrad.fDir), &(in_spec->uLGrad.fMap), in_spec->uLGrad.fStops[0].fColor, in_spec->uLGrad.fStops[in_spec->uLGrad.fStopLen-1].fColor);
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			SLIM_ASSERT(in_spec->uRGrad.fStopLen > 0);
			ok = TPixelWriter_RGrad_Init(&(self->fPixelWriter.uRGrad), in_target, in_spec->uRGrad.fSpread,  &(table_item->fTable), &in_spec->uRGrad.fOrigin, in_spec->uRGrad.fRadius, &in_spec->uRGrad.fFocal, &in_spec->uRGrad.fMap, in_spec->uRGrad.fStops[0].fColor, in_spec->uRGrad.fStops[in_spec->uRGrad.fStopLen-1].fColor, in_spec->uRGrad.fColorNum);
			break;
		default:
			ok = slim_false;
			SLIM_ASSERT(slim_false);
			break;
		}

		break;
	default:
		ok = slim_false;
		SLIM_ASSERT(slim_false);
		break;
	}
	return ok;
}

static void
TPainter_TidyPixelWriter(TPainter* self, TPaintSpecifier* in_spec)
{
	switch (in_spec->uBase.fPaintType) {
	case SLIM_DRAW_PAINT_TYPE_SOLID:
		TPixelWriter_Solid_Tidy(&(self->fPixelWriter.uSolid));
		break;
	case SLIM_DRAW_PAINT_TYPE_IMAGE:
		TPixelWriter_Image_Tidy(&(self->fPixelWriter.uImage));
		break;
	case SLIM_DRAW_PAINT_TYPE_MASKSOLID:
		TPixelWriter_Solid_Tidy(&(self->fPixelWriter.uSolid));
		break;
	case SLIM_DRAW_PAINT_TYPE_LGRAD:
	case SLIM_DRAW_PAINT_TYPE_RGRAD:
	{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		TGradientTable*     gtable;
#endif

		switch (in_spec->uBase.fPaintType) {
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			TPixelWriter_LGrad_Tidy(&(self->fPixelWriter.uLGrad));
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			TPixelWriter_RGrad_Tidy(&(self->fPixelWriter.uLGrad));
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

		/* been locked at TidyPixelWriter() */
		SLIM_ASSERT(self->fGradItem);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		gtable = &(self->fClass->fGradTable);
		TGradientTable_UnlockItem(gtable, self->fGradItem);
#else
		TGradientTable_UnlockItem(&(self->fClass->fGradTable), self->fGradItem);
#endif
		self->fGradItem = slim_pix_nil; /* for safe */

		break;
	}
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_int
TPainter_Paint(TPainter *self, TPaintSpecifier *in_spec, TPixelMapView *in_target, TPixelMapView *in_cache, slim_int in_x, slim_int in_y)
{
	TPixelMapView *target;
	slim_bool ok;
	slim_int  x, y, err;

	ok = TRasterizeCookie_SetClip(&(self->fClass->fRstCookie), &(in_target->fLockedRect));
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	ok = TRasterizeCookie_SetScreenWidth(&(self->fClass->fRstCookie), in_target->fRowBytes / in_target->fPixelBytes);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	if (in_cache) {
		target = in_cache;
		x = in_x;
		y = in_y;
	} else {
		target = in_target;
		x = 0;
		y = 0;
	}

	ok = TPainter_InitPixelWriter(self, in_spec, target);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	switch (in_spec->uBase.fRasterizeType) {
	case SLIM_DRAW_RASTERIZE_TYPE_SIMPLE:
		self->fClass->fPainterWritePixelsProc = slim_nil;
		self->fClass->fPainterWriteLineProc = slim_nil;
		err = TPainter_RasterizeSimple(self, &(self->fClass->fRstCookie), &(self->fPixelWriter.uBase), in_spec->uBase.fOpacity, &(in_target->fLockedRect), in_spec->uBase.fWindMask, x, y);
		break;
	case SLIM_DRAW_RASTERIZE_TYPE_MIDDLE:
		self->fClass->fPainterWritePixelsProc = Painter_WritePixels_Middle;
		self->fClass->fPainterWriteLineProc = Painter_WriteLine_Middle;
		err = TPainter_RasterizeMiddle(self, &(self->fClass->fRstCookie), &(self->fPixelWriter.uBase), in_spec->uBase.fOpacity, &(in_target->fLockedRect), in_spec->uBase.fWindMask, x, y);
		break;
	case SLIM_DRAW_RASTERIZE_TYPE_SMOOTH:
		self->fClass->fPainterWritePixelsProc = Painter_WritePixels_Smooth;
		self->fClass->fPainterWriteLineProc = Painter_WriteLine_Smooth;
		err = TPainter_RasterizeSmooth(self, &(self->fClass->fRstCookie), &(self->fPixelWriter.uBase), in_spec->uBase.fOpacity, &(in_target->fLockedRect), in_spec->uBase.fWindMask, x, y);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_OK;
		break;
	}

	TPainter_TidyPixelWriter(self, in_spec);

	return err;
}

enum {
	SLIM_EAGLE_PASSTESS_CURVE_STATE_BEGIN,
	SLIM_EAGLE_PASSTESS_CURVE_STATE_APPENDING,
	SLIM_EAGLE_PASSTESS_CURVE_STATE_DONE,
	SLIM_EAGLE_PASSTESS_CURVE_STATES
};


struct TPathTessInfo_ {
	/* references */
	TPathLiner*       fLiner;
	TFXPCodeBuilder*  fVertBuilder;
	TFXPCodeIterator* fPathIter;
	TLineSpecifier*   fSpec;
	/* state      */
	slim_int  fNumSubpath;
	slim_int  fNumCommand;
	slim_bool fStarting;
	slim_int  fCurveState;
	TFXPTuple fStart;
	TFXPTuple fCurrent; /* "current position" in eagle path semantics */
	TFXPTuple fLastCP;
	slim_int  fLastCPIndex;
	TFXPTuple fLast;
	TFXPTuple fLastNormal;
	/* helper cookie, used for speedup */
	TFXPCodeParamAppend fVertAppend;
};
typedef struct TPathTessInfo_ TPathTessInfo;


/* 
 * - half angle fomula: http://mathworld.wolfram.com/Half-AngleFormulas.html
 *   sin(t/2) = sqrt((1-cos(x))/2) ... remember days in high-school :D
 * 
 * - miter-ratio computation: see EAGLE-1.1 11.4
 *   r   = 1/sin(t/2)
 *
 *   r   = 1/sin(t/2)     = 1/sqrt((1-cos(t))/2)
 *   r^2 = 1/(1-cos(t))/2 = 2/(1-cos(t)) = 2/(1-dot(n0,n1))
 *
 */
slim_bool
PathTess_HandleMiter(TFXPTuple* in_n0, TFXPTuple* in_n1, slim_fxp in_limit, TFXPTuple* out_nm)
{
	slim_fxp  adot, dot, one_minus_epsilon, r_sq, l_sq, numor, denom;
	slim_bool dot_positive;

	FXPTuple_Dot(in_n0, in_n1, &dot);

	if (SLIM_FXP_LT(cSlim_fxp_zero, dot)) {
		dot_positive = slim_true;
		adot = dot;
	} else {
		dot_positive = slim_false;
		SLIM_FXP_NEG(adot, dot);
	}

	SLIM_FXP_SUB(one_minus_epsilon, cSlim_fxp_one, cSlim_fxp_epsilon);
	if (SLIM_FXP_ABS_LT(one_minus_epsilon, adot)) {
		if (dot_positive) {
			/* normals are near parallel, turn miter */
			*out_nm = *in_n1; /* approximation */
			return slim_true;
		} else {
			/* normals direct near invert, turn bevel */
			return slim_false;
		}
	}

	/* might lack precision... */
	SLIM_FXP_ADD(denom, cSlim_fxp_one, dot);
	SLIM_ASSERT(!SLIM_FXP_EQL_ERR(denom, cSlim_fxp_zero, cSlim_fxp_epsilon));

	SLIM_FXP_SET_INT(numor, 2);
	SLIM_FXP_DIV(r_sq, numor, denom);
	SLIM_FXP_MUL(l_sq, in_limit, in_limit);

	if (SLIM_FXP_LT(r_sq, l_sq)) {
		/* miter : might lack precision... */
		slim_fxp ratio;

		SLIM_FXP_SQRT(ratio, r_sq);
		TFXPTuple_SetAdd(out_nm, in_n0, in_n1);
		TFXPTuple_SetNormalized(out_nm, out_nm);
		TFXPTuple_SetScaled(out_nm, out_nm, ratio);

		return slim_true;
	} else {
		/* bevel */
	    return slim_false;
	}

}

static slim_int
PathTess_NumJoinRoundVertices(TPathTessInfo* in_info, TFXPTuple* in_from, TFXPTuple* in_to)
{
	slim_fxp cos, fxp_1, angle_factor, scale, num_vtx_fxp;
	slim_int num_vtx, lim_vtx;

	FXPTuple_Dot(in_from, in_to, &cos);
	SLIM_FXP_SET_INT(fxp_1, 1);
	SLIM_FXP_SUB(angle_factor, fxp_1, cos);

	TFXPTransform_GetMaxAbsMatrixElem(in_info->fLiner->fTransform, &scale);

	SLIM_FXP_MUL_SAFE(num_vtx_fxp, in_info->fSpec->fWidth, angle_factor);
	SLIM_FXP_MULDIV_SAFE(num_vtx_fxp, num_vtx_fxp, scale, in_info->fLiner->fClass->fVertDistance);
	num_vtx = SLIM_FXP_INT(num_vtx_fxp);
	num_vtx = SLIM_MAX(num_vtx, 2);

	lim_vtx = 1 << in_info->fLiner->fClass->fDivDepthLimit;

	return SLIM_MIN(num_vtx, lim_vtx);
}

static void
PathTess_SetJoinRoundVertices(TPathTessInfo* in_info, TFXPTuple in_n0, TFXPTuple in_n1, slim_int in_index0 ,slim_int in_index1, slim_fxp *out_buf, slim_int in_depth)
{
	TFXPTuple middle;
	slim_int half;

	SLIM_ASSERT(in_depth >= 0);

	if (in_index0 >= in_index1 - 1) {
		return;
	}

	TFXPTuple_SetAdd(&middle, &in_n0, &in_n1);
	if (TFXPTuple_Equals(&middle, &cSlim_fxp_tuple_zero)) {
		TFXPTuple_SetOrthoCW(&middle, &in_n0);
	}
	TFXPTuple_SetNormalized(&middle, &middle);

	half = (in_index0 + in_index1) / 2;

	((TFXPTuple*)out_buf)[2*half] = middle;
	((TFXPTuple*)out_buf)[2*half + 1] = in_info->fCurrent;

	PathTess_SetJoinRoundVertices(in_info, in_n0, middle, in_index0 ,half, out_buf, in_depth - 1);
	PathTess_SetJoinRoundVertices(in_info, middle, in_n1, half, in_index1, out_buf, in_depth - 1);
}

static void
PathTess_Join_Round(TPathTessInfo* in_info, TFXPTuple in_n0, TFXPTuple in_n1, TFXPTuple in_goal, slim_int in_num_vtx)
{
	TFXPCodeBuilder* builder;
	TFXPCodeParamAppend* append;
	slim_fxp *buf;

	builder = in_info->fVertBuilder;
	append  = &(in_info->fVertAppend);

	TFXPCodeBuilder_AllocParams(builder, append, 2*(in_num_vtx+1)*SLIM_FXP_SIZEOF(TFXPTuple), &buf);
	
	((TFXPTuple*)buf)[0] = in_n0;
	((TFXPTuple*)buf)[1] = in_info->fCurrent;

	PathTess_SetJoinRoundVertices(in_info, in_n0, in_n1, 0, in_num_vtx, buf, in_info->fLiner->fClass->fDivDepthLimit);

	((TFXPTuple*)buf)[2*in_num_vtx] = in_n1;
	((TFXPTuple*)buf)[2*in_num_vtx+1] = in_goal;
}

static slim_int
PathTess_Line(TPathTessInfo* in_info, slim_fxp* in_x, slim_fxp* in_y, slim_bool in_rel)
{
	TFXPCodeParamAppend* append;
	slim_fxp* buf;
	slim_int num_vtx;
	TFXPCodeBuilder* builder;
	TFXPTuple goal, normal, miter_normal;

	/*
	 * store last and update current 
	 */
	if (in_x) {
		if (in_rel) {
			SLIM_FXP_ADD(goal.fX, in_info->fCurrent.fX, *in_x);
		} else {
			SLIM_FXP_SET(goal.fX, *in_x);
		}
	} else {
		SLIM_FXP_SET(goal.fX, in_info->fCurrent.fX);
	}


	if (in_y) {
		if (in_rel) {
			SLIM_FXP_ADD(goal.fY, in_info->fCurrent.fY, *in_y);
		} else {
			SLIM_FXP_SET(goal.fY, *in_y);
		}
	} else {
		SLIM_FXP_SET(goal.fY, in_info->fCurrent.fY);
	}

	if (TFXPTuple_Equals(&(in_info->fLast), &goal)) {
		goto finish; /* skip to add same vert */
	}

	if (in_info->fLiner->fNeedNormal) {
		TFXPTuple_SetEdgeNormal(&normal, &(in_info->fLast), &goal);
	} else {
		normal = cSlim_fxp_tuple_invalid;
	}

	builder = in_info->fVertBuilder;
	append  = &(in_info->fVertAppend);

	if (TFXPTuple_EqualsInt(&(in_info->fLastNormal), 0, 0)) {
		/* special case: zero norm = subpath start */
		in_info->fLastNormal = normal;

		TFXPCodeBuilder_AllocParams(builder, append, 2*SLIM_FXP_SIZEOF(TFXPTuple), &buf);
		((TFXPTuple*)buf)[0] = normal;
		((TFXPTuple*)buf)[1] = goal;

	} else if (!in_info->fLiner->fNeedNormal) {
		TFXPCodeBuilder_AllocParams(builder, append, 2*SLIM_FXP_SIZEOF(TFXPTuple), &buf);
		((TFXPTuple*)buf)[0] = normal;
		((TFXPTuple*)buf)[1] = goal;
	} else {
		switch (in_info->fSpec->fJoin) {
		case SLIM_EAGLE_STROKE_JOIN_MITER:
			if (PathTess_HandleMiter(&(in_info->fLastNormal), &normal, in_info->fSpec->fMiterLimit, &miter_normal)) {
				TFXPCodeBuilder_AllocParams(builder, append, 2*SLIM_FXP_SIZEOF(TFXPTuple), &buf);
				((TFXPTuple*)buf)[0] = miter_normal;
				((TFXPTuple*)buf)[1] = goal;
				break;
			}
			/* else; fall through to case SLIM_EAGLE_STROKE_JOIN_BEVEL */
		case SLIM_EAGLE_STROKE_JOIN_BEVEL:
			TFXPCodeBuilder_AllocParams(builder, append, 4*SLIM_FXP_SIZEOF(TFXPTuple), &buf);
			((TFXPTuple*)buf)[0] = in_info->fLastNormal;
			((TFXPTuple*)buf)[1] = in_info->fCurrent;
			((TFXPTuple*)buf)[2] = normal;
			((TFXPTuple*)buf)[3] = goal;
			break;
		case SLIM_EAGLE_STROKE_JOIN_ROUND:
			num_vtx = PathTess_NumJoinRoundVertices(in_info, &(in_info->fLastNormal), &normal);
			SLIM_ASSERT(0 != num_vtx);
			PathTess_Join_Round(in_info, in_info->fLastNormal, normal, goal, num_vtx);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	in_info->fLastNormal = normal;
	SLIM_ASSERT(1242068 != in_info->fLastNormal.fY.n);
 finish:
	in_info->fCurrent    = goal;
	in_info->fLast       = goal;


	return SLIM_E_OK;
}

static slim_int
PathTess_CurveReserve(TPathTessInfo* in_info, slim_int in_segs)
{
	slim_int join_vtx, res;

	switch (in_info->fSpec->fJoin) {
	case SLIM_EAGLE_STROKE_JOIN_MITER:
		join_vtx = 1;
		break;
	case SLIM_EAGLE_STROKE_JOIN_ROUND:
		join_vtx = 1 << in_info->fLiner->fClass->fDivDepthLimit;
		break;
	case SLIM_EAGLE_STROKE_JOIN_BEVEL:
		join_vtx = 2;
		break;
	default:
		SLIM_ASSERT(slim_false);
		join_vtx = 1;
		break;
	}

	res = 1 << in_info->fLiner->fClass->fDivDepthLimit;
	res *= in_segs;
	res = (join_vtx+res+join_vtx)*4; /* (head+tess+tail)*(pos + normal) */

	return res;
}

/*
 * almost miter line, but not compute miter.
 * curve normal can approximated with ortho of edge direction.
 */
static slim_int
PathTess_CurveSegment(TPathTessInfo* in_info, TFXPTuple* in_p)
{

	if (SLIM_EAGLE_PASSTESS_CURVE_STATE_BEGIN == in_info->fCurveState) {
		slim_int  err;

		err = PathTess_Line(in_info, &(in_p->fX), &(in_p->fY), slim_false);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		in_info->fCurveState = SLIM_EAGLE_PASSTESS_CURVE_STATE_APPENDING;
		return SLIM_E_OK;
	} else {
		TFXPCodeBuilder*     builder;
		TFXPCodeParamAppend* append;
		slim_fxp* buf;

		SLIM_ASSERT(SLIM_EAGLE_PASSTESS_CURVE_STATE_APPENDING == in_info->fCurveState);

		if (TFXPTuple_Equals(&(in_info->fLast), in_p)) {
			/* keep fLastNormal as is */
			goto finish; /* skip to add same vert */
		}

		builder = in_info->fVertBuilder;
		append  = &(in_info->fVertAppend);

		/* compute normal for bevel */
		if (in_info->fLiner->fNeedNormal) {
			TFXPTuple_SetEdgeNormal(&(in_info->fLastNormal), &(in_info->fLast), (TFXPTuple*)in_p);
		} else {
			in_info->fLastNormal = cSlim_fxp_tuple_invalid;
		}

		TFXPCodeBuilder_AllocParams(builder, append, 2*SLIM_FXP_SIZEOF(TFXPTuple), &buf);
		((TFXPTuple*)buf)[0] = in_info->fLastNormal;
		((TFXPTuple*)buf)[1] = *in_p;
	finish:
		in_info->fLast = *((TFXPTuple*)in_p);
		return SLIM_E_OK;
	}
}

static slim_int
PathTess_CurveSegmentStart(TPathTessInfo* in_info, slim_int in_segs)
{
	slim_int ok;
	in_info->fCurveState = SLIM_EAGLE_PASSTESS_CURVE_STATE_BEGIN;

	ok = TFXPCodeBuilder_StartAppend(in_info->fVertBuilder, &(in_info->fVertAppend), PathTess_CurveReserve(in_info, in_segs));
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM; /* TODO: handle error */
	}

	return SLIM_E_OK;
}

static slim_int
PathTess_CurveSegmentEndEmpty(TPathTessInfo* in_info)
{
	TFXPCodeBuilder_EndAppend(in_info->fVertBuilder, &(in_info->fVertAppend));
	return SLIM_E_OK;
}

static slim_int
PathTess_CurveSegmentEnd(TPathTessInfo* in_info, TFXPTuple* in_p, slim_int in_len)
{
	slim_int err;

	SLIM_ASSERT(SLIM_EAGLE_PASSTESS_CURVE_STATE_DONE != in_info->fCurveState);
	SLIM_ASSERT(in_len == 3 || in_len == 4);

	/* reach last vertex */
	err = PathTess_CurveSegment(in_info, &in_p[in_len-1]);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	TFXPCodeBuilder_EndAppend(in_info->fVertBuilder, &(in_info->fVertAppend));

	in_info->fCurveState  = SLIM_EAGLE_PASSTESS_CURVE_STATE_DONE;
	in_info->fCurrent     = in_info->fLast;
	in_info->fLastCPIndex = in_info->fNumCommand;
	in_info->fLastCP      = in_p[in_len-2];

	return SLIM_E_OK;
}

enum {
	SLIM_DRAW_PATH_TESS_LINE_XY,
	SLIM_DRAW_PATH_TESS_LINE_X,
	SLIM_DRAW_PATH_TESS_LINE_Y,
	SLIM_DRAW_PATH_TESS_LINES
};

static slim_int
PathTess_LineReserve(TPathTessInfo* in_info, slim_int in_len, slim_int in_type)
{
	slim_int join_vtx, res, llen;

	switch (in_info->fSpec->fJoin) {
	case SLIM_EAGLE_STROKE_JOIN_MITER:
	case SLIM_EAGLE_STROKE_JOIN_BEVEL:
		join_vtx = 1;
		break;
	case SLIM_EAGLE_STROKE_JOIN_ROUND:
		join_vtx = 1 << in_info->fLiner->fClass->fDivDepthLimit;
		break;
	default:
		SLIM_ASSERT(slim_false);
		join_vtx = 1;
		break;
	}

	switch (in_type) {
	case SLIM_DRAW_PATH_TESS_LINE_X:
		llen = in_len;
		break;
	case SLIM_DRAW_PATH_TESS_LINE_Y:
		llen = in_len;
		break;
	case SLIM_DRAW_PATH_TESS_LINE_XY:
		llen = in_len/2;
		break;
	default:
		SLIM_ASSERT(slim_false);
		llen = 0;
		break;
	}

	res  = (join_vtx+llen+join_vtx)*8; /* (head+tess+tail)*(pos + normal)*2 */
	return res;
}

static slim_int
PathTess_LineToX(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel, slim_int in_type)
{
	slim_int err, i;
	slim_bool ok;

	SLIM_INT_UNINITIALIZE(err);

	SLIM_ASSERT(in_info->fStarting);

	ok = TFXPCodeBuilder_StartAppend(in_info->fVertBuilder, &(in_info->fVertAppend), PathTess_LineReserve(in_info, in_len, in_type));
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}
	/* TODO: state change */

	switch (in_type) {
	case SLIM_DRAW_PATH_TESS_LINE_XY:
		if (in_len%2) {
			SLIM_ASSERT_MSG(slim_false, "M/L Parameters Should Be Paired");
			err = SLIM_E_INVAL;
			goto finish;
		}
		
		for (i=0; i<in_len; i+=2) {
			err = PathTess_Line(in_info, &in_p[i+0], &in_p[i+1], in_rel);
			if (SLIM_E_OK != err) { 
				goto finish;
			}
		}

		break;
	case SLIM_DRAW_PATH_TESS_LINE_X:
		if (in_len < 1) {
			SLIM_ASSERT_MSG(slim_false, "H Require Parameter(s)");
			err = SLIM_E_INVAL;
			goto finish;
		}
		
		for (i=0; i<in_len; ++i) {
			err = PathTess_Line(in_info, &in_p[i], slim_nil, in_rel);
			if (SLIM_E_OK != err) { 
				goto finish;
			}
		}

		break;
	case SLIM_DRAW_PATH_TESS_LINE_Y:
		if (in_len < 1) {
			SLIM_ASSERT_MSG(slim_false, "V Require Parameter(s)");
			err = SLIM_E_INVAL;
			goto finish;
		}
		
		for (i=0; i<in_len; ++i) {
			err = PathTess_Line(in_info, slim_nil, &in_p[i], in_rel);
			if (SLIM_E_OK != err) { 
				goto finish;
			}
		}

		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

 finish:
	TFXPCodeBuilder_EndAppend(in_info->fVertBuilder, &(in_info->fVertAppend));
	/* TODO: state change */

	return err;
}

#define PathTess_LineTo(ck, p, len, rel) PathTess_LineToX((ck), (p), (len), (rel), SLIM_DRAW_PATH_TESS_LINE_XY)
#define PathTess_HLineTo(ck, p, len, rel) PathTess_LineToX((ck), (p), (len), (rel), SLIM_DRAW_PATH_TESS_LINE_X)
#define PathTess_VLineTo(ck, p, len, rel) PathTess_LineToX((ck), (p), (len), (rel), SLIM_DRAW_PATH_TESS_LINE_Y)

static slim_int 
PathTess_NumCapVertices(TPathTessInfo* in_info)
{
	slim_fxp factor, num_vtx_fxp;
	slim_int num_vtx, lim_vtx;

	switch (in_info->fSpec->fCap) {
	case SLIM_EAGLE_STROKE_CAP_BUTT:
		return 1;
	case SLIM_EAGLE_STROKE_CAP_ROUND:
		TFXPTransform_GetMaxAbsMatrixElem(in_info->fLiner->fTransform, &factor);
		SLIM_FXP_MULDIV_SAFE(num_vtx_fxp, in_info->fSpec->fWidth, factor, in_info->fLiner->fClass->fVertDistance);
		num_vtx = SLIM_FXP_INT(num_vtx_fxp);
		num_vtx = SLIM_MAX(num_vtx, 2);

		lim_vtx = 1 << in_info->fLiner->fClass->fDivDepthLimit;

		return SLIM_MIN(num_vtx, lim_vtx);
	case SLIM_EAGLE_STROKE_CAP_SQUARE:
		return 3;
	default:
		SLIM_ASSERT(slim_false);
		return 1;
	}
}

static slim_int
PathTess_Cap(TPathTessInfo* in_info)
{
	slim_int err;
	TFXPCodeBuilder*  builder;
	TFXPTuple nlast, dir, n0, n1, n_dir, spoke;
	TFXPVertex* v;
	slim_int vlen, num_vtx, i;
	slim_fxp angle, angle_div;

	SLIM_ASSERT(in_info->fStarting);

	TFXPTuple_SetNegate(&nlast, &(in_info->fLastNormal));
	builder = in_info->fVertBuilder;

	TFXPCodeBuilder_LockCurrentParams(builder, (slim_fxp**)&v, &vlen);
	TFXPCodeBuilder_UnlockCurrentParams(builder);
	if (vlen <= 2) {
		return SLIM_E_OK; /* empty vert-list does not need to be capped */
	}

	err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLastNormal));
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	switch (in_info->fSpec->fCap) {/* switch by cap */
	case SLIM_EAGLE_STROKE_CAP_BUTT:
		err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLast));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
		err = TFXPCodeBuilder_AppendTuple(builder, &nlast);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		/* rewrite head */
		TFXPCodeBuilder_LockCurrentParams(builder, (slim_fxp**)&v, &vlen);
		SLIM_ASSERT(SLIM_FXP_SIZEOF(TFXPVertex)*2 <= vlen);
		TFXPTuple_SetNegate(&(v[0].fNormal), &(v[1].fNormal));
		TFXPCodeBuilder_UnlockCurrentParams(builder);
		break;
	case SLIM_EAGLE_STROKE_CAP_ROUND:
		TFXPTuple_SetTuple(&n_dir, &(in_info->fLastNormal));
		num_vtx = PathTess_NumCapVertices(in_info);
		SLIM_ASSERT(0 < num_vtx);
		SLIM_FXP_SET_INT(angle_div, 180);
		SLIM_FXP_IDIV(angle_div, angle_div, num_vtx);
		SLIM_FXP_SET(angle, angle_div);

		for (i = 1; i < num_vtx; i++) {
			err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLast));
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}

			TFXPTuple_SetRotate(&spoke, &n_dir, angle);

			err = TFXPCodeBuilder_AppendTuple(builder, &spoke);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}

			SLIM_FXP_ADD(angle, angle, angle_div);
		}

		err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLast));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		err = TFXPCodeBuilder_AppendTuple(builder, &nlast);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		/* rewrite head */
		TFXPCodeBuilder_LockCurrentParams(builder, (slim_fxp**)&v, &vlen);
		SLIM_ASSERT(SLIM_FXP_SIZEOF(TFXPVertex)*(num_vtx + 1) <= vlen);
		SLIM_FXP_NEG(angle_div, angle_div);
		SLIM_FXP_SET(angle, angle_div);
		TFXPTuple_SetNegate(&(v[0].fNormal), &(v[num_vtx].fNormal));
		TFXPTuple_SetTuple(&n_dir, &(v[0].fNormal));
		for (i = 1; i < num_vtx; i++) {
			TFXPTuple_SetRotate(&spoke, &n_dir, angle);
			TFXPTuple_SetTuple(&(v[i].fNormal), &spoke);
			SLIM_FXP_ADD(angle, angle, angle_div);
		}
		TFXPCodeBuilder_UnlockCurrentParams(builder);
		break;
	case SLIM_EAGLE_STROKE_CAP_SQUARE:
		TFXPTuple_SetOrthoCW(&dir, &(in_info->fLastNormal));
		TFXPTuple_SetAdd(&n0, &dir, &(in_info->fLastNormal));
		TFXPTuple_SetAdd(&n1, &dir, &nlast);

		err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLast));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
		err = TFXPCodeBuilder_AppendTuple(builder, &n0);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLast));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
		err = TFXPCodeBuilder_AppendTuple(builder, &n1);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLast));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
		err = TFXPCodeBuilder_AppendTuple(builder, &nlast);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		/* rewrite head */
		TFXPCodeBuilder_LockCurrentParams(builder, (slim_fxp**)&v, &vlen);
		SLIM_ASSERT(SLIM_FXP_SIZEOF(TFXPVertex)*4 <= vlen);
		TFXPTuple_SetOrthoCW(&dir, &(v[3].fNormal));
		TFXPTuple_SetNegate(&(v[0].fNormal), &(v[3].fNormal));
		TFXPTuple_SetAdd(&(v[1].fNormal), &(v[0].fNormal), &dir);
		TFXPTuple_SetAdd(&(v[2].fNormal), &(v[3].fNormal), &dir);
		TFXPCodeBuilder_UnlockCurrentParams(builder);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return SLIM_E_OK;
}

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
/*SLIM_PRIVATE SLIM_ROM TFXPTuple cSlim_EAGLE_Tuple_Zero = {0, 0};*/
#else
SLIM_PRIVATE SLIM_ROM TFXPTuple cSlim_EAGLE_Tuple_Zero = {0, 0};
#endif

static slim_int
PathTess_PrepareCapHead(TPathTessInfo* in_info)
{
	slim_int i, n;
	slim_int err;
	TFXPCodeBuilder* builder;

	SLIM_ASSERT(!in_info->fStarting);
	builder = in_info->fVertBuilder;

	n = PathTess_NumCapVertices(in_info);
	for (i = 0; i < n; ++i) {
		err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fStart));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
		err = TFXPCodeBuilder_AppendTupleInt(builder, 0, 0);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
	}

	return SLIM_E_OK;
}

static slim_bool
PathTess_FindTerm(TPathTessInfo* in_info)
{
	TFXPCodeIterator iter;
	slim_int nparam;
	slim_int found;

	found  = 0;
	nparam = 0;
	TFXPCodeIterator_InitByIter(&iter, in_info->fPathIter);

	while (TFXPCodeIterator_Next(&iter)) {
		nparam += TFXPCodeIterator_ParamLength(&iter);

		switch (TFXPCodeIterator_ItemType(&iter)) {
		case SLIM_FXP_CODE_PATH_Z:
			goto finish;
		case SLIM_FXP_CODE_PATH_M:
			found = (2 <= nparam);
			goto finish;
		default:
			break;
		}

	}

	found = slim_true;

 finish:
	TFXPCodeIterator_Finalize(&iter);
	return found;
}


static slim_int
PathTess_SetupRestart(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	slim_int err;

	SLIM_ASSERT(2 == in_len);

	if (in_info->fStarting) {
		err = PathTess_Cap(in_info);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		in_info->fStarting = slim_false;
	}

	if (in_rel) {
		SLIM_FXP_ADD(in_info->fCurrent.fX, in_info->fCurrent.fX, in_p[0]);
		SLIM_FXP_ADD(in_info->fCurrent.fY, in_info->fCurrent.fY, in_p[1]);
	} else {
		SLIM_FXP_SET(in_info->fCurrent.fX, in_p[0]);
		SLIM_FXP_SET(in_info->fCurrent.fY, in_p[1]);
	}

	in_info->fStart = in_info->fCurrent; /* store subpath start */
	in_info->fLast  = in_info->fStart;
	in_info->fLastNormal = cSlim_fxp_tuple_zero;

	return SLIM_E_OK;
}

static slim_int
PathTess_MoveTo(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	slim_int err;
	TFXPCodeBuilder*  builder;

	if (in_len < 2) {
		SLIM_ASSERT_MSG(slim_false, "Move Require At Least 2 Parameters");
		return SLIM_E_INVAL;
	}

	err = PathTess_SetupRestart(in_info, in_p, 2, in_rel);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	builder = in_info->fVertBuilder;
	err = TFXPCodeBuilder_AppendItem(builder, SLIM_FXP_CODE_VERT, 0);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	if (PathTess_FindTerm(in_info)) {
		err = PathTess_PrepareCapHead(in_info);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
	}

	err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fStart));
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	in_info->fNumSubpath++;
    in_info->fStarting = slim_true;

	if (2 < in_len) {
		return PathTess_LineTo(in_info, in_p+2 , in_len-2, in_rel);
	} else {
		return SLIM_E_OK;
	}

}

static slim_int
PathTess_ClosePath_JoinRound(TPathTessInfo* in_info, TFXPTuple in_n0, TFXPTuple in_n1, slim_int in_index0 ,slim_int in_index1, slim_int in_depth)
{
	TFXPCodeBuilder*  builder;
	TFXPTuple middle;
	slim_int half, err;

	builder = in_info->fVertBuilder;

	SLIM_ASSERT(in_depth >= 0);
	if (in_index0 >= in_index1 - 1) {
		return SLIM_E_OK;
	}

	TFXPTuple_SetAdd(&middle, &in_n0, &in_n1);
	if (TFXPTuple_Equals(&middle, &cSlim_fxp_tuple_zero)) {
		TFXPTuple_SetOrthoCW(&middle, &in_n0);
	}
	TFXPTuple_SetNormalized(&middle, &middle);

	half = (in_index0 + in_index1) / 2;

	err = PathTess_ClosePath_JoinRound(in_info, in_n0, middle, in_index0 ,half, in_depth - 1);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fCurrent));
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}
	err = TFXPCodeBuilder_AppendTuple(builder, &middle);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	err = PathTess_ClosePath_JoinRound(in_info, middle, in_n1, half, in_index1, in_depth - 1);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
PathTess_ClosePath_CloseVerts(TPathTessInfo* in_info)
{
	slim_int err;
	TFXPCodeBuilder*  builder;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TFXPCodeParamAppend* append;
#endif
	TFXPVertex* v;
	slim_int    len, num_vtx;
	TFXPTuple   miter_normal;
	slim_bool   need_close;
	TFXPVertex  last, closer;

	need_close = slim_false;
	builder = in_info->fVertBuilder;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	append  = &(in_info->fVertAppend);
#endif

	TFXPCodeBuilder_LockCurrentParams(builder, (slim_fxp**)&v, &len);
	len /= SLIM_FXP_SIZEOF(TFXPVertex);
	closer = v[0];
	last = v[len-1];

	if (3 > len) {
		/* the length of the shape is zero. */
		TFXPCodeBuilder_UnlockCurrentParams(builder);
		return SLIM_E_OK;
	}

	SLIM_ASSERT(TFXPTuple_Equals(&(v[len-1].fPosition), &(v[0].fPosition)));
	if (in_info->fLiner->fNeedNormal) {
		switch (in_info->fSpec->fJoin) {
		case SLIM_EAGLE_STROKE_JOIN_MITER:
			if (PathTess_HandleMiter(&(v[len-1].fNormal), &(v[0].fNormal), in_info->fSpec->fMiterLimit, &miter_normal)) {
				v[len-1].fNormal = v[0].fNormal = miter_normal;
				break;
			}
			/* else; fall through to case SLIM_EAGLE_STROKE_JOIN_BEVEL */
		case SLIM_EAGLE_STROKE_JOIN_BEVEL:
			need_close = slim_true;
			break;
		case SLIM_EAGLE_STROKE_JOIN_ROUND:
			num_vtx = PathTess_NumJoinRoundVertices(in_info, &(in_info->fLastNormal), &(closer.fNormal));
			SLIM_ASSERT(0 != num_vtx);

			err = PathTess_ClosePath_JoinRound(in_info, last.fNormal, closer.fNormal, len-1, len+num_vtx-1, in_info->fLiner->fClass->fDivDepthLimit);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				TFXPCodeBuilder_UnlockCurrentParams(builder);
				return err;
			}
			need_close = slim_true;
			break;
		default:
			SLIM_ASSERT(slim_false);
			/* miter is the default value */
			if (PathTess_HandleMiter(&(v[len-1].fNormal), &(v[0].fNormal), in_info->fSpec->fMiterLimit, &miter_normal)) {
				v[len-1].fNormal = v[0].fNormal = miter_normal;
			} else {
				need_close = slim_true;
			}
			break;
		}
	} else {
		need_close = slim_true;
	}

	TFXPCodeBuilder_UnlockCurrentParams(builder);

	if (need_close) {
		err = TFXPCodeBuilder_AppendTuple(builder, &(closer.fPosition));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
		err = TFXPCodeBuilder_AppendTuple(builder, &(closer.fNormal));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}
	}

	return SLIM_E_OK;
}

static slim_int
PathTess_ClosePath(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len)
{
	slim_int err;
	TFXPTuple start;
	TFXPCodeBuilder*  builder;

	SLIM_ASSERT(in_info->fStarting);
	builder = in_info->fVertBuilder;

	if (0 < in_len) {
		SLIM_ASSERT_MSG(slim_false, "Close Should Have No Parameter");
		return SLIM_E_INVAL;
	}

	start = in_info->fStart;
	err = PathTess_LineTo(in_info, (slim_fxp*)&start, 2, slim_false);
	if (SLIM_E_OK != err) { return err; }

	/* last normal */
	err = TFXPCodeBuilder_AppendTuple(builder, &(in_info->fLastNormal));
	if (SLIM_E_OK != err) { return err; }

	err = PathTess_ClosePath_CloseVerts(in_info);
	if (SLIM_E_OK != err) { return err; }

    in_info->fStarting   = slim_false;

	return SLIM_E_OK;
}

static void
PathTess_MakeAbsolute(TFXPTuple* in_ref, TFXPTuple* in_p, slim_bool in_rel, TFXPTuple* out_p)
{
	if (in_rel) {
		SLIM_FXP_ADD(out_p->fX, in_ref->fX, in_p->fX); 
		SLIM_FXP_ADD(out_p->fY, in_ref->fY, in_p->fY); 
	} else {
		*out_p = *in_p;
	}
}


#define PathTess_BezierLeaf(info, p, len, out)						\
		{															\
			SLIM_FXP_SET((out)->fX, (p)[(len)-1].fX);				\
			SLIM_FXP_SET((out)->fY, (p)[(len)-1].fY);				\
		}

static void
PathTess_ControlPolygonLength(TPathTessInfo* in_info, TFXPTuple* in_p, slim_int in_len, slim_fxp* out_cplen)
{
	slim_int i, n;
	slim_fxp d;
	slim_fxp cplen;

	SLIM_ASSERT(in_len <= 4);

	n = in_len -1;
	SLIM_FXP_SET_INT(cplen, 0);

	if (in_info->fLiner->fTransform) {
		TFXPTuple t[4];
		TFXPTransform_MapTuplesSafe(in_info->fLiner->fTransform, in_p, t, in_len);
		for (i=0; i<n; ++i) {
			SLIM_FXP_SUB(d, t[i].fY, t[i+1].fY);
			SLIM_FXP_ABS(d, d);
			SLIM_FXP_ADD(cplen, cplen, d);
		}
	} else {
		/* treat as transorm=identity */
		for (i=0; i<n; ++i) {
			SLIM_FXP_SUB(d, in_p[i].fY, in_p[i+1].fY);
			SLIM_FXP_ABS(d, d);
			SLIM_FXP_ADD(cplen, cplen, d);
		}
	}

	SLIM_FXP_SET(*out_cplen, cplen);
}

static slim_int
PathTess_DivDepth(TPathTessInfo* in_info, TFXPTuple* in_p, slim_int in_len)
{
	slim_fxp cplen;
	slim_int d;

	d = 0;
	PathTess_ControlPolygonLength(in_info, in_p, in_len, &cplen);

	while (SLIM_FXP_LE(in_info->fLiner->fClass->fVertDistance, cplen)) {
		d++;
		SLIM_FXP_IDIV(cplen, cplen, 2);
	}

	return SLIM_MIN(d, in_info->fLiner->fClass->fDivDepthLimit);
}

static slim_int
PathTess_CubicBezier(TPathTessInfo* in_info, TFXPTuple* in_p, slim_int in_depth)
{
	TFXPTuple cp[4];
	slim_fxp x, y, s, t; 
	slim_int  err;

	SLIM_ASSERT(0 <= in_depth);

	if (in_depth == 0) {
		TFXPTuple p;
		PathTess_BezierLeaf(in_info, in_p, 4, &p);
		return PathTess_CurveSegment(in_info, &p);
	}/*if*/

	/* first half */
	cp[0] = in_p[0];

	SLIM_FXP_ADD(x, in_p[0].fX, in_p[1].fX); 
	SLIM_FXP_ADD(y, in_p[0].fY, in_p[1].fY); 
	SLIM_FXP_IDIV(x, x, 2);
	SLIM_FXP_IDIV(y, y, 2);
	TFXPTuple_Set(&cp[1], x, y);

	SLIM_FXP_IMUL(x, in_p[1].fX, 2);
	SLIM_FXP_ADD(x, x, in_p[0].fX);
	SLIM_FXP_ADD(x, x, in_p[2].fX);
	SLIM_FXP_IDIV(x, x, 4);
	SLIM_FXP_IMUL(y, in_p[1].fY, 2);
	SLIM_FXP_ADD(y, y, in_p[0].fY);
	SLIM_FXP_ADD(y, y, in_p[2].fY);
	SLIM_FXP_IDIV(y, y, 4);
	TFXPTuple_Set(&cp[2], x, y);

	SLIM_FXP_IMUL(s, in_p[1].fX, 3);
	SLIM_FXP_IMUL(t, in_p[2].fX, 3);
	SLIM_FXP_ADD(x, in_p[0].fX, in_p[3].fX);
	SLIM_FXP_ADD(x, x, s);
	SLIM_FXP_ADD(x, x, t);
	SLIM_FXP_IDIV(x, x, 8);
	SLIM_FXP_IMUL(s, in_p[1].fY, 3);
	SLIM_FXP_IMUL(t, in_p[2].fY, 3);
	SLIM_FXP_ADD(y, in_p[0].fY, in_p[3].fY);
	SLIM_FXP_ADD(y, y, s);
	SLIM_FXP_ADD(y, y, t);
	SLIM_FXP_IDIV(y, y, 8);
	TFXPTuple_Set(&cp[3], x, y);

	err = PathTess_CubicBezier(in_info, cp, in_depth-1);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	/* second half */
	cp[0] = cp[3];

	SLIM_FXP_IMUL(x, in_p[2].fX, 2);
	SLIM_FXP_ADD(x, x, in_p[1].fX);
	SLIM_FXP_ADD(x, x, in_p[3].fX);
	SLIM_FXP_IDIV(x, x, 4);
	SLIM_FXP_IMUL(y, in_p[2].fY, 2);
	SLIM_FXP_ADD(y, y, in_p[1].fY);
	SLIM_FXP_ADD(y, y, in_p[3].fY);
	SLIM_FXP_IDIV(y, y, 4);
	TFXPTuple_Set(&cp[1], x, y);

	SLIM_FXP_ADD(x, in_p[2].fX, in_p[3].fX); 
	SLIM_FXP_ADD(y, in_p[2].fY, in_p[3].fY); 
	SLIM_FXP_IDIV(x, x, 2);
	SLIM_FXP_IDIV(y, y, 2);
	TFXPTuple_Set(&cp[2], x, y);

	cp[3] = in_p[3];

	err = PathTess_CubicBezier(in_info, cp, in_depth-1);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE(); 
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
PathTess_QuadBezier(TPathTessInfo* in_info, TFXPTuple* in_p, slim_int in_depth)
{
	TFXPTuple cp[3];
	slim_int  err;

	SLIM_ASSERT(0 <= in_depth);

	if (in_depth == 0) {
		TFXPTuple p;
		PathTess_BezierLeaf(in_info, in_p, 3, &p);
		return PathTess_CurveSegment(in_info, &p);
	}/*if*/

	cp[0] = in_p[0];
	
	SLIM_FXP_ADD(cp[1].fX, in_p[0].fX, in_p[1].fX);
	SLIM_FXP_IDIV(cp[1].fX, cp[1].fX, 2);
	SLIM_FXP_ADD(cp[1].fY, in_p[0].fY, in_p[1].fY);
	SLIM_FXP_IDIV(cp[1].fY, cp[1].fY, 2);


	SLIM_FXP_IMUL(cp[2].fX, in_p[1].fX, 2);
	SLIM_FXP_ADD(cp[2].fX, cp[2].fX, in_p[0].fX);
	SLIM_FXP_ADD(cp[2].fX, cp[2].fX, in_p[2].fX);
	SLIM_FXP_IDIV(cp[2].fX, cp[2].fX, 4);

	SLIM_FXP_IMUL(cp[2].fY, in_p[1].fY, 2);
	SLIM_FXP_ADD(cp[2].fY, cp[2].fY, in_p[0].fY);
	SLIM_FXP_ADD(cp[2].fY, cp[2].fY, in_p[2].fY);
	SLIM_FXP_IDIV(cp[2].fY, cp[2].fY, 4);

	err = PathTess_QuadBezier(in_info, cp, in_depth-1);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}
	
	cp[0] = cp[2];

	SLIM_FXP_ADD(cp[1].fX, in_p[1].fX, in_p[2].fX);
	SLIM_FXP_IDIV(cp[1].fX, cp[1].fX, 2);
	SLIM_FXP_ADD(cp[1].fY, in_p[1].fY, in_p[2].fY);
	SLIM_FXP_IDIV(cp[1].fY, cp[1].fY, 2);

	cp[2] = in_p[2];

	err = PathTess_QuadBezier(in_info, cp, in_depth-1);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}
	
	return SLIM_E_OK;
}

static slim_int
PathTess_CCurveTo(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	TFXPTuple p[4];
	slim_int  i, n;
	slim_int  err, enderr;

	p[3] = in_info->fCurrent;

	if (in_len%6) {
		SLIM_ASSERT_MSG(slim_false, "C Parameters Should Be Tripled");
		return SLIM_E_INVAL;
	}

	err = PathTess_CurveSegmentStart(in_info, in_len/6);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	n = 0;
	for (i=0; i<in_len; i+=6) {
		p[0] = p[3];
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+0], in_rel, &p[1]);
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+2], in_rel, &p[2]);
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+4], in_rel, &p[3]);

		err = PathTess_CubicBezier(in_info, p, PathTess_DivDepth(in_info, p, 4));
		if (SLIM_E_NOTFOUND ==  err) {
			err = SLIM_E_OK;
			continue;
		} else if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		n++;
		in_info->fCurrent = in_info->fLast;
	}

 finish:
	if (0 < n) {
		enderr = PathTess_CurveSegmentEnd(in_info, p, 4);
	} else {
		enderr = PathTess_CurveSegmentEndEmpty(in_info);
	}

	SLIM_EAGLE_TRACE_IF(enderr != SLIM_E_OK);
	return slim_eagle_compute_ret(err, enderr);
}

static slim_int
PathTess_SCurveTo(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	TFXPTuple p[4];
	slim_int  i, n;
	slim_int  err, enderr;

	if (in_len%4) {
		SLIM_ASSERT_MSG(slim_false, "C Parameters Should Be Tripled");
		return SLIM_E_INVAL;
	}

	if (in_info->fLastCPIndex+1 == in_info->fNumCommand) {
		/* last cp has second cp */
		p[2] = in_info->fLastCP;
	} else {
		p[2] = in_info->fCurrent;
	}

	p[3] = in_info->fCurrent;

	err = PathTess_CurveSegmentStart(in_info, in_len/4);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	n = 0;
	for (i=0; i<in_len; i+=4) {
		p[0] = p[3];
		TFXPTuple_SetMirror(&p[1], &p[0], &p[2]);
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+0], in_rel, &p[2]);
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+2], in_rel, &p[3]);
		err = PathTess_CubicBezier(in_info, p, PathTess_DivDepth(in_info, p, 4));
		if (SLIM_E_NOTFOUND  == err) {
			err = SLIM_E_OK;
			continue;
		} else if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		n++;
		in_info->fCurrent = in_info->fLast;
	}

 finish:
	if (0 < n) {
		enderr = PathTess_CurveSegmentEnd(in_info, p, 4);
	} else {
		enderr = PathTess_CurveSegmentEndEmpty(in_info);
	}

	SLIM_EAGLE_TRACE_IF(enderr != SLIM_E_OK);
	return slim_eagle_compute_ret(err, enderr);
}

static slim_int
PathTess_QCurveTo(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	TFXPTuple p[3];
	slim_int  i, n;
	slim_int  enderr, err;

	p[2] = in_info->fCurrent;

	if (in_len%4) {
		SLIM_ASSERT_MSG(slim_false, "Q Parameters Should Be Tripled");
		return SLIM_E_INVAL;
	}

	err = PathTess_CurveSegmentStart(in_info, in_len/4);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	n = 0;
	for (i=0; i<in_len; i+=4) {
		p[0] = p[2];
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+0], in_rel, &p[1]);
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+2], in_rel, &p[2]);
		err = PathTess_QuadBezier(in_info, p, PathTess_DivDepth(in_info, p, 3));
		if (SLIM_E_NOTFOUND  == err) {
			err = SLIM_E_OK;
			continue;
		} else if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		n++;
		in_info->fCurrent = in_info->fLast;
	}

 finish:
	if (0 < n) {
		enderr = PathTess_CurveSegmentEnd(in_info, p, 3);
	} else {
		enderr = PathTess_CurveSegmentEndEmpty(in_info);
	}

	SLIM_EAGLE_TRACE_IF(enderr != SLIM_E_OK);
	return slim_eagle_compute_ret(err, enderr);
}

static slim_int
PathTess_TCurveTo(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	TFXPTuple p[3];
	slim_int  i, n;
	slim_int  err, enderr;

	if (in_len%2) {
		SLIM_ASSERT_MSG(slim_false, "C Parameters Should Be Tripled");
		return SLIM_E_INVAL;
	}

	if (in_info->fLastCPIndex+1 == in_info->fNumCommand) {
		/* last cp has second cp */
		p[1] = in_info->fLastCP;
	} else {
		p[1] = in_info->fCurrent;
	}

	p[2] = in_info->fCurrent;

	n = 0;
	err = PathTess_CurveSegmentStart(in_info, in_len/2);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	for (i=0; i<in_len; i+=2) {
		p[0] = p[2];
		TFXPTuple_SetMirror(&p[1], &p[0], &p[1]);
		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+0], in_rel, &p[2]);
		err = PathTess_QuadBezier(in_info, p, PathTess_DivDepth(in_info, p, 3));
		if (SLIM_E_NOTFOUND  == err) {
			err = SLIM_E_OK;
			continue;
		} else if (SLIM_E_OK != err) {
			goto finish;
		}
		
		n++;
		in_info->fCurrent = in_info->fLast;
	}

 finish:
	if (0 < n) {
		enderr = PathTess_CurveSegmentEnd(in_info, p, 3);
	} else {
		enderr = PathTess_CurveSegmentEndEmpty(in_info);
	}

	SLIM_EAGLE_TRACE_IF(enderr != SLIM_E_OK);
	return slim_eagle_compute_ret(err, enderr);
}

#define SLIM_DRAW_ARC_LARGE 0x0001
#define SLIM_DRAW_ARC_SWEEP 0x0002

/*
 * 141 in fxp = 0.552 
 * see:
 * http://graphics.stanford.edu/courses/cs248-98-fall/Final/q1.html
 */
SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_fxp_arc_factor = { 141 };

static slim_int
PathTess_Arc(TPathTessInfo* in_info, slim_fxp* in_r, TFXPTuple* in_start, TFXPTuple* in_goal, slim_fxp in_rotate, slim_word in_flag, TFXPTuple* out_p)
{
	TFXPTuple d, ad, r, v;
	slim_bool xy_order;

	TFXPTuple_SetSub(&d, in_goal, in_start);
	
	SLIM_FXP_MAX(r.fX, cSlim_fxp_zero, in_r[0]);
	SLIM_FXP_MAX(r.fY, cSlim_fxp_zero, in_r[1]);
	SLIM_FXP_ABS(ad.fX, d.fX);
	SLIM_FXP_ABS(ad.fY, d.fY);

	if (SLIM_FXP_EQL(ad.fX, r.fX) && SLIM_FXP_EQL(ad.fY, r.fY)) {
		TFXPTuple_SetScaled(&v, &d, cSlim_fxp_arc_factor);
		/* quarter pie */

		if (in_flag & SLIM_DRAW_ARC_LARGE) {
			TFXPTuple goal, start;
			slim_word flag;
			slim_int err;

			err = SLIM_E_OK;

			if (in_flag & SLIM_DRAW_ARC_SWEEP) {
				xy_order = (SLIM_FXP_LEZ(d.fX) != SLIM_FXP_LEZ(d.fY));
			} else{
				xy_order = (SLIM_FXP_LEZ(d.fX) == SLIM_FXP_LEZ(d.fY));
			}

			start = goal = *in_start;
			flag  = in_flag & ~SLIM_DRAW_ARC_LARGE;
			

			/* three-quater pie */
			if (xy_order) {
				/* TODO: impl */
				SLIM_FXP_SUB(goal.fX, goal.fX, d.fX);
				SLIM_FXP_ADD(goal.fY, goal.fY, d.fY);
				err = PathTess_Arc(in_info, in_r, &start, &goal, in_rotate, flag, out_p);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); return err; }

				start = goal;
				SLIM_FXP_ADD(goal.fX, goal.fX, d.fX);
				SLIM_FXP_ADD(goal.fY, goal.fY, d.fY);
				err = PathTess_Arc(in_info, in_r, &start, &goal, in_rotate, flag, out_p);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); return err; }

				start = goal;
				SLIM_FXP_ADD(goal.fX, goal.fX, d.fX);
				SLIM_FXP_SUB(goal.fY, goal.fY, d.fY);
				err = PathTess_Arc(in_info, in_r, &start, &goal, in_rotate, flag, out_p);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); return err; }
			    return SLIM_E_OK;
			} else {
				start = goal;
				SLIM_FXP_ADD(goal.fX, goal.fX, d.fX);
				SLIM_FXP_SUB(goal.fY, goal.fY, d.fY);
				err = PathTess_Arc(in_info, in_r, &start, &goal, in_rotate, flag, out_p);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); return err; }

				start = goal;
				SLIM_FXP_ADD(goal.fX, goal.fX, d.fX);
				SLIM_FXP_ADD(goal.fY, goal.fY, d.fY);
				err = PathTess_Arc(in_info, in_r, &start, &goal, in_rotate, flag, out_p);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); return err; }

				start = goal;
				SLIM_FXP_SUB(goal.fX, goal.fX, d.fX);
				SLIM_FXP_ADD(goal.fY, goal.fY, d.fY);
				err = PathTess_Arc(in_info, in_r, &start, &goal, in_rotate, flag, out_p);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); return err; }
			    return SLIM_E_OK;
			}

		} else {

			if (in_flag & SLIM_DRAW_ARC_SWEEP) {
				xy_order = (SLIM_FXP_GEZ(d.fX) == SLIM_FXP_GEZ(d.fY));
			} else{
				xy_order = (SLIM_FXP_GEZ(d.fX) != SLIM_FXP_GEZ(d.fY));
			}

			if (xy_order) {
				out_p[0] = *in_start;
				out_p[1] = *in_start;
				SLIM_FXP_ADD(out_p[1].fX, out_p[1].fX, v.fX);
				out_p[2] = *in_goal;
				SLIM_FXP_SUB(out_p[2].fY, out_p[2].fY, v.fY);
				out_p[3] = *in_goal;
			} else {
				out_p[0] = *in_start;
				out_p[1] = *in_start;
				SLIM_FXP_ADD(out_p[1].fY, out_p[1].fY, v.fY);
				out_p[2] = *in_goal;
				SLIM_FXP_SUB(out_p[2].fX, out_p[2].fX, v.fX);
				out_p[3] = *in_goal;
			}
		}

		return PathTess_CubicBezier(in_info, out_p, PathTess_DivDepth(in_info, out_p, 4));
	}

	/* TODO: impl generic case */
	return SLIM_E_NOTFOUND;
}

static slim_int
PathTess_ArcTo(TPathTessInfo* in_info, slim_fxp* in_p, slim_int in_len, slim_bool in_rel)
{
	
	TFXPTuple pos, p[4];
	slim_int  i, n;
	slim_int  err, enderr;

	if (in_len%7) {
		SLIM_ASSERT_MSG(slim_false, "Arc Parameters Should Be 7n");
		return SLIM_E_INVAL;
	}

	n = 0;
	err = PathTess_CurveSegmentStart(in_info, (in_len/7)*3); /* 3 = for large arc */
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	for (i=0; i<in_len; i+=7) {
		slim_word flag;

		PathTess_MakeAbsolute(&(in_info->fCurrent), (TFXPTuple*)&in_p[i+5], in_rel, &pos);
		flag = 0;

		if (!SLIM_FXP_EQL(cSlim_fxp_zero, in_p[i+3])) {
			flag |= SLIM_DRAW_ARC_LARGE;
		}

		if (!SLIM_FXP_EQL(cSlim_fxp_zero, in_p[i+4])) {
			flag |= SLIM_DRAW_ARC_SWEEP;
		}

		err = PathTess_Arc(in_info, &in_p[i], &(in_info->fCurrent), &pos, in_p[i+2], flag, p);
		if (SLIM_E_NOTFOUND  == err) {
			err = SLIM_E_OK;
			continue;
		} else if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		n++;
		in_info->fCurrent = in_info->fLast;
	}

 finish:
	if (0 < n) {
		enderr = PathTess_CurveSegmentEnd(in_info, p, 4);
	} else {
		enderr = PathTess_CurveSegmentEndEmpty(in_info);
	}

	SLIM_EAGLE_TRACE_IF(enderr != SLIM_E_OK);
	return slim_eagle_compute_ret(err, enderr);
}

slim_int
TPathLiner_Tesselate(TPathLiner* self, TLineSpecifier* in_spec, TFXPCodeIterator* in_path_iter, TFXPCodeBuilder* in_vert_buider)
{
	slim_int err;
	slim_int i;
	TPathTessInfo info;
	TFXPTuple seg_start;

	err = SLIM_E_OK;

	/* setup info */
	info.fLiner = self;
	info.fSpec = in_spec;
	info.fNumSubpath = 0;
	info.fNumCommand = 0;
	info.fLastCPIndex = -SLIM_INT_MAX;
	info.fVertBuilder  = in_vert_buider;
	info.fPathIter     = in_path_iter;
	info.fStarting = slim_false;
	info.fCurveState = SLIM_EAGLE_PASSTESS_CURVE_STATE_DONE;
	info.fStart      = cSlim_fxp_tuple_zero;
	info.fCurrent    = cSlim_fxp_tuple_zero;
	info.fLastNormal = cSlim_fxp_tuple_zero;

	while (TFXPCodeIterator_Next(in_path_iter)) {
		slim_fxp* p;
		slim_int  len;
		slim_int  type;
		slim_bool rel;
		slim_fxp* curr;

		info.fNumCommand++;

		type = TFXPCodeIterator_ItemType(in_path_iter);
		p    = TFXPCodeIterator_Param(in_path_iter);
		len  = TFXPCodeIterator_ParamLength(in_path_iter);
		rel  = TFXPCodeIterator_IsItemRelative(in_path_iter);

		/*
		 * type other than M need explicit open 
		 * skip explicit open when fSplitEachSegs, 
		 * because it is guaranteed that each ops use "moveto" first and
		 * duplicate "moveto" is not expected .
		 */
		if (SLIM_FXP_CODE_PATH_M != type &&
			!self->fSplitEachSegs &&
			!info.fStarting) {
			err = PathTess_MoveTo(&info, (slim_fxp*)&(info.fStart), 2, slim_false);
			if (SLIM_E_OK != err) {
				return err;
			}

			SLIM_ASSERT(info.fStarting);
		}

		switch (type) {
		case SLIM_FXP_CODE_PATH_M:
			if (self->fSplitEachSegs) {
				err = PathTess_SetupRestart(&info, p, 2, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				/* save real start point: will be lost on tesselation */
				seg_start = info.fStart; 

				p   += 2;
				len -= 2;

				for (i=0; i<len; i+=2) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_LineTo(&info, p+i, 2, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}

			} else {
				err = PathTess_MoveTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_Z:
			if (self->fSplitEachSegs) {
				curr = (slim_fxp*)&info.fCurrent;
				err = PathTess_MoveTo(&info, curr, 2, slim_false);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				err = PathTess_LineTo(&info, (slim_fxp*)&seg_start, 2, slim_false);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			} else {
				err = PathTess_ClosePath(&info, p, len);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_L:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=2) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_LineTo(&info, p+i, 2, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_LineTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_H:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=1) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_HLineTo(&info, p+i, 1, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_HLineTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_V:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=1) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_VLineTo(&info, p+i, 1, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_VLineTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_C:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=6) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_CCurveTo(&info, p+i, 6, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_CCurveTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_S:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=4) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_SCurveTo(&info, p+i, 4, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_SCurveTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_Q:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=4) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_QCurveTo(&info, p+i, 4, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_QCurveTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_T:
			if (self->fSplitEachSegs) {
				for (i=0; i<len; i+=2) {
					curr = (slim_fxp*)&info.fCurrent;
					err = PathTess_MoveTo(&info, curr, 2, slim_false);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
					err = PathTess_TCurveTo(&info, p+i, 2, rel);
					if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
				}
			} else {
				err = PathTess_TCurveTo(&info, p, len, rel);
				if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			}
			break;
		case SLIM_FXP_CODE_PATH_A:
			err = PathTess_ArcTo(&info, p, len, rel);
			if (SLIM_E_OK != err) { SLIM_EAGLE_TRACE(); goto end_loop; }
			break;
		default:
			SLIM_EAGLE_TRACE();
			err = SLIM_E_INVAL;
			break;
		}

	end_loop:
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			break;
		}

	}

	if (info.fStarting && SLIM_E_OK == err) {
		PathTess_Cap(&info);
	}

	return err;
}

slim_fxp
PathLiner_MakeDash_Distance(TFXPVertex* in_v, slim_int in_i, slim_int in_j)
{
	TFXPTuple v;
	slim_fxp len;

	TFXPTuple_SetSub(&v, &(in_v[in_i].fPosition), &(in_v[in_j].fPosition));
	TFXPTuple_LengthSquared(&v, &len);
	SLIM_FXP_SQRT(len, len);

	return len;
}

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
/*SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_fxp_half = { 128 };*/
#else
SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_fxp_half = { 128 };
#endif

static slim_bool
PathLiner_IsDashValid(slim_fxp* in_d, slim_int in_dlen)
{
	slim_fxp len;
	slim_int i;

	SLIM_FXP_SET_INT(len, 0);
	for (i=0; i<in_dlen; ++i) {
		if (SLIM_FXP_LT(in_d[i], cSlim_fxp_zero)) {
			return slim_false;
		}
		SLIM_FXP_ADD(len, len, in_d[i]);
	}

	return SLIM_FXP_LT(cSlim_fxp_zero, len);
}

static void
PathLiner_MakeDash_MidPoint(TFXPVertex* in_v, slim_int in_i, slim_int in_j, slim_fxp in_s, TFXPVertex* out_v, slim_bool in_before)
{
	TFXPVertex vi, vj;
	TFXPTuple dir;
	slim_fxp dist, t;

	SLIM_ASSERT(!TFXPTuple_Equals(&(in_v[in_i].fPosition), &(in_v[in_j].fPosition)));

	dist = PathLiner_MakeDash_Distance(in_v, in_i, in_j);

	if (SLIM_FXP_EQL(dist, cSlim_fxp_zero)) {
		if (in_before) {
			*out_v = in_v[in_i];
		} else {
			*out_v = in_v[in_j];
		}
		return;
	}

	dist.n /= 16;
	in_s.n /= 16;
	
	SLIM_FXP_SUB(t, dist, in_s);
	
	SLIM_FXP_MULDIV_SAFE(vi.fPosition.fX, in_v[in_i].fPosition.fX, t, dist);
	SLIM_FXP_MULDIV_SAFE(vi.fPosition.fY, in_v[in_i].fPosition.fY, t, dist);
	SLIM_FXP_MULDIV_SAFE(vj.fPosition.fX, in_v[in_j].fPosition.fX, in_s, dist);
	SLIM_FXP_MULDIV_SAFE(vj.fPosition.fY, in_v[in_j].fPosition.fY, in_s, dist);

	TFXPTuple_SetEdgeNormal(&dir, &(in_v[in_i].fPosition), &(in_v[in_j].fPosition));
	out_v->fNormal = dir;
	TFXPTuple_SetAdd(&(out_v->fPosition), &(vi.fPosition), &(vj.fPosition));


}

/*
 * foward cursor (index "vi" and progress "mod") and set it to out_*
 * @param in_fwd the distance to forward
 */
slim_int
PathLiner_MakeDash_Forward(TFXPVertex* in_v, slim_int in_v_len, slim_fxp in_fwd, slim_int in_vi, slim_fxp in_imod, slim_int* out_vj, slim_fxp* out_jmod)
{
	slim_int err;
	slim_fxp left, d;
	slim_int i;

	SLIM_STRUCT_UNINITIALIZE(d);

	i    = in_vi;
	left = in_fwd;

	err = SLIM_E_OK;
	SLIM_FXP_ADD(left, left, in_imod);
	for (;;) {

		if (i+1 == in_v_len) {
			i--; /* out_v should guarantee i+1 be safe */
			d    = PathLiner_MakeDash_Distance(in_v, i, i+1);
			left = cSlim_fxp_zero;
			err = SLIM_E_EOF;
			break;
		}

		d = PathLiner_MakeDash_Distance(in_v, i, i+1);
		SLIM_FXP_SUB(left, left, d);
		if (SLIM_FXP_LT(cSlim_fxp_zero, left)) {
			i++;
		} else {
			break;
		}

	}

	*out_vj = i;
	SLIM_FXP_ADD(*out_jmod, d, left);

	return err;
}

static slim_int
TFXPCodeBuilder_AppendVerts(TFXPCodeBuilder* self, TFXPVertex* in_v, slim_int in_vlen)
{
	slim_int i, err;

	err = SLIM_E_OK;
	for (i=0; i<in_vlen; ++i) {
		err = TFXPCodeBuilder_AppendTuple(self, &(in_v[i].fPosition));
		if (SLIM_E_OK != err) {
			break;
		}

		err = TFXPCodeBuilder_AppendTuple(self, &(in_v[i].fNormal));
		if (SLIM_E_OK != err) {
			break;
		}
	}

	return err;
}

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
/*SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_Draw_SimpleDashArray[]
= { { 30*SLIM_FXP_PREC }, { 30*SLIM_FXP_PREC } };*/
#else
SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_Draw_SimpleDashArray[]
= { { 30*SLIM_FXP_PREC }, { 30*SLIM_FXP_PREC } };
#endif


slim_int
PathLiner_MakeDash_VertPrev(TFXPVertex* in_v, slim_int in_vi)
{
	slim_int  i;
	TFXPTuple p;

	i = in_vi;
	p = in_v[in_vi].fPosition;
	while (0 < i &&
		   TFXPTuple_Equals(&p, &(in_v[i].fPosition))) {
		--i;
	}

	return i;
}

/* public API */
void
PathLiner_ZapDuplicate(TFXPVertex** inout_v, slim_int* inout_vlen)
{
	TFXPTuple p;

	p = (*inout_v)[0].fPosition;
	while (1 < (*inout_vlen)&&
		   TFXPTuple_Equals(&((*inout_v)[1].fPosition), &p)) {
		(*inout_v)++;
		(*inout_vlen)--;
	}

	p = (*inout_v)[(*inout_vlen)-1].fPosition;
	while (1 < (*inout_vlen) &&
		   TFXPTuple_Equals(&((*inout_v)[(*inout_vlen)-2].fPosition), &p)) {
		(*inout_vlen)--;
	}

}


static void
PathLiner_MakeDash_OffsetMove(slim_fxp* in_darray, slim_int in_darray_len, slim_fxp in_offset, slim_int* out_index, slim_int* out_count,slim_fxp* out_mod)
{
	slim_int i;
	slim_int loops;
	slim_fxp left;

	SLIM_FXP_ABS(left, in_offset);	
	if (SLIM_FXP_LE(cSlim_fxp_zero, in_offset)) {
		i = 0;
		loops = 0;

		for (;;) {
			if (SLIM_FXP_LE(in_darray[i], left)) {
				SLIM_FXP_SUB(left, left, in_darray[i]);
				i = (i+1)%in_darray_len;
				if (i == 0)
					loops++;
			} else {
				break;
			}
		}

		*out_mod   = left;
		*out_index = i;
		*out_count = i;
		if ((loops%2) && (in_darray_len%2))
			*out_count = i + 1;
	} else {
		i = in_darray_len-1;
		loops = 0;

		for (;;) {
			if (SLIM_FXP_LE(in_darray[i], left)) {
				SLIM_FXP_SUB(left, left, in_darray[i]);
				i = (i-1+in_darray_len)%in_darray_len;
				if (i == 0)
					loops++;
			} else {
				break;
			}
		}

		SLIM_FXP_SUB(*out_mod, in_darray[i], left);
		*out_index = i;
		*out_count = i;
		if (!(loops%2) && (in_darray_len%2))
			*out_count = i + 1;
	
	}

}

static void
TFXPVertex_SetInverse(TFXPVertex* self, TFXPVertex* in_v)
{
	self->fPosition = in_v->fPosition;
	TFXPTuple_SetNegate(&(self->fNormal), &(in_v->fNormal));
}


static slim_int
PathLiner_MakeDash(TFXPVertex* in_v, slim_int in_vlen, slim_fxp* in_darray, slim_int in_darray_len, slim_fxp in_offset, slim_fxp in_width, TFXPCodeBuilder* in_builder)
{
	slim_int err;
	slim_int vi, vj, di, dcount;
	slim_fxp omod, imod, jmod, fwd;
	TFXPVertex* v;
	slim_int vlen, zapped_start, zapped_end;
	slim_bool closed;

	SLIM_FXP_SET_INT(imod, 0);

	closed = TFXPVertex_Equals(&in_v[0], &in_v[in_vlen-1]);
	vi     = 0;
	v      = in_v;
	vlen   = in_vlen;

	PathLiner_ZapDuplicate(&v, &vlen);
	if (vlen < 2) {
		/* require at least 2 verts to make shape outline */
		return SLIM_E_OK;
	}

	zapped_start = v - in_v;
	zapped_end   = (in_v + in_vlen) - (v + vlen);

	PathLiner_MakeDash_OffsetMove(in_darray, in_darray_len, in_offset, &di, &dcount, &omod);

	while (vi<vlen) {
		slim_bool has_inter, eof;
		TFXPVertex hv, tv, inv;
		TFXPTuple normal;


		eof  = slim_false;
		SLIM_FXP_SUB(fwd, in_darray[di], omod);
		SLIM_FXP_SET_INT(omod, 0); /* offset is affected only once */
		err = PathLiner_MakeDash_Forward(v, vlen, fwd, vi, imod, &vj, &jmod);
		if (SLIM_E_EOF == err) {
			eof = slim_true;
		} else if (SLIM_E_OK != err) {
			break;
		}

		dcount++;
		if (!(dcount%2)) {
			goto finish_append;
		}

		SLIM_ASSERT(0 <= vi);
		SLIM_ASSERT(vi + 1 < vlen);
		SLIM_ASSERT(0 <= vj);
		SLIM_ASSERT(vj + 1 < vlen);
		
		PathLiner_MakeDash_MidPoint(v, vi, vi+1, imod, &hv, slim_true);
		PathLiner_MakeDash_MidPoint(v, vj, vj+1, jmod, &tv, slim_false);

		/* eat same position verts */
		while(vi < vj &&
			  TFXPTuple_Equals(&hv.fPosition, &v[vi+1].fPosition)) {
			hv = v[vi+1];
			vi++;
		}

		if (TFXPTuple_Equals(&(hv.fPosition), &(tv.fPosition))) {
			goto finish_append;
		}

		has_inter = vi < vj;
		err = TFXPCodeBuilder_AppendItem(in_builder, SLIM_FXP_CODE_VERT, 0);

		if (!has_inter) {
			/* straight segment should have same normal */
			TFXPTuple_SetEdgeNormal(&normal, &(hv.fPosition), &(tv.fPosition));
			hv.fNormal = tv.fNormal = normal;
		}

		if (zapped_start && !closed) {
			/* handle head cap */
			err = TFXPCodeBuilder_AppendVerts(in_builder, in_v, zapped_start);
			err = TFXPCodeBuilder_AppendVerts(in_builder, &hv, 1);
		} else {
			TFXPVertex_SetInverse(&inv, &hv);
			err = TFXPCodeBuilder_AppendVerts(in_builder, &inv, 1);
			err = TFXPCodeBuilder_AppendVerts(in_builder, &hv, 1);
		}

		if (has_inter) {
			err = TFXPCodeBuilder_AppendVerts(in_builder, v+vi+1, vj-vi);
		}

		if (eof && !closed) {
			/* handle tail cap */
			SLIM_ASSERT(zapped_end);
			err = TFXPCodeBuilder_AppendVerts(in_builder, &tv, 1);
			err = TFXPCodeBuilder_AppendVerts(in_builder, v + vlen, zapped_end);
		} else {
			TFXPVertex_SetInverse(&inv, &tv);
			err = TFXPCodeBuilder_AppendVerts(in_builder, &tv, 1);
			err = TFXPCodeBuilder_AppendVerts(in_builder, &inv, 1); 
		}

	finish_append:
		zapped_start = 0; /* zapped_start can be non-zero only at first loop */
		vi = vj;
		imod = jmod;
		di = (di+1)%in_darray_len;

		if (eof) {
			break;
		}
	}

	return SLIM_E_OK;
}

static slim_int
TPathLiner_FillPolygonize(TPathLiner* self, TFXPCodeIterator* in_vert_iter, TFXPCodeBuilder* in_poly_builder)
{
	slim_int err;
	
	while (TFXPCodeIterator_Next(in_vert_iter)) {
		TFXPVertex* v;
		slim_int    vlen;
		TFXPTuple*  phead;
		slim_int    plen;
		slim_int    i, num_skip;

		SLIM_ASSERT(SLIM_FXP_CODE_VERT == TFXPCodeIterator_ItemType(in_vert_iter));
		
		v    = (TFXPVertex*)TFXPCodeIterator_Param(in_vert_iter);
		vlen = TFXPCodeIterator_ParamLength(in_vert_iter)/4;
		if (vlen < 3) {/* less than 3 verts can't make face */
			continue;
		}

		err = TFXPCodeBuilder_AppendItem(in_poly_builder, SLIM_FXP_CODE_PATH_L, 0);			
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		err = TFXPCodeBuilder_AppendEmptyParams(in_poly_builder, vlen*SLIM_FXP_SIZEOF(TFXPTuple));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		TFXPCodeBuilder_LockCurrentParams(in_poly_builder, (slim_fxp**)&phead, &plen);
		SLIM_ASSERT(vlen == plen/SLIM_FXP_SIZEOF(TFXPTuple));
		num_skip = 0;
		for (i=0; i<vlen; ++i) {

			if (0 < i && TFXPTuple_Equals(&(v[i-1].fPosition), &(v[i+0].fPosition))) {
				num_skip++;
				continue;
			}

			SLIM_ASSERT(0 <= i-num_skip);					
			phead[i-num_skip] = v[i].fPosition;
		}

		TFXPCodeBuilder_UnlockCurrentParams(in_poly_builder);

		if (0 < num_skip) {
			TFXPCodeBuilder_RemoveParams(in_poly_builder, num_skip*2);
		}

		if (!TFXPTuple_Equals(&(v[0].fPosition), &(v[vlen-1].fPosition))) {
			/* close terminal */
			err = TFXPCodeBuilder_AppendTuple(in_poly_builder, &(v[0].fPosition));
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}
		}


	}

	return SLIM_E_OK;
}

static slim_int
TPathLiner_StrokePolygonize(TPathLiner *self, TFXPCodeIterator *in_vert_iter, TFXPCodeBuilder *in_poly_builder, TLineSpecifier *in_spec)
{
	slim_int   err;

	err = SLIM_E_OK;
	while (TFXPCodeIterator_Next(in_vert_iter)) {
		TFXPVertex *v, *w;
		slim_int    vlen, wlen;
		TFXPTuple  *phead;
		slim_int    len0, len1;
		slim_int    i;
		slim_fxp    width;
		slim_bool   closed;

		SLIM_ASSERT(SLIM_FXP_CODE_VERT == TFXPCodeIterator_ItemType(in_vert_iter));

		SLIM_FXP_IDIV(width, in_spec->fWidth, 2);
		v     = (TFXPVertex*)TFXPCodeIterator_Param(in_vert_iter);
		vlen  = TFXPCodeIterator_ParamLength(in_vert_iter)/SLIM_FXP_SIZEOF(TFXPVertex);
		if (vlen < 2) {/* less than 2 verts can't make segment */
			return SLIM_E_OK;
		}

		closed = TFXPVertex_Equals(&v[0], &v[vlen-1]);

		err = TFXPCodeBuilder_AppendItem(in_poly_builder, SLIM_FXP_CODE_PATH_L, 0);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		w    = v;
		wlen = vlen;
		if (!closed) {
			while (1 < wlen &&  TFXPTuple_Equals(&(w[0].fPosition), &(w[1].fPosition))) {
				/* skip offset */
				w++; 
				wlen--;
			}
		}

		/*
		 * make edge side 0
		 */
		err = TFXPCodeBuilder_AppendEmptyParams(in_poly_builder, wlen*SLIM_FXP_SIZEOF(TFXPTuple));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		TFXPCodeBuilder_LockCurrentParams(in_poly_builder, (slim_fxp**)&phead, &len0);
		for (i=0; i<wlen; ++i) {
			TFXPTuple n, p;
			TFXPTuple_SetScaled(&n, &(w[i].fNormal), width);
			TFXPTuple_SetAdd(&p,&(w[i].fPosition), &n);
			phead[i] = p;
		}
		TFXPCodeBuilder_UnlockCurrentParams(in_poly_builder);

		/*
		 * make edge side 1
		 */

		w    = v;
		wlen = vlen;
		if (closed) {
			err = TFXPCodeBuilder_AppendItem(in_poly_builder, SLIM_FXP_CODE_PATH_L, 0);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}
		} else {
			while (1 < wlen && 
				TFXPTuple_Equals(&(w[wlen-1].fPosition), &(w[wlen-2].fPosition))) {
				/* skip offset */
				wlen--;
			}
		}

		err = TFXPCodeBuilder_AppendEmptyParams(in_poly_builder, wlen*SLIM_FXP_SIZEOF(TFXPTuple));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		TFXPCodeBuilder_LockCurrentParams(in_poly_builder, (slim_fxp**)&phead, &len1);
		if (!closed) {
			phead += (len0/SLIM_FXP_SIZEOF(TFXPTuple));
		}

		for (i=0; i<wlen; ++i) {
			slim_int pi;
			TFXPTuple n, p;

			pi = wlen-i-1;
			TFXPTuple_SetScaled(&n, &(w[pi].fNormal), width);
			TFXPTuple_SetSub(&p, &(w[pi].fPosition), &n);
			phead[i] = p;
		}
		TFXPCodeBuilder_UnlockCurrentParams(in_poly_builder);
	}

	return SLIM_E_OK;
}

static slim_int
TPathLiner_TransformPolygons(TPathLiner* self, TFXPCodeIterator* in_iter, TFXPCodeBuilder* in_builder)
{
	slim_int err;

	err = SLIM_E_OK;
	while (TFXPCodeIterator_Next(in_iter)) {
		slim_int   len0, len1;
		TFXPTuple *p0, *p1;

		len0 = TFXPCodeIterator_ParamLength(in_iter);
		p0   = (TFXPTuple*)TFXPCodeIterator_Param(in_iter);
		SLIM_ASSERT(0 == len0%SLIM_FXP_SIZEOF(TFXPTuple));
		if (0 == len0) { continue; }

		err = TFXPCodeBuilder_AppendItem(in_builder, SLIM_FXP_CODE_PATH_L, 0);
		if (SLIM_E_OK != err) { goto finish; }
		err = TFXPCodeBuilder_AppendEmptyParams(in_builder, len0);
		if (SLIM_E_OK != err) {	goto finish; }

		TFXPCodeBuilder_LockCurrentParams(in_builder, (slim_fxp**)&p1, &len1);
		SLIM_ASSERT(len0 == len1);
		TFXPTransform_MapTuples(self->fTransform, p0, p1, len0/SLIM_FXP_SIZEOF(TFXPTuple));
		TFXPCodeBuilder_UnlockCurrentParams(in_builder);
	}
 finish:
	SLIM_EAGLE_TRACE_IF(SLIM_E_OK != err);
	return err;
}

static slim_int
TPathLiner_TransformBoundingBox(TPathLiner* self, TFXPCodeIterator* in_iter, TFXPCodeBuilder* in_builder, TFXPTransform *in_tm)
{
	slim_int err;

	err = SLIM_E_OK;
	while (TFXPCodeIterator_Next(in_iter)) {
		slim_int   len0, len1;
		TFXPTuple *p0, *p1;

		len0 = TFXPCodeIterator_ParamLength(in_iter);
		p0   = (TFXPTuple*)TFXPCodeIterator_Param(in_iter);
		SLIM_ASSERT(0 == len0%SLIM_FXP_SIZEOF(TFXPTuple));
		if (0 == len0) { continue; }

		err = TFXPCodeBuilder_AppendItem(in_builder, SLIM_FXP_CODE_PATH_L, 0);
		if (SLIM_E_OK != err) { goto finish; }
		err = TFXPCodeBuilder_AppendEmptyParams(in_builder, len0);
		if (SLIM_E_OK != err) { goto finish; }

		TFXPCodeBuilder_LockCurrentParams(in_builder, (slim_fxp**)&p1, &len1);
		SLIM_ASSERT(len0 == len1);
		TFXPTransform_MapTuples(in_tm, p0, p1, len0/SLIM_FXP_SIZEOF(TFXPTuple));
		TFXPCodeBuilder_UnlockCurrentParams(in_builder);
	}
 finish:
	SLIM_EAGLE_TRACE_IF(SLIM_E_OK != err);
	return err;
}

/* public API */
slim_bool
PathLiner_Initialize(TPathLinerClass* in_cls, slim_int in_depth_limit, slim_fxp in_vert_distance)
{
	in_cls->fDivDepthLimit = in_depth_limit;
	in_cls->fVertDistance  = in_vert_distance;
#ifdef SLIM_CONFIG_DEBUG
	slim_memset(&(in_cls->fDebugStatus), 0, sizeof(TPathLinerClass_Status));
#endif
	return slim_true;
}

/* public API */
void
PathLiner_Finalize(TPathLinerClass* in_cls)
{
}

slim_bool
TPathLiner_Initialize(TPathLinerClass* in_cls, TPathLiner* self, TFXPTransform* in_tm, slim_bool in_split_segs, slim_bool in_need_normal)
{
	self->fClass = in_cls;
	self->fTransform = in_tm;
	self->fSplitEachSegs = in_split_segs;
	self->fNeedNormal = in_need_normal;
	return slim_true;
}

void
TPathLiner_Finalize(TPathLiner* self)
{
}

static slim_int
TPathLiner_Translate_MakeDash(TPathLiner* self, TLineSpecifier* in_spec, TPathLinerStream* in_strm)
{
	slim_int err;
	slim_bool ok;
	TFXPCodeClass dcls;
	TFXPCode      d;
	TFXPCodeIterator v_iter;
	TFXPCodeBuilder  d_builder;

	ok = FXPCode_Initialize(&dcls);
	if (!ok)
		return SLIM_E_NOMEM;
	TFXPCodeIterator_Initialize(&v_iter, in_strm->fVertClass, in_strm->fFillVerts);
	TFXPCodeBuilder_Initialize(&d_builder, &dcls, &d);

	while (TFXPCodeIterator_Next(&v_iter)) {
		TFXPVertex* vhead;
		slim_int    vlen;
		vhead = (TFXPVertex*)TFXPCodeIterator_Param(&v_iter);
		vlen  = TFXPCodeIterator_ParamLength(&v_iter)/SLIM_FXP_SIZEOF(TFXPVertex);

		err = PathLiner_MakeDash(vhead, vlen,
								  (slim_fxp*)in_spec->fDash, in_spec->fDashLen,
								  in_spec->fDashOffset, in_spec->fWidth, &d_builder);
	}
	TFXPCodeBuilder_Finalize(&d_builder);
	TFXPCodeIterator_Finalize(&v_iter);

	err = FXPCode_Copy(&dcls, &d, in_strm->fVertClass, in_strm->fStrkVerts, slim_true);
	FXPCode_Finalize(&dcls);

	SLIM_EAGLE_TRACE_IF(err != SLIM_E_OK);
	return err;

}

slim_int 
TPathLiner_Translate(TPathLiner* self, TLineSpecifier* in_spec, TPathLinerStream* in_strm)
{
	slim_int err;
	TFXPCodeIterator iter;
	TFXPCodeBuilder  builder;
	
	TRect_SetXYWH(&(in_strm->fFillLocalBound), 0,0,0,0);
	TRect_SetXYWH(&(in_strm->fStrkLocalBound), 0,0,0,0);
	TRect_SetXYWH(&(in_strm->fFillScreenBound), 0,0,0,0);
	TRect_SetXYWH(&(in_strm->fStrkScreenBound), 0,0,0,0);

	/*
	 * 1st phase: make vertex array 
	 */
	if (in_strm->fPath) {
		TFXPCodeIterator_Initialize(&iter, in_strm->fPathClass, in_strm->fPath);
		TFXPCodeBuilder_Initialize(&builder, in_strm->fVertClass, in_strm->fFillVerts);

		err = TPathLiner_Tesselate(self, in_spec, &iter, &builder);

		TFXPCodeBuilder_Finalize(&builder);
		TFXPCodeIterator_Finalize(&iter);

		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

		if (!in_strm->fStrkVerts) {
			goto finish_tess;
		}

		if (!in_spec->fDash || 
			!PathLiner_IsDashValid(in_spec->fDash, in_spec->fDashLen)) {
			*(in_strm->fStrkVerts) = *(in_strm->fFillVerts);
			goto finish_tess;
		}


		err = TPathLiner_Translate_MakeDash(self, in_spec, in_strm);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			return err;
		}

	}
 finish_tess:


	switch (0) {
	default:
		/* 2nd phase : vertex -> polygon */
		if (in_strm->fFill) {
			TFXPCodeIterator_Initialize(&iter, in_strm->fVertClass, in_strm->fFillVerts);
			TFXPCodeBuilder_Initialize(&builder, in_strm->fPolyClass, in_strm->fFill);

			err = TPathLiner_FillPolygonize(self,  &iter, &builder);

			TFXPCodeBuilder_Finalize(&builder);
			TFXPCodeIterator_Finalize(&iter);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}
			
			EAGLEDraw_TRect_IncludePolygons(in_strm->fPolyClass, in_strm->fFill, &(in_strm->fFillLocalBound));
		}

		if (in_strm->fStrk) {
			TFXPCodeIterator_Initialize(&iter, in_strm->fVertClass, in_strm->fStrkVerts);
			TFXPCodeBuilder_Initialize(&builder, in_strm->fPolyClass, in_strm->fStrk);

			err = TPathLiner_StrokePolygonize(self,  &iter, &builder, in_spec);

			TFXPCodeBuilder_Finalize(&builder);
			TFXPCodeIterator_Finalize(&iter);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}

			EAGLEDraw_TRect_IncludePolygons(in_strm->fPolyClass, in_strm->fStrk, &(in_strm->fStrkLocalBound));
		}

		/* 3rd phase : polygon -> polygon */
		if (in_strm->fTrFill) {
			/* TODO: skip if overflow may come */

			TFXPCodeIterator_Initialize(&iter, in_strm->fPolyClass, in_strm->fFill);
			TFXPCodeBuilder_Initialize(&builder, in_strm->fTrPolyClass, in_strm->fTrFill);

			err = TPathLiner_TransformPolygons(self, &iter, &builder);

			TFXPCodeBuilder_Finalize(&builder);
			TFXPCodeIterator_Finalize(&iter);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}
			
			EAGLEDraw_TRect_IncludePolygons(in_strm->fTrPolyClass, in_strm->fTrFill, &(in_strm->fFillScreenBound));
		}

		if (in_strm->fTrStrk) {
			/* TODO: skip if overflow may come */

			TFXPCodeIterator_Initialize(&iter, in_strm->fPolyClass, in_strm->fStrk);
			TFXPCodeBuilder_Initialize(&builder, in_strm->fTrPolyClass, in_strm->fTrStrk);

			err = TPathLiner_TransformPolygons(self, &iter, &builder);

			TFXPCodeBuilder_Finalize(&builder);
			TFXPCodeIterator_Finalize(&iter);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				return err;
			}

			EAGLEDraw_TRect_IncludePolygons(in_strm->fTrPolyClass, in_strm->fTrStrk, &(in_strm->fStrkScreenBound));
		}
		break;
	}
	return SLIM_E_OK;	
}

/*
 * TEAGLEDraw implementation
 */
#define      SLIM_EAGLE_DRAW_DEPTH_LIMIT (6)
SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_eagle_draw_vert_dist = { SLIM_FXP_PREC*2 };

slim_bool
EAGLEDraw_Initialize(TEAGLEDrawClass* in_cls)
{
	slim_bool ok;

	in_cls->fPixelMapClasses = slim_nil;

	in_cls->fAllocator = slim_memory_alloc(sizeof(TTree));
	if (!in_cls->fAllocator) {
		SLIM_EAGLE_TRACE();
		return slim_false;
	}
	ok = TTree_Initialize(in_cls->fAllocator);
	if (!ok) {
		slim_memory_free(in_cls->fAllocator);
		in_cls->fAllocator = slim_nil;
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	ok = Painter_Initialize(&(in_cls->fPainterClass), in_cls->fAllocator);
	if (!ok) {
		TTree_Finalize(in_cls->fAllocator);
		slim_memory_free(in_cls->fAllocator);
		in_cls->fAllocator = slim_nil;
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	ok = PathLiner_Initialize(&(in_cls->fLinerClass), SLIM_EAGLE_DRAW_DEPTH_LIMIT, cSlim_eagle_draw_vert_dist);
	if (!ok) {
		Painter_Finalize(&(in_cls->fPainterClass));
		TTree_Finalize(in_cls->fAllocator);
		slim_memory_free(in_cls->fAllocator);
		in_cls->fAllocator = slim_nil;
		SLIM_EAGLE_TRACE();
		return slim_false;
	}

	return slim_true;	
}

void
EAGLEDraw_Finalize(TEAGLEDrawClass* in_cls)
{
	SLIM_ASSERT(in_cls->fAllocator);

	PathLiner_Finalize(&(in_cls->fLinerClass));
	Painter_Finalize(&(in_cls->fPainterClass));
	if (in_cls->fAllocator) {
		TTree_Finalize(in_cls->fAllocator);
		slim_memory_free(in_cls->fAllocator);
		in_cls->fAllocator = slim_nil;
	}
}

void
EAGLEDraw_SetPixelMapClasses(TEAGLEDrawClass* in_cls, TWWWPixelMapClassPool* in_clses)
{
	in_cls->fPixelMapClasses = in_clses;
	Painter_SetPixelMapClasses(&(in_cls->fPainterClass), in_clses);
}

void
EAGLEDraw_SetTextDraw(TEAGLEDrawClass* in_cls, TEAGLETextDraw* in_draw)
{
	in_cls->fTextDraw = in_draw;
}

void
EAGLEDraw_ClearGradientTable(TEAGLEDrawClass* in_cls)
{
	Painter_ClearGradientTable(&(in_cls->fPainterClass));
}

SLIM_PRIVATE SLIM_ROM 
TLineSpecifier cSlim_Draw_EmptyLineSpecifier =
{
	{ 1*SLIM_FXP_PREC }, /* width */
	{ 4*SLIM_FXP_PREC }, /* miter-limit */
	SLIM_EAGLE_STROKE_JOIN_MITER,
	SLIM_EAGLE_STROKE_CAP_BUTT,
	slim_nil,
	0, /* dash-array-len */
	{ 0*SLIM_FXP_PREC } /* dash-offset */
};

/* public API */
slim_int
PathLiner_MakePathVerts(TPathLinerClass* in_cls, TFXPCodeClass* in_pcls, TFXPCode* in_path, slim_bool in_split, TFXPCodeClass* out_vcls, TFXPCode* out_verts)
{
	slim_bool ok;
	slim_int  err;
	TPathLiner liner;
	TPathLinerStream strm;

	ok = FXPCode_Initialize(out_vcls);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	strm.fPathClass = in_pcls;
	strm.fPath      = in_path;
	strm.fVertClass = out_vcls;
	strm.fFillVerts = out_verts;
	strm.fStrkVerts = slim_nil;
	strm.fPolyClass = slim_nil;
	strm.fFill = slim_nil;
	strm.fStrk = slim_nil;
	strm.fTrPolyClass = slim_nil;
	strm.fTrFill = slim_nil;
	strm.fTrStrk = slim_nil;

	TPathLiner_Initialize(in_cls, &liner, slim_nil, in_split, slim_true);
	err = TPathLiner_Translate(&liner, (TLineSpecifier*)&cSlim_Draw_EmptyLineSpecifier, &strm);
	TPathLiner_Finalize(&liner);

	return err;
}

/* public API */
void
PathLiner_DeletePathVerts(TPathLinerClass* in_cls, TFXPCodeClass* in_vcls, TFXPCode* in_verts)
{
	FXPCode_Finalize(in_vcls);
}


slim_bool
TEAGLEDraw_Initialize(TEAGLEDrawClass* in_cls, TEAGLEDraw* self)
{
	slim_memset(self, 0, sizeof(TEAGLEDraw));
	self->fClass = in_cls;
	self->fPaintSpecStrk.uBase.fWindMask = SLIM_DRAW_WINDMASK_NONZERO;
	return slim_true;
}

void
TEAGLEDraw_Finalize(TEAGLEDraw* self)
{
}

/* utility */
void 
EAGLEDraw_TRect_IncludeTuples(TFXPTuple* in_t, slim_int in_len, TRect* out_rect)
{
	slim_int i;
	slim_fxp min_x, min_y, max_x, max_y;

	if (0 == in_len) {
		TRect_SetXYWH(out_rect, 0,0,0,0);
	}

	SLIM_ASSERT(0 < in_len);

	min_x = max_x = in_t[0].fX;
	min_y = max_y = in_t[0].fY;

	for (i=1; i<in_len; ++i) {
		if (SLIM_FXP_LT(in_t[i].fX, min_x))
			SLIM_FXP_SET(min_x, in_t[i].fX);
		else if (SLIM_FXP_LT(max_x, in_t[i].fX))
			SLIM_FXP_SET(max_x, in_t[i].fX);
		if (SLIM_FXP_LT(in_t[i].fY, min_y))
			SLIM_FXP_SET(min_y, in_t[i].fY);
		else if (SLIM_FXP_LT(max_y, in_t[i].fY))
			SLIM_FXP_SET(max_y, in_t[i].fY);
	}

	SLIM_ASSERT(SLIM_FXP_LE(min_x, max_x));
	SLIM_ASSERT(SLIM_FXP_LE(min_y, max_y));

	TRect_SetXYXY(out_rect, SLIM_FXP_IFLOOR(min_x), SLIM_FXP_IFLOOR(min_y), SLIM_FXP_ICEIL(max_x), SLIM_FXP_ICEIL(max_y));
}

slim_bool
EAGLEDraw_TRect_IsSafeRange(TRect* in_rect, TFXPTransform* in_trfm)
{
	slim_fxp src_max, tr_max;
	slim_fxp val;

	SLIM_FXP_SET_INT(src_max, 0);
	SLIM_FXP_SET_INT(val, in_rect->fX);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(src_max, src_max, val);
	SLIM_FXP_SET_INT(val, in_rect->fX + in_rect->fWidth);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(src_max, src_max, val);
	SLIM_FXP_SET_INT(val, in_rect->fY);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(src_max, src_max, val);
	SLIM_FXP_SET_INT(val, in_rect->fY + in_rect->fHeight);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(src_max, src_max, val);

	SLIM_FXP_SET_INT(tr_max, 0);
	SLIM_FXP_SET_FXP_H(val, in_trfm->fValues[0]);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(tr_max, tr_max, val);
	SLIM_FXP_SET_FXP_H(val, in_trfm->fValues[1]);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(tr_max, tr_max, val);
	SLIM_FXP_SET_FXP_H(val, in_trfm->fValues[3]);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(tr_max, tr_max, val);
	SLIM_FXP_SET_FXP_H(val, in_trfm->fValues[4]);
	SLIM_FXP_ABS(val, val);
	SLIM_FXP_MAX(tr_max, tr_max, val);

	return SLIM_FXP_SAFE_TO_MUL(src_max, tr_max);
}

void
EAGLEDraw_TRect_IncludeMapped(TRect* in_rect, TFXPTransform* in_trfm, TRect* out_rect)
{
	TFXPTuple p[4], q[4];
	
	TFXPTuple_SetInt(&p[0], in_rect->fX, in_rect->fY);
	TFXPTuple_SetInt(&p[1], in_rect->fX, in_rect->fY + in_rect->fHeight);
	TFXPTuple_SetInt(&p[2], in_rect->fX + in_rect->fWidth, in_rect->fY);
	TFXPTuple_SetInt(&p[3], in_rect->fX + in_rect->fWidth, in_rect->fY + in_rect->fHeight);
	TFXPTransform_MapTuplesSafe(in_trfm, p, q, 4);
	EAGLEDraw_TRect_IncludeTuples(q, 4, out_rect);
}

/* utility */
void
EAGLEDraw_TRect_IncludePolygons(TFXPCodeClass* in_cls, TFXPCode* in_code, TRect* out_rect)
{
	TFXPCodeIterator iter;
	slim_bool ok;
	TRect r;
	slim_int len;
	TFXPTuple *t;

	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
	TRect_SetXYWH(out_rect, 0, 0, 0, 0);

	ok = TFXPCodeIterator_Next(&iter);
	if (!ok) {
		TFXPCodeIterator_Finalize(&iter);
		return;
	}

	SLIM_ASSERT(SLIM_FXP_CODE_PATH_L == TFXPCodeIterator_ItemType(&iter));
	len = TFXPCodeIterator_ParamLength(&iter);
	t = (TFXPTuple*)TFXPCodeIterator_Param(&iter);
	EAGLEDraw_TRect_IncludeTuples(t, len/SLIM_FXP_SIZEOF(TFXPTuple), out_rect);

	while (TFXPCodeIterator_Next(&iter)) {
		SLIM_ASSERT(SLIM_FXP_CODE_PATH_L == TFXPCodeIterator_ItemType(&iter));
		len = TFXPCodeIterator_ParamLength(&iter);
		t = (TFXPTuple*)TFXPCodeIterator_Param(&iter);
		EAGLEDraw_TRect_IncludeTuples(t, len/SLIM_FXP_SIZEOF(TFXPTuple), &r);
		TRect_EAGLE_UnionRect(out_rect, &r, out_rect);
	}

	TFXPCodeIterator_Finalize(&iter);
}

static slim_int
TPathLiner_TransformLocalBound(TPathLiner* self, TPathLinerStream* in_strm, TFXPTransform *in_tm, TRect *out_fill_rect, TRect *out_strk_rect)
{
	slim_int err = SLIM_E_OK;
	slim_bool ok;
	TFXPCodeIterator iter;
	TFXPCodeBuilder  builder;
	TFXPCodeClass class;
	TFXPCode fill_code, strk_code;

	ok = FXPCode_Initialize(&class);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	if (in_strm->fFill) {
		/* TODO: skip if overflow may come */
		TFXPCodeIterator_Initialize(&iter, in_strm->fPolyClass, in_strm->fFill);
		TFXPCodeBuilder_Initialize(&builder, &class, &fill_code);
		err = TPathLiner_TransformBoundingBox(self, &iter, &builder, in_tm);
		if (SLIM_E_OK != err) {
			TFXPCodeIterator_Finalize(&iter);
			TFXPCodeBuilder_Finalize(&builder);
			FXPCode_Finalize(&class);
			SLIM_EAGLE_TRACE();
			return err;
		}

		TFXPCodeBuilder_Finalize(&builder);
		TFXPCodeIterator_Finalize(&iter);
		
		EAGLEDraw_TRect_IncludePolygons(&class, &fill_code, out_fill_rect);
	}

	if (in_strm->fStrk) {
		/* TODO: skip if overflow may come */
		TFXPCodeIterator_Initialize(&iter, in_strm->fPolyClass, in_strm->fStrk);
		TFXPCodeBuilder_Initialize(&builder, &class, &strk_code);
		err = TPathLiner_TransformBoundingBox(self, &iter, &builder, in_tm);
		if (SLIM_E_OK != err) {
			TFXPCodeIterator_Finalize(&iter);
			TFXPCodeBuilder_Finalize(&builder);
			FXPCode_Finalize(&class);
			SLIM_EAGLE_TRACE();
			return err;
		}

		TFXPCodeBuilder_Finalize(&builder);
		TFXPCodeIterator_Finalize(&iter);

		EAGLEDraw_TRect_IncludePolygons(&class, &strk_code, out_strk_rect);
	}

	FXPCode_Finalize(&class);

	return err;
}

static slim_int
TEAGLEDraw_TranslatePathLocalBound(TEAGLEDraw* self,  TPathLinerStream* in_strm, TFXPTransform *in_tm, TRect *out_flii_rect, TRect *out_strk_rect)
{
	slim_bool ok;
	slim_int  err;
	TPathLiner liner;

	ok = TPathLiner_Initialize(&(self->fClass->fLinerClass), &liner, self->fTransform, slim_false, (slim_nil != in_strm->fStrkVerts));
	if (!ok) {
		/* unexpected */
		SLIM_EAGLE_TRACE();
		return SLIM_E_GENERIC;
	}

	err = TPathLiner_Translate(&liner, &(self->fLineSpec), in_strm);
	if (SLIM_E_OK != err) {
		TPathLiner_Finalize(&liner);
		return err;
	}

	err = TPathLiner_TransformLocalBound(&liner, in_strm, in_tm, out_flii_rect, out_strk_rect);
	TPathLiner_Finalize(&liner);

	return err;
}

slim_int
TEAGLEDraw_TranslatePath(TEAGLEDraw* self, 
					   TPathLinerStream* in_strm)
{
	slim_bool ok;
	slim_int  err;
	TPathLiner liner;

	ok = TPathLiner_Initialize(&(self->fClass->fLinerClass), &liner, self->fTransform, slim_false, (slim_nil != in_strm->fStrkVerts));
	if (!ok) {
		/* unexpected */
		SLIM_EAGLE_TRACE();
		return SLIM_E_GENERIC;
	}

	err = TPathLiner_Translate(&liner, &(self->fLineSpec), in_strm);
	TPathLiner_Finalize(&liner);

	return err;
}

static slim_int
TEAGLEDraw_DrawPolygonList(TEAGLEDraw* self, 
						 TFXPCodeClass* in_pcls, TFXPCode* in_poly, 
						 TPaintSpecifier* in_pspec,
						 TPixelMapView* in_targets, slim_int in_target_len, 
						 TRect* in_bound, TPixelMapView *in_cache,
						 slim_int in_cache_x, slim_int in_cache_y)
{
	slim_int i;
	slim_int  err;
	slim_bool ok;
	TFXPCodeIterator iter;
	TPainter painter;

	err = SLIM_E_OK;

	ok = TPainter_Initialize(&(self->fClass->fPainterClass), &painter);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	TFXPCodeIterator_Initialize(&iter, in_pcls, in_poly);

	while (TFXPCodeIterator_Next(&iter)) {
		slim_int len;

		SLIM_ASSERT(SLIM_FXP_CODE_PATH_L == TFXPCodeIterator_ItemType(&iter));		
		len   = TFXPCodeIterator_ParamLength(&iter)/SLIM_FXP_SIZEOF(TFXPTuple);
		if (len < 3) {
			continue;
		}

		ok = TPainter_PushPolygon(&painter, (TFXPTuple*)TFXPCodeIterator_Param(&iter), len);
		if (!ok) {
			SLIM_EAGLE_TRACE();
			err = SLIM_E_NOMEM;
			goto finish;
		}
	}
	

	ok = TPainter_StartPaint(&painter);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	if (in_cache) {
		SLIM_ASSERT(1 == in_target_len);
		err = TPainter_Paint(&painter, in_pspec, &in_targets[0], in_cache, in_cache_x, in_cache_y);
		SLIM_EAGLE_TRACE_IF(SLIM_E_OK != err);
		goto finish_paint;
	}

	for (i=0; i<in_target_len; ++i) {
		if (!TRect_EAGLE_IntersectRect(&(in_targets[i].fLockedRect), in_bound, slim_nil)) {
			continue;
		}

		err = TPainter_Paint(&painter, in_pspec, &in_targets[i], slim_nil, 0, 0);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish_paint;
		}
	}
 finish_paint:
	TPainter_EndPaint(&painter);

 finish:
	TFXPCodeIterator_Finalize(&iter);
	TPainter_Finalize(&painter);

	return err;
}


static void
TEAGLEDraw_ShouldDrawWhich(TEAGLEDraw* self, slim_bool* out_draw_fill, slim_bool* out_draw_strk)
{
	*out_draw_fill =
		(SLIM_DRAW_PAINT_TYPE_NONE != self->fPaintSpecFill.uBase.fPaintType);
	*out_draw_strk = 
		(SLIM_DRAW_PAINT_TYPE_NONE != self->fPaintSpecStrk.uBase.fPaintType &&
		 SLIM_FXP_LT(cSlim_fxp_zero, self->fLineSpec.fWidth));
}

slim_int
TEAGLEDraw_PathLocalBound(TEAGLEDraw* self,
						TFXPCodeClass* in_ccls, TFXPCode* in_code,
						TFXPTransform *in_tm,
						TRect* out_fill_bound, TRect* out_strk_bound,
						TRect* out_trfm_fill_bound, TRect* out_trfm_strk_bound)
{
	slim_bool ok;
	slim_int  err;
	slim_bool draw_fill, draw_strk;
	TPathLinerStream strm;
	TFXPCodeClass vert_cls, poly_cls;
	TFXPCode fverts, sverts, fill, strk;

	ok = FXPCode_Initialize(&vert_cls);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	ok = FXPCode_Initialize(&poly_cls);
	if (!ok) {
		FXPCode_Finalize(&vert_cls);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM; 
	}

	TEAGLEDraw_ShouldDrawWhich(self, &draw_fill, &draw_strk);

	/* 
	 * setup stream
	 * TODO: enable/disable fill/stroke 
	 */
	TPathLinerStream_Clear(&strm);
	strm.fPathClass = in_ccls;
	strm.fPath = in_code;
	strm.fVertClass = &vert_cls;
	strm.fFillVerts = &fverts;
	strm.fStrkVerts = draw_strk ? &sverts : slim_nil;
	strm.fPolyClass = &poly_cls;
	strm.fFill = &fill;
	strm.fStrk = draw_strk ? &strk : slim_nil;
	strm.fTrPolyClass = slim_nil;
	strm.fTrFill = slim_nil;
	strm.fTrStrk = slim_nil;

	err = TEAGLEDraw_TranslatePathLocalBound(self, &strm, in_tm, out_trfm_fill_bound, out_trfm_strk_bound);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	TRect_SetRect(out_fill_bound, &(strm.fFillLocalBound));
	TRect_SetRect(out_strk_bound, &(strm.fStrkLocalBound));

 finish:
	FXPCode_Finalize(&poly_cls);
	FXPCode_Finalize(&vert_cls);

	return err;
}

SLIM_PRIVATE SLIM_ROM TRect cSlim_EAGLE_SafeBound = { -SLIM_SHORT_MAX/2, -SLIM_SHORT_MAX/2, SLIM_SHORT_MAX, SLIM_SHORT_MAX };

static slim_int
TEAGLEDraw_DrawPath_InitFXPCode(TEAGLEDraw* self,
							  TFXPCodeClass *in_vert_cls, TFXPCodeClass *in_poly_cls,
							  TFXPCodeClass *in_tr_poly_cls)
{
	slim_bool ok;

	ok = FXPCode_Initialize(in_vert_cls);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	ok = FXPCode_Initialize(in_poly_cls);
	if (!ok) {
		FXPCode_Finalize(in_vert_cls);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM; 
	}

	ok = FXPCode_Initialize(in_tr_poly_cls);
	if (!ok) {
		FXPCode_Finalize(in_poly_cls);
		FXPCode_Finalize(in_vert_cls);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM; 
	}
	
	return SLIM_E_OK;
}

static void
TEAGLEDraw_DrawPath_TidyFXPCode(TEAGLEDraw* self,
							  TFXPCodeClass *in_vert_cls, TFXPCodeClass *in_poly_cls,
							  TFXPCodeClass *in_tr_poly_cls)
{
	FXPCode_Finalize(in_vert_cls);
	FXPCode_Finalize(in_poly_cls);
	FXPCode_Finalize(in_tr_poly_cls);
}

struct TDrawPathInfo_ {
		TFXPCode fFillVerts;
		TFXPCode fStrkVerts;
		TFXPCode fFill;
		TFXPCode fStrk;
		TFXPCode fTrFill;
		TFXPCode fTrStrk;
};
typedef struct TDrawPathInfo_ TDrawPathInfo;

static slim_int
TEAGLEDraw_PrepareDrawPath(TEAGLEDraw* self, 
						 TFXPCodeClass* in_ccls, TFXPCode* in_code, 
						 TFXPCodeClass *in_vert_cls, TFXPCodeClass *in_poly_cls,
						 TFXPCodeClass *in_tr_poly_cls, TDrawPathInfo *in_info,
						 slim_bool in_draw_fill, slim_bool in_draw_strk,
						 TPathLinerStream *out_strm, TRect* out_dirty)
{
	slim_int err;


	/* 
	 * setup stream
	 * TODO: enable/disable fill/stroke 
	 */
	TPathLinerStream_Clear(out_strm);
	out_strm->fPathClass = in_ccls;
	out_strm->fPath = in_code;
	out_strm->fVertClass = in_vert_cls;
	out_strm->fFillVerts = &(in_info->fFillVerts);
	out_strm->fStrkVerts = in_draw_strk ? &(in_info->fStrkVerts) : slim_nil;
	out_strm->fPolyClass = in_poly_cls;
	out_strm->fFill = in_draw_fill ? &(in_info->fFill) : slim_nil;
	out_strm->fStrk = in_draw_strk ? &(in_info->fStrk) : slim_nil;
	out_strm->fTrPolyClass = in_tr_poly_cls;
	out_strm->fTrFill = in_draw_fill ? &(in_info->fTrFill) : slim_nil;
	out_strm->fTrStrk = in_draw_strk ? &(in_info->fTrStrk) : slim_nil;

	err = TEAGLEDraw_TranslatePath(self, out_strm);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	TRect_SetXYWH(out_dirty, 0,0,0,0);
	TRect_UnionRect(out_dirty, &(out_strm->fFillScreenBound), out_dirty);
	TRect_UnionRect(out_dirty, &(out_strm->fStrkScreenBound), out_dirty);

	return SLIM_E_OK;
}

/*
 * @param in_clip union of targt[i].fLockedRect
 * @param out_dirty rect that contains path polygon on screen coord.
 *                  this parameter does not consider clip, 
 *                  so actual dirty rect is intersection of 
 *                  in_clip and out_dirty.
 */
slim_int
TEAGLEDraw_DrawPath(TEAGLEDraw* self, 
				  TFXPCodeClass* in_ccls, TFXPCode* in_code, 
				  TPixelMapView* in_targets, slim_int in_target_len, 
				  TRect* out_dirty)
{
	slim_int  err;
	slim_bool draw_fill, draw_strk;
	TPathLinerStream strm;
	TFXPCodeClass vert_cls, poly_cls, tr_poly_cls;
	TDrawPathInfo info;

#ifdef SLIM_EAGLE_CONFIG_DEBUG_VISUAL
	TEAGLEDraw_SetFillOpacity(self, self->fPaintSpecFill.uBase.fOpacity/4);
	TEAGLEDraw_SetStrkOpacity(self, self->fPaintSpecStrk.uBase.fOpacity/4);
#endif
	err = TEAGLEDraw_DrawPath_InitFXPCode(self, &vert_cls, &poly_cls, &tr_poly_cls);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	TEAGLEDraw_ShouldDrawWhich(self, &draw_fill, &draw_strk);

	err = TEAGLEDraw_PrepareDrawPath(self, in_ccls, in_code, &vert_cls, &poly_cls, &tr_poly_cls, &info, draw_fill, draw_strk, &strm, out_dirty);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	if (draw_fill) {
		if (!TRect_IsRectIn((TRect*)&cSlim_EAGLE_SafeBound, &(strm.fFillScreenBound))) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		err = TEAGLEDraw_DrawPolygonList(self, &tr_poly_cls, strm.fTrFill, &(self->fPaintSpecFill), in_targets, in_target_len, &(strm.fFillScreenBound), slim_nil, 0, 0);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}
	}

	if (draw_strk) {
		if (!TRect_IsRectIn((TRect*)&cSlim_EAGLE_SafeBound, &(strm.fStrkScreenBound))) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		err = TEAGLEDraw_DrawPolygonList(self, &tr_poly_cls, strm.fTrStrk, &(self->fPaintSpecStrk), in_targets, in_target_len, &(strm.fStrkScreenBound), slim_nil, 0, 0);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}
	}

 finish:
	TEAGLEDraw_DrawPath_TidyFXPCode(self, &vert_cls, &poly_cls, &tr_poly_cls);

	return err;
}

static void
TPixelMapView_Composite(TPixelMapView *self, TPixelMapView *in_src, slim_int in_x, slim_int in_y, slim_opacity in_opacity)
{
	slim_int x, y;
	slim_int left, right, top, bottom;
	TPixelWriter_Solid writer;
	slim_byte *src;
	slim_half src_pixel_16;
	slim_int src_r, src_g, src_b;
	TRect src_rect, dst_rect;
	slim_bool ok;
	
	TPixelWriter_Solid_Init(&writer, self, SLIM_COLOR_WHITE, slim_nil, slim_nil, slim_nil);

	TRect_SetRect(&src_rect, &(in_src->fLockedRect));
	TRect_SetRect(&dst_rect, &(self->fLockedRect));
	TRect_Offset(&dst_rect, -in_x, -in_y);
	ok = TRect_IntersectRect(&src_rect, &dst_rect, &dst_rect);
	if (!ok) {
		return;
	}

	left = dst_rect.fX;
	right = dst_rect.fX + dst_rect.fWidth;
	top = dst_rect.fY;
	bottom = dst_rect.fY + dst_rect.fHeight;

	for (y = top; y < bottom; y++) {
		src = TPixelMapView_Seek(in_src, left, y);
		for (x = left; x < right; x++) {
			switch (in_src->fType) {
			case SLIM_WWWPIXMAP_RGB32:
			case SLIM_WWWPIXMAP_ARGB32:
				writer.fColor =  SLIM_PEEK_32_NE_AL(src);
				break;
			case SLIM_WWWPIXMAP_RGB12:
			case SLIM_WWWPIXMAP_RGB12MASK:
			case SLIM_WWWPIXMAP_ARGB12:	
				src_pixel_16 = SLIM_PEEK_16_NE_AL(src);
				src_r = SLIM_EAGLE_PIXEL_PEEK_R_RGB12(src_pixel_16);
				src_g = SLIM_EAGLE_PIXEL_PEEK_G_RGB12(src_pixel_16);
				src_b = SLIM_EAGLE_PIXEL_PEEK_B_RGB12(src_pixel_16);
				writer.fColor = SLIM_COLOR_RGB(src_r, src_g, src_b);
				break;
			case SLIM_WWWPIXMAP_RGB16:
			case SLIM_WWWPIXMAP_RGB16MASK:
			case SLIM_WWWPIXMAP_RGAB16:
				src_pixel_16 = SLIM_PEEK_16_NE_AL(src);
				src_r = SLIM_EAGLE_PIXEL_PEEK_R_RGB16(src_pixel_16);
				src_g = SLIM_EAGLE_PIXEL_PEEK_G_RGB16(src_pixel_16);
				src_b = SLIM_EAGLE_PIXEL_PEEK_B_RGB16(src_pixel_16);
				writer.fColor = SLIM_COLOR_RGB(src_r, src_g, src_b);
				break;
			case SLIM_WWWPIXMAP_ARGB16:
				src_pixel_16 = SLIM_PEEK_16_NE_AL(src);
				src_r = SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(src_pixel_16);
				src_g = SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(src_pixel_16);
				src_b = SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(src_pixel_16);
				writer.fColor = SLIM_COLOR_RGB(src_r, src_g, src_b);
				break;
			case SLIM_WWWPIXMAP_SPECIAL16:
				src_pixel_16 = SLIM_PEEK_16_NE_AL(src);
				src_r = SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(src_pixel_16);
				src_g = SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(src_pixel_16);
				src_b = SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(src_pixel_16);
				writer.fColor = SLIM_COLOR_RGB(src_r, src_g, src_b);
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
			
			TPixelWriter_WriteLine((TPixelWriter *)&writer, x + in_x, y + in_y, in_opacity, 1);
			src += in_src->fPixelBytes;
		}
	}
}

slim_int
TEAGLEDraw_DrawPath_Opacity(TEAGLEDraw* self, 
				  TFXPCodeClass* in_ccls, TFXPCode* in_code, 
				  TPixelMapView* in_targets, slim_int in_target_len, 
				  TScreenBoundPixelMap *in_cache, TRect* out_dirty)
{
	slim_int  err, i;
	slim_bool ok, draw_fill, draw_strk;
	TPathLinerStream strm;
	TFXPCodeClass vert_cls, poly_cls, tr_poly_cls;
	TDrawPathInfo info;
	TPixelMapView cache;
	TRect cache_rect;

	err = TEAGLEDraw_DrawPath_InitFXPCode(self, &vert_cls, &poly_cls, &tr_poly_cls);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	TEAGLEDraw_ShouldDrawWhich(self, &draw_fill, &draw_strk);

	err = TEAGLEDraw_PrepareDrawPath(self, in_ccls, in_code, &vert_cls, &poly_cls, &tr_poly_cls, &info, draw_fill, draw_strk, &strm, out_dirty);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	TRect_SetRect(&cache_rect, out_dirty);
	for (i = 0; i < in_target_len; i++) {
		if (!TRect_IsPointIn(&(in_targets[i].fLockedRect), out_dirty->fX, out_dirty->fY)) {
			ok = TRect_IntersectRect(out_dirty, &(in_targets[i].fLockedRect), &cache_rect);
			if (!ok) {
				goto finish;
			}
		}

		if ((cache_rect.fX != in_cache->fX) || (cache_rect.fY != in_cache->fY)) {
			TScreenBoundPixelMap_SetPosition(in_cache, cache_rect.fX, cache_rect.fY);
		}

		if ((cache_rect.fWidth !=  in_cache->fBase.fWidth) || (cache_rect.fHeight != in_cache->fBase.fHeight)) {
			TScreenBoundPixelMap_FreePixels(in_cache);
			TScreenBoundPixelMap_SetType(in_cache, in_targets[0].fType);
			TScreenBoundPixelMap_SetSize(in_cache, cache_rect.fWidth, cache_rect.fHeight);
			ok = TScreenBoundPixelMap_AllocPixels(in_cache);
			if (!ok) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
		}

		TPixelMapView_LockPixelMapWhole(&cache, (TWWWPixelMap *)in_cache);
		TPixelMapView_CopyPartialToSameType(&in_targets[i], in_cache->fX, in_cache->fY, &cache);

		if (draw_fill) {
			if (!TRect_IsRectIn((TRect*)&cSlim_EAGLE_SafeBound, &(strm.fFillScreenBound))) {
				SLIM_EAGLE_TRACE();
				TPixelMapView_UnlockPixelMap(&cache, (TWWWPixelMap *)in_cache);
				goto finish;
			}

			err = TEAGLEDraw_DrawPolygonList(self, &tr_poly_cls, strm.fTrFill, &(self->fPaintSpecFill), &in_targets[i], 1, &(strm.fFillScreenBound), &cache, in_cache->fX, in_cache->fY);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				TPixelMapView_UnlockPixelMap(&cache, (TWWWPixelMap *)in_cache);
				goto finish;
			}
		}

		if (draw_strk) {
			if (!TRect_IsRectIn((TRect*)&cSlim_EAGLE_SafeBound, &(strm.fStrkScreenBound))) {
				SLIM_EAGLE_TRACE();
				TPixelMapView_UnlockPixelMap(&cache, (TWWWPixelMap *)in_cache);
				goto finish;
			}

			err = TEAGLEDraw_DrawPolygonList(self, &tr_poly_cls, strm.fTrStrk, &(self->fPaintSpecStrk), &in_targets[i], 1, &(strm.fStrkScreenBound), &cache, in_cache->fX, in_cache->fY);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				TPixelMapView_UnlockPixelMap(&cache, (TWWWPixelMap *)in_cache);
				goto finish;
			}
		}

		TPixelMapView_Composite(&in_targets[i], &cache, in_cache->fX, in_cache->fY, self->fOpacity);
		TPixelMapView_UnlockPixelMap(&cache, (TWWWPixelMap *)in_cache);
	}

 finish:
	TEAGLEDraw_DrawPath_TidyFXPCode(self, &vert_cls, &poly_cls, &tr_poly_cls);

	return err;
}

static void
EAGLEDraw_SetupRectVerts(TFXPTuple* in_t, TRect* in_r)
{
	slim_fxp a;

	SLIM_FXP_SET_INT(in_t[0].fX, in_r->fX);
	SLIM_FXP_SET_INT(in_t[0].fY, in_r->fY);

	SLIM_FXP_SET_INT(in_t[1].fX, in_r->fX);
	SLIM_FXP_SET_INT(in_t[1].fY, in_r->fY);
	SLIM_FXP_SET_INT(a, in_r->fWidth);
	SLIM_FXP_ADD(in_t[1].fX, in_t[1].fX, a);

	SLIM_FXP_SET_INT(in_t[2].fX, in_r->fX);
	SLIM_FXP_SET_INT(in_t[2].fY, in_r->fY);
	SLIM_FXP_SET_INT(a, in_r->fWidth);
	SLIM_FXP_ADD(in_t[2].fX, in_t[2].fX, a);
	SLIM_FXP_SET_INT(a, in_r->fHeight);
	SLIM_FXP_ADD(in_t[2].fY, in_t[2].fY, a);

	SLIM_FXP_SET_INT(in_t[3].fX, in_r->fX);
	SLIM_FXP_SET_INT(in_t[3].fY, in_r->fY);
	SLIM_FXP_SET_INT(a, in_r->fHeight);
	SLIM_FXP_ADD(in_t[3].fY, in_t[3].fY, a);

	SLIM_FXP_SET_INT(in_t[4].fX, in_r->fX);
	SLIM_FXP_SET_INT(in_t[4].fY, in_r->fY);

}

/*
 *
 * @param out_dirty rect that contains path polygon on screen coord.
 *                  this parameter does not consider clip, 
 *                  so actual dirty rect is intersection of 
 *                  in_clip and out_dirty.
 */
slim_int
TEAGLEDraw_DrawRect(TEAGLEDraw *self, TRect *in_rect, TPixelMapView *in_targets, slim_int in_target_len, TRect *out_dirty)
{
	TPaintSpecifier *specifier;
	slim_bool ok;
	slim_int err, backup_type;
	TPainter painter;
	TFXPTuple local[5], screen[5];
	TRect bound;

	ok = slim_true;
	err = SLIM_E_OK;

#ifdef SLIM_EAGLE_CONFIG_DEBUG_VISUAL
	TEAGLEDraw_SetFillOpacity(self, self->fPaintSpecFill.uBase.fOpacity/4);
	TEAGLEDraw_SetStrkOpacity(self, self->fPaintSpecStrk.uBase.fOpacity/4);
#endif

	EAGLEDraw_SetupRectVerts(local, in_rect);
	TFXPTransform_MapTuplesSafe(self->fTransform, local, screen, 5);
	EAGLEDraw_TRect_IncludeTuples(screen, 5, &bound);

	ok = TPainter_Initialize(&(self->fClass->fPainterClass), &painter);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	ok = TPainter_PushPolygon(&painter, screen, 5);
	if (!ok) {
		TPainter_Finalize(&painter);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	ok = TPainter_StartPaint(&painter);
	if (!ok) {
		TPainter_Finalize(&painter);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	TRect_SetXYWH(out_dirty, 0,0,0,0);

	if (SLIM_DRAW_PAINT_TYPE_NONE != self->fPaintSpecFill.uBase.fPaintType) {
		specifier = &(self->fPaintSpecFill);
		backup_type = specifier->uBase.fRasterizeType;
		specifier->uBase.fRasterizeType = SLIM_DRAW_RASTERIZE_TYPE_SIMPLE;
		err = TPainter_Paint(&painter, specifier, in_targets, slim_nil, 0, 0);
		specifier->uBase.fRasterizeType = backup_type;
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}
	}

#if 0 /* for debug */
	if (SLIM_DRAW_PAINT_TYPE_NONE != self->fPaintSpecFill.uBase.fPaintType) {
		specifier = self->fPaintSpecFill;
		backup_type = specifier->uBase.fRasterizeType;
		specifier->uBase.fRasterizeType = SLIM_DRAW_RASTERIZE_TYPE_SIMPLE;
		TEAGLEDraw_SetFillOpacity(self, 32);
		TEAGLEDraw_SetFillPaint_Solid(self, SLIM_COLOR_BLACK);
		err = TPainter_Paint(&painter, &specier, in_targets, slim_nil, 0, 0);
		specifier->uBase.fRasterizeType = backup_type;
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}
	}
#endif

	/* TODO: compute dirty rect */
	EAGLEDraw_TRect_IncludeTuples(screen, 5, out_dirty);

 finish:
	TPainter_EndPaint(&painter);
	TPainter_Finalize(&painter);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	return err;
}

static void
slim_eagle_make_pixmap_mask(slim_byte* in_src, slim_int in_src_rowbytes, slim_int in_src_pixel_size, slim_int in_transp, slim_byte* in_dst, slim_int in_dst_rowbytes, slim_int in_width, slim_int in_height)
{
	slim_int i, j;
	slim_byte *src, *dst;
	slim_word val;

	src = in_src;
	dst = in_dst;

	for (i=0; i<in_height; ++i) {
		dst = in_dst + in_dst_rowbytes*i;
		src = in_src + in_src_rowbytes*i;
		for (j=0; j<in_width; ++j) {
			switch (in_src_pixel_size) {
			case 2:
				val = SLIM_PEEK_16_NE_UA(src);
				break;
			case 4:
				val = SLIM_PEEK_32_NE_UA(src);
				break;
			default:
				SLIM_ASSERT(slim_false);
				val = 0;
				break;
			}

			if (in_transp == val) {
				*dst = SLIM_COLOR_ALPHA_TRANSPARENT;
			} else {
				*dst = SLIM_COLOR_ALPHA_OPAQUE;
			}

			src += in_src_pixel_size;
			dst += 1; /* mask pixel is always 1 byte */
		}
	}
}

slim_int
TEAGLEDraw_TextLocalBound(TEAGLEDraw* self, 
						TEAGLETextDrawContext in_dc, slim_int in_charset,
						slim_fxp in_x, slim_fxp in_y, slim_fxp in_r,
						slim_char* in_s, slim_int in_len,
						TRect* out_bound, slim_int* out_width)
{
	slim_opaque  font;
	slim_int     x, y, height_given, height_local, width_given, width_local, actual_font_size;
	TFontMetrics fmet;
	TFXPTransform rt; 
	TRect bound;

	if (self->fFontSpec.fStyle.fFontSize <= 0) {
		TRect_SetXYWH(out_bound, SLIM_FXP_INT(in_x), SLIM_FXP_INT(in_y), 0, 0);
		return SLIM_E_OK;
	}

	font = TEAGLETextDraw_FindFont(self->fClass->fTextDraw, in_dc, self->fFontSpec.fFamily, &(self->fFontSpec.fStyle), in_charset, &actual_font_size);
	TEAGLETextDraw_GetFontMetrics(self->fClass->fTextDraw, in_dc, font, actual_font_size, &fmet);
	height_given = fmet.fHeight;
	width_given  = TEAGLETextDraw_GetTextWidth(self->fClass->fTextDraw, in_dc, font, in_s, in_len, in_charset);
	if (0 < height_given) {
		/* specified size is local height */
		height_local = self->fFontSpec.fStyle.fFontSize; 
		/* width_local/width_given = height_local/height_given */
		width_local  = (width_given*height_local)/height_given;
		x = SLIM_FXP_INT(in_x);
		y = SLIM_FXP_INT(in_y) - height_local;
		TRect_SetXYWH(&bound, x, y, width_local, height_local);
		*out_width = width_local;
	} else {
		x = SLIM_FXP_INT(in_x);
		y = SLIM_FXP_INT(in_y);
		TRect_SetXYWH(&bound, x, y, 0, 0);
		*out_width = 0;
	}

	TEAGLETextDraw_ForgetFont(self->fClass->fTextDraw, in_dc, font);

	if (!SLIM_FXP_EQL_INT(in_r, 0)) {
		/* transform for rotate */
		TRect_SetXYWH(out_bound, 0,0,0,0);
		TFXPTransform_SetCenterRotate(&rt, in_r, in_x, in_y);
		EAGLEDraw_TRect_IncludeMapped(&bound, &rt, out_bound);
	} else {
		*out_bound = bound;
	}


	return SLIM_E_OK;
}

slim_fxp 
EAGLEDraw_ComputeScreenFont(TFXPTransform* in_tm, slim_int in_size)
{
	TFXPTuple t[2], s[2];
	slim_fxp len[2], size_fxp, ret;
	TFXPTransform tm;
	tm = *in_tm;

	if (in_size <= 0) { 
		/* following code assume positive-size */
		return cSlim_fxp_zero;
	}

	SLIM_FXP_SET_INT(size_fxp, in_size);

	/* reset translate element */
	TFXPTransform_SetInt(&tm, 0, 2, 0);
	TFXPTransform_SetInt(&tm, 1, 2, 0);
	SLIM_FXP_SET_INT(t[0].fX, 0);
	SLIM_FXP_SET(t[0].fY, size_fxp);
	SLIM_FXP_SET(t[1].fX, size_fxp);
	SLIM_FXP_SET_INT(t[1].fY, 0);
	TFXPTransform_MapTuples(&tm, t, s, 2);
	TFXPTuple_Length(&s[0], &len[0]);
	TFXPTuple_Length(&s[1], &len[1]);
	SLIM_FXP_MAX(ret, len[0], len[1]);

	return ret;
}

static slim_bool
EAGLEDraw_IsJustSizeTransform(TFXPTransform* in_tm)
{
	if (!SLIM_FXP_H_EQL(in_tm->fValues[1], cSlim_fxp_h_zero) ||
		!SLIM_FXP_H_EQL(in_tm->fValues[3], cSlim_fxp_h_zero)) {
		/* has orientation */
		return slim_false;
	}

	if (!SLIM_FXP_H_EQL(in_tm->fValues[0], in_tm->fValues[4])) {
		/* not keeping aspects */
		return slim_false;
	}

	return slim_true;
}

static void
TEAGLEDraw_DrawTextToView(TEAGLEDraw* self, 
						TEAGLETextDrawContext in_dc, TPixelMapView* in_targets, slim_int in_target_len, TEAGLETextDrawFont in_font,
 						slim_char* in_s, slim_int in_len, slim_int in_charset,
						slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h,
						TColor in_color)
{
	TRect clip;
	TWWWPixelMap pixelmap;
	slim_int i, x, y;

	TRect_SetXYWH(&clip, in_x, in_y, in_w, in_h);

	for (i=0; i<in_target_len; ++i) {

		if (!TRect_IntersectRect(&clip, &(in_targets[i].fLockedRect), slim_nil)) {
			continue;
		}

		TWWWPixelMap_Initialize(&pixelmap, self->fClass->fPixelMapClasses);
		TWWWPixelMap_SetType(&pixelmap, in_targets[i].fType);
		TWWWPixelMap_SetSize(&pixelmap, in_targets[i].fLockedRect.fWidth, in_targets[i].fLockedRect.fHeight);
		TWWWPixelMap_SetStaticPixels(&pixelmap, in_targets[i].fSafeHead, slim_nil, slim_nil);
		/* overwrite computed rowbytes with view */
		pixelmap.fRowBytes = in_targets[i].fRowBytes;
		/* offset text position with view window position */
		x = in_x - in_targets[i].fLockedRect.fX;
		y = in_y - in_targets[i].fLockedRect.fY;
		TEAGLETextDraw_DrawTextToPixelMap(self->fClass->fTextDraw, in_dc, &pixelmap, in_font, in_s, in_len, in_charset, x, y, in_w, in_h, in_color);
		TWWWPixelMap_Finalize(&pixelmap);
	}

}

static slim_int
TEAGLEDraw_DrawTextToMask(TEAGLEDraw* self, 
						TEAGLETextDrawContext in_dc, slim_int in_charset,
						slim_char* in_s, slim_int in_len,
						TEAGLETextDrawFont in_font,
						slim_int in_type,
						TWWWPixelMap* in_mask)
{
	slim_bool ok;
	TWWWPixelMap pixmap;
	slim_byte *pixmap_head, *mask_head;
	slim_int width, height;
	TRect rect;

	SLIM_ASSERT(in_mask->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL8);

	width  = in_mask->fWidth;
	height = in_mask->fHeight;

	/*
	 * allocate temporal screen ant render text into it 
	 */
	SLIM_ASSERT(self->fClass->fPixelMapClasses);
	TWWWPixelMap_Initialize(&pixmap, self->fClass->fPixelMapClasses);
	TWWWPixelMap_SetType(&pixmap, in_type);
	TWWWPixelMap_SetSize(&pixmap, width, height);
	ok = TWWWPixelMap_AllocPixels(&pixmap);	
	if (!ok) {
		TWWWPixelMap_Finalize(&pixmap);
		return SLIM_E_NOMEM;
	}
	
	TRect_SetXYWH(&rect, 0, 0, width, height);
	TWWWPixelMap_EAGLEFillRectTransp(&pixmap, &rect);
	TEAGLETextDraw_DrawTextToPixelMap(self->fClass->fTextDraw, in_dc, &pixmap, in_font, in_s, in_len, in_charset, 0, 0, width, height, SLIM_COLOR_WHITE);

	/*
	 * convert given temporal screen to mask
	 */	
	pixmap_head = TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
	mask_head   = TWWWPixelMap_LockPixel(in_mask, slim_nil, slim_nil);
	slim_eagle_make_pixmap_mask(pixmap_head, pixmap.fRowBytes, pixmap.fPixelMapClass->fBytesPerPixel, slim_eagle_reduce_color(SLIM_COLOR_TRANSPARENT, pixmap.fPixelMapType), mask_head, in_mask->fRowBytes, width, height);
	TWWWPixelMap_UnlockPixel(in_mask);
	TWWWPixelMap_UnlockPixel(&pixmap);

	/* done */
	TWWWPixelMap_Finalize(&pixmap);

	return SLIM_E_OK;
}

slim_int
TEAGLEDraw_DrawText(TEAGLEDraw* self, 
				  TEAGLETextDrawContext in_dc, slim_int in_charset,
				  slim_fxp in_x, slim_fxp in_y, slim_fxp in_r,
				  slim_char* in_s, slim_int in_len,
				  TPixelMapView* in_targets, slim_int in_target_len, 
				  TRect* out_dirty)
{
	slim_bool ok;
	slim_int  err;
	TColor color;
	slim_int type, actual_font_size;
	slim_fxp size_local, size_screen, size_given;
	slim_int given_width, given_height;
	TFontStyle screen_style;
	TFXPTuple o, to; /* origin, transformed origin */
    TWWWPixelMap mask;
	TEAGLETextDrawFont font;
	TFontMetrics fmet;
	TRect rect;
	TFXPRect fxprect;
	TFXPTransform rt;
	
    if (in_target_len <= 0) { /* nothing to be drawn */
		return SLIM_E_OK;
	}
	if(!self->fClass->fTextDraw)
	{
		return SLIM_E_OK;
	}
 
	if (!SLIM_FXP_EQL_INT(in_r, 0)) {
		/*
		 * overwrite transfrom.
		 * remark that "rt" should valid during the function.
		 * draw object refer that
		 */
		TFXPTransform_SetCenterRotate(&rt, in_r, in_x, in_y);
		TFXPTransform_SetAccumulate(&rt, self->fTransform, &rt);
		TEAGLEDraw_SetTransform(self, &rt);
	}

	color = self->fPaintSpecFill.uSolid.fColor;
	type  = in_targets[0].fType;

	/*
	 * compute font size(s), source buffer size
	 */
	SLIM_FXP_SET_INT(size_local, self->fFontSpec.fStyle.fFontSize);
	size_screen = EAGLEDraw_ComputeScreenFont(self->fTransform, self->fFontSpec.fStyle.fFontSize);
	
	screen_style = self->fFontSpec.fStyle;
	screen_style.fFontSize = SLIM_FXP_INT(size_screen);
	if (screen_style.fFontSize <= 0) {
		/* skip drawing text with zero-size font */
		return SLIM_E_OK;
	}

	font = TEAGLETextDraw_FindFont(self->fClass->fTextDraw, in_dc, self->fFontSpec.fFamily, &screen_style, in_charset, &actual_font_size);
	TEAGLETextDraw_GetFontMetrics(self->fClass->fTextDraw, in_dc, font, actual_font_size, &fmet);
	given_height = fmet.fHeight;
	given_width  = TEAGLETextDraw_GetTextWidth(self->fClass->fTextDraw, in_dc, font, in_s, in_len, in_charset);
	SLIM_FXP_SET_INT(size_given, fmet.fHeight);

	if (SLIM_FXP_INT(size_screen) == fmet.fHeight &&
		EAGLEDraw_IsJustSizeTransform(self->fTransform) &&
		SLIM_EAGLE_OPACITY_OPAQUE == self->fPaintSpecFill.uBase.fOpacity) {
		slim_int tx, ty, tw, th;

		/*
		 * compute text position on screen. 
		 * (width and height should be as-is) 
		 * note that TEAGLEDraw_DrawTextToView() does no transformation,
		 * so caller should compute the screen position of the text.
		 */
		SLIM_FXP_SET(o.fX, in_x);
		SLIM_FXP_SUB(o.fY, in_y, size_local);
		TFXPTransform_MapTuples(self->fTransform, &o, &to, 1);

		tx = SLIM_FXP_INT(to.fX);
		ty = SLIM_FXP_INT(to.fY);
		tw = given_width;
		th = given_height;
		TRect_SetXYWH(out_dirty, tx, ty, tw, th);
		TEAGLEDraw_DrawTextToView(self, in_dc, in_targets, in_target_len, font, in_s, in_len, in_charset, tx, ty, tw, th, color);
		TEAGLETextDraw_ForgetFont(self->fClass->fTextDraw, in_dc, font);

		return SLIM_E_OK;
	}
	
	/* 
	 * make text mask 
	 */
	TWWWPixelMap_Initialize(&mask, self->fClass->fPixelMapClasses);
	TWWWPixelMap_SetType(&mask, SLIM_WWWPIXMAP_SPECIAL8);
	TWWWPixelMap_SetSize(&mask, given_width, given_height);
	ok = TWWWPixelMap_AllocPixels(&mask);
	if (!ok) {
		TWWWPixelMap_Finalize(&mask);
		TEAGLETextDraw_ForgetFont(self->fClass->fTextDraw, in_dc, font);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	err = TEAGLEDraw_DrawTextToMask(self, in_dc, in_charset, in_s, in_len, font, type, &mask);
	if (SLIM_E_OK != err) {
		TWWWPixelMap_Finalize(&mask);
		TEAGLETextDraw_ForgetFont(self->fClass->fTextDraw, in_dc, font);
		SLIM_EAGLE_TRACE();
		return err;
	}

	/*
	 * fill solid with text mask
	 */

	/* give rect on local coord. */
	/* compute local size with given size scaled */
	SLIM_FXP_SET_INT(fxprect.fWidth, given_width);
	SLIM_FXP_SET_INT(fxprect.fHeight, given_height);
	SLIM_FXP_MULDIV_SAFE(fxprect.fWidth, fxprect.fWidth, size_local, size_given);
	SLIM_FXP_MULDIV_SAFE(fxprect.fHeight, fxprect.fHeight, size_local, size_given);
	fxprect.fX = in_x;
	SLIM_FXP_SUB(fxprect.fY, in_y, fxprect.fHeight);
	if (!TFXPRect_IsEmpty(&fxprect)) {
		TEAGLEDraw_SetPaint_MaskSolid(self, SLIM_DRAW_PAINT_TARGET_FILL, &mask, self->fTransform, &fxprect, color);
		TFXPRect_Rect(&fxprect, &rect);
		err = TEAGLEDraw_DrawRect(self, &rect, in_targets, in_target_len, out_dirty);
	}
	
	/* done */
	TWWWPixelMap_Finalize(&mask);
	TEAGLETextDraw_ForgetFont(self->fClass->fTextDraw, in_dc, font);

	return err;
}

static TPaintSpecifier*
TEAGLEDraw_PaintSpec(TEAGLEDraw* self, slim_int in_target)
{
	switch (in_target) {
	case SLIM_DRAW_PAINT_TARGET_FILL:
		return &(self->fPaintSpecFill);
	case SLIM_DRAW_PAINT_TARGET_STRK:
		return &(self->fPaintSpecStrk);
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

}

void
TEAGLEDraw_SetPaint_None(TEAGLEDraw* self, slim_int in_target)
{
	TPaintSpecifier* spec;

	spec = TEAGLEDraw_PaintSpec(self, in_target);
	spec->uBase.fPaintType = SLIM_DRAW_PAINT_TYPE_NONE;
}

void
TEAGLEDraw_SetPaint_Solid(TEAGLEDraw* self, slim_int in_target, TColor in_color)
{
	TPaintSpecifier* spec;

	spec = TEAGLEDraw_PaintSpec(self, in_target);
	spec->uBase.fPaintType  = SLIM_DRAW_PAINT_TYPE_SOLID;
	spec->uSolid.fColor     = in_color;
}

void
TEAGLEDraw_SetPaint_Image(TEAGLEDraw* self, slim_int in_target, TWWWPixelMap* in_pixmap, TFXPTransform* in_tm, TFXPRect* in_rect)
{
	TPaintSpecifier* spec;
	
	spec = TEAGLEDraw_PaintSpec(self, in_target);
	spec->uBase.fPaintType = SLIM_DRAW_PAINT_TYPE_IMAGE;
	spec->uImage.fSource = in_pixmap;
	spec->uImage.fTransform = *in_tm;
	spec->uImage.fRect = *in_rect;
}

void
TEAGLEDraw_SetPaint_MaskSolid(TEAGLEDraw* self, slim_int in_target, TWWWPixelMap* in_pixmap, TFXPTransform* in_tm, TFXPRect* in_rect, TColor in_color)
{
	TPaintSpecifier* spec;

	spec = TEAGLEDraw_PaintSpec(self, in_target);
	spec->uBase.fPaintType   = SLIM_DRAW_PAINT_TYPE_MASKSOLID;
	spec->uMaskSolid.fSource = in_pixmap;
	spec->uMaskSolid.fTransform = *(in_tm);
	spec->uMaskSolid.fRect = *in_rect;
	spec->uMaskSolid.fColor = in_color;
}

void
TEAGLEDraw_SetPaint_LGrad(TEAGLEDraw* self, slim_int in_target, slim_int in_spread, TGradientStop* in_stops, slim_int in_stop_len, TFXPTuple* in_origin, TFXPTuple* in_dir, TFXPTransform* in_tm)
{
	TPaintSpecifier* spec;

	spec = TEAGLEDraw_PaintSpec(self, in_target);
	spec->uLGrad.fPaintType = SLIM_DRAW_PAINT_TYPE_LGRAD;
	spec->uLGrad.fSpread    = in_spread;
	spec->uLGrad.fStops   = in_stops;
	spec->uLGrad.fStopLen = in_stop_len;
	spec->uLGrad.fOrigin  = *(in_origin);
	spec->uLGrad.fDir     = *(in_dir);
	spec->uLGrad.fMap     = *(in_tm);
}

void
TEAGLEDraw_SetPaint_RGrad(TEAGLEDraw* self, slim_int in_target, slim_int in_spread, TGradientStop* in_stops, slim_int in_stop_len, TFXPTuple* in_origin, slim_fxp in_radius, TFXPTuple* in_focal, TFXPTransform* in_tm, slim_int in_num)
{
	TPaintSpecifier* spec;

	spec = TEAGLEDraw_PaintSpec(self, in_target);
	spec->uRGrad.fPaintType = SLIM_DRAW_PAINT_TYPE_RGRAD;
	spec->uRGrad.fSpread    = in_spread;
	spec->uRGrad.fStops   = in_stops;
	spec->uRGrad.fStopLen = in_stop_len;
	spec->uRGrad.fOrigin  = *(in_origin);
	spec->uRGrad.fRadius  = in_radius;
	spec->uRGrad.fFocal   = *(in_focal);
	spec->uRGrad.fMap     = *(in_tm);
	spec->uRGrad.fColorNum = in_num;
}


static slim_bool
slim_measure_inner_object_line(slim_fxp in_x, TMonoSegment* in_seg0, TMonoSegment* in_seg1, slim_fxp in_cl, slim_fxp in_cr)
{
	slim_fxp ix0, ix1;

	SLIM_FXP_MAX(ix0, in_cl, in_seg0->fIX);
	SLIM_FXP_MIN(ix1, in_cr, in_seg1->fIX);

	if (SLIM_FXP_LE(ix0, in_x) && SLIM_FXP_LE(in_x, ix1)) {
		return slim_true;
	}

	return slim_false;
}

static slim_bool
slim_measure_inner_object(TRasterizeCookie* in_cookie, slim_fxp in_x, slim_fxp in_y, TRect* in_clip, slim_word in_wc_mask)
{
	slim_bool ok;
	slim_fxp scanline;
	slim_fxp cl, cr, t;
	slim_int icl, icr;
	TActiveSegList* as_list;
	TMonoSegment**  seg;
	slim_int        len;

	ok = slim_false;

	SLIM_FXP_SET_INT(t, in_clip->fY);
	if (SLIM_FXP_LE(in_y, t)) {
		return slim_false;
	}

	SLIM_FXP_SET_INT(t, in_clip->fY + in_clip->fHeight );
	if (SLIM_FXP_LE(t, in_y)) {
		return slim_false;
	}

	SLIM_FXP_SET(scanline, in_y);
	icl = in_clip->fX;
	icr = in_clip->fX + in_clip->fWidth;
	SLIM_FXP_SET_INT(cl, icl);
	SLIM_FXP_SET_INT(cr, icr);

	seg     = TLinearArray_LockBuffer(&(in_cookie->fSegPtrs));
	len     = TLinearArray_Length(&(in_cookie->fSegPtrs));
	as_list = &(in_cookie->fActiveSegs);

	TActiveSegList_Set(as_list, seg, len);

	/* prepare fLastIX for the first scan */
	ok = TActiveSegList_PrepareScan(as_list, scanline, cSlim_fxp_one);
	if (!ok) { 
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	ok = slim_false;
	if (0 < as_list->fSegLen && 0 < as_list->fASLen) {
		slim_int  nspan, i, j;
		slim_word wc;

		TActiveSegList_UpdateSegments(as_list, scanline);
		nspan = as_list->fASLen-1;

		switch (nspan) {
		case 0:
			break;
		case 1:
			/* special case: single span (just for speedup) */
			ok = slim_measure_inner_object_line(in_x, as_list->fAS1[0], as_list->fAS1[1], cl, cr);
			break;
		default:
			/* general case */
			wc = 0;
			j  = 0;
			for (i=0; i<nspan; ++i) {
				wc += as_list->fAS1[i]->fDirection;

				if (wc&in_wc_mask) {
					if ((wc + as_list->fAS1[i+1]->fDirection)&in_wc_mask) {
						/* concatinate continuous range */
						j--;
					} else {
						ok = slim_measure_inner_object_line(in_x, as_list->fAS1[i+j], as_list->fAS1[i+1], cl, cr);
						if (ok) {
							break;
						}
						j = 0;
					}
				}
			}
			break;
		}
	}

 finish:
	TLinearArray_UnlockBuffer(&(in_cookie->fSegPtrs));

	return ok;
}

static slim_int
TEAGLEDraw_InnerPolygonList(TEAGLEDraw* self, 
						 TFXPCodeClass* in_pcls, TFXPCode* in_poly, 
						 TPaintSpecifier* in_pspec,
						 TRect *in_dirty,
						 TRect* in_bound, slim_fxp in_x, slim_fxp in_y)
{
	slim_int  err;
	slim_bool ok;
	TFXPCodeIterator iter;
	TPainter painter;

	err = SLIM_E_OK;

	ok = TPainter_Initialize(&(self->fClass->fPainterClass), &painter);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	TFXPCodeIterator_Initialize(&iter, in_pcls, in_poly);

	while (TFXPCodeIterator_Next(&iter)) {
		slim_int len;

		SLIM_ASSERT(SLIM_FXP_CODE_PATH_L == TFXPCodeIterator_ItemType(&iter));		
		len = TFXPCodeIterator_ParamLength(&iter)/SLIM_FXP_SIZEOF(TFXPTuple);
		if (len < 3) {
			continue;
		}

		ok = TPainter_PushPolygon(&painter, (TFXPTuple*)TFXPCodeIterator_Param(&iter), len);
		if (!ok) {
			SLIM_EAGLE_TRACE();
			err = SLIM_E_NOMEM;
			goto finish;
		}
	}
	

	ok = TPainter_StartPaint(&painter);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	if (!TRect_EAGLE_IntersectRect(in_dirty, in_bound, slim_nil)) {
		err = SLIM_E_NOTFOUND;
		goto finish;
	}

	ok = slim_measure_inner_object(&(painter.fClass->fRstCookie), in_x, in_y, in_dirty, in_pspec->uBase.fWindMask);
	if (!ok) {
		err = SLIM_E_NOTFOUND;
	} else {
		err = SLIM_E_OK;
	}

 finish:
	TPainter_EndPaint(&painter);
	TFXPCodeIterator_Finalize(&iter);
	TPainter_Finalize(&painter);

	return err;
}


/*
 * utility function
 */
slim_int
TEAGLEDraw_PointInPath(TEAGLEDraw* self, 
				  TFXPCodeClass* in_ccls, TFXPCode* in_code, 
				  slim_fxp in_x, slim_fxp in_y)
{
	slim_int  err;
	slim_bool draw_fill, draw_strk;
	TPathLinerStream strm;
	TFXPCodeClass vert_cls, poly_cls, tr_poly_cls;
	TDrawPathInfo info;
	TRect dirty;

	err = TEAGLEDraw_DrawPath_InitFXPCode(self, &vert_cls, &poly_cls, &tr_poly_cls);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		return err;
	}

	TEAGLEDraw_ShouldDrawWhich(self, &draw_fill, &draw_strk);

	err = TEAGLEDraw_PrepareDrawPath(self, in_ccls, in_code, &vert_cls, &poly_cls, &tr_poly_cls, &info, draw_fill, draw_strk, &strm, &dirty);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		goto finish;
	}

	err = SLIM_E_NOTFOUND;
	if (draw_fill) {
		if (!TRect_IsRectIn((TRect*)&cSlim_EAGLE_SafeBound, &(strm.fFillScreenBound))) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		err = TEAGLEDraw_InnerPolygonList(self, &tr_poly_cls, strm.fTrFill, &(self->fPaintSpecFill), &dirty, &(strm.fFillScreenBound), in_x, in_y);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}
	}

 finish:
	TEAGLEDraw_DrawPath_TidyFXPCode(self, &vert_cls, &poly_cls, &tr_poly_cls);

	return err;
}

#endif /* SLIM_CONFIG_USE_EAGLE */
