/*
	svgtypes.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_TYPES_H_PRIVATE
#define SLIM_WWW_SVG_TYPES_H_PRIVATE

#include <slim/libcore.h>
#include <slim/www/ml/svg/svgtypes.h>
#include <slim/private/www/ml/svg/svgbase.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * quantity : number qualified with unit.
 */
/* unit: see SVG-1.1 4.1, 7.19 */
enum {
	SLIM_FXP_Q_UNIT_NONE = 0,
	SLIM_FXP_Q_UNIT_PX,
	SLIM_FXP_Q_UNIT_PT,
	SLIM_FXP_Q_UNIT_PC,
	SLIM_FXP_Q_UNIT_MM,
	SLIM_FXP_Q_UNIT_CM,
	SLIM_FXP_Q_UNIT_IN,
	SLIM_FXP_Q_UNIT_EM,
	SLIM_FXP_Q_UNIT_EX,
	SLIM_FXP_Q_UNIT_DEG,
	SLIM_FXP_Q_UNIT_GRAD,
	SLIM_FXP_Q_UNIT_RAD,
	SLIM_FXP_Q_UNIT_HZ,
	SLIM_FXP_Q_UNIT_KHZ,
	SLIM_FXP_Q_UNIT_MSEC,
	SLIM_FXP_Q_UNIT_SEC,
	SLIM_FXP_Q_UNIT_PERCENT,
	SLIM_FXP_Q_UNIT_NIL, /* special : the value is not given */
	SLIM_FXP_Q_UNITS
};

struct TFXPQuantity_ {
	slim_fxp fNum;
	slim_int fUnit; /* SLIM_FXP_Q_UNIT_* */
};
typedef struct TFXPQuantity_ TFXPQuantity;

void TFXPQuantity_Set(TFXPQuantity* self, slim_fxp in_num, slim_int in_unit);
void TFXPQuantity_SetFrac(TFXPQuantity* self, slim_int in_numer, slim_int in_denom, slim_int in_unit);
void TFXPQuantity_SetInt(TFXPQuantity* self, slim_int in_n, slim_int in_unit);
void TFXPQuantity_SetNil(TFXPQuantity* self);
void TFXPQuantity_Resolve(TFXPQuantity* self, slim_fxp* out_num);
void TFXPQuantity_ResolveWithNorm(TFXPQuantity* self, slim_fxp in_norm, slim_fxp* out_num);
void TFXPQuantity_Copy(TFXPQuantity *self, TFXPQuantity *in_other);
#define TFXPQuantity_IsPercent(self) (SLIM_FXP_Q_UNIT_PERCENT == (self)->fUnit)
#define TFXPQuantity_IsNil(self) (SLIM_FXP_Q_UNIT_NIL == (self)->fUnit)
#define TFXPQuantity_Num(self) ((self)->fNum)
#define TFXPQuantity_Unit(self) ((self)->fUnit)
slim_bool TFXPQuantity_Equals(TFXPQuantity* self, TFXPQuantity* other);


/*
 * basic shapes
 */
struct TShape_Rect_ {
	TFXPQuantity fX;
	TFXPQuantity fY;
	TFXPQuantity fRX;
	TFXPQuantity fRY;
	TFXPQuantity fWidth;
	TFXPQuantity fHeight;
};
typedef struct TShape_Rect_ TShape_Rect;

struct TShape_Circle_ {
	TFXPQuantity fRadius;
	TFXPQuantity fCX;
	TFXPQuantity fCY;
};
typedef struct TShape_Circle_ TShape_Circle;

struct TShape_Ellipse_ {
	TFXPQuantity fRX;
	TFXPQuantity fRY;
	TFXPQuantity fCX;
	TFXPQuantity fCY;
};
typedef struct TShape_Ellipse_ TShape_Ellipse;

struct TShape_Line_ {
	TFXPQuantity fBeginX;
	TFXPQuantity fBeginY;
	TFXPQuantity fEndX;
	TFXPQuantity fEndY;
};
typedef struct TShape_Line_ TShape_Line;


void TShape_Rect_Clear(TShape_Rect* self);
void TShape_Rect_Set(TShape_Rect* self, TFXPQuantity *in_x, TFXPQuantity *in_y, TFXPQuantity *in_rx, TFXPQuantity *in_ry, TFXPQuantity *in_w, TFXPQuantity *in_h);
slim_bool TShape_Rect_Equals(TShape_Rect* self, TShape_Rect* other);
void TShape_Circle_Clear(TShape_Circle* self);
void TShape_Circle_Set(TShape_Circle* self, TFXPQuantity* in_cx, TFXPQuantity* in_cy, TFXPQuantity* in_r);
void TShape_Ellipse_Clear(TShape_Ellipse* self);
void TShape_Ellipse_Set(TShape_Ellipse* self, TFXPQuantity* in_cx, TFXPQuantity* in_cy, TFXPQuantity* in_rx, TFXPQuantity* in_ry);
void TShape_Line_Clear(TShape_Line* self);
void TShape_Line_Set(TShape_Line* self, TFXPQuantity* in_x1, TFXPQuantity* in_y1, TFXPQuantity* in_x2, TFXPQuantity* in_y2);

struct TRectInfo_ {
	TFXPQuantity fX;
	TFXPQuantity fY;
	TFXPQuantity fWidth;
	TFXPQuantity fHeight;
};
typedef struct TRectInfo_ TRectInfo;

void    TRectInfo_Clear(TRectInfo* self);
#define TRectInfo_Equals(self, other) (0 == slim_memcmp((self), (other), sizeof(TRectInfo)))

struct TTextPosition_ {
	TFXPCode fX;
	TFXPCode fY;
	TFXPCode fDX;
	TFXPCode fDY;
	TFXPCode fRotate;
};
typedef struct TTextPosition_ TTextPosition;

void      TTextPosition_Clear(TTextPosition* self);
slim_int  TTextPosition_SetDefaultIfNil(TTextPosition *self, TFXPCodeClass *in_code_cls);
slim_bool TTextPosition_Equals(TTextPosition* self, TFXPCodeClass* in_s_ccls, TTextPosition* in_other, TFXPCodeClass* in_o_ccls);
slim_int  TTextPosition_Assign(TTextPosition* self, TFXPCodeClass* in_s_ccls, TTextPosition* in_other, TFXPCodeClass* in_o_ccls);
slim_int  TTextPosition_Copy(TTextPosition* self, TFXPCodeClass* in_s_ccls, TTextPosition* in_other, TFXPCodeClass* in_o_ccls);
#define   TTextPosition_XAt(self, ccls, i, val) FXPCode_ParamAt((ccls), &((self)->fX), 0, (i), (val))
#define   TTextPosition_YAt(self, ccls, i, val) FXPCode_ParamAt((ccls), &((self)->fY), 0, (i), (val))
#define   TTextPosition_DXAt(self, ccls, i, val) FXPCode_ParamAt((ccls), &((self)->fDX), 0, i, (val))
#define   TTextPosition_DYAt(self, ccls, i, val) FXPCode_ParamAt((ccls), &((self)->fDY), 0, (i), (val))
#define   TTextPosition_RotateAt(self, ccls, i, val) FXPCode_ParamAt((ccls), &((self)->fRotate), 0, (i), (val))
#define   TTextPosition_SetXAt(self, ccls, i, val) FXPCode_SetParamAt((ccls), &((self)->fX), 0, (i), (val))
#define   TTextPosition_SetYAt(self, ccls, i, val) FXPCode_SetParamAt((ccls), &((self)->fY), 0, (i), (val))

struct TPosition_ {
	TFXPQuantity fX;
	TFXPQuantity fY;
};
typedef struct TPosition_ TPosition;

struct TShape_Star_ {
       TFXPQuantity fCX;
       TFXPQuantity fCY;
       TFXPQuantity fOutRadius;
       TFXPQuantity fInRadius;
};
typedef struct TShape_Star_ TShape_Star;

void TShape_Star_Clear(TShape_Star *self);
void TShape_Star_Set(TShape_Star* self, TFXPQuantity* in_cx,TFXPQuantity* in_cy,TFXPQuantity* in_outr, TFXPQuantity* in_inr);

/*
 * TPreserveAspectRatio
 */
#define SLIM_SVG_PAR_DEFER (1<<0)
#define SLIM_SVG_PAR_SLICE (1<<1)

struct TPreserveAspectRatio_ {
	slim_int fFlag;
	slim_int fAlign;
};
typedef struct TPreserveAspectRatio_ TPreserveAspectRatio;

void TPreserveAspectRatio_Clear(TPreserveAspectRatio *self);
slim_bool TPreserveAspectRatio_IsNil(TPreserveAspectRatio *self);

/*
 * TViewportInfo 
 */
struct TViewportInfo_ {
	TRectInfo fPort;
	TFXPRect  fViewBox;
	TPreserveAspectRatio fPreserveAspectRatio;
};
typedef struct TViewportInfo_ TViewportInfo;

void  ViewportInfo_Transform(TFXPRect* in_resolved, TFXPRect* in_actual, TFXPTransform *out_tm);

void TViewportInfo_Clear(TViewportInfo *self);
void TViewportInfo_Compute(TViewportInfo *self, TFXPTuple* in_scale, TFXPRect* out_resolved, TFXPRect* out_actual);
void TViewportInfo_ComputeTransform(TViewportInfo *self, TFXPTuple* in_scale, TFXPTransform* out_tm);

enum {
	SLIM_SVG_PAINT_TYPE_NONE,
	SLIM_SVG_PAINT_TYPE_COLOR,
	SLIM_SVG_PAINT_TYPE_REF,
	SLIM_SVG_PAINT_TYPE_CONTEXT,
	SLIM_SVG_PAINT_TYPES
};

struct TPaintInfo_ {
	slim_int fType;
	union {
		slim_opaque uObject;
		TColor      uColor;
		slim_pix    uRef;
	} fVal;
};
typedef struct TPaintInfo_ TPaintInfo;

void TPaintInfo_SetNone(TPaintInfo* self);
void TPaintInfo_SetColor(TPaintInfo* self, TColor in_color);
void TPaintInfo_SetRef(TPaintInfo* self, slim_pix in_ref);
void TPaintInfo_SetContext(TPaintInfo* self);

enum {
	SLIM_SVG_UNIT_TYPE_USERSPACE,
	SLIM_SVG_UNIT_TYPE_BOUNDINGBOX,
	SLIM_SVG_UNIT_TYPES
};

enum {
	SLIM_SVG_GRADIENT_SPREAD_METHOD_PAD,
	SLIM_SVG_GRADIENT_SPREAD_METHOD_REPEAT,
	SLIM_SVG_GRADIENT_SPREAD_METHOD_REFLECT,
	SLIM_SVG_GRADIENT_SPREAD_METHODS
};

enum {
	SLIM_SVG_GRADIENT_TYPE_LINEAR,
	SLIM_SVG_GRADIENT_TYPE_RADIAL,
	SLIM_SVG_GRADIENT_TYPES
};

#define SLIM_SVG_GRADIENTINFO_INDEX_X1 (0)
#define SLIM_SVG_GRADIENTINFO_INDEX_X2 (1)
#define SLIM_SVG_GRADIENTINFO_INDEX_Y1 (2)
#define SLIM_SVG_GRADIENTINFO_INDEX_Y2 (3)

#define SLIM_SVG_GRADIENTINFO_INDEX_CX (0)
#define SLIM_SVG_GRADIENTINFO_INDEX_CY (1)
#define SLIM_SVG_GRADIENTINFO_INDEX_R  (2)
#define SLIM_SVG_GRADIENTINFO_INDEX_FX (3)
#define SLIM_SVG_GRADIENTINFO_INDEX_FY (4)

struct TGradientInfo_ {
	slim_int      fType;
	slim_int      fSpreadMethod;
	slim_int      fUnitType;
	TFXPTransform fTransform;
	TFXPQuantity  fVector[5];
};
typedef struct TGradientInfo_ TGradientInfo;

void    TGradientInfo_Clear(TGradientInfo *self, slim_int in_type);
#define TGradientInfo_Equals(self, other) (0 == slim_memcmp((self), (other), sizeof(TGradientInfo)))
/* code to value object */
slim_int slim_svg_set_rect_path(TShape_Rect* in_rect, TFXPCodeClass* in_cls, TFXPCode* in_target);
slim_int slim_svg_build_rect_path(TShape_Rect* in_rect, TFXPCodeBuilder* inout_builder);
slim_int slim_svg_set_line_path(TShape_Line* in_line, TFXPCodeClass* in_cls, TFXPCode* in_target);
slim_int slim_svg_build_line_path(TShape_Line* in_line, TFXPCodeBuilder* inout_builder);
slim_int slim_svg_set_circle_path(TShape_Circle* in_circle, TFXPCodeClass* in_cls, TFXPCode *in_target);
slim_int slim_svg_build_circle_path(TShape_Circle* in_circle, TFXPCodeBuilder* inout_builder);
slim_int slim_svg_set_ellipse_path(TShape_Ellipse* in_ellipse, TFXPCodeClass* in_cls, TFXPCode* in_target);
slim_int slim_svg_build_ellipse_path(TShape_Ellipse* in_ellipse, TFXPCodeBuilder* inout_builder);
slim_int slim_svg_build_fxprect_code(TFXPRect* in_rect, TFXPCodeBuilder* inout_builder);
slim_int slim_svg_set_star_path(TShape_Star* in_star, TFXPCodeClass* in_cls, TFXPCode* in_target);
slim_int slim_svg_build_star_path(TShape_Star* in_star, TFXPCodeBuilder* inout_builder);

/*
 *
 */
enum {
	SLIM_SVG_VALUE_TYPE_NONE = 0,
	SLIM_SVG_VALUE_TYPE_SYMBOL,
	SLIM_SVG_VALUE_TYPE_NUMBER,
	SLIM_SVG_VALUE_TYPE_COLOR,
	SLIM_SVG_VALUE_TYPE_QUANTITY,
	SLIM_SVG_VALUE_TYPE_REF,
	SLIM_SVG_VALUE_TYPE_PAINT,
	SLIM_SVG_VALUE_TYPE_OFFLEN,
	SLIM_SVG_VALUE_TYPE_POINTS,
	SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE, /* no interpolation */
	SLIM_SVG_VALUE_TYPE_PATH,
	SLIM_SVG_VALUE_TYPE_TRANSFORM,
	SLIM_SVG_VALUE_TYPE_RECT,
	SLIM_SVG_VALUE_TYPE_MOTION, /* special */
	SLIM_SVG_VALUE_TYPE_PAR,
	SLIM_SVG_VALUE_TYPES
};

union TSVGValue_ {
	slim_int     uID;
	slim_pix     uRef;
	slim_fxp     uNumber;
	TColor       uColor;
	TFXPQuantity uQuantity;
	TPaintInfo   uPaint;
	slim_offlen  uOfflen;
	TFXPCode     uPoints;
	TFXPCode     uTransform;
	TFXPCode     uPath;
	TFXPCode     uRect;
	TFXPCode     uMotion;
	TPreserveAspectRatio uPar;
};
typedef union TSVGValue_ TSVGValue;

slim_int TSVGValue_Initialize(TSVGValue* self, slim_int in_type);
slim_bool SVGValue_AdditionDefined(slim_int in_type);
void      SVGValue_Add(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1, TSVGValue* out_val);
void      SVGValue_Sub(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1, TSVGValue* out_val);
void      SVGValue_IMul(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_val, slim_int in_int, TSVGValue* out_val);
slim_int  SVGValue_Interpolate(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1, TSVGValue* out_val, slim_int in_numor, slim_int in_denom);
slim_bool SVGValue_Equals(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1);
slim_int  SVGValue_Set(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_src, TSVGValue* in_dest);
slim_bool slim_svg_value_type_interpolatable(slim_int in_type);

/*
 * font related objects
 */
struct TSVGFontInfo_ {
	slim_fxp    fHorizOriginX;
	slim_fxp    fHorizOriginY;
	slim_fxp    fHorizAdv;
	/* for vertical oriented text */
	slim_fxp    fVertOriginX;
	slim_fxp    fVertOriginY;
	slim_fxp    fVertAdv;
};
typedef struct TSVGFontInfo_ TSVGFontInfo;

#define TSVGFontInfo_Clear(self) slim_memset((self), 0, sizeof(TSVGFontInfo))
void    TSVGFontInfo_Set(TSVGFontInfo* self, slim_fxp in_hox, slim_fxp in_hoy, slim_fxp in_ha, slim_fxp in_vox, slim_fxp in_voy, slim_fxp in_va);

#define SLIM_SVG_FONT_SIZE_DEFAULT 12

struct TSVGFontFaceInfo_ {
	slim_offlen fFontFamily;
	slim_fxp    fFontSize;
	slim_fxp    fFontSizeAdjust;
	slim_byte   fFontStretch;
	slim_byte   fFontStyle;
	slim_byte   fFontVariant;
	slim_byte   fFontWeight;
	slim_fxp    fUnits; /* @units-per-em */
};
typedef struct TSVGFontFaceInfo_ TSVGFontFaceInfo;

#define TSVGFontFaceInfo_Clear(self) slim_memset((self), 0, sizeof(TSVGFontFaceInfo))
void    TSVGFontFaceInfo_Set(TSVGFontFaceInfo* self, slim_offlen* in_family, slim_fxp in_size, slim_fxp in_adjust, slim_byte in_stretch, slim_byte in_style, slim_byte in_variant, slim_byte in_weight, slim_fxp in_units);


struct TSVGFontGlyphInfo_ {
	slim_offlen fName;   /* @glyph-name */
	slim_offlen fString; /* @unicode    */
	slim_fxp    fHorizAdv;
	/* for vertical oriented text */
	slim_fxp    fVertOriginX;
	slim_fxp    fVertOriginY;
	slim_fxp    fVertAdv;
};
typedef struct TSVGFontGlyphInfo_ TSVGFontGlyphInfo;

#define TSVGFontGlyphInfo_Clear(self) slim_memset((self), 0, sizeof(TSVGFontGlyphInfo))
void    TSVGFontGlyphInfo_Set(TSVGFontGlyphInfo* self, slim_offlen* in_name, slim_offlen* in_str, slim_fxp in_ha, slim_fxp in_vox, slim_fxp in_voy, slim_fxp in_va);

struct TSVGFontKernInfo_ {
	slim_offlen fU1;	/* @u1 */
	slim_offlen fU2;	/* @u2 */
	slim_offlen fG1;	/* @g1 */
	slim_offlen fG2;	/* @g2 */
	slim_fxp    fKern;	/* @k */
	slim_pix    fG1GlyphRefList;	/* list of reference information of glyph corresponding to g1 */
	slim_pix    fG2GlyphRefList;	/* list of reference information of glyph corresponding to g2 */
};
typedef struct TSVGFontKernInfo_ TSVGFontKernInfo;

#define TSVGFontKernInfo_Clear(self) slim_memset((self), 0, sizeof(TSVGFontKernInfo))
void    TSVGFontKernInfo_SetAttr(TSVGFontKernInfo* self, slim_offlen* in_u1, slim_offlen* in_u2, slim_offlen* in_g1, slim_offlen* in_g2, slim_fxp in_kern);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/* SLIM_WWW_SVG_TYPES_H_PRIVATE */

