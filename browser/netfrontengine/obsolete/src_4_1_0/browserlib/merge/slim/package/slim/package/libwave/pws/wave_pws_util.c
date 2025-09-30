/*
	wave_pws_util.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>
#include <slim/basis/archchst.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you don't use PLATE, you mustn't compile this file.
#endif

SLIM_ROM SLIM_PRIVATE TColor cSlim_WavePWSContext_PolygonalFocusColors[] = {
	SLIM_COLOR_RGB(36,26,102),
	SLIM_COLOR_RGB(34,102,187),
	SLIM_COLOR_RGB(0,255,255),
	SLIM_COLOR_RGB(34,102,187),
	SLIM_COLOR_RGB(36,26,102)
};

/*					*/
/*	TWavePWSContext	*/
/*					*/
slim_bool
TWavePWSContext_Initialize(TWavePWSContext *self)
{
	slim_memset(self, 0, sizeof(TWavePWSContext));

	self->fTextBoxMaxLength = -1;
	self->fFlag = SLIM_FLAG_NONE;
	self->fFileButtonLabel = slim_nil;
	self->fFileButtonCharset = SLIM_CHARSET_UTF_8;
	self->fMaxControlsPerWindow = -1;
	self->fButtonLabelMaxLength = -1;
	self->fDrawFocusOutlinePenProc = slim_nil;
	self->fDrawFocusOutlinePenContext = slim_nil;
	self->fFocusOutlineColor = SLIM_COLOR_BLACK;

	self->fUserData = slim_nil;

	self->fPolygonalFocusColor = WAVE_PWSCONTEXT_POLYGONAL_FOCUS_COLOR;
	self->fPolygonalFocusColors = (TColor*)cSlim_WavePWSContext_PolygonalFocusColors;
	self->fPolygonalFocusWidth = SLIM_ARRAYSIZE(cSlim_WavePWSContext_PolygonalFocusColors);

	self->fFramedFocusColor = WAVE_PWSCONTEXT_FRAMED_FOCUS_COLOR;
	self->fFramedFocusWidth = WAVE_PWSCONTEXT_FRAMED_FOCUS_WIDTH;

	return slim_true;
}

void
TWavePWSContext_Finalize(TWavePWSContext *self)
{
	slim_memset(self, 0, sizeof(TWavePWSContext));
}

void
TWavePWSContext_EnableFileControlTextBoxFocus(TWavePWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_PWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS;
	}else{
		self->fFlag &= ~WAVE_PWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS;
	}
}

void
TWavePWSContext_EnablePolygonalFocus(TWavePWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_PWS_CONTEXT_FLAG_POLYGONAL_FOCUS;
	}else{
		self->fFlag &= ~WAVE_PWS_CONTEXT_FLAG_POLYGONAL_FOCUS;
	}
}

void
TWavePWSContext_SetPolygonalFocusColor(TWavePWSContext *self, slim_int in_width, TColor in_color)
{
	self->fPolygonalFocusWidth = in_width;
	self->fPolygonalFocusColor = in_color;
	self->fPolygonalFocusColors = slim_nil;
}

void
TWavePWSContext_SetPolygonalFocusColors(TWavePWSContext *self, slim_int in_width, TColor *in_colors)
{
	self->fPolygonalFocusWidth = in_width;
	self->fPolygonalFocusColors = in_colors;
}

void
TWavePWSContext_EnableFramedFocus(TWavePWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_PWS_CONTEXT_FLAG_FRAMED_FOCUS;
	}else{
		self->fFlag &= ~WAVE_PWS_CONTEXT_FLAG_FRAMED_FOCUS;
	}
}

void
TWavePWSContext_SetFramedFocusColor(TWavePWSContext *self, slim_int in_width, TColor in_color)
{
	self->fFramedFocusColor = in_color;
	self->fFramedFocusWidth = in_width;
}

void
TWavePWSContext_EnableEmbedFullScreenFocus(TWavePWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_PWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS;
	}else{
		self->fFlag &= ~WAVE_PWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS;
	}
}

slim_bool
wave_pws_make_char_width_info(TGraphics *in_g, TFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
	slim_int i, sz;
	slim_byte buf[2];

	TGraphics_SetCharset(in_g, in_charset);

	switch (in_charset){
	case SLIM_CHARSET_US_ASCII:
	case SLIM_CHARSET_ISO_8859_1:
		buf[1] = SLIM_C('\0');
		for (i = 0; i < 256; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		return slim_true;
		break;

#ifdef SLIM_CONFIG_USE_JAPANESE
	case SLIM_CHARSET_SHIFT_JIS:
		buf[1] = SLIM_C('\0');
		/* us-ascii */
		for (i = 0; i <= 128; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		/* hankaku kana */
		for (i = 160; i < 224; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		/* trailer */
		for (i = 253; i < 256; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		sz = TGraphics_CharsWidth(in_g, in_font, SLIM_T("\x88\x9F"), 0, 2);
		for (i = 129; i < 160; i++)
			out_info->fCharWidth[i] = (slim_short)sz;
		for (i = 224; i < 252; i++)
			out_info->fCharWidth[i] = (slim_short)sz;
		return slim_true;
		break;
#endif
#ifdef SLIM_CONFIG_USE_SIMPLIFIED_CHINESE
	case SLIM_CHARSET_GB2312:
		/* Ugh! implement SLIM_CHARSET_GB2312 */
		return slim_false;
		break;
#endif
	case SLIM_CHARSET_UTF_8:
		/* Not implement yet */
		return slim_false;
	default:
		/* Ugh! Implement this */
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_false;
}
