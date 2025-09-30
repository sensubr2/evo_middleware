/*
	slim_svg_wv_textdraw.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/* $Header: $ */

#include <slim/package/svgwvtd.h>
#include <slim/libwave.h>
#include <slim/wave/wvpeer.h>

#ifdef SLIM_CONFIG_USE_SVG

/*
 * WAVE TextDraw : temporal location, should be placed applicaton layer...
 */
static TSVGTextDrawFont 
WAVETextDraw_FindFontProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, slim_char* in_family, TFontStyle* in_style, slim_int in_charset, slim_int *out_actual_font_size)
{
	SLIM_ASSERT(in_ctx);
	*out_actual_font_size = in_style->fFontSize;
	return (slim_opaque)waveFindFontPeer((slim_opaque)WAVE_SCREEN_CONTEXT_PRIMARY, in_family, in_style, in_charset);
}

static void 
WAVETextDraw_ForgetFontProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font)
{
	SLIM_ASSERT(in_ctx);
	/* do nothing */
}

static void
WAVETextDraw_GetFontMetricsProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_int in_actual_font_size, TFontMetrics *out_metrics)
{
	SLIM_ASSERT(in_ctx);
	waveGetFontInfoPeer((slim_opaque)WAVE_SCREEN_CONTEXT_PRIMARY, (slim_int)in_font, out_metrics);
}

static slim_int
WAVETextDraw_GetTextWidthProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	SLIM_ASSERT(in_ctx);
	return waveGetTextWidthPeer((slim_opaque)WAVE_SCREEN_CONTEXT_PRIMARY, in_s, in_len, (slim_int)in_font);
}

static void
WAVETextDraw_DrawTextToPixelMapProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TWWWPixelMap *out_pixmap, TSVGTextDrawFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{
	TRect r, clip;
	void *bitmap;
	slim_int rowbytes;
	TSVGTextDrawFont font;

	SLIM_ASSERT(in_ctx);

	font = in_font;
	TRect_SetXYWH(&r, in_x, in_y, in_width, in_height);
	TRect_SetXYWH(&clip, 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	if 	(TRect_IntersectRect(&clip, &r, &clip)) {
		rowbytes = out_pixmap->fRowBytes;
		bitmap = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
		waveDrawScreenTextPeer((slim_opaque)WAVE_SCREEN_CONTEXT_PRIMARY, bitmap, rowbytes, in_x, in_y, in_s, in_len, in_color, (slim_int)font, &clip);
		TWWWPixelMap_UnlockPixel(out_pixmap);
	}
}

slim_bool
TWAVETextDraw_Initialize(TWAVETextDraw* self)
{
	slim_memset(self, 0, sizeof(TWAVETextDraw));
	self->fBase.fFindFontProc = WAVETextDraw_FindFontProc;
	self->fBase.fForgetFontProc = WAVETextDraw_ForgetFontProc;
	self->fBase.fGetTextWidthProc = WAVETextDraw_GetTextWidthProc;
	self->fBase.fGetFontMetricsProc = WAVETextDraw_GetFontMetricsProc;
	self->fBase.fDrawTextToPixelMapProc = WAVETextDraw_DrawTextToPixelMapProc;
	return slim_true;
}

void
TWAVETextDraw_Finalize(TWAVETextDraw* self)
{
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
