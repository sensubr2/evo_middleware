/*
	slim_offscreen.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/liboffsc.h>

#ifdef SLIM_CONFIG_USE_OFFSCREEN

static slim_int
OffScreen_MagnifyAndRoundUp(slim_int in_val, slim_int in_elem, slim_int in_denom)
{
	slim_int ret;
	slim_decimal_fixed_point mag_fp, val_fp;

	mag_fp = SLIM_DECIMAL_FIXED_POINT(in_elem, in_denom);

	val_fp = SLIM_DECIMAL_FIXED_POINT_IMUL(mag_fp, in_val);
	val_fp = SLIM_ROUNDUP(val_fp, SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	ret = SLIM_DECIMAL_FIXED_POINT_INT(val_fp);

	return ret;
}

TOffScreenClass *
TOffScreen_OffScreenClass(TOffScreen self)
{
	iTOffScreen *ioffscreen;
	TOffScreenClass *offsccls;

	ioffscreen = TOffScreen_Locate(self);
	offsccls = ioffscreen->fOffScreenClass;
	TOffScreen_Unlocate(self);
	return offsccls;
}

void
TOffScreen_CalcRealRect(TOffScreen self, TRect *in_virtual_r, TRect *out_real_r, slim_int in_edge)
{
	iTOffScreen *ioffscreen;
	slim_int x1, y1, x2, y2, rwidth, rheight, vwidth, vheight;

	ioffscreen = TOffScreen_Locate(self);
	rwidth = ioffscreen->fRealWidth;
	rheight = ioffscreen->fRealHeight;
	vwidth = ioffscreen->fVirtualWidth;
	vheight = ioffscreen->fVirtualHeight;
	TOffScreen_Unlocate(self);

	if (vwidth == 0 || vheight == 0) {
		return;
	}
	x1 = y1 = x2 = y2 = 0;
	switch (in_edge) {
	case SLIM_OFFSCREEN_REDUCE_EDGE:
		x1 = OffScreen_MagnifyAndRoundDown(in_virtual_r->fX, rwidth, vwidth);
		y1 = OffScreen_MagnifyAndRoundDown(in_virtual_r->fY, rheight, vheight);
		x2 = OffScreen_MagnifyAndRoundDown(in_virtual_r->fX + in_virtual_r->fWidth, rwidth, vwidth);
		y2 = OffScreen_MagnifyAndRoundDown(in_virtual_r->fY + in_virtual_r->fHeight, rheight, vheight);
		break;
	case SLIM_OFFSCREEN_STRETCH_EDGE:
		x1 = OffScreen_MagnifyAndRoundDown(in_virtual_r->fX, rwidth, vwidth);
		y1 = OffScreen_MagnifyAndRoundDown(in_virtual_r->fY, rheight, vheight);
		x2 = OffScreen_MagnifyAndRoundUp(in_virtual_r->fX + in_virtual_r->fWidth, rwidth, vwidth);
		y2 = OffScreen_MagnifyAndRoundUp(in_virtual_r->fY + in_virtual_r->fHeight, rheight, vheight);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (in_virtual_r->fWidth > 0) {
		x2 = SLIM_MAX(x2, x1 + 1);
	}
	if (in_virtual_r->fHeight > 0) {
		y2 = SLIM_MAX(y2, y1 + 1);
	}
	TRect_SetXYXY(out_real_r, x1, y1, x2, y2);
}

TOffScreen
OffScreen_New(TOffScreenClass *in_offscreen_class, slim_int in_virtual_width, slim_int in_virtual_height, slim_int in_real_width, slim_int in_real_height)
{
	TOffScreen offscreen;
	iTOffScreen *ioffscreen;

	offscreen = (*in_offscreen_class->fInterface.fNewProc)(in_offscreen_class, in_real_width, in_real_height);
	if (offscreen == slim_nil) {
		return slim_nil;
	}
	ioffscreen = TOffScreen_Lock(offscreen);
	ioffscreen->fOffScreenClass = in_offscreen_class;
	ioffscreen->fVirtualWidth = in_virtual_width;
	ioffscreen->fVirtualHeight = in_virtual_height;
	ioffscreen->fRealWidth = in_real_width;
	ioffscreen->fRealHeight = in_real_height;
	TRect_SetXYWH(&(ioffscreen->fVirtualClipRect), 0, 0, in_virtual_width, in_virtual_height);
	TRect_SetXYWH(&(ioffscreen->fRealClipRect), 0, 0, in_real_width, in_real_height);
	TOffScreen_Unlock(offscreen);
	return offscreen;
}

void
TOffScreen_Delete(TOffScreen self)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	(*offsccls->fInterface.fDeleteProc)(self);
}

void
TOffScreen_FillRect(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_edge)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fFillRectProc != slim_nil) {
		(*offsccls->fInterface.fFillRectProc)(self, in_r, in_color, in_edge);
	}
}

void
TOffScreen_BitBltFromPixelMap(TOffScreen self, slim_int in_dest_x, slim_int in_dest_y, TWWWPixelMap *in_pixmap, TRect *in_src_r)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fBitBltFromPixelMapProc != slim_nil) {
		(*offsccls->fInterface.fBitBltFromPixelMapProc)(self, in_dest_x, in_dest_y, in_pixmap, in_src_r);
	}
}

void
TOffScreen_BitBltToPixelMap(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fBitBltToPixelMapProc != slim_nil) {
		(*offsccls->fInterface.fBitBltToPixelMapProc)(self, in_src_x, in_src_y, out_pixmap, in_dest_r);
	}
}

void
TOffScreen_BitBlt(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fBitBltProc != slim_nil) {
		(*offsccls->fInterface.fBitBltProc)(self, in_src_x, in_src_y, out_offscreen, in_dest_r);
	}
}

void
TOffScreen_AlphaBlend(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r, slim_int in_alpha)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fAlphaBlendProc != slim_nil) {
		(*offsccls->fInterface.fAlphaBlendProc)(self, in_src_x, in_src_y, out_offscreen, in_dest_r, in_alpha);
	}
}

void
TOffScreen_DrawFocusOutline(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_width)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fDrawFocusOutlineProc != slim_nil) {
		(*offsccls->fInterface.fDrawFocusOutlineProc)(self, in_r, in_color, in_width);
	}
}

void
TOffScreen_DrawBorder(TOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fDrawBorderProc != slim_nil) {
		(*offsccls->fInterface.fDrawBorderProc)(self, in_outer_r, in_inner_r, in_color, in_type);
	}
}

void
TOffScreen_DrawText(TOffScreen self, TWWWPixelMapClassPool *in_pool, TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, 
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fDrawTextProc != slim_nil) {
		(*offsccls->fInterface.fDrawTextProc)(self, in_pool, in_pane, in_font, in_s, in_len, in_charset, in_x, in_y, in_width, in_height, in_color, in_mode);
	}
}

void
TOffScreen_DrawSymbolMarker(TOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fDrawSymbolMarkerProc != slim_nil) {
		(*offsccls->fInterface.fDrawSymbolMarkerProc)(self, in_font, in_symbol, in_r, in_color);
	}
}

void
TOffScreen_Clear(TOffScreen self, TColor in_color)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fClearProc != slim_nil) {
		(*offsccls->fInterface.fClearProc)(self, in_color);
	}
}

void
TOffScreen_SetClipRect(TOffScreen self, TRect *in_r)
{
	iTOffScreen *ioffscreen;
	TRect rclip_r, vsize_r, rsize_r;

	TOffScreen_CalcRealRect(self, in_r, &rclip_r, SLIM_OFFSCREEN_STRETCH_EDGE);
	ioffscreen = TOffScreen_Lock(self);
	TRect_SetXYWH(&vsize_r, 0, 0, ioffscreen->fVirtualWidth, ioffscreen->fVirtualHeight);
	TRect_SetXYWH(&rsize_r, 0, 0, ioffscreen->fRealWidth, ioffscreen->fRealHeight);
	TRect_IntersectRect(&vsize_r, in_r, &ioffscreen->fVirtualClipRect);
	TRect_IntersectRect(&rsize_r, &rclip_r, &ioffscreen->fRealClipRect);
	TOffScreen_Unlock(self);
}

void
TOffScreen_GetClipRect(TOffScreen self, TRect *out_r)
{
	iTOffScreen *ioffscreen;

	ioffscreen = TOffScreen_Lock(self);
	TRect_SetRect(out_r, &(ioffscreen->fVirtualClipRect));
	TOffScreen_Unlock(self);
}

void
TOffScreen_GetRealClipRect(TOffScreen self, TRect *out_r)
{
	iTOffScreen *ioffscreen;

	ioffscreen = TOffScreen_Lock(self);
	TRect_SetRect(out_r, &(ioffscreen->fRealClipRect));
	TOffScreen_Unlock(self);
}

void
TOffScreen_GetVirtualSize(TOffScreen self, slim_int *out_width, slim_int *out_height)
{
	iTOffScreen *ioffscreen;

	ioffscreen = TOffScreen_Locate(self);
	if (out_width != slim_nil) {
		*out_width = ioffscreen->fVirtualWidth;
	}
	if (out_height != slim_nil) {
		*out_height = ioffscreen->fVirtualHeight;
	}
	TOffScreen_Unlocate(self);
}

void
TOffScreen_GetRealSize(TOffScreen self, slim_int *out_width, slim_int *out_height)
{
	iTOffScreen *ioffscreen;

	ioffscreen = TOffScreen_Locate(self);
	if (out_width != slim_nil) {
		*out_width = ioffscreen->fRealWidth;
	}
	if (out_height != slim_nil) {
		*out_height = ioffscreen->fRealHeight;
	}
	TOffScreen_Unlocate(self);
}

void
TOffScreen_SetVirtualSize(TOffScreen self, slim_int in_width, slim_int in_height)
{
	iTOffScreen *ioffscreen;
	TRect rect;

	ioffscreen = TOffScreen_Lock(self);
	ioffscreen->fVirtualWidth = in_width;
	ioffscreen->fVirtualHeight = in_height;
	TOffScreen_Unlock(self);
	TRect_SetXYWH(&rect, 0, 0, in_width, in_height);
	TOffScreen_SetClipRect(self, &rect);
}

slim_bool
TOffScreenClass_Initialize(TOffScreenClass *self, slim_int in_color_type, TOffScreenClassInterface *in_interface)
{
	if (in_color_type == SLIM_WWWPIXMAP_TYPE_UNKNOWN) {
		return slim_false;
	}
	self->fColorType = in_color_type;
	self->fDrawTextToOffScreenProc = slim_nil;
	slim_memcpy(&self->fInterface, in_interface, sizeof(TOffScreenClassInterface));
	return slim_true;
}

void
TOffScreenClass_Finalize(TOffScreenClass *self)
{
	/* do nothing */
}

void
TOffScreen_LockAll(TOffScreen self, TOffScreenCookie *out_cookie)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fLockAllProc != slim_nil) {
		(*offsccls->fInterface.fLockAllProc)(self, out_cookie);
	}
}

void
TOffScreen_UnlockAll(TOffScreen self, TOffScreenCookie *in_cookie)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fUnlockAllProc != slim_nil) {
		(*offsccls->fInterface.fUnlockAllProc)(self, in_cookie);
	}
}

void
TOffScreen_LockRect(TOffScreen self, TRect *in_r, TOffScreenCookie *out_cookie)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fLockRectProc != slim_nil) {
		(*offsccls->fInterface.fLockRectProc)(self, in_r, out_cookie);
	}
}

void
TOffScreen_UnlockRect(TOffScreen self, TOffScreenCookie *in_cookie)
{
	TOffScreenClass *offsccls;

	offsccls = TOffScreen_OffScreenClass(self);
	if (offsccls->fInterface.fUnlockRectProc != slim_nil) {
		(*offsccls->fInterface.fUnlockRectProc)(self, in_cookie);
	}
}

SLIM_API void *
TOffScreenCookie_GetPixel(TOffScreenCookie *self, slim_int in_x, slim_int in_y)
{
	TOffScreenClass *offsccls = self->fIOffScreen->fOffScreenClass;
	
	if (offsccls->fInterface.fGetPixelProc != slim_nil) {
		return (*offsccls->fInterface.fGetPixelProc)(self, in_x, in_y);
	} else {
		return slim_nil;
	}
}

SLIM_API void *
TOffScreenCookie_GetNextLine(TOffScreenCookie *self)
{
	TOffScreenClass *offsccls = self->fIOffScreen->fOffScreenClass;
	
	if (offsccls->fInterface.fGetNextLineProc != slim_nil) {
		return (*offsccls->fInterface.fGetNextLineProc)(self);
	} else {
		return slim_nil;
	}
}

SLIM_API void *
TOffScreenCookie_GetNextBlock(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset)
{
	TOffScreenClass *offsccls = self->fIOffScreen->fOffScreenClass;
	
	if (offsccls->fInterface.fGetNextBlockProc != slim_nil) {
		return (*offsccls->fInterface.fGetNextBlockProc)(self, out_lines, out_offset);
	} else {
		return slim_nil;
	}
}

SLIM_API void *
TOffScreenCookie_GetPixelAndMask(TOffScreenCookie *self, slim_int in_x, slim_int in_y, void **out_mask)
{
	TOffScreenClass *offsccls = self->fIOffScreen->fOffScreenClass;
	
	if (offsccls->fInterface.fGetPixelAndMaskProc != slim_nil) {
		return (*offsccls->fInterface.fGetPixelAndMaskProc)(self, in_x, in_y, out_mask);
	} else {
		return slim_nil;
	}
}

SLIM_API void *
TOffScreenCookie_GetNextLineAndMask(TOffScreenCookie *self, void **out_mask)
{
	TOffScreenClass *offsccls = self->fIOffScreen->fOffScreenClass;
	
	if (offsccls->fInterface.fGetNextLineAndMaskProc != slim_nil) {
		return (*offsccls->fInterface.fGetNextLineAndMaskProc)(self, out_mask);
	} else {
		return slim_nil;
	}
}

SLIM_API void *
TOffScreenCookie_GetNextBlockAndMask(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset, void **out_mask, slim_int *out_mask_offset)
{
	TOffScreenClass *offsccls = self->fIOffScreen->fOffScreenClass;
	
	if (offsccls->fInterface.fGetNextBlockAndMaskProc != slim_nil) {
		return (*offsccls->fInterface.fGetNextBlockAndMaskProc)(self, out_lines, out_offset, out_mask, out_mask_offset);
	} else {
		return slim_nil;
	}
}

SLIM_API slim_int
TOffScreenCookie_ColorType(TOffScreenCookie *self)
{
	return self->fColorType;
}

#endif /* SLIM_CONFIG_USE_OFFSCREEN */
