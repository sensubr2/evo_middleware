/*
	slim_wwwcanvas_style.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/www/canvas.h>
#include <slim/private/token/cnvslc.h>
#include <slim/private/token/cnvslj.h>

#ifdef SLIM_CONFIG_USE_CANVAS

static slim_bool
TGradientStopArray_InsertNth(TGradientStopArray *self, slim_int in_n, TGradientStop *in_stop)
{
	TGradientStop *stops;
	slim_int len;

	len = TGradientStopArray_Length(self);
	if (!TGradientStopArray_SetLength(self, len + 1)) {
		return slim_false;
	}
	stops = TGradientStopArray_Lock(self);
	slim_memmove(&stops[in_n+1], &stops[in_n], sizeof(TGradientStop) * (len - in_n));
	slim_memcpy(&stops[in_n], in_stop, sizeof(TGradientStop));
	TGradientStopArray_Unlock(self);
	return slim_true;
}

slim_int
CanvasGradient_NewLinear(slim_double in_x0, slim_double in_y0, slim_double in_x1, slim_double in_y1, TCanvasGradient *out_gradient)
{
	iTCanvasGradient *igrad;
	slim_fxp x0, y0, x1, y1, dx, dy;

	SLIM_ASSERT(out_gradient != slim_nil);

	*out_gradient = (TCanvasGradient)slim_handle_alloc(sizeof(iTCanvasGradient));
	if (*out_gradient == slim_nil) {
		return SLIM_E_NOMEM;
	}
	igrad = TCanvasGradient_Lock(*out_gradient);
	SLIM_FXP_SET_DOUBLE(x0, in_x0);
	SLIM_FXP_SET_DOUBLE(y0, in_y0);
	SLIM_FXP_SET_DOUBLE(x1, in_x1);
	SLIM_FXP_SET_DOUBLE(y1, in_y1);
	SLIM_FXP_SUB(dx, x1, x0);
	SLIM_FXP_SUB(dy, y1, y0);
	TFXPTuple_Set(&igrad->u.LGrad.fOrigin, x0, y0);
	TFXPTuple_Set(&igrad->u.LGrad.fDir, dx, dy);
	igrad->fType = SLIM_DRAW_PAINT_TYPE_LGRAD;
	TGradientStopArray_Initialize(&igrad->fStopArray);
	TCanvasGradient_Unlock(*out_gradient);
	return SLIM_E_OK;
}

slim_int
CanvasGradient_NewRadial(slim_double in_x0, slim_double in_y0, slim_double in_r0,
	slim_double in_x1, slim_double in_y1, slim_double in_r1, TCanvasGradient *out_gradient)
{
	iTCanvasGradient *igrad;
	slim_fxp x0, y0, r0, x1, y1, r1;

	SLIM_ASSERT(out_gradient != slim_nil);

	if (in_r0 < SLIM_WWWCANVAS_DOUBLE(0) || in_r1 < SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_INVAL;
	}
	*out_gradient = (TCanvasGradient)slim_handle_alloc(sizeof(iTCanvasGradient));
	if (*out_gradient == slim_nil) {
		return SLIM_E_NOMEM;
	}
	igrad = TCanvasGradient_Lock(*out_gradient);
	SLIM_FXP_SET_DOUBLE(x0, in_x0);
	SLIM_FXP_SET_DOUBLE(y0, in_y0);
	SLIM_FXP_SET_DOUBLE(r0, in_r0);
	SLIM_FXP_SET_DOUBLE(x1, in_x1);
	SLIM_FXP_SET_DOUBLE(y1, in_y1);
	SLIM_FXP_SET_DOUBLE(r1, in_r1);
	if (SLIM_FXP_LE(r0, r1)) {
		TFXPTuple_Set(&igrad->u.RGrad.fOrigin, x1, y1);
		/* Ugh!: fRadius must be greater or equal to 1.0 because of infinite loop in slim_eagle_compute_circle_ray_it() */
		SLIM_FXP_MAX(igrad->u.RGrad.fRadius, r1, cSlim_fxp_one);
		TFXPTuple_Set(&igrad->u.RGrad.fFocal, x0, y0);
		igrad->u.RGrad.fReverse = slim_false;
	} else {
		TFXPTuple_Set(&igrad->u.RGrad.fOrigin, x0, y0);
		/* Ugh!: fRadius must be greater or equal to 1.0 because of infinite loop in slim_eagle_compute_circle_ray_it() */
		SLIM_FXP_MAX(igrad->u.RGrad.fRadius, r0, cSlim_fxp_one);
		TFXPTuple_Set(&igrad->u.RGrad.fFocal, x1, y1);
		igrad->u.RGrad.fReverse = slim_true;
	}
	igrad->u.RGrad.fColorNum = 0;
	igrad->fType = SLIM_DRAW_PAINT_TYPE_RGRAD;
	TGradientStopArray_Initialize(&igrad->fStopArray);
	TCanvasGradient_Unlock(*out_gradient);
	return SLIM_E_OK;
}

void
TCanvasGradient_Delete(TCanvasGradient self)
{
	iTCanvasGradient *iself;

	iself = TCanvasGradient_Lock(self);
	TGradientStopArray_Finalize(&iself->fStopArray);
	TCanvasGradient_Unlock(self);
	slim_handle_free((slim_handle)self);
}

slim_int
TCanvasGradient_AddColorStop(TCanvasGradient self, slim_double in_offset, TColor in_color)
{
	iTCanvasGradient *iself;
	TGradientStop stop, *stops;
	slim_fxp_h offset, last_offset;
	slim_int i, len;
	slim_bool ok, same = slim_false;

	if (in_offset < SLIM_WWWCANVAS_DOUBLE(0) || in_offset > SLIM_WWWCANVAS_DOUBLE(1)) {
		return SLIM_E_INVAL;
	}
	iself = TCanvasGradient_Lock(self);
	SLIM_FXP_H_SET_DOUBLE(offset, in_offset);
	if (iself->fType == SLIM_DRAW_PAINT_TYPE_RGRAD && iself->u.RGrad.fReverse) {
		SLIM_FXP_H_SUB(offset, cSlim_fxp_h_one, offset);
	}
	SLIM_FXP_H_SET(stop.fOffset, offset);
	stop.fColor = in_color;
	len = TGradientStopArray_Length(&iself->fStopArray);
	if (iself->fType == SLIM_DRAW_PAINT_TYPE_RGRAD) {
		if (len == 0) {
			iself->u.RGrad.fColorNum++;
		} else {
			stops = TGradientStopArray_Locate(&iself->fStopArray);
			for (i = len; i > 0; i--) {
				if (in_color == stops[i - 1].fColor) {
					same = slim_true;
					break;
				}
			}
			TGradientStopArray_Unlocate(&iself->fStopArray);
			if (!same) {
				iself->u.RGrad.fColorNum++;
			}
		}
	}
	stops = TGradientStopArray_Locate(&iself->fStopArray);
	SLIM_FXP_H_SET(last_offset, stops[len-1].fOffset);
	TGradientStopArray_Unlocate(&iself->fStopArray);
	if (len == 0 || SLIM_FXP_H_GE(offset, last_offset)) {
		ok = TGradientStopArray_Append(&iself->fStopArray, &stop);
	} else {
		stops = TGradientStopArray_Locate(&iself->fStopArray);
		for (i = len - 1; i > 0; i--) {
			if (SLIM_FXP_H_GE(offset, stops[i-1].fOffset)) {
				break;
			}
		}
		TGradientStopArray_Unlocate(&iself->fStopArray);
		ok = TGradientStopArray_InsertNth(&iself->fStopArray, i, &stop);
	}
	TCanvasGradient_Unlock(self);
	if (!ok) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

slim_int
TWWWCanvas_SetGlobalAlpha(TWWWCanvas self, slim_double in_opacity)
{
	iTWWWCanvas *iself;

	if (in_opacity < SLIM_WWWCANVAS_DOUBLE(0) || in_opacity > SLIM_WWWCANVAS_DOUBLE(1)) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Locate(self);
#ifdef STB_PATCHES_230
    SLIM_POKE_DOUBLE(iself->fCtx.fGlobalOpacity, in_opacity);
#else
	iself->fCtx.fGlobalOpacity = in_opacity;
#endif
	TWWWCanvas_Unlocate(self);
	return SLIM_E_OK;
}

slim_double
TWWWCanvas_GlobalAlpha(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_double opacity;

	iself = TWWWCanvas_Locate(self);
#ifdef STB_PATCHES_230
    SLIM_PEEK_DOUBLE(opacity, iself->fCtx.fGlobalOpacity);
#else
	opacity = iself->fCtx.fGlobalOpacity;
#endif
	TWWWCanvas_Unlocate(self);
	return opacity;
}

void
TWWWCanvas_SetFillColor(TWWWCanvas self, TColor in_color)
{
	iTWWWCanvas *iself;

	iself = TWWWCanvas_Locate(self);
	iself->fCtx.fFillType = SLIM_WWWCANVAS_STYLE_COLOR;
	iself->fCtx.uFillSpec.fColor = in_color;
	TWWWCanvas_Unlocate(self);
}

TColor
TWWWCanvas_FillColor(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	TColor color;

	iself = TWWWCanvas_Locate(self);
	SLIM_ASSERT(iself->fCtx.fFillType == SLIM_WWWCANVAS_STYLE_COLOR);
	color = iself->fCtx.uFillSpec.fColor;
	TWWWCanvas_Unlocate(self);
	return color;
}

void
TWWWCanvas_SetFillGradient(TWWWCanvas self, TCanvasGradient in_grad)
{
	iTWWWCanvas *iself;

	SLIM_ASSERT(in_grad != slim_nil);

	iself = TWWWCanvas_Locate(self);
	iself->fCtx.fFillType = SLIM_WWWCANVAS_STYLE_GRADIENT;
	iself->fCtx.uFillSpec.fGrad = in_grad;
	TWWWCanvas_Unlocate(self);
}

TCanvasGradient
TWWWCanvas_FillGradient(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	TCanvasGradient grad;

	iself = TWWWCanvas_Locate(self);
	SLIM_ASSERT(iself->fCtx.fFillType == SLIM_WWWCANVAS_STYLE_GRADIENT);
	grad = iself->fCtx.uFillSpec.fGrad;
	TWWWCanvas_Unlocate(self);
	return grad;
}

slim_int
TWWWCanvas_FillStyleType(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_int type;

	iself = TWWWCanvas_Locate(self);
	type = iself->fCtx.fFillType;
	TWWWCanvas_Unlocate(self);
	return type;
}

void
TWWWCanvas_SetStrokeColor(TWWWCanvas self, TColor in_color)
{
	iTWWWCanvas *iself;

	iself = TWWWCanvas_Locate(self);
	iself->fCtx.fStrkType = SLIM_WWWCANVAS_STYLE_COLOR;
	iself->fCtx.uStrkSpec.fColor = in_color;
	TWWWCanvas_Unlocate(self);
}

TColor
TWWWCanvas_StrokeColor(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	TColor color;

	iself = TWWWCanvas_Locate(self);
	SLIM_ASSERT(iself->fCtx.fStrkType == SLIM_WWWCANVAS_STYLE_COLOR);
	color = iself->fCtx.uStrkSpec.fColor;
	TWWWCanvas_Unlocate(self);
	return color;
}

void
TWWWCanvas_SetStrokeGradient(TWWWCanvas self, TCanvasGradient in_grad)
{
	iTWWWCanvas *iself;

	SLIM_ASSERT(in_grad != slim_nil);

	iself = TWWWCanvas_Locate(self);
	iself->fCtx.fStrkType = SLIM_WWWCANVAS_STYLE_GRADIENT;
	iself->fCtx.uStrkSpec.fGrad = in_grad;
	TWWWCanvas_Unlocate(self);
}

TCanvasGradient
TWWWCanvas_StrokeGradient(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	TCanvasGradient grad;

	iself = TWWWCanvas_Locate(self);
	SLIM_ASSERT(iself->fCtx.fStrkType == SLIM_WWWCANVAS_STYLE_GRADIENT);
	grad = iself->fCtx.uStrkSpec.fGrad;
	TWWWCanvas_Unlocate(self);
	return grad;
}

slim_int
TWWWCanvas_StrokeStyleType(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_int type;

	iself = TWWWCanvas_Locate(self);
	type = iself->fCtx.fStrkType;
	TWWWCanvas_Unlocate(self);
	return type;
}

slim_int
TWWWCanvas_SetLineWidth(TWWWCanvas self, slim_double in_width)
{
	iTWWWCanvas *iself;
	slim_fxp width;

	if (in_width <= SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(width, in_width);
	TEAGLEDraw_SetLineWidth(&iself->fCtx.fDraw, width);
	TWWWCanvas_Unlock(self);
	return SLIM_E_OK;
}

slim_double
TWWWCanvas_LineWidth(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_double width;

	iself = TWWWCanvas_Locate(self);
	width = SLIM_FXP_DOUBLE(iself->fCtx.fDraw.fLineSpec.fWidth);
	TWWWCanvas_Unlocate(self);
	return width;
}

slim_int
TWWWCanvas_SetLineCap(TWWWCanvas self, slim_char *in_str, slim_int in_len)
{
	iTWWWCanvas *iself;
	TCanvasLineCapInfo *info;

	if (in_str == slim_nil) {
		return SLIM_E_INVAL;
	}
	info = CanvasLineCapInfo_CaseFindSS(in_str, in_len);
	if (info == slim_nil) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Lock(self);
	TEAGLEDraw_SetLineCap(&iself->fCtx.fDraw, info->fLineCap);
	TWWWCanvas_Unlock(self);
	return SLIM_E_OK;
}

slim_int
TWWWCanvas_LineCap(TWWWCanvas self, slim_char **out_str)
{
	iTWWWCanvas *iself;
	slim_int len;
	slim_int cap;

	SLIM_ASSERT(out_str != slim_nil);

	iself = TWWWCanvas_Locate(self);
	cap = iself->fCtx.fDraw.fLineSpec.fCap;
	TWWWCanvas_Unlocate(self);
	switch (cap) {
	case SLIM_EAGLE_STROKE_CAP_BUTT:
		*out_str = SLIM_TKNAM_CNVSLC_butt;
		len = SLIM_TKLEN_CNVSLC_butt;
		break;
	case SLIM_EAGLE_STROKE_CAP_SQUARE:
		*out_str = SLIM_TKNAM_CNVSLC_square;
		len = SLIM_TKLEN_CNVSLC_square;
		break;
	case SLIM_EAGLE_STROKE_CAP_ROUND:
		*out_str = SLIM_TKNAM_CNVSLC_round;
		len = SLIM_TKLEN_CNVSLC_round;
		break;
	default:
		SLIM_ASSERT(slim_false);
		len = 0;
		break;
	}
	return len;
}

slim_int
TWWWCanvas_SetLineJoin(TWWWCanvas self, slim_char *in_str, slim_int in_len)
{
	iTWWWCanvas *iself;
	TCanvasLineJoinInfo *info;

	if (in_str == slim_nil) {
		return SLIM_E_INVAL;
	}
	info = CanvasLineJoinInfo_CaseFindSS(in_str, in_len);
	if (info == slim_nil) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Lock(self);
	TEAGLEDraw_SetLineJoin(&iself->fCtx.fDraw, info->fLineJoin);
	TWWWCanvas_Unlock(self);
	return SLIM_E_OK;
}

slim_int
TWWWCanvas_LineJoin(TWWWCanvas self, slim_char **out_str)
{
	iTWWWCanvas *iself;
	slim_int len;
	slim_int join;

	SLIM_ASSERT(out_str != slim_nil);

	iself = TWWWCanvas_Locate(self);
	join = iself->fCtx.fDraw.fLineSpec.fJoin;
	TWWWCanvas_Unlocate(self);
	switch (join) {
	case SLIM_EAGLE_STROKE_JOIN_MITER:
		*out_str = SLIM_TKNAM_CNVSLJ_miter;
		len = SLIM_TKLEN_CNVSLJ_miter;
		break;
	case SLIM_EAGLE_STROKE_JOIN_BEVEL:
		*out_str = SLIM_TKNAM_CNVSLJ_bevel;
		len = SLIM_TKLEN_CNVSLJ_bevel;
		break;
	case SLIM_EAGLE_STROKE_JOIN_ROUND:
		*out_str = SLIM_TKNAM_CNVSLJ_round;
		len = SLIM_TKLEN_CNVSLJ_round;
		break;
	default:
		SLIM_ASSERT(slim_false);
		len = 0;
		break;
	}
	return len;
}

slim_int
TWWWCanvas_SetMiterLimit(TWWWCanvas self, slim_double in_limit)
{
	iTWWWCanvas *iself;
	slim_fxp limit;

	if (in_limit <= SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(limit, in_limit);
	TEAGLEDraw_SetLineMiterLimit(&iself->fCtx.fDraw, limit);
	TWWWCanvas_Unlock(self);
	return SLIM_E_OK;
}

slim_double
TWWWCanvas_MiterLimit(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_double limit;

	iself = TWWWCanvas_Locate(self);
	limit = SLIM_FXP_DOUBLE(iself->fCtx.fDraw.fLineSpec.fMiterLimit);
	TWWWCanvas_Unlocate(self);
	return limit;
}

#endif /* SLIM_CONFIG_USE_CANVAS */
