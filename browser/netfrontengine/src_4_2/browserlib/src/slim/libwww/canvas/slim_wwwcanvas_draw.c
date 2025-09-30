/*
	slim_wwwcanvas_draw.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/canvas.h>

#ifdef SLIM_CONFIG_USE_CANVAS

#define TEAGLEDraw_SetFillRasterizeType(self, type) ((self)->fPaintSpecFill.uBase.fRasterizeType = (type))
#define TEAGLEDraw_FillRasterizeType(self) ((self)->fPaintSpecFill.uBase.fRasterizeType) 

SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_fxp_360 = { 92160 };
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
/*SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_fxp_180 = { 46080 };*/
#else
SLIM_PRIVATE SLIM_ROM slim_fxp cSlim_fxp_180 = { 46080 };
#endif

static void
iTWWWCanvas_ApplyFillStyle(iTWWWCanvas *iself)
{
	iTCanvasGradient *igrad;
	TGradientStop *stops;
	slim_double global_opacity;
	slim_fxp_h global_opacity_h, fill_opacity_h;
	slim_int fill_opacity = SLIM_EAGLE_OPACITY_OPAQUE;
	slim_int len;

	switch (iself->fCtx.fFillType) {
	case SLIM_WWWCANVAS_STYLE_COLOR:
		TEAGLEDraw_SetPaint_Solid(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL, iself->fCtx.uFillSpec.fColor);
		fill_opacity = SLIM_COLOR_PEEK_OPAQUE(iself->fCtx.uFillSpec.fColor);
		break;
	case SLIM_WWWCANVAS_STYLE_GRADIENT:
		igrad = TCanvasGradient_Lock(iself->fCtx.uFillSpec.fGrad);
		stops = TGradientStopArray_Lock(&igrad->fStopArray); /* will be unlocked at iTWWWCanvas_TidyFillStyle() */
		len = TGradientStopArray_Length(&igrad->fStopArray);
		switch (igrad->fType) {
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			if (len >= 1 && !TFXPTuple_Equals(&igrad->u.LGrad.fDir, &cSlim_fxp_tuple_zero)) {
				TEAGLEDraw_SetPaint_LGrad(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL, SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD,
					stops, len, &igrad->u.LGrad.fOrigin, &igrad->u.LGrad.fDir, &iself->fCtx.fTransform);
			} else {
				TEAGLEDraw_SetPaint_None(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL);
			}
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			/* Ugh!: check x0 == x1 && y0 == y1 && r0 == r1 */
			if (len >= 1) {
				TEAGLEDraw_SetPaint_RGrad(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL, SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD,
					stops, len, &igrad->u.RGrad.fOrigin, igrad->u.RGrad.fRadius, &igrad->u.RGrad.fFocal, &iself->fCtx.fTransform, igrad->u.RGrad.fColorNum);
			} else {
				TEAGLEDraw_SetPaint_None(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL);
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		} 
		TCanvasGradient_Unlock(iself->fCtx.uFillSpec.fGrad);
		break;
	case SLIM_WWWCANVAS_STYLE_PATTERN:
		/* TODO: implement */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
#ifdef STB_PATCHES_230
    SLIM_PEEK_DOUBLE(global_opacity, iself->fCtx.fGlobalOpacity);
#else
	global_opacity = iself->fCtx.fGlobalOpacity;
#endif
	SLIM_FXP_H_SET_DOUBLE(global_opacity_h, global_opacity);
	SLIM_FXP_H_IMUL(fill_opacity_h, global_opacity_h, fill_opacity);
	fill_opacity = SLIM_FXP_H_INT(fill_opacity_h);
	TEAGLEDraw_SetFillOpacity(&iself->fCtx.fDraw, fill_opacity);
}

static void
iTWWWCanvas_TidyFillStyle(iTWWWCanvas *iself)
{
	iTCanvasGradient *igrad;

	if (iself->fCtx.fFillType == SLIM_WWWCANVAS_STYLE_GRADIENT) {
		igrad = TCanvasGradient_Locate(iself->fCtx.uFillSpec.fGrad);
		TGradientStopArray_Unlock(&igrad->fStopArray);
		TCanvasGradient_Unlocate(iself->fCtx.uFillSpec.fGrad);
	}
}

static void
iTWWWCanvas_ApplyStrokeStyle(iTWWWCanvas *iself)
{
	iTCanvasGradient *igrad;
	TGradientStop *stops;
	slim_double global_opacity;
	slim_fxp_h global_opacity_h, strk_opacity_h;
	slim_int strk_opacity = SLIM_EAGLE_OPACITY_OPAQUE;
	slim_int len;

	switch (iself->fCtx.fStrkType) {
	case SLIM_WWWCANVAS_STYLE_COLOR:
		TEAGLEDraw_SetPaint_Solid(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK, iself->fCtx.uStrkSpec.fColor);
		strk_opacity = SLIM_COLOR_PEEK_OPAQUE(iself->fCtx.uStrkSpec.fColor);
		break;
	case SLIM_WWWCANVAS_STYLE_GRADIENT:
		igrad = TCanvasGradient_Lock(iself->fCtx.uStrkSpec.fGrad);
		stops = TGradientStopArray_Lock(&igrad->fStopArray); /* will be unlocked at iTWWWCanvas_TidyStrokeStyle() */
		len = TGradientStopArray_Length(&igrad->fStopArray);
		switch (igrad->fType) {
		case SLIM_DRAW_PAINT_TYPE_LGRAD:
			if (len >= 1 && !TFXPTuple_Equals(&igrad->u.LGrad.fDir, &cSlim_fxp_tuple_zero)) {
				TEAGLEDraw_SetPaint_LGrad(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK, SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD,
					stops, len, &igrad->u.LGrad.fOrigin, &igrad->u.LGrad.fDir, &iself->fCtx.fTransform);
			} else {
				TEAGLEDraw_SetPaint_None(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK);
			}
			break;
		case SLIM_DRAW_PAINT_TYPE_RGRAD:
			/* Ugh!: check x0 == x1 && y0 == y1 && r0 == r1 */
			if (len >= 1) {
				TEAGLEDraw_SetPaint_RGrad(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK, SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD,
					stops, len, &igrad->u.RGrad.fOrigin, igrad->u.RGrad.fRadius, &igrad->u.RGrad.fFocal, &iself->fCtx.fTransform, igrad->u.RGrad.fColorNum);
			} else {
				TEAGLEDraw_SetPaint_None(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK);
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		} 
		TCanvasGradient_Unlock(iself->fCtx.uStrkSpec.fGrad);
		break;
	case SLIM_WWWCANVAS_STYLE_PATTERN:
		/* TODO: implement */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
#ifdef STB_PATCHES_230
    SLIM_PEEK_DOUBLE(global_opacity, iself->fCtx.fGlobalOpacity);
#else
	global_opacity = iself->fCtx.fGlobalOpacity;
#endif
	SLIM_FXP_H_SET_DOUBLE(global_opacity_h, global_opacity);
	SLIM_FXP_H_IMUL(strk_opacity_h, global_opacity_h, strk_opacity);
	strk_opacity = SLIM_FXP_H_INT(strk_opacity_h);
	TEAGLEDraw_SetStrkOpacity(&iself->fCtx.fDraw, strk_opacity);
}

static void
iTWWWCanvas_TidyStrokeStyle(iTWWWCanvas *iself)
{
	iTCanvasGradient *igrad;

	if (iself->fCtx.fStrkType == SLIM_WWWCANVAS_STYLE_GRADIENT) {
		igrad = TCanvasGradient_Locate(iself->fCtx.uStrkSpec.fGrad);
		TGradientStopArray_Unlock(&igrad->fStopArray);
		TCanvasGradient_Unlocate(iself->fCtx.uStrkSpec.fGrad);
	}
}

static slim_int
iTWWWCanvas_DrawPath(iTWWWCanvas *iself, TFXPCodeClass* in_ccls, TFXPCode* in_code)
{
	TRect dirty, bound;
	slim_int err;

	TPixelMapView_LockPixelMapWhole(&iself->fPixelMapView, &iself->fPixelMap);
	err = TEAGLEDraw_DrawPath(&iself->fCtx.fDraw, in_ccls, in_code, &iself->fPixelMapView, 1, &dirty);
	TPixelMapView_UnlockPixelMap(&iself->fPixelMapView, &iself->fPixelMap);
	if (err == SLIM_E_OK) {
		TRect_SetRect(&bound, &iself->fBoundRect);
		TRect_Offset(&bound, -iself->fPane->fPageLayout.fDisplayLeft, -iself->fPane->fPageLayout.fDisplayTop);
		TRect_Resize(&dirty, iself->fPixelMap.fWidth, iself->fPixelMap.fHeight, bound.fWidth, bound.fHeight);
		TRect_Offset(&dirty, bound.fX, bound.fY);
		if (TRect_IntersectRect(&bound, &dirty, &dirty)) {
			TBrowserPane_AWSInvalRect(iself->fPane, &dirty);
		}
	} else if (err != SLIM_E_NOMEM) {
		err = SLIM_E_GENERIC;
	}
	return err;
}

static slim_int
iTWWWCanvas_DrawRect(iTWWWCanvas *iself, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height)
{
	TFXPCodeClass ccls;
	TFXPCode code;
	TFXPCodeBuilder builder;
	TFXPTuple t[4];
	slim_fxp left, top, width, height, right, bottom;
	slim_int i, err;

	if (!FXPCode_Initialize(&ccls)) {
		return SLIM_E_NOMEM;
	}
	SLIM_FXP_SET_DOUBLE(left, in_x);
	SLIM_FXP_SET_DOUBLE(top, in_y);
	SLIM_FXP_SET_DOUBLE(width, in_width);
	SLIM_FXP_SET_DOUBLE(height, in_height);
	SLIM_FXP_ADD(right, left, width);
	SLIM_FXP_ADD(bottom, top, height);
	TFXPTuple_Set(&t[0], left, top);
	TFXPTuple_Set(&t[1], right, top);
	TFXPTuple_Set(&t[2], right, bottom);
	TFXPTuple_Set(&t[3], left, bottom);
	TFXPCodeBuilder_Initialize(&builder, &ccls, &code);
	err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_M, 0);
	if (err != SLIM_E_OK) {
		goto error;
	}
	for (i = 0; i < 4; i++) {
		err = TFXPCodeBuilder_AppendTuple(&builder, &t[i]);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto error;
		}
	}
	err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_Z, 0);
	if (err != SLIM_E_OK) {
		goto error;
	}
	TFXPCodeBuilder_Finalize(&builder);
	err = iTWWWCanvas_DrawPath(iself, &ccls, &code);
	FXPCode_Finalize(&ccls);
	return err;

error:
	TFXPCodeBuilder_Finalize(&builder);
	FXPCode_Finalize(&ccls);
	return err;
}

slim_int
TWWWCanvas_ClearRect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height)
{
	iTWWWCanvas *iself;
	TEAGLEDraw *draw;
	slim_int rasterize_type;
	slim_int err;

	if (in_width == SLIM_WWWCANVAS_DOUBLE(0) || in_height == SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_OK;
	}
	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	TEAGLEDraw_SetFillOpacity(draw, SLIM_EAGLE_OPACITY_OPAQUE);
	TEAGLEDraw_SetPaint_Solid(draw, SLIM_DRAW_PAINT_TARGET_FILL, SLIM_COLOR_TRANSPARENT);
	TEAGLEDraw_SetPaint_None(draw, SLIM_DRAW_PAINT_TARGET_STRK);
	rasterize_type = TEAGLEDraw_FillRasterizeType(draw);
	TEAGLEDraw_SetFillRasterizeType(draw, SLIM_DRAW_RASTERIZE_TYPE_SIMPLE);
	err = iTWWWCanvas_DrawRect(iself, in_x, in_y, in_width, in_height);
	TEAGLEDraw_SetFillRasterizeType(draw, rasterize_type);
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_FillRect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height)
{
	iTWWWCanvas *iself;
	TEAGLEDraw *draw;
	slim_int err;

	if (in_width == SLIM_WWWCANVAS_DOUBLE(0) || in_height == SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_OK;
	}
	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	TEAGLEDraw_SetPaint_None(draw, SLIM_DRAW_PAINT_TARGET_STRK);
	iTWWWCanvas_ApplyFillStyle(iself);
	err = iTWWWCanvas_DrawRect(iself, in_x, in_y, in_width, in_height);
	iTWWWCanvas_TidyFillStyle(iself);
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_StrokeRect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height)
{
	iTWWWCanvas *iself;
	TEAGLEDraw *draw;
	slim_int err;

	if (in_width == SLIM_WWWCANVAS_DOUBLE(0) && in_height == SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_OK;
	}
	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	TEAGLEDraw_SetPaint_None(draw, SLIM_DRAW_PAINT_TARGET_FILL);
	iTWWWCanvas_ApplyStrokeStyle(iself);
	err = iTWWWCanvas_DrawRect(iself, in_x, in_y, in_width, in_height);
	iTWWWCanvas_TidyStrokeStyle(iself);
	TWWWCanvas_Unlock(self);
	return err;
}

void
TWWWCanvas_BeginPath(TWWWCanvas self)
{
	iTWWWCanvas *iself;

	iself = TWWWCanvas_Lock(self);
	TFXPCodeBuilder_Finalize(&iself->fCodeBuilder);
	FXPCode_Clear(iself->fCodeClass);
	TFXPCodeBuilder_Initialize(&iself->fCodeBuilder, iself->fCodeClass, iself->fCode);
	TWWWCanvas_Unlock(self);
}

slim_int
TWWWCanvas_ClosePath(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_int err = SLIM_E_NOTFOUND;

	iself = TWWWCanvas_Lock(self);
	if (!TFXPCodeBuilder_IsEmpty(&iself->fCodeBuilder)) {
		err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_Z, 0);
	}
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_MoveTo(TWWWCanvas self, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	slim_fxp x, y;
	slim_int err;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_M, 0);
	if (err != SLIM_E_OK) {
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y);
	SLIM_ASSERT(err != SLIM_E_INVAL);
exit:
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_LineTo(TWWWCanvas self, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	slim_fxp x, y;
	slim_int err;

	iself = TWWWCanvas_Lock(self);
	if (TFXPCodeBuilder_IsEmpty(&iself->fCodeBuilder)) {
		err = SLIM_E_NOTFOUND;
		goto exit;
	}
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_L, 0);
	if (err != SLIM_E_OK) {
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y);
	SLIM_ASSERT(err != SLIM_E_INVAL);
exit:
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_QuadraticCurveTo(TWWWCanvas self, slim_double in_cpx, slim_double in_cpy, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	slim_fxp cpx, cpy, x, y;
	slim_int err;

	iself = TWWWCanvas_Lock(self);
	if (TFXPCodeBuilder_IsEmpty(&iself->fCodeBuilder)) {
		err = SLIM_E_NOTFOUND;
		goto exit;
	}
	SLIM_FXP_SET_DOUBLE(cpx, in_cpx);
	SLIM_FXP_SET_DOUBLE(cpy, in_cpy);
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_Q, 0);
	if (err != SLIM_E_OK) {
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, cpx);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, cpy);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y);
	SLIM_ASSERT(err != SLIM_E_INVAL);
exit:
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_BezierCurveTo(TWWWCanvas self, slim_double in_cp1x, slim_double in_cp1y,
	slim_double in_cp2x, slim_double in_cp2y, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	slim_fxp cp1x, cp1y, cp2x, cp2y, x, y;
	slim_int err;

	iself = TWWWCanvas_Lock(self);
	if (TFXPCodeBuilder_IsEmpty(&iself->fCodeBuilder)) {
		err = SLIM_E_NOTFOUND;
		goto exit;
	}
	SLIM_FXP_SET_DOUBLE(cp1x, in_cp1x);
	SLIM_FXP_SET_DOUBLE(cp1y, in_cp1y);
	SLIM_FXP_SET_DOUBLE(cp2x, in_cp2x);
	SLIM_FXP_SET_DOUBLE(cp2y, in_cp2y);
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_C, 0);
	if (err != SLIM_E_OK) {
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, cp1x);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, cp1y);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, cp2x);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, cp2y);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y);
	SLIM_ASSERT(err != SLIM_E_INVAL);
exit:
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_Rect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height)
{
	iTWWWCanvas *iself;
	TFXPTuple t[4];
	slim_fxp left, top, width, height, right, bottom;
	slim_int i, err;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(left, in_x);
	SLIM_FXP_SET_DOUBLE(top, in_y);
	SLIM_FXP_SET_DOUBLE(width, in_width);
	SLIM_FXP_SET_DOUBLE(height, in_height);
	SLIM_FXP_ADD(right, left, width);
	SLIM_FXP_ADD(bottom, top, height);
	TFXPTuple_Set(&t[0], left, top);
	TFXPTuple_Set(&t[1], right, top);
	TFXPTuple_Set(&t[2], right, bottom);
	TFXPTuple_Set(&t[3], left, bottom);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_M, 0);
	if (err != SLIM_E_OK) {
		goto exit;
	}
	for (i = 0; i < 4; i++) {
		err = TFXPCodeBuilder_AppendTuple(&iself->fCodeBuilder, &t[i]);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
	}
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_Z, 0);
exit:
	TWWWCanvas_Unlock(self);
	return err;
}

static slim_int
iTWWWCanvas_Circle(iTWWWCanvas *iself, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r)
{
	slim_fxp x0, y0, x1, y1, x_axis_rotation, large_arc_flag, sweep_flag;
	slim_int err;

	SLIM_FXP_ADD(x0, in_x, in_r);
	SLIM_FXP_SET(y0, in_y);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_M, 0);
	if (err != SLIM_E_OK) {
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x0);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y0);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	SLIM_FXP_SET_INT(x_axis_rotation, 0);
	SLIM_FXP_SET_INT(large_arc_flag, 0);
	SLIM_FXP_SET_INT(sweep_flag, 1);
	SLIM_FXP_SET(x1, in_x);
	SLIM_FXP_ADD(y1, in_y, in_r);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_A, 0);
	if (err != SLIM_E_OK) {
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, in_r);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, in_r);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x_axis_rotation);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, large_arc_flag);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, sweep_flag);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x1);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y1);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	SLIM_FXP_SET_INT(large_arc_flag, 1);
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_A, 0);
	if (err != SLIM_E_OK) {
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, in_r);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, in_r);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x_axis_rotation);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, large_arc_flag);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, sweep_flag);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x0);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y0);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		return err;
	}
	err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_Z, 0);
	return err;
}

slim_int
TWWWCanvas_Arc(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_radius,
	slim_double in_start_angle, slim_double in_end_angle, slim_bool in_anticlockwize)
{
	iTWWWCanvas *iself;
	slim_fxp_h x_h, y_h, r_h, sin, cos;
	slim_fxp start_angle, end_angle, rotate, cx, cy, r, x, y, x0, y0;
	slim_int err;

	if (in_radius < SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(cx, in_x);
	SLIM_FXP_SET_DOUBLE(cy, in_y);
	SLIM_FXP_SET_DOUBLE(r, in_radius);
	SLIM_FXP_H_SET_DOUBLE(r_h, in_radius);
	SLIM_FXP_DRADIAN_TO_DEGREE(start_angle, in_start_angle);
	SLIM_FXP_DRADIAN_TO_DEGREE(end_angle, in_end_angle);
	slim_trig_sin_cos(start_angle, &sin, &cos);
	SLIM_FXP_H_MUL(x_h, r_h, cos);
	SLIM_FXP_H_MUL(y_h, r_h, sin);
	SLIM_FXP_SET_FXP_H(x0, x_h);
	SLIM_FXP_SET_FXP_H(y0, y_h);
	SLIM_FXP_ADD(x0, x0, cx);
	SLIM_FXP_ADD(y0, y0, cy);
	if (TFXPCodeBuilder_IsEmpty(&iself->fCodeBuilder)) {
		err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_M, 0);
	} else {
		err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_L, 0);
	}
	if (err != SLIM_E_OK) {
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x0);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y0);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err != SLIM_E_INVAL);
		goto exit;
	}
	slim_trig_sin_cos(end_angle, &sin, &cos);
	SLIM_FXP_H_MUL(x_h, r_h, cos);
	SLIM_FXP_H_MUL(y_h, r_h, sin);
	SLIM_FXP_SET_FXP_H(x, x_h);
	SLIM_FXP_SET_FXP_H(y, y_h);
	SLIM_FXP_ADD(x, x, cx);
	SLIM_FXP_ADD(y, y, cy);
	SLIM_FXP_SUB(rotate, end_angle, start_angle);
	if (SLIM_FXP_GT(rotate, cSlim_fxp_zero) && in_anticlockwize) {
		while (SLIM_FXP_GE(rotate, cSlim_fxp_360)) {
			SLIM_FXP_SUB(rotate, rotate, cSlim_fxp_360);
		}
		SLIM_FXP_SUB(rotate, cSlim_fxp_360, rotate);
	} else if (SLIM_FXP_LT(rotate, cSlim_fxp_zero) && !in_anticlockwize) {
		while (SLIM_FXP_LE(rotate, cSlim_fxp_zero)) {
			SLIM_FXP_ADD(rotate, rotate, cSlim_fxp_360);
		}
	}
	if (SLIM_FXP_ABS_LT(rotate, cSlim_fxp_360)) {
#if 0 /* not supported */
		slim_fxp x_axis_rotation, large_arc_flag, sweep_flag;
		SLIM_FXP_SET_INT(x_axis_rotation, 0);
		if (SLIM_FXP_ABS_LT(rotate, cSlim_fxp_180)) {
			SLIM_FXP_SET_INT(large_arc_flag, 0);
		} else {
			SLIM_FXP_SET_INT(large_arc_flag, 1);
		}
		SLIM_FXP_SET_INT(sweep_flag, in_anticlockwize ? 0 : 1);
		err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_A, 0);
		if (err != SLIM_E_OK) {
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, r);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, r);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x_axis_rotation);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, large_arc_flag);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, sweep_flag);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
#else
		err = SLIM_E_OK;
#endif
	} else {
		err = iTWWWCanvas_Circle(iself, cx, cy, r);
		if (err != SLIM_E_OK) {
			goto exit;
		}
		err = TFXPCodeBuilder_AppendItem(&iself->fCodeBuilder, SLIM_FXP_CODE_PATH_M, 0);
		if (err != SLIM_E_OK) {
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, x);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err != SLIM_E_INVAL);
			goto exit;
		}
		err = TFXPCodeBuilder_AppendParam(&iself->fCodeBuilder, y);
		SLIM_ASSERT(err != SLIM_E_INVAL);
	}
exit:
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_Fill(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	TEAGLEDraw *draw;
	slim_int err = SLIM_E_GENERIC;

	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	if (!TFXPCodeBuilder_HasError(&iself->fCodeBuilder)) {
		TFXPCodeBuilder_Flush(&iself->fCodeBuilder);
		TEAGLEDraw_SetPaint_None(draw, SLIM_DRAW_PAINT_TARGET_STRK);
		iTWWWCanvas_ApplyFillStyle(iself);
		err = iTWWWCanvas_DrawPath(iself, iself->fCodeClass, iself->fCode);
		iTWWWCanvas_TidyFillStyle(iself);
	}
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_Stroke(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	TEAGLEDraw *draw;
	slim_int err = SLIM_E_GENERIC;

	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	if (!TFXPCodeBuilder_HasError(&iself->fCodeBuilder)) {
		TFXPCodeBuilder_Flush(&iself->fCodeBuilder);
		TEAGLEDraw_SetPaint_None(draw, SLIM_DRAW_PAINT_TARGET_FILL);
		iTWWWCanvas_ApplyStrokeStyle(iself);
		err = iTWWWCanvas_DrawPath(iself, iself->fCodeClass, iself->fCode);
		iTWWWCanvas_TidyStrokeStyle(iself);
	}
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_DrawImage(TWWWCanvas self, TWWWPixelMap *in_src_pixmap,
	slim_double in_src_x, slim_double in_src_y, slim_double in_src_width, slim_double in_src_height, 
	slim_double in_dest_x, slim_double in_dest_y, slim_double in_dest_width, slim_double in_dest_height)
{
	iTWWWCanvas *iself;
	TRect whole_r, clip_r;
	TEAGLEDraw *draw;
	TFXPRect image_r;
	TWWWPixelMap tmp_pixmap;
	slim_double global_opacity;
	slim_fxp image_x, image_y, image_width, image_height, margin_x, margin_y;
	slim_fxp clip_x, clip_y, clip_width, clip_height;
	slim_fxp src_x, src_y, src_width, src_height;
	slim_fxp dest_x, dest_y, dest_width, dest_height;
	slim_fxp_h global_opacity_h, fill_opacity_h;
	slim_int fill_opacity, pixmap_type, pixmap_flag;
	slim_int err;

	if (in_src_pixmap == slim_nil) {
		return SLIM_E_NOTFOUND;
	}
	if (in_src_width == SLIM_WWWCANVAS_DOUBLE(0) || in_src_height == SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_INVAL;
	}
	if (in_dest_width == SLIM_WWWCANVAS_DOUBLE(0) || in_dest_height == SLIM_WWWCANVAS_DOUBLE(0)) {
		return SLIM_E_OK;
	}
	SLIM_FXP_SET_DOUBLE(src_x, in_src_x);
	SLIM_FXP_SET_DOUBLE(src_y, in_src_y);
	SLIM_FXP_SET_DOUBLE(src_width, in_src_width);
	SLIM_FXP_SET_DOUBLE(src_height, in_src_height);
	if (SLIM_FXP_GEZ(src_width)) {
		SLIM_FXP_SET(clip_x, src_x);
		SLIM_FXP_SET(clip_width, src_width);
	} else {
		SLIM_FXP_ADD(clip_x, src_x, src_width);
		SLIM_FXP_NEG(clip_width, src_width);
	}
	if (SLIM_FXP_GEZ(src_height)) {
		SLIM_FXP_SET(clip_y, src_y);
		SLIM_FXP_SET(clip_height, src_height);
	} else {
		SLIM_FXP_ADD(clip_y, src_y, src_height);
		SLIM_FXP_NEG(clip_height, src_height);
	}
	TRect_SetXYWH(&whole_r, 0, 0, in_src_pixmap->fWidth, in_src_pixmap->fHeight);
	TRect_EAGLE_SetXYWHFxp(&clip_r, clip_x, clip_y, clip_width, clip_height);
	if (!TRect_IsRectIn(&whole_r, &clip_r)) {
		return SLIM_E_INVAL;
	}

	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	SLIM_FXP_SET_DOUBLE(dest_x, in_dest_x);
	SLIM_FXP_SET_DOUBLE(dest_y, in_dest_y);
	SLIM_FXP_SET_DOUBLE(dest_width, in_dest_width);
	SLIM_FXP_SET_DOUBLE(dest_height, in_dest_height);
	SLIM_FXP_MULDIV_SAFE(margin_x, src_x, dest_width, src_width);
	SLIM_FXP_MULDIV_SAFE(margin_y, src_y, dest_height, src_height);
	SLIM_FXP_SUB(image_x, dest_x, margin_x);
	SLIM_FXP_SUB(image_y, dest_y, margin_y);
	SLIM_FXP_SET_INT(image_width, in_src_pixmap->fWidth);
	SLIM_FXP_SET_INT(image_height, in_src_pixmap->fHeight);
	SLIM_FXP_MULDIV_SAFE(image_width, image_width, dest_width, src_width);
	SLIM_FXP_MULDIV_SAFE(image_height, image_height, dest_height, src_height);
	TFXPRect_SetXYWH(&image_r, image_x, image_y, image_width, image_height);
#ifdef STB_PATCHES_230
    SLIM_PEEK_DOUBLE(global_opacity, iself->fCtx.fGlobalOpacity);
#else
	global_opacity = iself->fCtx.fGlobalOpacity;
#endif
	SLIM_FXP_H_SET_DOUBLE(global_opacity_h, global_opacity);
	SLIM_FXP_H_IMUL(fill_opacity_h, global_opacity_h, SLIM_EAGLE_OPACITY_OPAQUE);
	fill_opacity = SLIM_FXP_H_INT(fill_opacity_h);
	TEAGLEDraw_SetFillOpacity(draw, fill_opacity);
	TEAGLEDraw_SetPaint_None(draw, SLIM_DRAW_PAINT_TARGET_STRK);
	if (WWWPixelMap_EAGLE_IsTypeCompatible(iself->fPixelMap.fPixelMapType, in_src_pixmap->fPixelMapType)) {
	TEAGLEDraw_SetPaint_Image(draw, SLIM_DRAW_PAINT_TARGET_FILL, in_src_pixmap, &iself->fCtx.fTransform, &image_r);
	err = iTWWWCanvas_DrawRect(iself, in_dest_x, in_dest_y, in_dest_width, in_dest_height);
	} else {
		pixmap_type = WWWPixelMap_EAGLE_ImageType(iself->fPixelMap.fPixelMapType);
		pixmap_flag = in_src_pixmap->fPixelMapFlag;
		in_src_pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
		if (TWWWPixelMap_InitializePixelMap(&tmp_pixmap, pixmap_type, in_src_pixmap->fWidth, in_src_pixmap->fHeight, in_src_pixmap)) {
			TEAGLEDraw_SetPaint_Image(draw, SLIM_DRAW_PAINT_TARGET_FILL, &tmp_pixmap, &iself->fCtx.fTransform, &image_r);
			err = iTWWWCanvas_DrawRect(iself, in_dest_x, in_dest_y, in_dest_width, in_dest_height);
			TWWWPixelMap_Finalize(&tmp_pixmap);
		} else {
			err = SLIM_E_NOMEM;
		}
		in_src_pixmap->fPixelMapFlag = pixmap_flag;
	}
	TWWWCanvas_Unlock(self);
	return err;
}

slim_int
TWWWCanvas_DrawImageByCanvas(TWWWCanvas self, TWWWCanvas in_src_canvas,
	slim_double in_src_x, slim_double in_src_y, slim_double in_src_width, slim_double in_src_height, 
	slim_double in_dest_x, slim_double in_dest_y, slim_double in_dest_width, slim_double in_dest_height)
{
	iTWWWCanvas *icanvas;
	slim_int err;

	if (in_src_canvas == slim_nil) {
		return SLIM_E_INVAL;
	}
	icanvas = TWWWCanvas_Lock(in_src_canvas);
	err = TWWWCanvas_DrawImage(self, &icanvas->fPixelMap, in_src_x, in_src_y, in_src_width, in_src_height,
		in_dest_x, in_dest_y, in_dest_width, in_dest_height);
	TWWWCanvas_Unlock(in_src_canvas);
	return err;
}

/* text */
slim_int
TWWWCanvas_FillText(TWWWCanvas self, slim_char *in_text, slim_int in_char_set,slim_double in_x, slim_double in_y, slim_double in_max_width)
{
	iTWWWCanvas *iself;
	TEAGLEDraw *draw;
	slim_int err;
	TAWSDrawContext text_draw_context;

	slim_fxp x, y;
	TRect dirty_r;
	
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);

	iself = TWWWCanvas_Lock(self);
	draw = &iself->fCtx.fDraw;
	text_draw_context = TBrowserPane_AWSGetDrawContext(iself->fPane, &iself->fPane->fPageLayout.fDrawRect);
	TPixelMapView_LockPixelMapWhole(&iself->fPixelMapView, &iself->fPixelMap);
	err = TEAGLEDraw_DrawText(draw, (TEAGLETextDrawContext)iself->fPane, in_char_set, x, y, cSlim_fxp_zero, 
		in_text, slim_strlen(in_text), &iself->fPixelMapView, 1, &dirty_r);
	TPixelMapView_UnlockPixelMap(&iself->fPixelMapView, &iself->fPixelMap);
	TBrowserPane_AWSReleaseDrawContext(iself->fPane, text_draw_context);
	TWWWCanvas_Unlock(self);
	return err;
}

#endif /* SLIM_CONFIG_USE_CANVAS */
