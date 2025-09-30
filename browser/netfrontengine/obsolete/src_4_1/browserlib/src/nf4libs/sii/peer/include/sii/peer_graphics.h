/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_PEER_GRAPHICS_H
#define SII_PEER_GRAPHICS_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#ifndef SII_GUIBASE_H
#include <sii/guibase.h>
#endif


SII_BEGIN_C_LINKAGE

/* predefinition */

typedef sii_opaque FPeerWindow;
typedef sii_opaque FPeerSurface;

/* font metrics */

typedef sii_opaque FPeerFont;
typedef sii_opaque FPeerFontMetricsContext;

sii_int FPeerFontMetricsContext_NewFont(FPeerFontMetricsContext self, sii_wchar *in_family_name, sii_int in_family_name_len, FFontRequestInfo *in_request_info, FPeerFont *out_font);
void FPeerFontMetricsContext_DeleteFont(FPeerFont in_font);
void FPeerFontMetricsContext_SetFont(FPeerFontMetricsContext self, FPeerFont in_font);
void FPeerFontMetricsContext_GetFontMetricsInfo(FPeerFontMetricsContext self, FFontMetricsInfo *out_metrics);
void FPeerFontMetricsContext_GetTextAdvance(FPeerFontMetricsContext self, sii_wchar *in_text, sii_int in_len, sii_int in_flag, sii_int *out_advance);
void FPeerFontMetricsContext_GetTextExtent(FPeerFontMetricsContext self, sii_wchar *in_text, sii_int in_len, sii_int in_flag, sii_int *out_underhang, sii_int *out_overhang);
void FPeerFontMetricsContext_GetActualWeight(FPeerFontMetricsContext self, sii_wchar *in_family_name, sii_int in_family_name_len, FFontRequestInfo *in_request_info, FFontRequestInfo_WEIGHT *out_weight);

/* draw context */

#define FPeerDrawContext_DRAWCAPS_MASK                  0x00000001
#define FPeerDrawContext_DRAWCAPS_INVERTRECT            0x00000002
#define FPeerDrawContext_DRAWCAPS_FILTER                0x00000004
#define FPeerDrawContext_DRAWCAPS_LOCKPIXELARRAY        0x00000008

#define FPeerDrawContext_VECTORCAPS_PATHDRAW            0x00000001
#define FPeerDrawContext_VECTORCAPS_COMPOSITEOPERATION  0x00000002
#define FPeerDrawContext_VECTORCAPS_ELLIPTICALARC       0x00000004
#define FPeerDrawContext_VECTORCAPS_CLIPPATH            0x00000008
#define FPeerDrawContext_VECTORCAPS_ISPOINTINPATH       0x00000010
#define FPeerDrawContext_VECTORCAPS_PATHLENGTH          0x00000020

#define FPeerDrawContext_TEXTCAPS_STROKE                0x00000001
#define FPeerDrawContext_TEXTCAPS_LINEWIDTH             0x00000002
#define FPeerDrawContext_TEXTCAPS_LINEJOIN              0x00000004
#define FPeerDrawContext_TEXTCAPS_MITERLIMIT            0x00000008
#define FPeerDrawContext_TEXTCAPS_LINEDASH              0x00000010
#define FPeerDrawContext_TEXTCAPS_TEXTTRANSFORM         0x00000020

#define FPeerDrawContext_DRAW_FILL        0x01
#define FPeerDrawContext_DRAW_STROKE      0x02

#define FPeerDrawContext_TEXT_JOINRIGHT   0x01
#define FPeerDrawContext_TEXT_JOINLEFT    0x02
#define FPeerDrawContext_TEXT_RIGHTTOLEFT 0x04
#define FPeerDrawContext_TEXT_VERTICAL    0x08
#define FPeerDrawContext_TEXT_FILL        0x10
#define FPeerDrawContext_TEXT_STROKE      0x20

typedef sii_opaque FPeerDrawContext;
typedef sii_opaque FPeerPath;
typedef sii_opaque FPeerGradient;
typedef sii_opaque FPeerPattern;

sii_enum(FPeerDrawContext_DEVICECAPSTYPE) {
    FPeerDrawContext_DEVICECAPSTYPE_PIXELFORMAT,
    FPeerDrawContext_DEVICECAPSTYPE_DRAWCAPS,
    FPeerDrawContext_DEVICECAPSTYPE_VECTORCAPS,
    FPeerDrawContext_DEVICECAPSTYPE_TEXTCAPS,
    FPeerDrawContext_DEVICECAPSTYPE_Enums
};

sii_enum(FPeerDrawContext_INTERPOLATIONMODE) {
    FPeerDrawContext_INTERPOLATIONMODE_DEFAULT,
    FPeerDrawContext_INTERPOLATIONMODE_BILINEAR,
    FPeerDrawContext_INTERPOLATIONMODE_NEARESTNEIGHBOR,
    FPeerDrawContext_INTERPOLATIONMODE_QUALITY,
    FPeerDrawContext_INTERPOLATIONMODE_SPEED,
    FPeerDrawContext_INTERPOLATIONMODE_Enums
};

sii_enum(FPeerDrawContext_PAINTTYPE) {
    FPeerDrawContext_PAINTTYPE_SOLIDCOLOR,
    FPeerDrawContext_PAINTTYPE_GRADIENT,
    FPeerDrawContext_PAINTTYPE_PATTERN,
    FPeerDrawContext_PAINTTYPE_Enums
};

sii_enum(FPeerDrawContext_LINECAP) {
    FPeerDrawContext_LINECAP_BUTT,
    FPeerDrawContext_LINECAP_ROUND,
    FPeerDrawContext_LINECAP_SQUARE,
    FPeerDrawContext_LINECAP_Enums
};

sii_enum(FPeerDrawContext_LINEJOIN) {
    FPeerDrawContext_LINEJOIN_MITER,
    FPeerDrawContext_LINEJOIN_ROUND,
    FPeerDrawContext_LINEJOIN_BEVEL,
    FPeerDrawContext_LINEJOIN_Enums
};

sii_enum(FPeerDrawContext_FILLRULE) {
    FPeerDrawContext_FILLRULE_NONZERO,
    FPeerDrawContext_FILLRULE_EVENODD,
    FPeerDrawContext_FILLRULE_Enums
};

sii_enum(FPeerDrawContext_OPERATION) {
    FPeerDrawContext_OPERATION_SRC_OVER,
    FPeerDrawContext_OPERATION_SRC_IN,
    FPeerDrawContext_OPERATION_SRC_OUT,
    FPeerDrawContext_OPERATION_SRC_ATOP,
    FPeerDrawContext_OPERATION_DEST_OVER,
    FPeerDrawContext_OPERATION_DEST_IN,
    FPeerDrawContext_OPERATION_DEST_OUT,
    FPeerDrawContext_OPERATION_DEST_ATOP,
    FPeerDrawContext_OPERATION_XOR,
    FPeerDrawContext_OPERATION_COPY,
    FPeerDrawContext_OPERATION_MULTIPLY,
    FPeerDrawContext_OPERATION_SCREEN,
    FPeerDrawContext_OPERATION_DARKEN,
    FPeerDrawContext_OPERATION_LIGHTEN,
    FPeerDrawContext_OPERATION_Enums
};

sii_enum(FPeerDrawContext_ANTIALIAS) {
    FPeerDrawContext_ANTIALIAS_NONE,
    FPeerDrawContext_ANTIALIAS_DEFAULT,
    FPeerDrawContext_ANTIALIAS_SUBPIXEL,
    FPeerDrawContext_ANTIALIAS_QUALITY,
    FPeerDrawContext_ANTIALIAS_SPEED,
    FPeerDrawContext_ANTIALIAS_CRISP,
    FPeerDrawContext_ANTIALIAS_Enums
};

sii_enum(FPeerGradient_SPREADMODE) {
    FPeerGradient_SPREADMODE_PAD,
    FPeerGradient_SPREADMODE_REPEAT,
    FPeerGradient_SPREADMODE_REFLECT,
    FPeerGradient_SPREADMODE_Enums
};

sii_enum(FPeerPattern_SPREADMODE) {
    FPeerPattern_SPREADMODE_NONE,
    FPeerPattern_SPREADMODE_REPEAT,
    FPeerPattern_SPREADMODE_REPEAT_X,
    FPeerPattern_SPREADMODE_REPEAT_Y,
    FPeerPattern_SPREADMODE_Enums
};

sii_int FPeerDrawContext_GetDeviceCaps(FPeerDrawContext self, FPeerDrawContext_DEVICECAPSTYPE in_device_caps_type);
void FPeerDrawContext_GetClipRect(FPeerDrawContext self, FRect *out_r);
void FPeerDrawContext_SetClipRect(FPeerDrawContext self, FRect *in_r);
sii_bool FPeerDrawContext_IntersectClipRect(FPeerDrawContext self, FRect *in_r);
FColor FPeerDrawContext_GetFillColor(FPeerDrawContext self);
void FPeerDrawContext_SetFillColor(FPeerDrawContext self, FColor in_color);
sii_int FPeerDrawContext_GetAlpha(FPeerDrawContext self);
void FPeerDrawContext_SetAlpha(FPeerDrawContext self, sii_int in_alpha);
FPeerDrawContext_INTERPOLATIONMODE FPeerDrawContext_GetInterpolationMode(FPeerDrawContext self);
void FPeerDrawContext_SetInterpolationMode(FPeerDrawContext self, FPeerDrawContext_INTERPOLATIONMODE in_interpolation_mode);
void FPeerDrawContext_Mask(FPeerDrawContext self, FPeerSurface in_mask, sii_int in_x, sii_int in_y);
void FPeerDrawContext_Clear(FPeerDrawContext self);
void FPeerDrawContext_FillRect(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_fixed_point in_width, sii_fixed_point in_height);
void FPeerDrawContext_InvertRect(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_fixed_point in_width, sii_fixed_point in_height);
void FPeerDrawContext_DrawSurface(FPeerDrawContext self, FPeerSurface in_surface, sii_fixed_point in_src_x, sii_fixed_point in_src_y, sii_fixed_point in_src_width, sii_fixed_point in_src_height, sii_fixed_point in_dest_x, sii_fixed_point in_dest_y, sii_fixed_point in_dest_width, sii_fixed_point in_dest_height);
void FPeerDrawContext_DrawTiledSurface(FPeerDrawContext self, FPeerSurface in_surface, sii_fixed_point in_src_x, sii_fixed_point in_src_y, sii_fixed_point in_src_width, sii_fixed_point in_src_height, sii_fixed_point in_dest_x, sii_fixed_point in_dest_y, sii_fixed_point in_dest_width, sii_fixed_point in_dest_height, sii_fixed_point in_pos_x, sii_fixed_point in_pos_y, sii_fixed_point in_tile_width, sii_fixed_point in_tile_height, sii_bool in_repeat_x, sii_bool in_repeat_y);
void FPeerDrawContext_DrawPixelArray(FPeerDrawContext self, FPixelFormat_TYPE in_pixel_format, void *in_pixels, sii_int in_row_bytes, void *in_mask, sii_int in_mask_row_bytes, sii_fixed_point in_src_x, sii_fixed_point in_src_y, sii_fixed_point in_src_width, sii_fixed_point in_src_height, sii_fixed_point in_dest_x, sii_fixed_point in_dest_y, sii_fixed_point in_dest_width, sii_fixed_point in_dest_height);
void FPeerDrawContext_DrawTiledPixelArray(FPeerDrawContext self, FPixelFormat_TYPE in_pixel_format, void *in_pixels, sii_int in_row_bytes, void *in_mask, sii_int in_mask_row_bytes, sii_fixed_point in_src_x, sii_fixed_point in_src_y, sii_fixed_point in_src_width, sii_fixed_point in_src_height, sii_fixed_point in_dest_x, sii_fixed_point in_dest_y, sii_fixed_point in_dest_width, sii_fixed_point in_dest_height, sii_fixed_point in_pos_x, sii_fixed_point in_pos_y, sii_fixed_point in_tile_width, sii_fixed_point in_tile_height, sii_bool in_repeat_x, sii_bool in_repeat_y);
void FPeerDrawContext_Filter(FPeerDrawContext self, FSurfaceFilter *in_filter);
FColor FPeerDrawContext_GetPixel(FPeerDrawContext self, sii_int in_x, sii_int in_y);
void FPeerDrawContext_SetPixel(FPeerDrawContext self, sii_int in_x, sii_int in_y, FColor in_color);
void FPeerDrawContext_DrawPixel(FPeerDrawContext self, sii_int in_x, sii_int in_y, FColor in_color);
void *FPeerDrawContext_LockPixelArray(FPeerDrawContext self, sii_int *out_row_bytes, void **out_mask, sii_int *out_mask_row_bytes);
void FPeerDrawContext_UnlockPixelArray(FPeerDrawContext self);
void FPeerDrawContext_Save(FPeerDrawContext self);
void FPeerDrawContext_Restore(FPeerDrawContext self);
FPeerDrawContext_PAINTTYPE FPeerDrawContext_GetFillPaintType(FPeerDrawContext self);
FPeerGradient FPeerDrawContext_GetFillGradient(FPeerDrawContext self);
void FPeerDrawContext_SetFillGradient(FPeerDrawContext self, FPeerGradient in_gradient);
FPeerPattern FPeerDrawContext_GetFillPattern(FPeerDrawContext self);
void FPeerDrawContext_SetFillPattern(FPeerDrawContext self, FPeerPattern in_pattern);
FPeerDrawContext_PAINTTYPE FPeerDrawContext_GetStrokePaintType(FPeerDrawContext self);
FColor FPeerDrawContext_GetStrokeColor(FPeerDrawContext self);
void FPeerDrawContext_SetStrokeColor(FPeerDrawContext self, FColor in_color);
FPeerGradient FPeerDrawContext_GetStrokeGradient(FPeerDrawContext self);
void FPeerDrawContext_SetStrokeGradient(FPeerDrawContext self, FPeerGradient in_gradient);
FPeerPattern FPeerDrawContext_GetStrokePattern(FPeerDrawContext self);
void FPeerDrawContext_SetStrokePattern(FPeerDrawContext self, FPeerPattern in_pattern);
sii_fixed_point FPeerDrawContext_GetLineWidth(FPeerDrawContext self);
void FPeerDrawContext_SetLineWidth(FPeerDrawContext self, sii_fixed_point in_width);
FPeerDrawContext_LINECAP FPeerDrawContext_GetLineCap(FPeerDrawContext self);
void FPeerDrawContext_SetLineCap(FPeerDrawContext self, FPeerDrawContext_LINECAP in_line_cap);
FPeerDrawContext_LINEJOIN FPeerDrawContext_GetLineJoin(FPeerDrawContext self);
void FPeerDrawContext_SetLineJoin(FPeerDrawContext self, FPeerDrawContext_LINEJOIN in_line_join);
sii_fixed_point FPeerDrawContext_GetMiterLimit(FPeerDrawContext self);
void FPeerDrawContext_SetMiterLimit(FPeerDrawContext self, sii_fixed_point in_miter_limit);
void FPeerDrawContext_GetLineDash(FPeerDrawContext self, sii_fixed_point *out_array, sii_int *out_num, sii_fixed_point *out_offset);
void FPeerDrawContext_SetLineDash(FPeerDrawContext self, sii_fixed_point *in_array, sii_int in_num, sii_fixed_point in_offset);
void FPeerDrawContext_GetTransform(FPeerDrawContext self, sii_fixed_point_h *out_m0, sii_fixed_point_h *out_m1, sii_fixed_point_h *out_m2, sii_fixed_point_h *out_m3, sii_fixed_point_h *out_m4, sii_fixed_point_h *out_m5);
void FPeerDrawContext_SetTransform(FPeerDrawContext self, sii_fixed_point_h in_m0, sii_fixed_point_h in_m1, sii_fixed_point_h in_m2, sii_fixed_point_h in_m3, sii_fixed_point_h in_m4, sii_fixed_point_h in_m5);
void FPeerDrawContext_SetIdentityTransform(FPeerDrawContext self);
void FPeerDrawContext_Transform(FPeerDrawContext self, sii_fixed_point_h in_m0, sii_fixed_point_h in_m1, sii_fixed_point_h in_m2, sii_fixed_point_h in_m3, sii_fixed_point_h in_m4, sii_fixed_point_h in_m5);
void FPeerDrawContext_Translate(FPeerDrawContext self, sii_fixed_point_h in_x, sii_fixed_point_h in_y);
void FPeerDrawContext_Scale(FPeerDrawContext self, sii_fixed_point_h in_x, sii_fixed_point_h in_y);
void FPeerDrawContext_Rotate(FPeerDrawContext self, sii_fixed_point_h in_angle);
void FPeerDrawContext_SkewX(FPeerDrawContext self, sii_fixed_point_h in_angle);
void FPeerDrawContext_SkewY(FPeerDrawContext self, sii_fixed_point_h in_angle);
FPeerDrawContext_FILLRULE FPeerDrawContext_GetFillRule(FPeerDrawContext self);
void FPeerDrawContext_SetFillRule(FPeerDrawContext self, FPeerDrawContext_FILLRULE in_fill_rule);
FPeerDrawContext_OPERATION FPeerDrawContext_GetCompositeOperation(FPeerDrawContext self);
void FPeerDrawContext_SetCompositeOperation(FPeerDrawContext self, FPeerDrawContext_OPERATION in_op);
FPeerDrawContext_ANTIALIAS FPeerDrawContext_GetAntialias(FPeerDrawContext self);
void FPeerDrawContext_SetAntialias(FPeerDrawContext self, FPeerDrawContext_ANTIALIAS in_antialias);
void FPeerDrawContext_StrokeRect(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_fixed_point in_width, sii_fixed_point in_height);
void FPeerDrawContext_ClearRect(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_fixed_point in_width, sii_fixed_point in_height);
void FPeerDrawContext_AddMoveTo(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddLineTo(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddHLineTo(FPeerDrawContext self, sii_fixed_point in_x, sii_bool in_relative);
void FPeerDrawContext_AddVLineTo(FPeerDrawContext self, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddQuadraticCurveTo(FPeerDrawContext self, sii_fixed_point in_cx, sii_fixed_point in_cy, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddCubicCurveTo(FPeerDrawContext self, sii_fixed_point in_cx1, sii_fixed_point in_cy1, sii_fixed_point in_cx2, sii_fixed_point in_cy2, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddSmoothQuadraticCurveTo(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddSmoothCubicCurveTo(FPeerDrawContext self, sii_fixed_point in_cx, sii_fixed_point in_cy, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddEllipticalArcTo(FPeerDrawContext self, sii_fixed_point in_rx, sii_fixed_point in_ry, sii_fixed_point_h in_rotation, sii_bool in_large_arc, sii_bool in_sweep, sii_fixed_point in_x, sii_fixed_point in_y, sii_bool in_relative);
void FPeerDrawContext_AddArc(FPeerDrawContext self, sii_fixed_point in_cx, sii_fixed_point in_cy, sii_fixed_point in_radius, sii_fixed_point_h in_start_angle, sii_fixed_point_h in_end_angle, sii_bool in_anticlockwize);
void FPeerDrawContext_AddRect(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y, sii_fixed_point in_width, sii_fixed_point in_height);
void FPeerDrawContext_ClosePath(FPeerDrawContext self);
void FPeerDrawContext_BeginPath(FPeerDrawContext self);
void FPeerDrawContext_AppendPath(FPeerDrawContext self, FPeerPath in_path);
void FPeerDrawContext_DrawPath(FPeerDrawContext self, sii_int in_draw);
sii_bool FPeerDrawContext_GetCurrentPoint(FPeerDrawContext self, sii_fixed_point *out_x, sii_fixed_point *out_y);
void FPeerDrawContext_GetPathBounds(FPeerDrawContext self, sii_int in_draw, FRect *out_bounds);
void FPeerDrawContext_IntersectClipPath(FPeerDrawContext self);
sii_bool FPeerDrawContext_IsPointInPath(FPeerDrawContext self, sii_fixed_point in_x, sii_fixed_point in_y);
sii_fixed_point FPeerDrawContext_GetPathLength(FPeerDrawContext self);
void FPeerDrawContext_GetPointAlongPath(FPeerDrawContext self, sii_fixed_point in_length, sii_fixed_point *out_x, sii_fixed_point *out_y, sii_fixed_point *out_tx, sii_fixed_point *out_ty);
FPeerPath FPeerDrawContext_MakeCopyPath(FPeerDrawContext self);
void FPeerPath_Delete(FPeerPath self);
FPeerGradient FPeerGradient_NewLinear(FPeerDrawContext in_dc, sii_fixed_point in_x0, sii_fixed_point in_y0, sii_fixed_point in_x1, sii_fixed_point in_y1);
FPeerGradient FPeerGradient_NewRadial(FPeerDrawContext in_dc, sii_fixed_point in_x0, sii_fixed_point in_y0, sii_fixed_point in_r0, sii_fixed_point in_x1, sii_fixed_point in_y1, sii_fixed_point in_r1);
void FPeerGradient_Delete(FPeerGradient self);
void FPeerGradient_AddColorStop(FPeerGradient self, sii_fixed_point_h in_offset, FColor in_color);
void FPeerGradient_SetSpreadMode(FPeerGradient self, FPeerGradient_SPREADMODE in_spread_mode);
void FPeerGradient_SetTransform(FPeerGradient self, sii_fixed_point_h in_m0, sii_fixed_point_h in_m1, sii_fixed_point_h in_m2, sii_fixed_point_h in_m3, sii_fixed_point_h in_m4, sii_fixed_point_h in_m5);
FPeerPattern FPeerPattern_New(FPeerDrawContext in_dc, FPeerSurface in_surface);
FPeerPattern FPeerPattern_NewByPixelArray(FPeerDrawContext in_dc, FPixelFormat_TYPE in_pixel_format, void *in_pixels, sii_int in_row_bytes, void *in_mask, sii_int in_mask_row_bytes);
void FPeerPattern_Delete(FPeerPattern self);
void FPeerPattern_SetSpreadMode(FPeerPattern self, FPeerPattern_SPREADMODE in_spread_mode);
void FPeerPattern_SetTransform(FPeerPattern self, sii_fixed_point_h in_m0, sii_fixed_point_h in_m1, sii_fixed_point_h in_m2, sii_fixed_point_h in_m3, sii_fixed_point_h in_m4, sii_fixed_point_h in_m5);
void FPeerDrawContext_SetFont(FPeerDrawContext self, FPeerFont in_font);
void FPeerDrawContext_DrawText(FPeerDrawContext self, sii_wchar *in_text, sii_int in_len, sii_int in_x, sii_int in_y, sii_int in_flag, sii_int in_mag);
void FPeerDrawContext_GetTextTransform(FPeerDrawContext self, sii_fixed_point_h *out_m0, sii_fixed_point_h *out_m1, sii_fixed_point_h *out_m2, sii_fixed_point_h *out_m3, sii_fixed_point_h *out_m4, sii_fixed_point_h *out_m5);
void FPeerDrawContext_SetTextTransform(FPeerDrawContext self, sii_fixed_point_h in_m0, sii_fixed_point_h in_m1, sii_fixed_point_h in_m2, sii_fixed_point_h in_m3, sii_fixed_point_h in_m4, sii_fixed_point_h in_m5);

/* surface */

#define FPeerSurface_PROPERTYFLAG_DEVICEINDEPENDENT 0x00000001
#define FPeerSurface_PROPERTYFLAG_ALPHA             0x00000002
#define FPeerSurface_PROPERTYFLAG_FULLCOLOR         0x00000004

sii_int FPeerSurface_New(FPeerWindow in_window, sii_int in_width, sii_int in_height, sii_int in_properties, FPeerSurface *out_surface);
sii_int FPeerSurface_NewCompatible(FPeerDrawContext in_dc, sii_int in_width, sii_int in_height, sii_int in_properties, FPeerSurface *out_surface);
sii_int FPeerSurface_NewCompatibleMask(FPeerDrawContext in_dc, sii_int in_width, sii_int in_height, sii_int in_rgb_mask, FPeerSurface *out_surface);
void FPeerSurface_Delete(FPeerSurface self);
sii_int FPeerSurface_GetWidth(FPeerSurface self);
sii_int FPeerSurface_GetHeight(FPeerSurface self);
FPixelFormat_TYPE FPeerSurface_GetPixelFormat(FPeerSurface self);
void FPeerSurface_CopyToPixelArray(FPeerSurface self, sii_int in_src_x, sii_int in_src_y, sii_int in_width, sii_int in_height, sii_int in_dest_x, sii_int in_dest_y, FPixelFormat_TYPE in_pixel_format, void *out_pixels, sii_int in_row_bytes, void *out_mask, sii_int in_mask_row_bytes);
FPeerDrawContext FPeerSurface_NewDrawContext(FPeerSurface self);
void FPeerSurface_DeleteDrawContext(FPeerSurface self, FPeerDrawContext in_dc);

/* window peer */

sii_enum(FPeerWindow_SystemFontType) {
    FPeerWindow_SYSTEMFONTTYPE_CAPTION,
    FPeerWindow_SYSTEMFONTTYPE_ICON,
    FPeerWindow_SYSTEMFONTTYPE_MENU,
    FPeerWindow_SYSTEMFONTTYPE_MESSAGEBOX,
    FPeerWindow_SYSTEMFONTTYPE_SMALLCAPTION,
    FPeerWindow_SYSTEMFONTTYPE_STATUSBAR,
    FPeerWindow_SYSTEMFONTTYPE_Enums
};

sii_bool FPeerWindow_GetSystemFontNameInfo(FPeerWindow self, sii_int in_system_font_type, sii_int *out_name_length, sii_int *out_charset);
sii_bool FPeerWindow_GetSystemFontName(FPeerWindow self, sii_int in_system_font_type, sii_wchar *out_name_str);
FPeerFontMetricsContext FPeerWindow_NewFontMetricsContext(FPeerWindow self);
void FPeerWindow_DeleteFontMetricsContext(FPeerWindow self, FPeerFontMetricsContext in_ctx);
void FPeerWindow_Scroll(FPeerWindow self, sii_int in_x, sii_int in_y);
void FPeerWindow_InvalRect(FPeerWindow self, FRect *in_rect);
void FPeerWindow_Update(FPeerWindow self);

SII_END_C_LINKAGE

#endif /* SII_PEER_GRAPHICS_H*/
