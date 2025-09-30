/*
	svgdraw.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_DRAW_H_PRIVATE
#define SLIM_WWW_SVG_DRAW_H_PRIVATE

#include <slim/libcore.h>
#include <slim/libcodec.h>
#include <slim/libeagle.h>
#include <slim/www/ml/svg/svg.h> /* for TSVGTextDraw */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

typedef TEAGLEDrawClass TSVGDrawClass;
typedef TEAGLEDraw      TSVGDraw;

/* storke-linejoin */
enum {
	SLIM_SVG_STROKE_JOIN_MITER = SLIM_EAGLE_STROKE_JOIN_MITER,
	SLIM_SVG_STROKE_JOIN_BEVEL = SLIM_EAGLE_STROKE_JOIN_BEVEL,
	SLIM_SVG_STROKE_JOIN_ROUND = SLIM_EAGLE_STROKE_JOIN_ROUND,
	SLIM_SVG_STROKE_JOINS
};

/* stroke-linecap */
enum {
	SLIM_SVG_STROKE_CAP_BUTT = SLIM_EAGLE_STROKE_CAP_BUTT,
	SLIM_SVG_STROKE_CAP_SQUARE = SLIM_EAGLE_STROKE_CAP_SQUARE,
	SLIM_SVG_STROKE_CAP_ROUND = SLIM_EAGLE_STROKE_CAP_ROUND,
	SLIM_SVG_STROKE_CAPS
};

#define SVGDraw_Initialize(in_cls) EAGLEDraw_Initialize((in_cls))
#define SVGDraw_Finalize(in_cls) EAGLEDraw_Finalize((in_cls))
#define SVGDraw_SetPixelMapClasses(in_cls, in_clses) EAGLEDraw_SetPixelMapClasses((in_cls), (in_clses))
#define SVGDraw_SetTextDraw(in_cls, in_draw) EAGLEDraw_SetTextDraw((in_cls), (in_draw))
#define SVGDraw_ClearGradientTable(in_cls) EAGLEDraw_ClearGradientTable((in_cls))
#define TSVGDraw_Initialize(in_cls, self) TEAGLEDraw_Initialize((in_cls), (self))
#define TSVGDraw_Finalize(self) TEAGLEDraw_Finalize((self))
#define TSVGDraw_PathLocalBound(self, in_ccls, in_code, in_tm, out_fill_bound, out_strk_bound, out_trfm_fill_bound, out_trfm_strk_bound) TEAGLEDraw_PathLocalBound((self), (in_ccls), (in_code), (in_tm), (out_fill_bound), (out_strk_bound), (out_trfm_fill_bound), (out_trfm_strk_bound))
#define TSVGDraw_DrawPath(self, in_ccls, in_code, in_targets, in_target_len, out_dirty) TEAGLEDraw_DrawPath((self), (in_ccls), (in_code), (in_targets), (in_target_len), (out_dirty))
#define TSVGDraw_DrawPath_Opacity(self, in_ccls, in_code, in_targets, in_target_len, in_cache, out_dirty) TEAGLEDraw_DrawPath_Opacity((self), (in_ccls), (in_code), (in_targets), (in_target_len), (in_cache), (out_dirty))
#define TSVGDraw_DrawRect(self, in_rect, in_targets, in_target_len, out_dirty) TEAGLEDraw_DrawRect((self), (in_rect), (in_targets), (in_target_len), (out_dirty))
#define TSVGDraw_TextLocalBound(self, in_dc, in_charset, in_x, in_y, in_r, in_s, in_len, out_dirty, out_width) TEAGLEDraw_TextLocalBound((self), (in_dc), (in_charset), (in_x), (in_y), (in_r), (in_s), (in_len), (out_dirty), (out_width))
#define TSVGDraw_DrawText(self, in_dc, in_charset, in_x, in_y, in_r, in_s, in_len,in_targets, in_target_len, out_dirty) TEAGLEDraw_DrawText((self), (in_dc), (in_charset), (in_x), (in_y), (in_r), (in_s), (in_len), (in_targets), (in_target_len), (out_dirty))
#define TSVGDraw_SetPaint_None(self, in_target) TEAGLEDraw_SetPaint_None((self), (in_target))
#define TSVGDraw_SetPaint_Solid(self, in_target, in_color) TEAGLEDraw_SetPaint_Solid((self), (in_target), (in_color))
#define TSVGDraw_SetPaint_Image(self, in_target, in_pixmap, in_tm, in_rect) TEAGLEDraw_SetPaint_Image((self), (in_target), (in_pixmap), (in_tm), (in_rect))
#define TSVGDraw_SetPaint_MaskSolid(self, in_target, in_pixmap, in_tm, in_rect, in_color) TEAGLEDraw_SetPaint_MaskSolid((self), (in_target), (in_pixmap), (in_tm), (in_rect), (in_color))
#define TSVGDraw_SetPaint_LGrad(self, in_target, in_spread, in_stops, in_stop_len, in_origin, in_dir, in_tm) TEAGLEDraw_SetPaint_LGrad((self), (in_target), (in_spread), (in_stops), (in_stop_len), (in_origin), (in_dir), (in_tm))
#define TSVGDraw_SetPaint_RGrad(self, in_target, in_spread, in_stops, in_stop_len, in_origin, in_radius, in_focal, in_tm) TEAGLEDraw_SetPaint_RGrad((self), (in_target), (in_spread), (in_stops), (in_stop_len), (in_origin), (in_radius), (in_focal), (in_tm), (-1))
#define TSVGDraw_SetTransform(self, trans)  TEAGLEDraw_SetTransform((self), (trans)) 
#define TSVGDraw_SetRasterizeType(self, type) TEAGLEDraw_SetRasterizeType((self), (type))
#define TSVGDraw_SetOpacity(self, ops) TEAGLEDraw_SetOpacity((self), (ops))
#define TSVGDraw_SetFillOpacity(self, ops) TEAGLEDraw_SetFillOpacity((self), (ops))
#define TSVGDraw_SetWindMask(self, mask) TEAGLEDraw_SetWindMask((self), (mask))
#define TSVGDraw_SetStrkOpacity(self, ops) TEAGLEDraw_SetStrkOpacity((self), (ops))
#define TSVGDraw_SetStrkMask(self, mask)  TEAGLEDraw_SetStrkMask((self), (mask))
#define TSVGDraw_SetLineWidth(self, width) TEAGLEDraw_SetLineWidth((self), (width))
#define TSVGDraw_SetLineWidthInt(self, width) TEAGLEDraw_SetLineWidthInt((self), (width))
#define TSVGDraw_SetLineMiterLimit(self, limit)  TEAGLEDraw_SetLineMiterLimit((self), (limit))
#define TSVGDraw_SetLineMiterLimitInt(self, limit)  TEAGLEDraw_SetLineMiterLimitInt((self), (limit))
#define TSVGDraw_SetLineJoin(self, join) TEAGLEDraw_SetLineJoin((self), (join))
#define TSVGDraw_SetLineCap(self, cap) TEAGLEDraw_SetLineCap((self), (cap))
#define TSVGDraw_SetLineDashArray(self, array, len) TEAGLEDraw_SetLineDashArray((self), (array), (len))
#define TSVGDraw_SetLineDashOffset(self, offs) TEAGLEDraw_SetLineDashOffset((self), (offs))
#define TSVGDraw_SetFontStyle(self, style) TEAGLEDraw_SetFontStyle((self), (style))
#define TSVGDraw_SetFontStyle_Size(self, val) TEAGLEDraw_SetFontStyle_Size((self), (val))
#define TSVGDraw_SetFontStyle_SizeAdjust(self, val) TEAGLEDraw_SetFontStyle_SizeAdjust((self), (val))
#define TSVGDraw_SetFontStyle_Stretch(self, val)  TEAGLEDraw_SetFontStyle_Stretch((self), (val))
#define TSVGDraw_SetFontStyle_Style(self, val) TEAGLEDraw_SetFontStyle_Style((self), (val))
#define TSVGDraw_SetFontStyle_Variant(self, val) TEAGLEDraw_SetFontStyle_Variant((self), (val))
#define TSVGDraw_SetFontStyle_Weight(self, val) TEAGLEDraw_SetFontStyle_Weight((self), (val))
#define TSVGDraw_SetFontFamily(self, family) TEAGLEDraw_SetFontFamily((self), (family))

#define SVGDraw_TRect_IncludeTuples(in_t, in_len, out_rect) EAGLEDraw_TRect_IncludeTuples((in_t), (in_len), (out_rect))
#define SVGDraw_TRect_IncludePolygons(in_cls, in_code, out_rect) EAGLEDraw_TRect_IncludePolygons((in_cls), (in_code), (out_rect))
#define SVGDraw_TRect_IncludeMapped(in_rect, in_trfm, out_rect) EAGLEDraw_TRect_IncludeMapped((in_rect), (in_trfm), (out_rect))
#define SVGDraw_TRect_IsSafeRange(in_rect, in_trfm) EAGLEDraw_TRect_IsSafeRange((in_rect), (in_trfm))
#define SVGDraw_ComputeScreenFont(in_tm, in_size) EAGLEDraw_ComputeScreenFont((in_tm), (in_size))

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_DRAW_H_PRIVATE*/

