/*
	wave_graphics.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvpeer.h>

/* types */

/* variable */

/* tan(0..180) * 1000 */
SLIM_PRIVATE SLIM_ROM slim_int cWave_Tan1000_Table[] = {
	0, 17, 34, 52, 69, 87, 105, 122, 
	140, 158, 176, 194, 212, 230, 249, 267, 
	286, 305, 324, 344, 363, 383, 404, 424, 
	445, 466, 487, 509, 531, 554, 577, 600, 
	624, 649, 674, 700, 726, 753, 781, 809, 
	839, 869, 900, 932, 965, 999, 1035, 1072, 
	1110, 1150, 1191, 1234, 1279, 1327, 1376, 1428, 
	1482, 1539, 1600, 1664, 1732, 1804, 1880, 1962, 
	2050, 2144, 2246, 2355, 2475, 2605, 2747, 2904, 
	3077, 3270, 3487, 3732, 4010, 4331, 4704, 5144, 
	5671, 6313, 7115, 8144, 9514, 11430, 14300, 19081, 
	28636, 57289, -2147483647, -57289, -28636, -19081, -14300, -11430, 
	-9514, -8144, -7115, -6313, -5671, -5144, -4704, -4331, 
	-4010, -3732, -3487, -3270, -3077, -2904, -2747, -2605, 
	-2475, -2355, -2246, -2144, -2050, -1962, -1880, -1804, 
	-1732, -1664, -1600, -1539, -1482, -1428, -1376, -1327, 
	-1279, -1234, -1191, -1150, -1110, -1072, -1035, -1000, 
	-965, -932, -900, -869, -839, -809, -781, -753, 
	-726, -700, -674, -649, -624, -600, -577, -554, 
	-531, -509, -487, -466, -445, -424, -404, -383, 
	-363, -344, -324, -305, -286, -267, -249, -230, 
	-212, -194, -176, -158, -140, -122, -105, -87, 
	-69, -52, -34, -17,
};

/* macros */

#define TAN(x) cWave_Tan1000_Table[x % 180]

static void TGraphics_FillOval(TGraphics *self, TRect *in_r);
static void TGraphics_FrameOval(TGraphics *self, TRect *in_r, TColor *in_colors);
static slim_int TGraphics_ArcPolygon(TGraphics *self, TRect *in_r, slim_int *out_points);
static slim_int TGraphics_FindArcStartPosition(TGraphics *self, slim_int in_angle, slim_int in_cx, slim_int in_cy, slim_int in_count, slim_int *in_points);

typedef struct TLineInfo_ {
	slim_int dx;
	slim_int dy;
	slim_int sx;
	slim_int e;
	slim_int p;
	slim_int cnt;
	slim_int x0;

	slim_int start;
	slim_int end;
} TLineInfo;

static void SetupLineInfo (TLineInfo *out_info, slim_int x0, slim_int y0, slim_int x1, slim_int y1);
static slim_int ScanLine (TLineInfo *inout_info, slim_int y, slim_int *x0, slim_int *x1);
static slim_int SaveEdgeAndSort(TLineInfo **out_active, slim_int *edge, slim_int in_nEdge, slim_int x0, slim_int x1);

/* function */

slim_int
TWave_Graphics_Initialize(TWave *in_wave, slim_int in_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle)
{
	in_wave->fCharset = in_charset;
	in_wave->fFontFamily = slim_nil;
	if (in_fontfamily)
		in_wave->fFontFamily = String_NewSS(in_fontfamily, slim_strlen(in_fontfamily));
	if (in_fontstyle)
		slim_memcpy(&in_wave->fFontStyle, in_fontstyle, sizeof(in_wave->fFontStyle));

	in_wave->fCalc3DColorProc = slim_nil;

	TWave_SetSystemProc(in_wave, WAVE_SYSTEM_PROC_FINDFONT, waveFindFontPeer);
	TWave_SetSystemProc(in_wave, WAVE_SYSTEM_PROC_GETFONTINFO, waveGetFontInfoPeer);
	TWave_SetSystemProc(in_wave, WAVE_SYSTEM_PROC_GETTEXTWIDTH, waveGetTextWidthPeer);

	TWave_Screen_Initialize(in_wave);
	return 0;
}

slim_int
TWave_Graphics_Finalize(TWave *in_wave)
{
	TWave_Screen_Finalize(in_wave);
	if (in_wave->fFontFamily)
		TString_Delete(in_wave->fFontFamily);

	return 0;
}

void
TWave_Graphics_SetDefaultFontStyle(struct TWave_ *in_wave, slim_int in_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle)
{
	in_wave->fCharset = in_charset;
	if (in_wave->fFontFamily)
		TString_Delete(in_wave->fFontFamily);
	in_wave->fFontFamily = (in_fontfamily) ? String_NewSS(in_fontfamily, slim_strlen(in_fontfamily)) : slim_nil;
	slim_memset(&in_wave->fFontStyle, 0, sizeof(in_wave->fFontStyle));
	if (in_fontstyle)
		slim_memcpy(&in_wave->fFontStyle, in_fontstyle, sizeof(in_wave->fFontStyle));

	TWave_Screen_SetDefaultFontStyle(in_wave, in_charset, in_fontfamily, in_fontstyle);
}

/* TGraphics function */

void
TWave_Graphics_Calc3DColor(TWave *in_wave, TColor in_base, slim_bool in_raise, TColor *out_lt, TColor *out_rb)
{
	slim_int r, g, b;
	slim_int rb, rd, gb, gd, bb, bd;

	SLIM_ENTER(TWave_Graphics_Calc3DColor);

	if (in_wave->fCalc3DColorProc) {
		(*in_wave->fCalc3DColorProc)(in_wave, in_base, in_raise, out_lt, out_rb);
		return;
	}
#if 0
	rb = 255; rd = 102;
	gb = 255; gd = 102;
	bb = 255; bd = 102;
#else
	r = SLIM_ROUNDDOWN(SLIM_COLOR_PEEK_RED(in_base) + 26, 51);
	if (r == 255 || r == 0) {
		rb = 204;
		rd = 102;
	} else {
		rb = r + 51;
		rd = r - 51;
	}
	g = SLIM_ROUNDDOWN(SLIM_COLOR_PEEK_GREEN(in_base) + 26, 51);
	if (g == 255 || g == 0) {
		gb = 204;
		gd = 102;
	} else {
		gb = g + 51;
		gd = g - 51;
	}
	b = SLIM_ROUNDDOWN(SLIM_COLOR_PEEK_BLUE(in_base) + 26, 51);
	if (b == 255 || b == 0) {
		bb = 204;
		bd = 102;
	} else {
		bb = b + 51;
		bd = b - 51;
	}
#endif
	if (in_raise) {
		*out_lt = SLIM_COLOR_RGB(rb, gb, bb);
		*out_rb = SLIM_COLOR_RGB(rd, gd, bd);
	} else {
		*out_lt = SLIM_COLOR_RGB(rd, gd, bd);
		*out_rb = SLIM_COLOR_RGB(rb, gb, bb);
	}
}

slim_bool
TGraphics_IsRectVisible(TGraphics *self, TRect *in_r)
{
	TRect r;

	SLIM_ENTER(TGraphics_IsRectVisible);

	if (self->fVisibleRegion == slim_nil) {
		return slim_false;
	}
	TRect_SetRect(&r, in_r);
	TRect_Offset(&r, self->fXOrigin, self->fYOrigin);
	return (TRegion_IsIntersectRect(self->fVisibleRegion, &r) &&
			TRect_IntersectRect(&self->fClipRect, in_r, slim_nil)) ? slim_true : slim_false;
}

slim_bool
TGraphics_VisibleRect(TGraphics *self, TRect *out_r)
{
	TRect *rp;
	TRegion rgn;
	TRegionVisit visit;

	SLIM_ENTER(TGraphics_VisibleRect);

	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		goto empty_exit;
	}
	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		TRect_SetRect(out_r, rp);
		rp = TRegion_VisitNext(rgn, &visit);
		while (rp != slim_nil) {
			TRect_UnionRect(out_r, rp, out_r);
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
		SLIM_ASSERT(!TRect_IsEmpty(out_r));
		TRect_Offset(out_r, -self->fXOrigin, -self->fYOrigin);
		if (!TRect_IntersectRect(out_r, &self->fClipRect, out_r)) {
			goto empty_exit;
		}
		return slim_true;
	} else {
		/* rgn is empty. */
	}
empty_exit:
	TRect_SetXYWH(out_r, 0, 0, 0, 0);
	return slim_false;
}

void
TGraphics_Lock(TGraphics *self, slim_int in_hint)
{
	SLIM_ENTER(TGraphics_Lock);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_LOCK) != slim_nil) {
		TScreenContext context = (TGraphics_IsDirectScreen(self)) ? TGraphics_ScreenContext(self) : (TScreenContext)TGraphics_Screen(self);
		(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_LOCK))(context, in_hint);
	}

	if (self->fScreen->fLockCount == 0) {
		TWave_Cursor_DrawBackground(TGraphics_Wave(self));
	}
	self->fScreen->fLockCount++;
}

void
TGraphics_Unlock(TGraphics *self, slim_int in_hint)
{
	SLIM_ENTER(TGraphics_Unlock);

	if (self->fScreen->fLockCount > 0)
		self->fScreen->fLockCount--;
	if (self->fScreen->fLockCount == 0)
		TWave_Cursor_DrawCursor(TGraphics_Wave(self));
	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_UNLOCK) != slim_nil) {
		TScreenContext context = (TGraphics_IsDirectScreen(self)) ? TGraphics_ScreenContext(self) : (TScreenContext)TGraphics_Screen(self);
		(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_UNLOCK))(context, in_hint);
	}
}

void
TGraphics_Refresh(TGraphics *self)
{
	SLIM_ENTER(TGraphics_Refresh);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_REFRESH) != slim_nil) {
		TScreenContext context = (TGraphics_IsDirectScreen(self)) ? TGraphics_ScreenContext(self) : (TScreenContext)TGraphics_Screen(self);
		(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_REFRESH))(context);
	}
}

TFont
TGraphics_FindFont(TGraphics *self, slim_char *in_font_family, TFontStyle *in_style, slim_int in_charset)
{
	TFont font;

	SLIM_ENTER(TGraphics_FindFont);

	font = (*TWave_SystemProc(TGraphics_Wave(self), WAVE_SYSTEM_PROC_FINDFONT))(TGraphics_ScreenContext(self), in_font_family, in_style, in_charset);
	return font;
}

void
TGraphics_FontMetrics(TGraphics *self, TFont in_font, TFontMetrics *out_met)
{
	SLIM_ENTER(TGraphics_FontMetrics);

	if (in_font == self->fFont) {
		if (self->fFontMetrics.fHeight != -1) {
			slim_memcpy(out_met, &self->fFontMetrics, sizeof(TFontMetrics));
		} else {
			(*TWave_SystemProc(TGraphics_Wave(self), WAVE_SYSTEM_PROC_GETFONTINFO))(TGraphics_ScreenContext(self), in_font, out_met);
			slim_memcpy(&self->fFontMetrics, out_met, sizeof(TFontMetrics));
		}
	} else {
		(*TWave_SystemProc(TGraphics_Wave(self), WAVE_SYSTEM_PROC_GETFONTINFO))(TGraphics_ScreenContext(self), in_font, out_met);
	}
}

slim_int
TGraphics_CharsWidth(TGraphics *self, TFont in_font, slim_char *in_chars, slim_int in_offset, slim_int in_len)
{
	SLIM_ENTER(TGraphics_CharsWidth);

	return (*TWave_SystemProc(TGraphics_Wave(self), WAVE_SYSTEM_PROC_GETTEXTWIDTH))(TGraphics_ScreenContext(self), in_chars + in_offset, in_len, in_font);
}

void
TGraphics_DrawChars(TGraphics *self, slim_char *in_chars, slim_int in_offset, slim_int in_len, slim_int in_x, slim_int in_y)
{
	TRect txtr, r, *rp, clip;
	TFont font;
	TFontMetrics met;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;
	TScreenContext context;

	SLIM_ENTER(TGraphics_DrawChars);

	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}
	context = (TGraphics_IsDirectScreen(self)) ? TGraphics_ScreenContext(self) : (TScreenContext)TGraphics_Screen(self);

	in_x += self->fXOrigin;
	in_y += self->fYOrigin;
	if (TRegion_BeginVisit(rgn, &visit)) {
		TGraphics_ClipRect(self, &clip);
		TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
		TGraphics_ScreenClipRect(self, &r);
		if (TRect_IntersectRect(&r, &clip, &clip)) {
			slim_int offset_x, offset_y, x, y;

			txtr.fX = in_x;
			txtr.fY = in_y;
			font = TGraphics_Font(self);
			TGraphics_FontMetrics(self, font, &met);
#if 1
			txtr.fWidth= TGraphics_CharsWidth(self,font,in_chars,in_offset,in_len);
#else
			txtr.fWidth = in_len * met.fMaxWidth;
#endif
			txtr.fHeight = met.fHeight;
			rp = TRegion_VisitFirst(rgn, &visit);
			if (!TRect_IntersectRect(&txtr, &clip, &txtr)) {
				rp = slim_nil;
			}
			/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
			offset_x = r.fX;
			offset_y = r.fY;
			x = in_x - offset_x;
			y = in_y - offset_y;
			while (rp != slim_nil) {
				if (TRect_IntersectRect(&txtr, rp, &r)) {
					TRect_Offset(&r, -offset_x, -offset_y);
					SLIM_LOG_FUNCENTER(TGraphics, ScreenProc, self, ("DrawText len=%d %d", in_len, *in_chars));
					(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_DRAWTEXT))(context, x, y, in_chars + in_offset, in_len, color, font, &r);
					SLIM_LOG_FUNCEXIT((""));
				}
				rp = TRegion_VisitNext(rgn, &visit);
			}
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

void
TGraphics_GetPixels(TGraphics *self, TWWWPixelMap *out_pixmap, TRect *in_dest, TRect *in_src)
{
	slim_int x, y;
	TRect r, clip;
	TScreenContext context;
	slim_int rowbytes;
	void *pixmap;

	SLIM_ENTER(TGraphics_GetPixels);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_GETPIXELS) == slim_nil)
		return;
	if (in_src->fWidth == 0 || in_src->fHeight == 0)
		return;
	if (in_src->fWidth != in_dest->fWidth || in_src->fHeight != in_dest->fHeight)
		return;
	TRect_SetRect(&r, in_src);
	TGraphics_ScreenClipRect(self, &clip);
	if (!TRect_IntersectRect(&clip, &r, &r))
		return;
	x = r.fX - clip.fX;
	y = r.fY - clip.fY;
	r.fX = in_dest->fX + (in_dest->fWidth - r.fWidth);
	r.fY = in_dest->fY + (in_dest->fHeight - r.fHeight);
	if (TGraphics_IsDirectScreen(self)) {
		context = TGraphics_ScreenContext(self);
		pixmap = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	} else {
		context = (TScreenContext)TGraphics_Screen(self);
		pixmap = out_pixmap;
	}
	rowbytes = SLIM_ROUNDUP_P2(TWWWPixelMap_BytesPerPixel(out_pixmap) * out_pixmap->fWidth, SLIM_WWWPIXMAP_SCANLINEALIGN);
	(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_GETPIXELS))(context, x, y, pixmap, rowbytes, &r);
	if (pixmap != out_pixmap)
		TWWWPixelMap_UnlockPixel(out_pixmap);
}

void
TGraphics_BitBlt(TGraphics *self, TRect *in_dest, TWWWPixelMap *in_pixmap, TRect *in_src)
{
	TRect r1, r2, *rp, src, dest, clip;
	TRegion rgn;
	TRegionVisit visit;
	TScreenContext context;
	slim_int width, height, offset_x, offset_y;
	void *pixmap, *mask;

	SLIM_ENTER(TGraphics_BitBlt);

	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}

	TGraphics_ClipRect(self, &clip);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r1);
	if (!TRect_IntersectRect(&r1, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r1.fX;
	offset_y = r1.fY;

	TRect_SetRect(&dest, in_dest);
	TRect_Offset(&dest, self->fXOrigin, self->fYOrigin);
	if (!TRect_IntersectRect(&clip, &dest, &r1)) {
		return;
	}

	width = in_pixmap->fWidth;
	height = in_pixmap->fHeight;
	if (TGraphics_IsDirectScreen(self)) {
		context = TGraphics_ScreenContext(self);
		pixmap = TWWWPixelMap_LockPixel(in_pixmap, &mask, slim_nil);
		if (TWWWPixelMap_IsAllOpaque(in_pixmap)) {
			mask = slim_nil;
		} else if (mask == slim_nil) {
			mask = pixmap;
		}
	} else {
		context = (TScreenContext)TGraphics_Screen(self);
		pixmap = in_pixmap;
		mask = slim_nil;
	}
	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			if (TRect_IntersectRect(&r1, rp, &r2)) {
				TRect_SetRect(&src, &r2);
				TRect_Offset(&src, -dest.fX, -dest.fY);
				TRect_Offset(&src, in_src->fX, in_src->fY);
				TRect_Offset(&r2, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_BITBLT))(context, src.fX, src.fY, pixmap, mask, width, height, &r2);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
	if (pixmap != in_pixmap)
		TWWWPixelMap_UnlockPixel(in_pixmap);
}

static void
TGraphics_StretchBlt_Alternative(TGraphics *self, TRect *in_dest, TWWWPixelMap *in_pixmap, TRect *in_src)
{
	TWWWPixelMap tmp, src_pixmap;
	slim_int valid_lines;
	TRect tmp_rect, r1;

	SLIM_ENTER(TGraphics_StretchBlt_Internal);

	if (self->fVisibleRegion == slim_nil) {
		return;
	}

	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0){
		return;
	}

	TRect_SetXYWH(&r1, 0, 0, in_pixmap->fWidth, in_pixmap->fHeight);
	if (!TRect_IsRectIn(&r1, in_src)){
		return;
	}

	if (in_dest->fWidth == in_src->fWidth
		&& in_dest->fHeight == in_src->fHeight) {
		TGraphics_BitBlt(self, in_dest, in_pixmap, in_src);
		return;
	}

	if (!TRect_IntersectRect(in_dest, &self->fClipRect, &r1)) {
		return;
	}

	if (in_pixmap->fValidLines <= in_src->fY){
		return;
	}

	TRect_SetRect(&tmp_rect, in_dest);
	tmp_rect.fX = tmp_rect.fY = 0;
	TWWWPixelMap_Initialize(&tmp, &TGraphics_Wave(self)->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(&tmp, in_pixmap->fPixelMapType);
	TWWWPixelMap_SetSize(&tmp, in_dest->fWidth, in_dest->fHeight);
	if (in_src->fY + in_src->fHeight > in_pixmap->fValidLines){
		valid_lines = in_pixmap->fValidLines - in_src->fY;
	}else{
		valid_lines = in_src->fHeight;
	}
	SLIM_ASSERT(valid_lines <= in_src->fHeight);
	tmp.fValidLines = valid_lines * in_dest->fHeight / in_src->fHeight;
	if (in_src->fWidth == in_pixmap->fWidth && in_src->fHeight == in_pixmap->fHeight){
		/* src pixmap size is original size. resize in_pixmap to tmp. */
		if (TWWWPixelMap_Resize(in_pixmap, tmp_rect.fWidth, tmp_rect.fHeight, &tmp)) {
			TGraphics_BitBlt(self, in_dest, &tmp, &tmp_rect);
		}
	} else {
		/* create src_pixmap as prtial pixmap of in_pixmap and resize src_pixmap to tmp. */
		TWWWPixelMap_Initialize(&src_pixmap, &TGraphics_Wave(self)->fWWWPixelMapClassPool);
		TWWWPixelMap_SetType(&src_pixmap, in_pixmap->fPixelMapType);
		TWWWPixelMap_SetSize(&src_pixmap, in_src->fWidth, in_src->fHeight);
		src_pixmap.fValidLines = valid_lines;
		if (TWWWPixelMap_AllocPixels(&src_pixmap)) {
			TWWWPixelMap_CopyPartialToSameType(in_pixmap, in_src->fX, in_src->fY, &src_pixmap);
			if (TWWWPixelMap_Resize(&src_pixmap, tmp_rect.fWidth, tmp_rect.fHeight, &tmp)) {
				TGraphics_BitBlt(self, in_dest, &tmp, &tmp_rect);
			}
		}
		TWWWPixelMap_Finalize(&src_pixmap);
	}
	TWWWPixelMap_Finalize(&tmp);
}


void
#ifdef USE_EXT_RESIZE
TGraphics_StretchBlt(TGraphics *self, TRect *in_src_rect, TRect *in_dest, TWWWPixelMap *in_pixmap, TRect *in_src)
#else /* USE_EXT_RESIZE */
TGraphics_StretchBlt(TGraphics *self, TRect *in_dest, TWWWPixelMap *in_pixmap, TRect *in_src)
#endif /* USE_EXT_RESIZE */
{
	TRect r1, r2, *rp, src, dest, clip;
	TRegion rgn;
	TRegionVisit visit;
	TScreenContext context;
	slim_int width, height, offset_x, offset_y;
	void *pixmap, *mask;

	SLIM_ENTER(TGraphics_StretchBlt);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_STRETCHBLT) == slim_nil) {
		TGraphics_StretchBlt_Alternative(self, in_dest, in_pixmap, in_src);
		return;
	}

	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}

	TGraphics_ClipRect(self, &clip);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r1);
	if (!TRect_IntersectRect(&r1, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r1.fX;
	offset_y = r1.fY;

	TRect_SetRect(&dest, in_dest);
	TRect_Offset(&dest, self->fXOrigin, self->fYOrigin);
	if (!TRect_IntersectRect(&clip, &dest, &r1)) {
		return;
	}

	width = in_pixmap->fWidth;
	height = in_pixmap->fHeight;
	if (TGraphics_IsDirectScreen(self)) {
		context = TGraphics_ScreenContext(self);
		pixmap = TWWWPixelMap_LockPixel(in_pixmap, &mask, slim_nil);
		if (TWWWPixelMap_IsAllOpaque(in_pixmap)) {
			mask = slim_nil;
		} else if (mask == slim_nil) {
			mask = pixmap;
		}
	} else {
		context = (TScreenContext)TGraphics_Screen(self);
		pixmap = in_pixmap;
		mask = slim_nil;
	}
	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			if (TRect_IntersectRect(&r1, rp, &r2)) {
				TRect_SetRect(&src, &r2);
				TRect_Offset(&src, -dest.fX, -dest.fY);
				if (dest.fWidth > 0 && dest.fHeight > 0) {
					TRect_Resize(&src, dest.fWidth, dest.fHeight, in_src->fWidth, in_src->fHeight);
					if (src.fWidth == 0 && dest.fWidth > 0) {
						src.fWidth = 1;
						src.fX -= 1;
					}
					if (src.fHeight == 0 && dest.fHeight > 0) {
						src.fHeight = 1;
						src.fY -= 1;
					}
				}
				TRect_Offset(&src, in_src->fX, in_src->fY);
				if (src.fX < 0)
					src.fX = 0;
				if (src.fY < 0)
					src.fY = 0;
				TRect_Offset(&r2, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_STRETCHBLT))(context, &src, pixmap, mask, width, height, &r2);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
	if (pixmap != in_pixmap)
		TWWWPixelMap_UnlockPixel(in_pixmap);
}

void
TGraphics_CopyArea(TGraphics *self, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	slim_int offset_x, offset_y;
	TRect r1, r2, *rp, clip;
	TRegion rgn;
	TRegionVisit visit;
	TScreenContext context;

	SLIM_ENTER(TGraphics_CopyArea);

	SLIM_ASSERT(SLIM_IF_THEN(in_dx != 0, in_dy == 0) || SLIM_IF_THEN(in_dy != 0, in_dx == 0));

	if (self->fVisibleRegion == slim_nil) {
		return;
	}

	TGraphics_ClipRect(self, &r1);
	TRect_Offset(&r1, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r2);
	if (!TRect_IntersectRect(&r1, &r2, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r2.fX;
	offset_y = r2.fY;

	TRect_SetRect(&r1, in_r);
	TRect_Offset(&r1, self->fXOrigin, self->fYOrigin);
	if (!TRect_IntersectRect(&r1, &clip, &r2))
		return;

	SLIM_FROM_PUSH(SLIM_WAVE_FROM_GRAPHICS);
	rgn = TRegion_Duplicate(self->fVisibleRegion);
	SLIM_FROM_POP();
	if (rgn == slim_nil) {
		return;
	}

	if (!TRegion_IntersectRect(rgn, &r2)) {
		goto escape;
	}
	TRegion_Offset(rgn, in_dx, in_dy);
	if (!TRegion_IntersectRegion(rgn, self->fVisibleRegion)) {
		goto escape;
	}
	if (!TRegion_IntersectRect(rgn, &clip)) {
		goto escape;
	}
	context = (TGraphics_IsDirectScreen(self)) ? TGraphics_ScreenContext(self) : (TScreenContext)TGraphics_Screen(self);

	if (in_dx != 0) {
		TRegion_Sort(rgn, slim_true);
		if (TRegion_BeginVisit(rgn, &visit)) {
			if (in_dx < 0) {
				rp = TRegion_VisitFirst(rgn, &visit);
				while (rp != slim_nil) {
					TRect_SetRect(&r1, rp);
					TRect_Offset(&r1, -in_dx - offset_x, -in_dy - offset_y);
					TRect_UnionRect(&r1, rp, &r1);
					(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_COPYAREA))(context, &r1, in_dx, in_dy);
					rp = TRegion_VisitNext(rgn, &visit);
				}
			} else {
				rp = TRegion_VisitLast(rgn, &visit);
				while (rp != slim_nil) {
					TRect_SetRect(&r1, rp);
					TRect_Offset(&r1, -in_dx - offset_x, -in_dy - offset_y);
					TRect_UnionRect(&r1, rp, &r1);
					(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_COPYAREA))(context, &r1, in_dx, in_dy);
					rp = TRegion_VisitPrev(rgn, &visit);
				}
			}
			TRegion_EndVisit(rgn, &visit);
		} else {
			/* rgn is empty. so do nothing. */
		}
	}else if (in_dy != 0) {
		TRegion_Sort(rgn, slim_false);
		if (TRegion_BeginVisit(rgn, &visit)) {
			if (in_dy < 0) {
				rp = TRegion_VisitFirst(rgn, &visit);
				while (rp != slim_nil) {
					TRect_SetRect(&r1, rp);
					TRect_Offset(&r1, -in_dx - offset_x, -in_dy - offset_y);
					TRect_UnionRect(&r1, rp, &r1);
					(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_COPYAREA))(context, &r1, in_dx, in_dy);
					rp = TRegion_VisitNext(rgn, &visit);
				}
			}else{
				rp = TRegion_VisitLast(rgn, &visit);
				while (rp != slim_nil) {
					TRect_SetRect(&r1, rp);
					TRect_Offset(&r1, -in_dx - offset_x, -in_dy - offset_y);
					TRect_UnionRect(&r1, rp, &r1);
					(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_COPYAREA))(context, &r1, in_dx, in_dy);
					rp = TRegion_VisitPrev(rgn, &visit);
				}
			}
			TRegion_EndVisit(rgn, &visit);
		} else {
			/* rgn is empty. so do nothing. */
		}
	}
escape:
	TRegion_Delete(rgn);
}

void
TGraphics_DrawVHLine(TGraphics *self, slim_int in_x0, slim_int in_y0, slim_int in_x1, slim_int in_y1, slim_int *inout_cnt)
{
	TRect r;
	TColor csave;
	SLIM_ENTER(TGraphics_DrawVHLine);

	/* This function is used only for vertical/horizontal line */
	SLIM_ASSERT(in_x0 == in_x1 || in_y0 == in_y1);

	if( (in_x0 > in_x1) || (in_y0 > in_y1) ){
		return;
	}

	if (TGraphics_PenProc(self) == slim_nil) {
		TRect_SetXYWH(&r, in_x0, in_y0, in_x1 - in_x0, in_y1 - in_y0);
		if (in_x1 == in_x0)
			r.fWidth = 1;
		else
			r.fHeight = 1;
		TGraphics_FillRect(self, &r);
		return;
	}
	csave = TGraphics_Color(self);
	TRect_SetXYWH(&r, in_x0, in_y0, 1, 1);
	if (in_x0 == in_x1) {
		slim_int y;
		if (in_y1 < in_y0) {
			y = in_y0;
			in_y0 = in_y1;
			in_y1 = y;
		}
		for (y = in_y0; y < in_y1; y++) {
			r.fY = y;
			TGraphics_SetColor(self, TGraphics_PenColor(self, (*inout_cnt)++, r.fX, r.fY));
			TGraphics_FillRect(self, &r);
		}
	} else {
		slim_int x;
		if (in_x1 < in_x0) {
			x = in_x0;
			in_x0 = in_x1;
			in_x1 = x;
		}
		for (x = in_x0; x < in_x1; x++) {
			r.fX = x;
			TGraphics_SetColor(self, TGraphics_PenColor(self, (*inout_cnt)++, r.fX, r.fY));
			TGraphics_FillRect(self, &r);
		}
	}
	TGraphics_FillRect(self, &r);
	TGraphics_SetColor(self, csave);
}

static void
TGraphics_DrawLine_Alternative(TGraphics *self, slim_int in_x0, slim_int in_y0, slim_int in_x1, slim_int in_y1)
{
	/*	(0, 0, 2, 1) and (2, 1, 0, 0) are not the same.
		       oo (2,1)				        o (2,1)
		(0,0) o						(0,0) oo			*/

	slim_int  dx, dy, sx, sy, e, ddx, ddy, p, cnt;

	SLIM_ENTER(TGraphics_DrawLine);

	if (in_x0 > in_x1)
		in_x0--;
	else if (in_x0 != in_x1)
		in_x1--;
	if (in_y0 > in_y1)
		in_y0--;
	else if (in_y0 != in_y1)
		in_y1--;
	cnt = 0;
	sx = 1;
	sy = 1;
	dx = in_x1 - in_x0;
	dy = in_y1 - in_y0;
	if (dx < 0) {
		dx = - dx;
		sx = -sx;
	}
	if (dy < 0) {
		dy = - dy;
		sy = -sy;
	}

	if (dx > dy) {
		if (dy != 0) {
			p = in_x0;
			e  = - dx;
			ddx = - (dx << 1);
			ddy = + (dy << 1);
			while (dx-- > 0) {
				e += ddy;
				if (e >= 0) {
					if (sx > 0) {
						TGraphics_DrawVHLine(self, p, in_y0, in_x0 + 1, in_y0, &cnt);
					} else {
						TGraphics_DrawVHLine(self, in_x0, in_y0, p + 1, in_y0, &cnt);
					}
					in_y0 += sy;
					e += ddx;
					p = in_x0 + sx;
				}
				in_x0 += sx;
			}
		} else {
			p = in_x1;
			sx = -sx;
		}
		if (sx > 0) {
			TGraphics_DrawVHLine(self, p, in_y0, in_x0 + 1, in_y0, &cnt);
		} else {
			TGraphics_DrawVHLine(self, in_x0, in_y0, p + 1, in_y0, &cnt);
		}
	} else {
		if (dx != 0) {
			p = in_y0;
			e  = - dy;
			ddy = - (dy << 1);
			ddx = + (dx << 1);
			while (dy-- > 0) {
				e += ddx;
				if (e >= 0) {
					if (sy > 0) {
						TGraphics_DrawVHLine(self, in_x0, p, in_x0, in_y0 + 1, &cnt);
					} else {
						TGraphics_DrawVHLine(self, in_x0, in_y0, in_x0, p + 1, &cnt);
					}
					in_x0 += sx;
					e += ddy;
					p = in_y0 + sy;
				}
				in_y0 += sy;
			}
		} else {
			p = in_y1;
			sy = -sy;
		}
		if (sy > 0) {
			TGraphics_DrawVHLine(self, in_x0, p, in_x0, in_y0 + 1, &cnt);
		} else {
			TGraphics_DrawVHLine(self, in_x0, in_y0, in_x0, p + 1, &cnt);
		}
	}
}

void
TGraphics_DrawLine(TGraphics *self, slim_int in_x0, slim_int in_y0, slim_int in_x1, slim_int in_y1)
{
	TRect clip, r, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;
	slim_int offset_x, offset_y;

	SLIM_ENTER(TGraphics_DrawLine);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_DRAWLINE) == slim_nil || TGraphics_PenProc(self) != slim_nil) {
		TGraphics_DrawLine_Alternative(self, in_x0, in_y0, in_x1, in_y1);
		return;
	}
	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}

	TGraphics_ClipRect(self, &clip);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r);
	if (!TRect_IntersectRect(&r, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r.fX;
	offset_y = r.fY;

	in_x0 += self->fXOrigin - offset_x;
	in_x1 += self->fXOrigin - offset_x;
	in_y0 += self->fYOrigin - offset_y;
	in_y1 += self->fYOrigin - offset_y;
	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			if (TRect_IntersectRect(&clip, &r, &r)) {
				TRect_Offset(&r, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_DRAWLINE))(TGraphics_ScreenContext(self), in_x0, in_y0, in_x1, in_y1, &r, color);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

static void
TGraphics_FrameRect_Alternative(TGraphics *self, TRect *in_r, slim_int in_thick)
{
	TRect r;
	slim_int cnt, i;

	SLIM_ENTER(TGraphics_FrameRect);

	/* top */
	TRect_SetRect(&r, in_r);
	r.fHeight = 1;
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		TGraphics_DrawVHLine(self, r.fX + i, r.fY + i, r.fX + r.fWidth - i, r.fY + i, &cnt);
	}
	/* left */
	TRect_SetRect(&r, in_r);
	r.fWidth = 1;
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		TGraphics_DrawVHLine(self, r.fX + i, r.fY + i, r.fX + i, r.fY + r.fHeight - i, &cnt);
	}

	/* bottom */
	TRect_SetXYWH(&r, in_r->fX, in_r->fY + in_r->fHeight - 1, in_r->fX + in_r->fWidth, 0); /* fWidth/fHeight is not width/height but p2 */
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		r.fX++;
		if (r.fX >= r.fWidth - i)
			break;
		TGraphics_DrawVHLine(self, r.fX, r.fY - i, r.fWidth - i, r.fY - i, &cnt);
	}

	/* right */
	TRect_SetXYWH(&r, in_r->fX + in_r->fWidth - 1, in_r->fY, 0, in_r->fY + in_r->fHeight); /* fWidth/fHeight is not width/height but p2 */
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		r.fY++;
		if (r.fY >= r.fHeight - i)
			break;
		TGraphics_DrawVHLine(self, r.fX - i, r.fY, r.fX - i, r.fHeight - i, &cnt);
	}
}

void
TGraphics_FrameRect(TGraphics *self, TRect *in_rect, slim_int in_thick)
{
	slim_int offset_x, offset_y;
	TRect clip, r, r0, r1, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;

	SLIM_ENTER(TGraphics_FrameRect);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FRAMERECT) == slim_nil || TGraphics_PenProc(self) != slim_nil) {
		TGraphics_FrameRect_Alternative(self, in_rect, in_thick);
		return;
	}
	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}

	TGraphics_ClipRect(self, &clip);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r);
	if (!TRect_IntersectRect(&r, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r.fX;
	offset_y = r.fY;

	TRect_SetRect(&r, in_rect);
	TRect_Offset(&r, self->fXOrigin, self->fYOrigin);
	TRect_SetRect(&r0, &r);
	TRect_Offset(&r0, -offset_x, -offset_y);
	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r1, rp);
			if (TRect_IntersectRect(&r, &r1, &r1)) {
				if (TRect_IntersectRect(&clip, &r1, &r1)) {
					TRect_Offset(&r1, -offset_x, -offset_y);
					(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FRAMERECT))(TGraphics_ScreenContext(self), &r0, &r1, color, in_thick);
				}
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

/**
 * Draws the frame. 
 * The thick of each frame edge is specified by the in_edges[SLIM_EDGES].
 * The frame is drawn inside the rectangle in_rect. 
 */
void
TGraphics_FrameRectEdges(TGraphics *self, TRect *in_rect, slim_int in_edges[SLIM_EDGES])
{
	TRect ir;
	TRect frames[4];
	int n;

	SLIM_ENTER(TGraphics_FrameRectEdges);

	TRect_SetRect(&ir, in_rect);
	TRect_InsetEdgesA(&ir, in_edges);
	if (ir.fWidth <= 0 || ir.fHeight <= 0) {
		TGraphics_FillRect(self, in_rect);
	} else {
		n = TRect_SubRect(in_rect, &ir, frames);
		while (n--) {
			TGraphics_FillRect(self, &frames[n]);
		}
	}
}

void
TGraphics_FillRect(TGraphics *self, TRect *in_r)
{
	slim_int offset_x, offset_y;
	TRect clip, r1, r2, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;
	TScreenContext context;

	SLIM_ENTER(TGraphics_FillRect);

	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
#ifndef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}
#endif

	TGraphics_ClipRect(self, &clip);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r1);
	if (!TRect_IntersectRect(&r1, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r1.fX;
	offset_y = r1.fY;

	TRect_SetRect(&r1, in_r);
	TRect_Offset(&r1, self->fXOrigin, self->fYOrigin);
	if (!TRect_IntersectRect(&clip, &r1, &r1)) {
		return;
	}
	context = (TGraphics_IsDirectScreen(self)) ? TGraphics_ScreenContext(self) : (TScreenContext)TGraphics_Screen(self);

	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			if (TRect_IntersectRect(&r1, rp, &r2)) {
				TRect_Offset(&r2, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FILLRECT))(context, &r2, color);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

void
TGraphics_FrameRoundRect(TGraphics *self, TRect *in_r, TRect *in_round)
{
	TRect r0;
	slim_int cnt;

	/* Uppler Left */
	TRect_SetXYWH(&r0, in_r->fX, in_r->fY, in_round->fWidth, in_round->fHeight);
	TGraphics_FrameArc(self, &r0, 90, 90);

	/* left */
	cnt = 0;
	TGraphics_DrawVHLine(self, in_r->fX, in_r->fY + in_round->fHeight / 2, in_r->fX, in_r->fY + in_r->fHeight - in_round->fHeight / 2, &cnt);

	/* Lower Left */
	TRect_SetXYWH(&r0, in_r->fX, in_r->fY + in_r->fHeight - in_round->fHeight, in_round->fWidth, in_round->fHeight);
	TGraphics_FrameArc(self, &r0, 180, 90);

	/* upper */
	cnt = 0;
	TGraphics_DrawVHLine(self, in_r->fX + in_round->fWidth / 2, in_r->fY, in_r->fX + in_r->fWidth - in_round->fWidth / 2, in_r->fY, &cnt);

	/* lower */
	cnt = 0;
	TGraphics_DrawVHLine(self, in_r->fX + in_round->fWidth / 2, in_r->fY + in_r->fHeight - 1, in_r->fX + in_r->fWidth - in_round->fWidth / 2, in_r->fY + in_r->fHeight - 1, &cnt);

	/* Upper Right */
	TRect_SetXYWH(&r0, in_r->fX + in_r->fWidth - in_round->fWidth, in_r->fY, in_round->fWidth, in_round->fHeight);
	TGraphics_FrameArc(self, &r0, 0, 90);

	/* right */
	cnt = 0;
	TGraphics_DrawVHLine(self, in_r->fX + in_r->fWidth - 1, in_r->fY + in_round->fHeight / 2, in_r->fX + in_r->fWidth - 1, in_r->fY + in_r->fHeight - in_round->fHeight / 2, &cnt);

	/* Lower Right */
	TRect_SetXYWH(&r0, in_r->fX + in_r->fWidth - in_round->fWidth, in_r->fY + in_r->fHeight - in_round->fHeight, in_round->fWidth, in_round->fHeight);
	TGraphics_FrameArc(self, &r0, 270, 90);
}

void
TGraphics_FillRoundRect(TGraphics *self, TRect *in_r, TRect *in_round)
{
	TRect r0;

	/* Uppler Left */
	TRect_SetXYWH(&r0, in_r->fX, in_r->fY, in_round->fWidth, in_round->fHeight);
	TGraphics_FillArc(self, &r0, 90, 90);

	/* left */
	TRect_SetXYWH(&r0, in_r->fX, in_r->fY + in_round->fHeight / 2, in_round->fWidth / 2, in_r->fHeight - in_round->fHeight);
	TGraphics_FillRect(self, &r0);

	/* Lower Left */
	TRect_SetXYWH(&r0, in_r->fX, in_r->fY + in_r->fHeight - in_round->fHeight, in_round->fWidth, in_round->fHeight);
	TGraphics_FillArc(self, &r0, 180, 90);

	/* center */
	TRect_SetXYWH(&r0, in_r->fX + in_round->fWidth / 2, in_r->fY, in_r->fWidth - in_round->fWidth, in_r->fHeight);
	TGraphics_FillRect(self, &r0);

	/* Upper Right */
	TRect_SetXYWH(&r0, in_r->fX + in_r->fWidth - in_round->fWidth, in_r->fY, in_round->fWidth, in_round->fHeight);
	TGraphics_FillArc(self, &r0, 0, 90);

	/* right */
	TRect_SetXYWH(&r0, in_r->fX + in_r->fWidth - in_round->fWidth / 2, in_r->fY + in_round->fHeight / 2, in_round->fWidth / 2, in_r->fHeight - in_round->fHeight);
	TGraphics_FillRect(self, &r0);

	/* Lower Right */
	TRect_SetXYWH(&r0, in_r->fX + in_r->fWidth - in_round->fWidth, in_r->fY + in_r->fHeight - in_round->fHeight, in_round->fWidth, in_round->fHeight);
	TGraphics_FillArc(self, &r0, 270, 90);
}

void
TGraphics_Frame3DRect(TGraphics *self, TRect *in_r, slim_bool in_raise, slim_int in_thick)
{
	TRect r;
	TColor csave, c_lt, c_rb;
	slim_int cnt, i;

	SLIM_ENTER(TGraphics_Frame3DRect);

	csave = TGraphics_Color(self);
	TWave_Graphics_Calc3DColor(TGraphics_Wave(self), csave, in_raise, &c_lt, &c_rb);

	TGraphics_SetColor(self, c_lt);
	/* top */
	TRect_SetRect(&r, in_r);
	r.fHeight = 1;
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		TGraphics_DrawVHLine(self, r.fX + i, r.fY + i, r.fX + r.fWidth - i, r.fY + i, &cnt);
	}
	/* left */
	TRect_SetRect(&r, in_r);
	r.fWidth = 1;
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		TGraphics_DrawVHLine(self, r.fX + i, r.fY + i, r.fX + i, r.fY + r.fHeight - i, &cnt);
	}

	TGraphics_SetColor(self, c_rb);
	/* bottom */
	TRect_SetXYWH(&r, in_r->fX, in_r->fY + in_r->fHeight - 1, in_r->fX + in_r->fWidth, 0); /* fWidth/fHeight is not width/height but p2 */
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		r.fX++;
		if (r.fX >= r.fWidth - i)
			break;
		TGraphics_DrawVHLine(self, r.fX, r.fY - i, r.fWidth - i, r.fY - i, &cnt);
	}

	/* right */
	TRect_SetXYWH(&r, in_r->fX + in_r->fWidth - 1, in_r->fY, 0, in_r->fY + in_r->fHeight); /* fWidth/fHeight is not width/height but p2 */
	for (i = 0; i < in_thick; i++) {
		cnt = i;
		r.fY++;
		if (r.fY >= r.fHeight - i)
			break;
		TGraphics_DrawVHLine(self, r.fX - i, r.fY, r.fX - i, r.fHeight - i, &cnt);
	}
	TGraphics_SetColor(self, csave);
}

void
TGraphics_Fill3DRect(TGraphics *self, TRect *in_r, slim_bool in_raise, slim_int in_thick)
{
	TRect r;
	TColor csave, c_lt, c_rb;
	slim_int x01, y01, x02, x11, y11, y12;

	SLIM_ENTER(TGraphics_Fill3DRect);

	csave = TGraphics_Color(self);
	TRect_SetXYWH(&r, in_r->fX + in_thick, in_r->fY + in_thick, in_r->fWidth - in_thick * 2, in_r->fHeight - in_thick * 2);
	TGraphics_FillRect(self, &r);

	TWave_Graphics_Calc3DColor(TGraphics_Wave(self), csave, in_raise, &c_lt, &c_rb);
	TGraphics_SetColor(self, c_lt);
	TRect_SetRect(&r, in_r);
	r.fHeight = in_thick;
	TGraphics_FillRect(self, &r);
	TRect_SetRect(&r, in_r);
	r.fWidth = in_thick;
	TGraphics_FillRect(self, &r);
	TGraphics_SetColor(self, c_rb);

	x01 = in_r->fX;
	y01 = in_r->fY + in_r->fHeight - 1;
	x02 = x01 + in_r->fWidth;
	x11 = in_r->fX + in_r->fWidth - 1;
	y11 = in_r->fY;
	y12 = y11 + in_r->fHeight;
	while (in_thick-- > 0) {
		TRect_SetXYWH(&r, x01, y01, x02 - x01, 1);
		TGraphics_FillRect(self, &r);
		x01++;
		y01--;
		TRect_SetXYWH(&r, x11, y11, 1, y12 - y11);
		TGraphics_FillRect(self, &r);
		y11++;
		x11--;
	}
	TGraphics_SetColor(self, csave);
}

static void
TGraphics_FramePolygon_Alternative(TGraphics *self, slim_int in_count, slim_int *in_points, slim_int in_rule)
{
	slim_int i, x1, y1, x2, y2, *p;
	SLIM_ENTER(TGraphics_FramePolygon);

	SLIM_ASSERT(in_count >= 2 && in_points != slim_nil);

	p = in_points;
	x1 = *p++;
	y1 = *p++;
	for (i = 1; i < in_count; i++) {
		x2 = *p++;
		y2 = *p++;
		TGraphics_DrawLine(self, x1, y1, x2, y2);
		x1 = x2;
		y1 = y2;
	}
	if (in_rule && in_count >= 3)
		TGraphics_DrawLine(self, x1, y1, in_points[0], in_points[1]);
}

void
TGraphics_FramePolygon(TGraphics *self, slim_int in_count, slim_int *in_points, slim_int in_rule)
{
	slim_int offset_x, offset_y;
	TRect clip, r, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;

	SLIM_ENTER(TGraphics_FramePolygon);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FRAMEPOLYGON) == slim_nil || TGraphics_PenProc(self) != slim_nil) {
		TGraphics_FramePolygon_Alternative(self, in_count, in_points, in_rule);
		return;
	}
	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}

	TGraphics_ClipRect(self, &clip);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r);
	if (!TRect_IntersectRect(&r, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r.fX;
	offset_y = r.fY;

	if (TRegion_BeginVisit(rgn, &visit)) {
		slim_int xoff, yoff;

		xoff = self->fXOrigin - offset_x;
		yoff = self->fYOrigin - offset_y;
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			if (TRect_IntersectRect(&clip, &r, &r)) {
				TRect_Offset(&r, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FRAMEPOLYGON))(TGraphics_ScreenContext(self), in_count, in_points, in_rule, &r, color, xoff, yoff);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

static void
TGraphics_FillPolygon_Alternative(TGraphics *self, slim_int in_count, slim_int *in_points)
{
	TLineInfo *pInfo, **active;
	slim_int *edges;
	slim_int ymin, ymax;

	SLIM_ENTER(TGraphics_FillPolygon);


	{	  /* allocate buffer */
		pInfo = slim_memory_alloc(sizeof (TLineInfo) * in_count);
		if (pInfo == slim_nil)
			return;
		edges = slim_memory_alloc(sizeof(slim_int) * 2 * in_count);
		if (edges == slim_nil) {
			slim_memory_free(pInfo);
			return;
		}
		active = slim_memory_alloc(sizeof(TLineInfo *) * in_count);
		if (active == slim_nil) {
			slim_memory_free(pInfo);
			slim_memory_free(edges);
			return;
		}
	}

	{ /* setup info */
		slim_int *p, i, x0, y0, x1, y1;

		p = in_points;
		x0 = *p++;
		ymin = ymax = y0 = *p++;
		for (i = 1; i < in_count; i++) {
			x1 = *p++;
			y1 = *p++;
			if (y1 == y0) {
				/* Don't store horizontal line,  fill it at this time. */
				if (x0 != x1) {
					TRect r;
					if (x0 < x1) {
						r.fX = x0;
						r.fWidth = x1 - x0 + 1;
					} else {
						r.fX = x1 + 1;
						r.fWidth = x0 - x1;
					}
					r.fY = y0;
					r.fHeight = 1;
					TGraphics_FillRect(self, &r);
				}
				x0 = x1;
				in_count--;
				i--;
				continue;
			}
			SetupLineInfo(&pInfo[i - 1], x0, y0, x1, y1);
			ymin = ymin > y1 ? y1 : ymin;
			ymax = ymax < y1 ? y1 : ymax;
			x0 = x1;
			y0 = y1;
			active[i - 1] = &pInfo[i - 1];
		}
		if (in_points[1] == y0) {
			/* Don't store horizontal line,  fill it at this time. */
			x1 = in_points[0];
			y1 = in_points[1];
			if (x0 != x1) {
				TRect r;
				if (x0 < x1) {
					r.fX = x0;
					r.fWidth = x1 - x0 + 1;
				} else {
					r.fX = x1 + 1;
					r.fWidth = x0 - x1;
				}
				r.fY = y0;
				r.fHeight = 1;
				TGraphics_FillRect(self, &r);
			}
			in_count--;
		} else  {
			SetupLineInfo(&pInfo[i - 1], x0, y0, in_points[0], in_points[1]);
			active[i - 1] = &pInfo[i - 1];
			ymax++; /* for horizontal line */
		}
	}

	{ /* scan line */
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		slim_int y, x0, x1, x2, x3, xmin, xmax, nEdge;
#else
		slim_int y, x0, x1, x3, xmin, xmax, nEdge;
#endif
		slim_int i, *p, nActive;

		nActive = in_count;
		for (y = ymin; y < ymax; y++) {
			nEdge = 0;
			for (i = 0; i < nActive; i++) {
				switch (ScanLine(active[i], y, &x0, &x1)) {
				case 0:
				if (x1 < x0)
					nEdge = SaveEdgeAndSort(active, edges, nEdge, x1, x0);
				else
					nEdge = SaveEdgeAndSort(active, edges, nEdge, x0, x1);
					break;
				case -1:
					/* nop */
					break;
				case 1:
					/* The line is no more active. */
					if (nActive > i + 1)
						slim_memmove(&active[i], &active[i + 1], (nActive - i) * sizeof(TLineInfo *));
					nActive--;
					i--;
					break;
				default:
					break;
				}
			}

			/* fill out */
			p = edges;
			for (i = 0; i < nEdge; i += 2) {
				TRect r;
				x0 = *p++;
				x1 = *p++;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
				x2 = *p++;
#endif
				x3 = *p++;

				xmin = x0;
				xmax = x1 > x3 ? x1 : x3;

				TRect_SetXYWH(&r, xmin, y, xmax - xmin, 1);
				TGraphics_FillRect(self, &r);
			}
		}
	}

	slim_memory_free(active);
	slim_memory_free(edges);
	slim_memory_free(pInfo);
}

void
TGraphics_FillPolygon(TGraphics *self, slim_int in_count, slim_int *in_points)
{
	slim_int offset_x, offset_y;
	TRect clip, r, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;

	SLIM_ENTER(TGraphics_FillPolygon);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FILLPOLYGON) == slim_nil) {
		TGraphics_FillPolygon_Alternative(self, in_count, in_points);
		return;
	}
	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}
	TRect_SetRect(&clip, &self->fClipRect);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r);
	if (!TRect_IntersectRect(&r, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r.fX;
	offset_y = r.fY;

	if (TRegion_BeginVisit(rgn, &visit)) {
		slim_int xoff, yoff;

		xoff = self->fXOrigin - offset_x;
		yoff = self->fYOrigin - offset_y;
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			if (TRect_IntersectRect(&clip, &r, &r)) {
				TRect_Offset(&r, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FILLPOLYGON))(TGraphics_ScreenContext(self), in_count, in_points, &r, color, xoff, yoff);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

static slim_int
TGraphics_FindArcStartPosition(TGraphics *self, slim_int in_angle, slim_int in_cx, slim_int in_cy, slim_int in_count, slim_int *in_points)
{
	slim_int s, start, *p;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	start = 0;
#endif
	s = TAN(in_angle);
	p = in_points;
	if (in_angle % 90 == 0)
		return in_angle / 90 * in_count;
	switch (in_angle / 90) {
	case 0:
		for (start = 0; start < in_count; start++) {
			if (s * (*p - in_cx) <= 1000 * -(*(p + 1) - in_cy))
				break;
			p += 2;
		}
		break;
	case 1:
		p = &p[in_count * 2];
		for (start = in_count; start < in_count * 2; start++) {
			if (s * (*p - in_cx) >= 1000 * -(*(p + 1) - in_cy))
				break;
			p += 2;
		}
		break;
	case 2:
		p = &p[in_count * 4];
		for (start = in_count * 2; start < in_count * 3; start++) {
			if (s * (*p - in_cx) >= 1000 * -(*(p + 1) - in_cy))
				break;
			p += 2;
		}
		break;
	case 3:
		p = &p[in_count * 6];
		for (start = in_count * 3; start < in_count * 4; start++) {
			if (s * (*p - in_cx) <= 1000 * -(*(p + 1) - in_cy))
				break;
			p += 2;
		}
		break;
	}
	return start;
}

static void
TGraphics_FrameArc_Alternative(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative)
{
	SLIM_ENTER(TGraphics_FrameArc);

	if (in_r->fWidth <= 2 || in_r->fHeight <= 2) {
		TGraphics_FillArc(self, in_r, in_angle_from, in_angle_relative);
		return;
	}

	if (in_angle_relative >= 360) {
		TGraphics_FrameOval(self, in_r, slim_nil);
	} else {
		slim_int cnt, start, end, cx, cy;
		slim_int *points;

		cnt = TGraphics_ArcPolygon(self, in_r, slim_nil);
		cx = in_r->fX + in_r->fWidth / 2;
		cy = in_r->fY + in_r->fHeight / 2;
		if (cnt > 0) {
			points = slim_memory_alloc(cnt * sizeof(slim_int) * 2);
			if (points) {
				TGraphics_ArcPolygon(self, in_r, points);
				start = TGraphics_FindArcStartPosition(self, in_angle_from, cx, cy, cnt / 4, points);
				end = TGraphics_FindArcStartPosition(self, (in_angle_from + in_angle_relative) % 360, cx, cy, cnt / 4, points);
				if (start <= end)
					TGraphics_FramePolygon(self, end - start, &points[start * 2], 0);
				else {
					TGraphics_FramePolygon(self, end, points, 0);
					TGraphics_FramePolygon(self, cnt - start, &points[start * 2], 0);
				}

				slim_memory_free(points);
			}
		}
	}
}

void
TGraphics_FrameArc(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative)
{
	slim_int offset_x, offset_y;
	TRect clip, r0, r, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;

	SLIM_ENTER(TGraphics_FrameArc);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FRAMEARC) == slim_nil || TGraphics_PenProc(self) != slim_nil) {
		TGraphics_FrameArc_Alternative(self, in_r, in_angle_from, in_angle_relative);
		return;
	}
	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}

	TRect_SetRect(&clip, &self->fClipRect);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r);
	if (!TRect_IntersectRect(&r, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r.fX;
	offset_y = r.fY;

	TRect_SetRect(&r0, in_r);
	TRect_Offset(&r0, self->fXOrigin, self->fYOrigin);

	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			if (TRect_IntersectRect(&clip, &r, &r)) {
				TRect_Offset(&r, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FRAMEARC))(TGraphics_ScreenContext(self), &r0, in_angle_from, in_angle_relative, &r, color);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

static void
TGraphics_FillArc_Alternative(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative)
{
	SLIM_ENTER(TGraphics_FillArc);

	if (in_angle_relative >= 360) {
		TGraphics_FillOval(self, in_r);
		return;
	} else {
		slim_int cnt, start, end, cx, cy;
		slim_int *points;

		cnt = TGraphics_ArcPolygon(self, in_r, slim_nil);
		cx = in_r->fX + in_r->fWidth / 2;
		cy = in_r->fY + in_r->fHeight / 2;
		if (cnt > 0) {
			points = slim_memory_alloc((cnt + 1) * sizeof(slim_int) * 2);
			if (points) {
				TGraphics_ArcPolygon(self, in_r, points);
				start = TGraphics_FindArcStartPosition(self, in_angle_from, cx, cy, cnt / 4, points);
				end = TGraphics_FindArcStartPosition(self, (in_angle_from + in_angle_relative) % 360, cx, cy, cnt / 4, points);
				if (start <= end) {
					if (start > 0) {
						start--;
						points[start * 2] = cx;
						points[start * 2 + 1] = cy;
					} else {
						points[end * 2] = cx;
						points[end * 2 + 1] = cy;
						end++;
					}
					TGraphics_FillPolygon(self, end - start, &points[start * 2]);
				} else {
					points[end * 2] = cx;
					points[end * 2 + 1] = cy;
					end++;
					start--;
					points[start * 2] = cx;
					points[start * 2 + 1] = cy;
					TGraphics_FillPolygon(self, end, points);
					TGraphics_FillPolygon(self, cnt - start, &points[start * 2]);
				}

				slim_memory_free(points);
			}
		}
	}

	return;
}

void
TGraphics_FillArc(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative)
{
	slim_int offset_x, offset_y;
	TRect clip, r0, r, *rp;
	TRegion rgn;
	TRegionVisit visit;
	TColor color;

	SLIM_ENTER(TGraphics_FillArc);

	if (TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FILLARC) == slim_nil) {
		TGraphics_FillArc_Alternative(self, in_r, in_angle_from, in_angle_relative);
		return;
	}
	rgn = self->fVisibleRegion;
	if (rgn == slim_nil) {
		return;
	}
	color = TGraphics_Color(self);
	if (color == SLIM_COLOR_TRANSPARENT) {
		return;
	}

	TRect_SetRect(&clip, &self->fClipRect);
	TRect_Offset(&clip, self->fXOrigin, self->fYOrigin);
	TGraphics_ScreenClipRect(self, &r);
	if (!TRect_IntersectRect(&r, &clip, &clip))
		return;
	/* TGraphics_ScreenOffset(self, &offset_x, &offset_y); */
	offset_x = r.fX;
	offset_y = r.fY;

	TRect_SetRect(&r0, in_r);
	TRect_Offset(&r0, self->fXOrigin, self->fYOrigin);

	if (TRegion_BeginVisit(rgn, &visit)) {
		rp = TRegion_VisitFirst(rgn, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			if (TRect_IntersectRect(&clip, &r, &r)) {
				TRect_Offset(&r, -offset_x, -offset_y);
				(*TGraphics_ScreenProc(self, WAVE_SCREEN_PROC_FILLARC))(TGraphics_ScreenContext(self), &r0, in_angle_from, in_angle_relative, &r, color);
			}
			rp = TRegion_VisitNext(rgn, &visit);
		}
		TRegion_EndVisit(rgn, &visit);
	} else {
		/* rgn is empty. so do nothing. */
	}
}

void
TGraphics_Frame3DArc(TGraphics *self, TRect *in_r, slim_int in_angle_from, slim_int in_angle_relative, slim_bool in_raise)
{
	TColor csave, c_lt, c_rb;
	TColor colors[8];

	SLIM_ENTER(TGraphics_Frame3DArc);

	csave = TGraphics_Color(self);
	TWave_Graphics_Calc3DColor(TGraphics_Wave(self), csave, in_raise, &c_lt, &c_rb);
	colors[0] = colors[5] = colors[6] = colors[7] = c_rb;
	colors[1] = colors[2] = colors[3] = colors[4] = c_lt;

	if (in_r->fWidth < 2 || in_r->fHeight < 2) {
		TGraphics_SetColor(self, c_lt);
		TGraphics_FillRect(self, in_r);
		TGraphics_SetColor(self, csave);
		return;
	}

	if (in_angle_relative >= 360) {
		TGraphics_FrameOval(self, in_r, colors);
	} else {
		slim_int cnt, start, end, cx, cy;
		slim_int i, c, n, len, s, e;
		slim_int *points;

		cnt = TGraphics_ArcPolygon(self, in_r, slim_nil);
		cx = in_r->fX + in_r->fWidth / 2;
		cy = in_r->fY + in_r->fHeight / 2;
		if (cnt <= 0)
			return;

		points = slim_memory_alloc(cnt * sizeof(slim_int) * 2);
		if (points == slim_nil)
			return;

		TGraphics_ArcPolygon(self, in_r, points);
		start = TGraphics_FindArcStartPosition(self, in_angle_from, cx, cy, cnt / 4, points);
		end = TGraphics_FindArcStartPosition(self, (in_angle_from + in_angle_relative) % 360, cx, cy, cnt / 4, points);

		n = 0;
		s = start;
		if (start > end)
			e = cnt;
		else
			e = end;
		for (i = 0; i < 8; i++) {
			c = n;
			n += cnt / 8;
			if (c <= s && n >= s) {
				len = e - s;
				if (e >= n)
					len = n - s;
				TGraphics_SetColor(self, colors[i]);
				TGraphics_FramePolygon(self, len, &points[s * 2], 0);
				s = n;
				if (e < n)
					break;
			}
		}
		if (start > end) {
			n = 0;
			s = 0;
			e = end;
			for (i = 0; i < 8; i++) {
				c = n;
				n += cnt / 8;
				if (c <= s && n >= s) {
					len = e - s;
					if (e >= n)
						len = n - s;
					TGraphics_SetColor(self, colors[i]);
					TGraphics_FramePolygon(self, len, &points[s * 2], 0);
					s = n;
					if (e < n)
						break;
				}
			}
		}
		slim_memory_free(points);
	}
	TGraphics_SetColor(self, csave);
}

/* support functions */

/* Variable for arc drawing.
 * for each 1/8 arc,  use this 5x2 matrix to calculate (x,y) from dx0,dy0,dx1,dy1.
 * 5th element is used as constants value.
matrix matrixes[8] = 
	{ { 1, 0, 0, 0, x14 }, { 0, 0, 0, -1, y12 } },
	{ { 0, 1, 0, 0, x14 }, { 0, 0, -1, 0, y12 } },
	{ { 0, -1, 0, 0, x23 }, { 0, 0, -1, 0, y12 } },
	{ { -1, 0, 0, 0, x23 }, { 0, 0, 0, -1, y12 } },

	{ { -1, 0, 0, 0, x23 }, { 0, 0, 0, 1, y34 } },
	{ { 0, -1, 0, 0, x23 }, { 0, 0, 1, 0, y34 } },
	{ { 0, 1, 0, 0, x14 }, { 0, 0, 1, 0, y34 } },
	{ { 1, 0, 0, 0, x14 }, { 0, 0, 0, 1, y34 } },
};
 * We use these matrix's expanded array below.
 * We can ommit some elements because of the fact that
 *       x doesn't depend on dx1, dy1 and y dosen't depend on dx0, dy0.
 */
#define OVALCONV_X(mat, dx0, dy0) ((mat)[0 + 0] * dx0 + (mat)[0 + 1] * dy0 + (mat)[0 + 2])
#define OVALCONV_Y(mat, dx1, dy1) ((mat)[3 + 0] * dx1 + (mat)[3 + 1] * dy1 + (mat)[3 + 2])

SLIM_PRIVATE SLIM_ROM slim_int ovalconv_template[3 * 2 * 8] = {
	 1,  0,  0,   0, -1, 0,
	 0,  1,  0,  -1,  0, 0,
	 0, -1,  0,  -1,  0, 0,
	-1,  0,  0,   0, -1, 0,
	-1,  0,  0,   0,  1, 0,
	 0, -1,  0,   1,  0, 0,
	 0,  1,  0,   1,  0, 0,
	 1,  0,  0,   0,  1, 0,
};

#define SETUP_OVALCONV_CONSTANT(mattop, x14, y12, x23, y34) \
	(mattop[3 * 2 * 0 + 2] = mattop[3 * 2 * 1 + 2] = mattop[3 * 2 * 6 + 2] = mattop[3 * 2 * 7 + 2] = (x14), \
	 mattop[3 + 3 * 2 * 0 + 2] = mattop[3 + 3 * 2 * 1 + 2] = mattop[3 + 3 * 2 * 2 + 2] = mattop[3 + 3 * 2 * 3 + 2] = (y12), \
	 mattop[3 * 2 * 2 + 2] = mattop[3 * 2 * 3 + 2] = mattop[3 * 2 * 4 + 2] = mattop[3 * 2 * 5 + 2] = (x23), \
	 mattop[3 + 3 * 2 * 4 + 2] = mattop[3 + 3 * 2 * 5 + 2] = mattop[3 + 3 * 2 * 6 + 2] = mattop[3 + 3 * 2 * 7 + 2] = (y34))

/* function */
static void
TGraphics_FrameOval(TGraphics *self, TRect *in_r, TColor *in_colors)
{
	slim_int radius0, dx0, dy0, dx1, dy1, x, y;
	slim_int radius_x, radius_y;
	slim_int ovalconv[3 * 2 * 8], *oc;
	slim_int i, cnt, cnt18;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TRect rect;
#endif

	SLIM_ENTER(TGraphics_FrameOval);

	{ /* setup matrix for each 1/8 arc */
		slim_int center_x14, center_y12, center_x23, center_y34;

		slim_memcpy (ovalconv, (slim_int *)ovalconv_template, sizeof (ovalconv));
		radius_x = in_r->fWidth / 2;
		radius_y = in_r->fHeight / 2;
		center_x14 = in_r->fX + radius_x + (((in_r->fWidth & 1) == 0) ? -1 : 0);
		center_y12 = in_r->fY + radius_y;
		center_x23 = in_r->fX + radius_x;
		center_y34 = in_r->fY + radius_y + (((in_r->fHeight & 1) == 0) ? -1 : 0);
		SETUP_OVALCONV_CONSTANT(ovalconv, center_x14, center_y12, center_x23, center_y34);
	}

	cnt = 0;
	oc = ovalconv;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	rect.fWidth = rect.fHeight = 1;
#endif
	if (in_r->fWidth >= in_r->fHeight) {
		for (i = 0; i < 8; i++) {
			dy0 = 0;
			dx0 = radius0 = radius_x;
			while (dx0 >= dy0) {
				dx1 = dx0 * radius_y / radius_x;
				dy1 = dy0 * radius_y / radius_x;

				x = OVALCONV_X(oc, dx0, dy0);
				y = OVALCONV_Y(oc, dx1, dy1);
				if (in_colors)
					TGraphics_SetColor(self, in_colors[i]);
				TGraphics_DrawVHLine(self, x, y, x + 1, y, &cnt);
				if (i % 2)	/* odd part is drawn reverse order, adjust line count */
					cnt -= 2;
				if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
					radius0 += --dx0 << 1;
				}
			}
			oc += 3 * 2;
			if (i == 0)
				cnt18 = cnt;	/* save 1/8 part line count */
			/* odd part is drawn reverse order, adjust line count */
			cnt += cnt18;
		}
	} else { /* in_r->fWidth < in_r->fHeight */
		for (i = 0; i < 8; i++) {
			dy0 = 0;
			dx0 = radius0 = radius_y;
			while (dx0 >= dy0) {
				dx1 = dx0 * radius_x / radius_y;
				dy1 = dy0 * radius_x / radius_y;

				x = OVALCONV_X(oc, dx1, dy1);
				y = OVALCONV_Y(oc, dx0, dy0);
				if (in_colors)
					TGraphics_SetColor(self, in_colors[i]);
				TGraphics_DrawVHLine(self, x, y, x + 1, y, &cnt);
				if (i % 2)	/* odd part is drawn reverse order, adjust line count */
					cnt -= 2;
				if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
					radius0 += --dx0 << 1;
				}
			}
			oc += 3 * 2;
			if (i == 0)
				cnt18 = cnt;	/* save 1/8 part line count */
			/* odd part is drawn reverse order, adjust line count */
			cnt += cnt18 + 1;
		}
	}
}

static void
TGraphics_FillOval(TGraphics *self, TRect *in_r)
{
	slim_int radius0, dx0, dy0, dx1, dy1;
	slim_int radius_x, center_revision_x, radius_y, center_revision_y;
	slim_int center_x14, center_y12, center_x23, center_y34;
	TRect rect;

	SLIM_ENTER(TGraphics_FillOval);

	/* start and end angle are not supported yet */
	if (in_r->fWidth < 2 || in_r->fHeight < 2) {
		TGraphics_FillRect(self, in_r);
		return;
	}
	radius_x = in_r->fWidth / 2;	center_revision_x = ((in_r->fWidth & 1) == 0) ? -1 : 0;
	radius_y = in_r->fHeight / 2;	center_revision_y = ((in_r->fHeight & 1) == 0) ? -1 : 0;
	center_x14 = in_r->fX + radius_x + center_revision_x;
	center_y12 = in_r->fY + radius_y;
	center_x23 = in_r->fX + radius_x;
	center_y34 = in_r->fY + radius_y + center_revision_y;
	rect.fHeight = 1;
	dy0 = 0;

	if (in_r->fWidth == in_r->fHeight) {
		dx0 = radius0 = radius_x;
		while (dx0 >= dy0) {
			if (dx0 == 0 &&  center_revision_x != 0) {
				rect.fX = center_x14; rect.fWidth = 2;
			} else {
				rect.fX = center_x23 - dx0; rect.fWidth = 2 * dx0 + center_revision_x + 1;
			}
			rect.fY = center_y12 - dy0; TGraphics_FillRect(self, &rect); /* (4 ~ 3)*PI/4 - (0 ~ 1)*PI/4 */
			rect.fY = center_y34 + dy0; TGraphics_FillRect(self, &rect); /* (4 ~ 5)*PI/4 - (8 ~ 7)*PI/4 */
			if (dy0 == 0 &&  center_revision_x != 0) {
				rect.fX = center_x14; rect.fWidth = 2;
			} else {
				rect.fX = center_x23 - dy0; rect.fWidth = 2 * dy0 + center_revision_x + 1;
			}
			rect.fY = center_y12 - dx0; TGraphics_FillRect(self, &rect); /* (2 ~ 3)*PI/4 - (2 ~ 1)*PI/4 */
			rect.fY = center_y34 + dx0; TGraphics_FillRect(self, &rect); /* (6 ~ 5)*PI/4 - (6 ~ 7)*PI/4 */
			if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
				radius0 += --dx0 << 1;
			}
		}
	} else if (in_r->fWidth > in_r->fHeight) {
		dx0 = radius0 = radius_x;
		while (dx0 >= dy0) {
			dx1 = dx0 * radius_y / radius_x; dy1 = dy0 * radius_y / radius_x;
			if (dx0 == 0 &&  center_revision_x != 0) {
				rect.fX = center_x14; rect.fWidth = 2;
			} else {
				rect.fX = center_x23 - dx0; rect.fWidth = 2 * dx0 + center_revision_x + 1;
			}
			rect.fY = center_y12 - dy1; TGraphics_FillRect(self, &rect); /* (4 ~ 3)*PI/4 - (0 ~ 1)*PI/4 */
			rect.fY = center_y34 + dy1; TGraphics_FillRect(self, &rect); /* (4 ~ 5)*PI/4 - (8 ~ 7)*PI/4 */
			if (dy0 == 0 &&  center_revision_x != 0) {
				rect.fX = center_x14; rect.fWidth = 2;
			} else {
				rect.fX = center_x23 - dy0; rect.fWidth = 2 * dy0 + center_revision_x + 1;
			}
			rect.fY = center_y12 - dx1; TGraphics_FillRect(self, &rect); /* (2 ~ 3)*PI/4 - (2 ~ 1)*PI/4 */
			rect.fY = center_y34 + dx1; TGraphics_FillRect(self, &rect); /* (6 ~ 5)*PI/4 - (6 ~ 7)*PI/4 */
			if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
				radius0 += --dx0 << 1;
			}
		}
	} else { /* in_r->fWidth < in_r->fHeight */
		dx0 = radius0 = radius_y;
		while (dx0 >= dy0) {
			dx1 = dx0 * radius_x  / radius_y; dy1 = dy0 * radius_x  / radius_y;
			if (dx1 == 0 &&  center_revision_x != 0) {
				rect.fX = center_x14; rect.fWidth = 2;
			} else {
				rect.fX = center_x23 - dx1; rect.fWidth = 2 * dx1 + center_revision_x + 1;
			}
			rect.fY = center_y12 - dy0; TGraphics_FillRect(self, &rect); /* (4 ~ 3)*PI/4 - (0 ~ 1)*PI/4 */
			rect.fY = center_y34 + dy0; TGraphics_FillRect(self, &rect); /* (4 ~ 5)*PI/4 - (8 ~ 7)*PI/4 */
			if (dy1 == 0 &&  center_revision_x != 0) {
				rect.fX = center_x14; rect.fWidth = 2;
			} else {
				rect.fX = center_x23 - dy1; rect.fWidth = 2 * dy1 + center_revision_x + 1;
			}
			rect.fY = center_y12 - dx0; TGraphics_FillRect(self, &rect); /* (2 ~ 3)*PI/4 - (2 ~ 1)*PI/4 */
			rect.fY = center_y34 + dx0; TGraphics_FillRect(self, &rect); /* (6 ~ 5)*PI/4 - (6 ~ 7)*PI/4 */
			if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
				radius0 += --dx0 << 1;
			}
		}
	}
}

static slim_int
TGraphics_ArcPolygon(TGraphics *self, TRect *in_r, slim_int *out_points)
{
	slim_int radius0, dx0, dy0, dx1, dy1, x, y;
	slim_int radius_x, radius_y;
	slim_int ovalconv[3 * 2 * 8], *oc;
	slim_int i, *points, count;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TRect rect;
#endif

	SLIM_ENTER(TGraphics_ArcPolygon);

	points = out_points;
	count = 0;

	if (in_r->fWidth <= 1 && in_r->fHeight <= 1) {
		slim_int dummy[4 * 2];
		if (points == slim_nil)
			points = dummy;
		*points++ = in_r->fX;
		*points++ = in_r->fY;
		count++;
		if (in_r->fWidth) {
			*points++ = in_r->fX + 1;
			*points++ = in_r->fY;
			count++;
			if (in_r->fHeight) {
				*points++ = in_r->fX + 1;
				*points++ = in_r->fY + 1;
				count++;
			}
		} else {
			if (in_r->fHeight) {
				*points++ = in_r->fX;
				*points++ = in_r->fY + 1;
				count++;
			}
		}
		return count;
	}

	{ /* setup matrix for each 1/8 arc */
		slim_int center_x14, center_y12, center_x23, center_y34;

		slim_memcpy (ovalconv, (slim_int *)ovalconv_template, sizeof (ovalconv));
		radius_x = in_r->fWidth / 2;
		radius_y = in_r->fHeight / 2;
		center_x14 = in_r->fX + radius_x + (((in_r->fWidth & 1) == 0) ? -1 : 0);
		center_y12 = in_r->fY + radius_y;
		center_x23 = in_r->fX + radius_x;
		center_y34 = in_r->fY + radius_y + (((in_r->fHeight & 1) == 0) ? -1 : 0);
		SETUP_OVALCONV_CONSTANT(ovalconv, center_x14, center_y12, center_x23, center_y34);
	}

	oc = ovalconv;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	rect.fWidth = rect.fHeight = 1;
#endif
	if (in_r->fWidth >= in_r->fHeight) {
		for (i = 0; i < 8; i++) {
			dy0 = 0;
			dx0 = radius0 = radius_x;
			while (dx0 >= dy0) {
				dx1 = dx0 * radius_y / radius_x;
				dy1 = dy0 * radius_y / radius_x;

				x = OVALCONV_X(oc, dx0, dy0);
				y = OVALCONV_Y(oc, dx1, dy1);
				if (points) {
					if (i & 1) {
						*--points = y;
						*--points = x;
					} else {
						*points++ = x;
						*points++ = y;
					}
				}
				if (i == 0)
					count++;
				if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
					radius0 += --dx0 << 1;
				}
			}
			if (points == 0)
				return count * 8;
			oc += 3 * 2;
			points += count * 2;
		}
	} else { /* in_r->fWidth < in_r->fHeight */
		for (i = 0; i < 8; i++) {
			dy0 = 0;
			dx0 = radius0 = radius_y;
			while (dx0 >= dy0) {
				dx1 = dx0 * radius_x / radius_y;
				dy1 = dy0 * radius_x / radius_y;

				x = OVALCONV_X(oc, dx1, dy1);
				y = OVALCONV_Y(oc, dx0, dy0);
				if (points) {
					if (i & 1) {
						*--points = y;
						*--points = x;
					} else {
						*points++ = x;
						*points++ = y;
					}
				}
				if (i == 0)
					count++;
				if ((radius0 -= (dy0++ << 1) + 1) <= 0 ) {
					radius0 += --dx0 << 1;
				}
			}
			if (points == 0)
				return count * 8;
			oc += 3 * 2;
			points += count * 2;
		}
	}
	/* not happen */
	return 0;
}

static void
SetupLineInfo (TLineInfo *out_info, slim_int in_x0, slim_int in_y0, slim_int in_x1, slim_int in_y1)
{
	SLIM_ENTER(SetupLineInfo);

	if (in_y0 > in_y1) {
		in_y0--;
	} else if (in_y0 != in_y1)
		in_y1--;
	if (in_x0 > in_x1)
		in_x0--;
	else if (in_x0 != in_x1)
		in_x1--;
	if (in_y0 > in_y1) { /* dy must be positive for scan convertion */
		slim_int tmp;
		tmp = in_x0; in_x0 = in_x1; in_x1 = tmp;
		tmp = in_y0; in_y0 = in_y1; in_y1 = tmp;
	}

	out_info->sx = 1;
	out_info->dx = in_x1 - in_x0;
	out_info->dy = in_y1 - in_y0;
	if (out_info->dx < 0) {
		out_info->dx = -out_info->dx;
		out_info->sx = -out_info->sx;
	}
	out_info->x0 = in_x0;
	out_info->start = in_y0;
	out_info->end = in_y1;

	if (out_info->dx > out_info->dy) {
		out_info->p = in_x0;
		out_info->e  = -out_info->dx;
		out_info->cnt = out_info->dx;
		if (out_info->dy == 0) {
			/* horizontal line */
			out_info->p = in_x1;
		}
	} else {
		out_info->p = in_y0;
		out_info->e = -out_info->dy;
		if (out_info->dx == 0) {
			/* vertical line */
		}
	}
}

static slim_int
ScanLine (TLineInfo *inout_info, slim_int in_y, slim_int *out_x0, slim_int *out_x1)
{
	slim_int ddx, ddy;

	if (in_y < inout_info->start)
		return -1;
	if (in_y > inout_info->end)
		return 1;

	if (inout_info->dx > inout_info->dy) {
		if (inout_info->dy != 0) {
			ddx = - (inout_info->dx << 1);
			ddy = + (inout_info->dy << 1);
			while (inout_info->cnt-- > 0) {
				inout_info->e += ddy;
				if (inout_info->e >= 0) {
					if (inout_info->sx > 0) {
						*out_x0 = inout_info->p;
						*out_x1 = inout_info->x0 + 1;
					} else {
						*out_x0 = inout_info->x0;
						*out_x1 = inout_info->p + 1;
					}
					inout_info->e += ddx;
					inout_info->p = inout_info->x0 + inout_info->sx;
					inout_info->x0 += inout_info->sx;
					return 0;
				}
				inout_info->x0 += inout_info->sx;
			}
			if (inout_info->sx > 0) {
				*out_x0 = inout_info->p;
				*out_x1 = inout_info->x0 + 1;
			} else {
				*out_x0 = inout_info->x0;
				*out_x1 = inout_info->p + 1;
			}
		} else {
			/* horizontal line */
			if (inout_info->sx > 0) {
				*out_x0 = inout_info->x0;
				*out_x1 = inout_info->p + 1;
			} else {
				*out_x0 = inout_info->p;
				*out_x1 = inout_info->x0 + 1;
			}
			return 0;
		}
	} else {
		if (inout_info->dx != 0) {
			ddy = - (inout_info->dy << 1);
			ddx = + (inout_info->dx << 1);

			*out_x0 = inout_info->x0;
			*out_x1 = inout_info->x0 + 1;
			inout_info->e += ddx;
			if (inout_info->e >= 0) {
				inout_info->x0 += inout_info->sx;
				inout_info->e += ddy;
				inout_info->p = in_y + 1;
			}
			return 0;
		} else {
			/* vertical line */
			*out_x0 = inout_info->x0;
			*out_x1 = inout_info->x0 + 1;
			return 0;
		}
	}
	return 0;
}

static slim_int
SaveEdgeAndSort(TLineInfo **inout_active, slim_int *edge, slim_int in_nEdge, slim_int x0, slim_int x1)
{
	slim_int nEdge, i;

	i = nEdge = in_nEdge;
	if (in_nEdge && edge[(in_nEdge - 1) * 2] > x0) {
		for (i = 0; i < in_nEdge; i++) {
			if (edge[i * 2] > x0) {
				if (i < in_nEdge) {
					TLineInfo *mine;
					slim_memmove(&edge[(i + 1) * 2], &edge[i * 2], (nEdge - i) * sizeof (slim_int) * 2);
					mine = inout_active[nEdge];
					slim_memmove(&inout_active[i + 1], &inout_active[i], (nEdge - i) * sizeof (TLineInfo *));
					inout_active[i] = mine;
				}
				break;
			}
		}
	}

	edge[i * 2] = x0;
	edge[i * 2 + 1] = x1;
	return ++nEdge;
}

