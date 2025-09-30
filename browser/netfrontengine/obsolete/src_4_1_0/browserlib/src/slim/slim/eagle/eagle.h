/*
	eagle.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_EAGLE_H
#define SLIM_EAGLE_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_EAGLE

/*
 * device context for text drawing.
 */
typedef slim_opaque          TEAGLETextDrawContext;
typedef slim_opaque          TEAGLETextDrawFont;
typedef struct TEAGLETextDraw_ TEAGLETextDraw;

typedef TEAGLETextDrawFont (*EAGLETextDraw_FindFontProc)(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, slim_char* in_family, TFontStyle* in_style, slim_int in_charset, slim_int *out_actual_font_size);
typedef void (*EAGLETextDraw_ForgetFontProc)(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TEAGLETextDrawFont in_font);
typedef slim_int (*EAGLETextDraw_GetTextWidthProc)(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TEAGLETextDrawFont in_font, slim_char* in_s, slim_int in_len, slim_int in_charset);
typedef void (*EAGLETextDraw_GetFontMetricsProc)(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TEAGLETextDrawFont in_font, slim_int in_actual_font_size, TFontMetrics *out_metrics);
typedef void (*EAGLETextDraw_DrawTextToPixelMapProc)(TEAGLETextDraw* self, TEAGLETextDrawContext in_ctx, TWWWPixelMap *out_pixmap, TEAGLETextDrawFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color);

struct TEAGLETextDraw_ {
	EAGLETextDraw_FindFontProc fFindFontProc;
	EAGLETextDraw_ForgetFontProc fForgetFontProc;
	EAGLETextDraw_GetTextWidthProc fGetTextWidthProc;
	EAGLETextDraw_GetFontMetricsProc fGetFontMetricsProc;
	EAGLETextDraw_DrawTextToPixelMapProc fDrawTextToPixelMapProc;
};

#define TEAGLETextDraw_FindFont(self, ctx, family, style, charset, actsize) ((self)->fFindFontProc((self), (ctx), (family), (style), (charset), (actsize)))
#define TEAGLETextDraw_ForgetFont(self, ctx, font) ((self)->fForgetFontProc((self), (ctx), (font)))
#define TEAGLETextDraw_GetTextWidth(self, ctx, font, s, len, charset) ((self)->fGetTextWidthProc((self), (ctx), (font), (s), (len), (charset)))
#define TEAGLETextDraw_GetFontMetrics(self, ctx, font, actsize, met) ((self)->fGetFontMetricsProc((self), (ctx), (font), (actsize), (met)))
#define TEAGLETextDraw_DrawTextToPixelMap(self, ctx, pixmap, font, s, len, charset, x, y, width, height, color) ((self)->fDrawTextToPixelMapProc((self), (ctx), (pixmap), (font), (s), (len), (charset), (x), (y), (width), (height), (color)))

#endif /*SLIM_CONFIG_USE_EAGLE*/

SLIM_END_C_LINKAGE

#endif/*SLIM_EAGLE_H*/

