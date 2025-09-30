/*
	slim_svg_types.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/www/ml/svg/svgtypes.h>

#ifdef  SLIM_CONFIG_USE_SVG

void
TFXPQuantity_Set(TFXPQuantity* self, slim_fxp in_num, slim_int in_unit)
{
	self->fNum  = in_num;
	self->fUnit = in_unit;
}

void
TFXPQuantity_SetFrac(TFXPQuantity* self, slim_int in_numer, slim_int in_denom, slim_int in_unit)
{
	SLIM_FXP_SET_FRAC(self->fNum, in_numer, in_denom);
	self->fUnit = in_unit;
}

void
TFXPQuantity_SetInt(TFXPQuantity* self, slim_int in_n, slim_int in_unit)
{
	SLIM_FXP_SET_INT(self->fNum, in_n);
	self->fUnit = in_unit;
}

void
TFXPQuantity_SetNil(TFXPQuantity* self)
{
	SLIM_FXP_SET_INT(self->fNum, 0);
	self->fUnit = SLIM_FXP_Q_UNIT_NIL;
}

void
TFXPQuantity_Resolve(TFXPQuantity* self, slim_fxp* out_num)
{
	slim_int dpi = 90;
	slim_fxp f;

	/*
	 * 1 in = 72 pt
	 * 1 in = 2.54 cm
	 * 1 pc = 12 pt
	 */
	switch (self->fUnit) {
	case SLIM_FXP_Q_UNIT_PERCENT:
	    *out_num = self->fNum;
		break;
	case SLIM_FXP_Q_UNIT_PX:
	    *out_num = self->fNum;
		break;
	case SLIM_FXP_Q_UNIT_PT:
		SLIM_FXP_SET_FRAC(f, dpi, 72);
		SLIM_FXP_MUL(*out_num, self->fNum, f);
		break;
	case SLIM_FXP_Q_UNIT_PC:
		SLIM_FXP_SET_FRAC(f, dpi, 72 / 12);
		SLIM_FXP_MUL(*out_num, self->fNum, f);
		break;
	case SLIM_FXP_Q_UNIT_MM:
		SLIM_FXP_SET_FRAC(f, dpi, 254);
		SLIM_FXP_IMUL(f, f, 10);
		SLIM_FXP_MUL(*out_num, self->fNum, f);
		break;
	case SLIM_FXP_Q_UNIT_CM:
		SLIM_FXP_SET_FRAC(f, dpi, 254);
		SLIM_FXP_IMUL(f, f, 100);
		SLIM_FXP_MUL(*out_num, self->fNum, f);
		break;
	case SLIM_FXP_Q_UNIT_IN:
		SLIM_FXP_IMUL(*out_num, self->fNum, dpi);
		break;

	case SLIM_FXP_Q_UNIT_EM:
	case SLIM_FXP_Q_UNIT_EX:
		/* TODO: impl */

	default:
	    *out_num = self->fNum;
		break;
	}
}

void
TFXPQuantity_ResolveWithNorm(TFXPQuantity* self, slim_fxp in_norm, slim_fxp* out_num)
{
	slim_fxp p;
	switch (self->fUnit) {
	case SLIM_FXP_Q_UNIT_PERCENT:
		SLIM_FXP_IDIV(p, self->fNum, 100);
		SLIM_FXP_MUL(*out_num, in_norm, p);
		break;
	default:
		TFXPQuantity_Resolve(self, out_num);
		break;
	}
}

void
TFXPQuantity_Copy(TFXPQuantity *self, TFXPQuantity *in_other)
{
	TFXPQuantity_Set(self, in_other->fNum, in_other->fUnit);
}

slim_bool
TFXPQuantity_Equals(TFXPQuantity* self, TFXPQuantity* other)
{
	if (0 == slim_memcmp(self, other, sizeof(TFXPQuantity)))
		return slim_true;
	return slim_false;
}

void
TShape_Rect_Clear(TShape_Rect* self)
{
	TFXPQuantity_SetNil(&(self->fX));
	TFXPQuantity_SetNil(&(self->fY));
	TFXPQuantity_SetNil(&(self->fRX));
	TFXPQuantity_SetNil(&(self->fRY));
	TFXPQuantity_SetNil(&(self->fWidth));
	TFXPQuantity_SetNil(&(self->fHeight));
}

void
TShape_Rect_Set(TShape_Rect* self, TFXPQuantity* in_x, TFXPQuantity* in_y, TFXPQuantity* in_rx, TFXPQuantity* in_ry, TFXPQuantity* in_w, TFXPQuantity* in_h)
{
	self->fX = *in_x;
	self->fY = *in_y;
	self->fRX = *in_rx;
	self->fRY = *in_ry;
	self->fWidth = *in_w;
	self->fHeight = *in_h;
}

slim_bool
TShape_Rect_Equals(TShape_Rect* self, TShape_Rect* other)
{
	if (!TFXPQuantity_Equals(&self->fX, &other->fX))
		return slim_false;
	if (!TFXPQuantity_Equals(&self->fY, &other->fY))
		return slim_false;
	if (!TFXPQuantity_Equals(&self->fRX, &other->fRX))
		return slim_false;
	if (!TFXPQuantity_Equals(&self->fRY, &other->fRY))
		return slim_false;
	if (!TFXPQuantity_Equals(&self->fWidth, &other->fWidth))
		return slim_false;
	if (!TFXPQuantity_Equals(&self->fHeight, &other->fHeight))
		return slim_false;

	return slim_true;
}

void
TShape_Circle_Clear(TShape_Circle* self)
{
	TFXPQuantity_SetNil(&(self->fCX));
	TFXPQuantity_SetNil(&(self->fCY));
	TFXPQuantity_SetNil(&(self->fRadius));
}

void
TShape_Circle_Set(TShape_Circle* self, TFXPQuantity* in_cx, TFXPQuantity* in_cy, TFXPQuantity* in_r)
{
	self->fCX = *in_cx;
	self->fCY = *in_cy;
	self->fRadius = *in_r;
}

void
TShape_Ellipse_Clear(TShape_Ellipse* self)
{
	TFXPQuantity_SetNil(&(self->fCX));
	TFXPQuantity_SetNil(&(self->fCY));
	TFXPQuantity_SetNil(&(self->fRX));
	TFXPQuantity_SetNil(&(self->fRY));
}

void
TShape_Ellipse_Set(TShape_Ellipse* self, TFXPQuantity* in_cx, TFXPQuantity* in_cy, TFXPQuantity* in_rx, TFXPQuantity* in_ry)
{
	self->fCX = *in_cx;
	self->fCY = *in_cy;
	self->fRX = *in_rx;
	self->fRY = *in_ry;
}

void
TShape_Line_Clear(TShape_Line* self)
{
	TFXPQuantity_SetNil(&(self->fBeginX));
	TFXPQuantity_SetNil(&(self->fBeginY));
	TFXPQuantity_SetNil(&(self->fEndX));
	TFXPQuantity_SetNil(&(self->fEndY));
}

void
TShape_Line_Set(TShape_Line* self, TFXPQuantity* in_x1, TFXPQuantity* in_y1, TFXPQuantity* in_x2, TFXPQuantity* in_y2)
{
	self->fBeginX = *in_x1;
	self->fBeginY = *in_y1;
	self->fEndX = *in_x2;
	self->fEndY = *in_y2;
}

void
TShape_Star_Set(TShape_Star* self, TFXPQuantity* in_cx,TFXPQuantity* in_cy,TFXPQuantity* in_outr, TFXPQuantity* in_inr)
{
	self->fCX = *in_cx;
	self->fCY = *in_cy;
	self->fOutRadius = *in_outr;
	self->fInRadius = *in_inr;
}

void
TShape_Star_Clear(TShape_Star* self)
{
	TFXPQuantity_SetNil(&(self->fCX));
	TFXPQuantity_SetNil(&(self->fCY));
	TFXPQuantity_SetNil(&(self->fOutRadius));
	TFXPQuantity_SetNil(&(self->fInRadius));
}



/*
 * TPreserveAspectRatio
 */
void
TPreserveAspectRatio_Clear(TPreserveAspectRatio *self)
{
	self->fAlign = SLIM_SVG_PAR_ALIGN_NIL;
}

slim_bool
TPreserveAspectRatio_IsNil(TPreserveAspectRatio *self)
{
	return SLIM_SVG_PAR_ALIGN_NIL == self->fAlign;
}


void
TRectInfo_Clear(TRectInfo* self)
{
	TFXPQuantity_SetNil(&(self->fX));
	TFXPQuantity_SetNil(&(self->fY));
	TFXPQuantity_SetNil(&(self->fWidth));
	TFXPQuantity_SetNil(&(self->fHeight));
}

void
TTextPosition_Clear(TTextPosition* self)
{
	TFXPCode_SetEmpty(&(self->fX));
	TFXPCode_SetEmpty(&(self->fY));
	TFXPCode_SetEmpty(&(self->fDX));
	TFXPCode_SetEmpty(&(self->fDY));
	TFXPCode_SetEmpty(&(self->fRotate));
}

static slim_int
slim_svg_append_text_pos_zero(TFXPCodeClass* in_ccls, TFXPCode* out_code)
{
	slim_int err;
	TFXPCodeBuilder builder;
	
	err = SLIM_E_OK;
	TFXPCodeBuilder_Initialize(&builder, in_ccls, out_code);
	err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_ARRAY, 0);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	err = TFXPCodeBuilder_AppendParam(&builder, cSlim_fxp_zero);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

 finish:
	TFXPCodeBuilder_Finalize(&builder);
	return err;
}




slim_int
TTextPosition_SetDefaultIfNil(TTextPosition *self, TFXPCodeClass *in_code_cls)
{
	slim_int err;
	if (TFXPCode_IsEmpty(&(self->fX))) {
		err = slim_svg_append_text_pos_zero(in_code_cls, &(self->fX));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
	}

	if (TFXPCode_IsEmpty(&(self->fY))) {
		err = slim_svg_append_text_pos_zero(in_code_cls, &(self->fY));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
	}

	if (TFXPCode_IsEmpty(&(self->fDX))) {
		err = slim_svg_append_text_pos_zero(in_code_cls, &(self->fDX));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
	}

	if (TFXPCode_IsEmpty(&(self->fDY))) {
		err = slim_svg_append_text_pos_zero(in_code_cls, &(self->fDY));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
	}

	if (TFXPCode_IsEmpty(&(self->fRotate))) {
		err = slim_svg_append_text_pos_zero(in_code_cls, &(self->fRotate));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
	}
	return SLIM_E_OK;
}

slim_bool
TTextPosition_Equals(TTextPosition* self, TFXPCodeClass* in_s_ccls, TTextPosition* in_other, TFXPCodeClass* in_o_ccls)
{
	return (FXPCode_Equals(in_s_ccls, &(self->fX), in_o_ccls, &(in_other->fX), slim_true)   &&
			FXPCode_Equals(in_s_ccls, &(self->fY), in_o_ccls, &(in_other->fY), slim_true)   &&
			FXPCode_Equals(in_s_ccls, &(self->fDX), in_o_ccls, &(in_other->fDX), slim_true) &&
			FXPCode_Equals(in_s_ccls, &(self->fDY), in_o_ccls, &(in_other->fDY), slim_true) &&
			FXPCode_Equals(in_s_ccls, &(self->fRotate), in_o_ccls, &(in_other->fRotate), slim_true));
}

slim_int
TTextPosition_Assign(TTextPosition* self, TFXPCodeClass* in_s_ccls, TTextPosition* in_other, TFXPCodeClass* in_o_ccls)
{
	slim_int err;

	err = FXPCode_Assign(in_s_ccls, &(self->fX), in_o_ccls, &(in_other->fX));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Assign(in_s_ccls, &(self->fY), in_o_ccls, &(in_other->fY));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Assign(in_s_ccls, &(self->fDX), in_o_ccls, &(in_other->fDX));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Assign(in_s_ccls, &(self->fDY), in_o_ccls, &(in_other->fDY));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Assign(in_s_ccls, &(self->fRotate), in_o_ccls, &(in_other->fRotate));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_int
TTextPosition_Copy(TTextPosition* self, TFXPCodeClass* in_s_ccls, TTextPosition* in_other, TFXPCodeClass* in_o_ccls)
{
	slim_int err;

	err = FXPCode_Copy(in_s_ccls, &(self->fX), in_o_ccls, &(in_other->fX), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Copy(in_s_ccls, &(self->fY), in_o_ccls, &(in_other->fY), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Copy(in_s_ccls, &(self->fDX), in_o_ccls, &(in_other->fDX), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Copy(in_s_ccls, &(self->fDY), in_o_ccls, &(in_other->fDY), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = FXPCode_Copy(in_s_ccls, &(self->fRotate), in_o_ccls, &(in_other->fRotate), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

/*
 * TViewportInfo 
 */

void
TViewportInfo_Clear(TViewportInfo *self)
{
	TFXPQuantity_Set(&self->fPort.fX, cSlim_fxp_zero, SLIM_FXP_Q_UNIT_PX);
	TFXPQuantity_Set(&self->fPort.fY, cSlim_fxp_zero, SLIM_FXP_Q_UNIT_PX);
	TFXPQuantity_SetFrac(&self->fPort.fWidth, 100, 1, SLIM_FXP_Q_UNIT_PERCENT);
	TFXPQuantity_SetFrac(&self->fPort.fHeight, 100, 1, SLIM_FXP_Q_UNIT_PERCENT);
	TFXPRect_SetNil(&self->fViewBox);
	TPreserveAspectRatio_Clear(&self->fPreserveAspectRatio);
}

static void
TViewportInfo_Resolve(TViewportInfo *self, TFXPTuple *in_scale, TFXPRect* out_viewport)
{
	/* resolve */
	TFXPQuantity_ResolveWithNorm(&self->fPort.fX, in_scale->fX, &(out_viewport->fX));
	TFXPQuantity_ResolveWithNorm(&self->fPort.fY, in_scale->fY, &(out_viewport->fY));
	TFXPQuantity_ResolveWithNorm(&self->fPort.fWidth, in_scale->fX, &(out_viewport->fWidth));
	TFXPQuantity_ResolveWithNorm(&self->fPort.fHeight, in_scale->fY, &(out_viewport->fHeight));
}

static void
TViewportInfo_Actual(TViewportInfo *self, TFXPRect* in_resolved, TFXPRect* out_actual)
{
	TPreserveAspectRatio par;

	if (TPreserveAspectRatio_IsNil(&self->fPreserveAspectRatio)) {
		TPreserveAspectRatio_Clear(&par);
		par.fFlag = 0;
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMidYMid;
	} else {
		par = self->fPreserveAspectRatio;
	}

	if (SLIM_FXP_LE(in_resolved->fWidth, cSlim_fxp_zero)
		|| SLIM_FXP_LE(in_resolved->fHeight, cSlim_fxp_zero)
		|| (!TFXPRect_IsNil(&self->fViewBox)
			&& (SLIM_FXP_LE(self->fViewBox.fWidth, cSlim_fxp_zero)
				|| SLIM_FXP_LE(self->fViewBox.fHeight, cSlim_fxp_zero)))) {
		SLIM_FXP_SET(out_actual->fX, self->fViewBox.fX);
		SLIM_FXP_SET(out_actual->fY, self->fViewBox.fY);
		SLIM_FXP_SET(out_actual->fWidth, cSlim_fxp_zero);
		SLIM_FXP_SET(out_actual->fHeight, cSlim_fxp_zero);
	} else if (TFXPRect_IsNil(&self->fViewBox)) {
		SLIM_FXP_SET_INT(out_actual->fX, 0);
		SLIM_FXP_SET_INT(out_actual->fY, 0);
		out_actual->fWidth  = in_resolved->fWidth;
		out_actual->fHeight = in_resolved->fHeight;
	} else if (SLIM_SVG_PAR_ALIGN_none == par.fAlign) {
		*out_actual = self->fViewBox;
	} else {
		slim_fxp fx, fy, tx, ty, mx, my;

		switch (par.fAlign) {
		case SLIM_SVG_PAR_ALIGN_xMinYMin:
		case SLIM_SVG_PAR_ALIGN_xMinYMid:
		case SLIM_SVG_PAR_ALIGN_xMinYMax:
			SLIM_FXP_SET(mx, cSlim_fxp_zero);
			break;
		case SLIM_SVG_PAR_ALIGN_xMidYMin:
		case SLIM_SVG_PAR_ALIGN_xMidYMid:
		case SLIM_SVG_PAR_ALIGN_xMidYMax:
			SLIM_FXP_SET_FRAC(mx, 1, 2);
			break;
		case SLIM_SVG_PAR_ALIGN_xMaxYMin:
		case SLIM_SVG_PAR_ALIGN_xMaxYMid:
		case SLIM_SVG_PAR_ALIGN_xMaxYMax:
			SLIM_FXP_SET(mx, cSlim_fxp_one);
			break;
		default:
			SLIM_ASSERT(slim_false);
			SLIM_FXP_SET(mx, cSlim_fxp_zero);
			break;
		}
		switch (par.fAlign) {
		case SLIM_SVG_PAR_ALIGN_xMinYMin:
		case SLIM_SVG_PAR_ALIGN_xMidYMin:
		case SLIM_SVG_PAR_ALIGN_xMaxYMin:
			SLIM_FXP_SET(my, cSlim_fxp_zero);
			break;
		case SLIM_SVG_PAR_ALIGN_xMinYMid:
		case SLIM_SVG_PAR_ALIGN_xMidYMid:
		case SLIM_SVG_PAR_ALIGN_xMaxYMid:
			SLIM_FXP_SET_FRAC(my, 1, 2);
			break;
		case SLIM_SVG_PAR_ALIGN_xMinYMax:
		case SLIM_SVG_PAR_ALIGN_xMidYMax:
		case SLIM_SVG_PAR_ALIGN_xMaxYMax:
			SLIM_FXP_SET(my, cSlim_fxp_one);
			break;
		default:
			SLIM_ASSERT(slim_false);
			SLIM_FXP_SET(my, cSlim_fxp_zero);
			break;
		}

		/* compute size */
		SLIM_ASSERT(SLIM_FXP_GEZ(in_resolved->fWidth));
		SLIM_ASSERT(SLIM_FXP_GEZ(in_resolved->fHeight));
		SLIM_FXP_DIV(fx, self->fViewBox.fWidth,  in_resolved->fWidth);
		SLIM_FXP_DIV(fy, self->fViewBox.fHeight, in_resolved->fHeight);

		if ((par.fFlag & SLIM_SVG_PAR_SLICE) && !SLIM_FXP_GE(fx, fy)
			|| !(par.fFlag & SLIM_SVG_PAR_SLICE) && SLIM_FXP_GE(fx, fy)) {
			SLIM_FXP_SET(out_actual->fWidth,  self->fViewBox.fWidth);
			SLIM_FXP_MULDIV_SAFE(out_actual->fHeight, in_resolved->fHeight, self->fViewBox.fWidth, in_resolved->fWidth);
		} else {
			SLIM_FXP_MULDIV_SAFE(out_actual->fWidth,  in_resolved->fWidth,  self->fViewBox.fHeight, in_resolved->fHeight);
			SLIM_FXP_SET(out_actual->fHeight, self->fViewBox.fHeight);
		}

		/* compute position */
		SLIM_FXP_SUB(tx, self->fViewBox.fWidth,  out_actual->fWidth);
		SLIM_FXP_SUB(ty, self->fViewBox.fHeight, out_actual->fHeight);
		SLIM_FXP_MUL(tx, tx, mx);
		SLIM_FXP_MUL(ty, ty, my);
		SLIM_FXP_ADD(out_actual->fX, tx, self->fViewBox.fX);
		SLIM_FXP_ADD(out_actual->fY, ty, self->fViewBox.fY);
	}
}

void
TViewportInfo_Compute(TViewportInfo *self, TFXPTuple* in_scale, TFXPRect* out_resolved, TFXPRect* out_actual)
{
	TViewportInfo_Resolve(self, in_scale, out_resolved);
	TViewportInfo_Actual(self, out_resolved, out_actual);
}

void
ViewportInfo_Transform(TFXPRect* in_resolved, TFXPRect* in_actual, TFXPTransform *out_tm)
{
	TFXPTransform tm;
	slim_fxp fx, fy, tx, ty;

	/* translate */
	SLIM_FXP_NEG(tx, in_actual->fX);
	SLIM_FXP_NEG(ty, in_actual->fY);
	TFXPTransform_SetTranslate(out_tm, tx, ty);

	/* scale */
	if (SLIM_FXP_EQL(in_actual->fWidth, cSlim_fxp_zero))
		SLIM_FXP_SET(fx, cSlim_fxp_zero);
	else
		SLIM_FXP_DIV(fx, in_resolved->fWidth, in_actual->fWidth);

	if (SLIM_FXP_EQL(in_actual->fHeight, cSlim_fxp_zero))
		SLIM_FXP_SET(fy, cSlim_fxp_zero);
	else
		SLIM_FXP_DIV(fy, in_resolved->fHeight, in_actual->fHeight);

	TFXPTransform_SetScale(&tm, fx, fy);
	TFXPTransform_SetAccumulate(out_tm, &tm, out_tm);

	/* translate */
	TFXPTransform_SetTranslate(&tm, in_resolved->fX, in_resolved->fY);
	TFXPTransform_SetAccumulate(out_tm, &tm, out_tm);
}

void
TViewportInfo_ComputeTransform(TViewportInfo *self, TFXPTuple* in_scale, TFXPTransform* out_tm)
{
	TFXPRect resolved, actual;

	TViewportInfo_Compute(self, in_scale, &resolved, &actual);
	ViewportInfo_Transform(&resolved, &actual, out_tm);
}


/*
 * TPaintInfo
 */

void
TPaintInfo_SetNone(TPaintInfo* self)
{
	self->fType = SLIM_SVG_PAINT_TYPE_NONE;
	self->fVal.uObject = (slim_opaque)0;
}

void
TPaintInfo_SetColor(TPaintInfo* self, TColor in_color)
{
	self->fType = SLIM_SVG_PAINT_TYPE_COLOR;
	self->fVal.uColor = in_color;
}

void
TPaintInfo_SetRef(TPaintInfo* self, slim_pix in_ref)
{
	self->fType = SLIM_SVG_PAINT_TYPE_REF;
	self->fVal.uRef = in_ref;
}

void
TPaintInfo_SetContext(TPaintInfo* self)
{
	self->fType = SLIM_SVG_PAINT_TYPE_CONTEXT;
	self->fVal.uObject = (slim_opaque)0;
}

void
TGradientInfo_Clear(TGradientInfo *self, slim_int in_type)
{
	slim_memset(self, 0, sizeof(TGradientInfo));
	self->fType         = in_type;
	self->fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_PAD;
	self->fUnitType     = SLIM_SVG_UNIT_TYPE_BOUNDINGBOX;

	TFXPTransform_SetIdentity(&(self->fTransform));

	switch (self->fType) {
	case SLIM_SVG_GRADIENT_TYPE_LINEAR:
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X1]),   0, 1, SLIM_FXP_Q_UNIT_PERCENT);
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X2]), 100, 1, SLIM_FXP_Q_UNIT_PERCENT);
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y1]),   0, 1, SLIM_FXP_Q_UNIT_PERCENT);
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y2]),   0, 1, SLIM_FXP_Q_UNIT_PERCENT);
		break;
	case SLIM_SVG_GRADIENT_TYPE_RADIAL:
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CX]),  50, 1, SLIM_FXP_Q_UNIT_PERCENT);
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CY]),  50, 1, SLIM_FXP_Q_UNIT_PERCENT);
		TFXPQuantity_SetFrac(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_R ]),  50, 1, SLIM_FXP_Q_UNIT_PERCENT);
		/* fx and fy are coinside with cx and cy */
		TFXPQuantity_SetNil(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX]));
		TFXPQuantity_SetNil(&(self->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY]));
		break;
	}
}

static TColor
TColor_SVG_SafeAdd(TColor in_c0, TColor in_c1)
{
	slim_int a0, r0, g0, b0, a1, r1, g1, b1, a, r, g, b;

	a0 = SLIM_COLOR_PEEK_ALPHA(in_c0);	
	r0 = SLIM_COLOR_PEEK_RED(in_c0);
	g0 = SLIM_COLOR_PEEK_GREEN(in_c0);
	b0 = SLIM_COLOR_PEEK_BLUE(in_c0);
	a1 = SLIM_COLOR_PEEK_ALPHA(in_c1);	
	r1 = SLIM_COLOR_PEEK_RED(in_c1);
	g1 = SLIM_COLOR_PEEK_GREEN(in_c1);
	b1 = SLIM_COLOR_PEEK_BLUE(in_c1);
	
	a = SLIM_CLAMP(a0+a1, 0, 255);
	r = SLIM_CLAMP(r0+r1, 0, 255);
	g = SLIM_CLAMP(g0+g1, 0, 255);
	b = SLIM_CLAMP(b0+b1, 0, 255);

	return SLIM_COLOR_ARGB(a, r, g, b);
}

static TColor
TColor_SVG_SafeSub(TColor in_c0, TColor in_c1)
{
	slim_int a0, r0, g0, b0, a1, r1, g1, b1, a, r, g, b;

	a0 = SLIM_COLOR_PEEK_ALPHA(in_c0);	
	r0 = SLIM_COLOR_PEEK_RED(in_c0);
	g0 = SLIM_COLOR_PEEK_GREEN(in_c0);
	b0 = SLIM_COLOR_PEEK_BLUE(in_c0);
	a1 = SLIM_COLOR_PEEK_ALPHA(in_c1);	
	r1 = SLIM_COLOR_PEEK_RED(in_c1);
	g1 = SLIM_COLOR_PEEK_GREEN(in_c1);
	b1 = SLIM_COLOR_PEEK_BLUE(in_c1);
	
	a = SLIM_CLAMP(a0-a1, 0, 255);
	r = SLIM_CLAMP(r0-r1, 0, 255);
	g = SLIM_CLAMP(g0-g1, 0, 255);
	b = SLIM_CLAMP(b0-b1, 0, 255);

	return SLIM_COLOR_ARGB(a, r, g, b);
}

static TColor
TColor_SVG_SafeIMul(TColor in_c0, slim_int in_int)
{
	slim_int a0, r0, g0, b0, a, r, g, b;

	a0 = SLIM_COLOR_PEEK_ALPHA(in_c0);	
	r0 = SLIM_COLOR_PEEK_RED(in_c0);
	g0 = SLIM_COLOR_PEEK_GREEN(in_c0);
	b0 = SLIM_COLOR_PEEK_BLUE(in_c0);
	
	a = SLIM_CLAMP(a0 * in_int, 0, 255);
	r = SLIM_CLAMP(r0 * in_int, 0, 255);
	g = SLIM_CLAMP(g0 * in_int, 0, 255);
	b = SLIM_CLAMP(b0 * in_int, 0, 255);

	return SLIM_COLOR_ARGB(a, r, g, b);
}

static TColor
TColor_SVG_Interpolate(TColor in_c0, TColor in_c1, slim_int in_numor, slim_int in_denom)
{
	slim_int s, t;
	slim_int a0, r0, g0, b0, a1, r1, g1, b1, a, r, g, b;

	SLIM_ASSERT(in_denom);

	s = in_denom - in_numor;
	t = in_numor;

	a0 = SLIM_COLOR_PEEK_ALPHA(in_c0);	
	r0 = SLIM_COLOR_PEEK_RED(in_c0);
	g0 = SLIM_COLOR_PEEK_GREEN(in_c0);
	b0 = SLIM_COLOR_PEEK_BLUE(in_c0);
	a1 = SLIM_COLOR_PEEK_ALPHA(in_c1);	
	r1 = SLIM_COLOR_PEEK_RED(in_c1);
	g1 = SLIM_COLOR_PEEK_GREEN(in_c1);
	b1 = SLIM_COLOR_PEEK_BLUE(in_c1);
	
	a = SLIM_CLAMP((s*a0+t*a1)/in_denom, 0, 255);
	r = SLIM_CLAMP((s*r0+t*r1)/in_denom, 0, 255);
	g = SLIM_CLAMP((s*g0+t*g1)/in_denom, 0, 255);
	b = SLIM_CLAMP((s*b0+t*b1)/in_denom, 0, 255);

	return SLIM_COLOR_ARGB(a, r, g, b);
}

slim_int
TSVGValue_Initialize(TSVGValue* self, slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NONE:
		/* nothing to do */
		break;
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
		self->uID = 0;
		break;
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		self->uNumber = cSlim_fxp_zero;
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		self->uColor = SLIM_COLOR_BLACK; /* TODO: define default color */
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		self->uQuantity.fNum = cSlim_fxp_zero;
		self->uQuantity.fUnit = SLIM_FXP_Q_UNIT_NONE;
		break;
	case SLIM_SVG_VALUE_TYPE_REF:
		self->uRef = slim_pix_nil;
		break;
	case SLIM_SVG_VALUE_TYPE_PAINT:
		self->uPaint.fVal.uColor = SLIM_COLOR_BLACK; /* TODO: define default color */
		break;
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
		self->uOfflen.off = -1;
		self->uOfflen.len = -1;
		break;
	case SLIM_SVG_VALUE_TYPE_POINTS:
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
		TFXPCode_SetEmpty(&(self->uPoints));
		break;
	case SLIM_SVG_VALUE_TYPE_PATH:
		TFXPCode_SetEmpty(&(self->uPath));
		break;
	case SLIM_SVG_VALUE_TYPE_TRANSFORM:
		TFXPCode_SetEmpty(&(self->uTransform));
		self->uTransform.fItemRange.off = -1;
		self->uTransform.fItemRange.len = -1;
		break;
	case SLIM_SVG_VALUE_TYPE_RECT:
		TFXPCode_SetEmpty(&(self->uRect));
		break;
	case SLIM_SVG_VALUE_TYPE_MOTION:
		TFXPCode_SetEmpty(&(self->uMotion));
		break;
	case SLIM_SVG_VALUE_TYPE_PAR:
		TPreserveAspectRatio_Clear(&(self->uPar));
		break;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

slim_bool
SVGValue_AdditionDefined(slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NONE:
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
	case SLIM_SVG_VALUE_TYPE_REF:
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
	case SLIM_SVG_VALUE_TYPE_PAR:
		return slim_false;
	case SLIM_SVG_VALUE_TYPE_NUMBER:
	case SLIM_SVG_VALUE_TYPE_COLOR:
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
	case SLIM_SVG_VALUE_TYPE_PAINT:
		return slim_true;
	case SLIM_SVG_VALUE_TYPE_POINTS:
	case SLIM_SVG_VALUE_TYPE_PATH:
	case SLIM_SVG_VALUE_TYPE_RECT:
		return slim_true;
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
		return slim_false;
	case SLIM_SVG_VALUE_TYPE_MOTION:
		return slim_false; /* ? */
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

slim_bool
slim_svg_value_type_interpolatable(slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NUMBER:
	case SLIM_SVG_VALUE_TYPE_COLOR:
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
	case SLIM_SVG_VALUE_TYPE_PAINT:
	case SLIM_SVG_VALUE_TYPE_POINTS:
	case SLIM_SVG_VALUE_TYPE_PATH:
	case SLIM_SVG_VALUE_TYPE_RECT:
		return slim_true;
	case SLIM_SVG_VALUE_TYPE_NONE:
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
	case SLIM_SVG_VALUE_TYPE_REF:
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
	case SLIM_SVG_VALUE_TYPE_TRANSFORM: /* TODO: not used, should be delete */
	case SLIM_SVG_VALUE_TYPE_MOTION:    /* TODO: not used, should be delete */
	case SLIM_SVG_VALUE_TYPE_PAR:
		return slim_false;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

slim_int
TFXPCode_Interpolate(TFXPCodeClass* in_ccls, TFXPCode* in_v0, TFXPCode* in_v1, TFXPCode* out_val, slim_int in_numor, slim_int in_denom)
{
	slim_int err = SLIM_E_OK;
	slim_bool ok;
	TFXPCodeIterator iter0, iter1, iter_out;
	slim_fxp* p0, *p1, *p_out;
	slim_int len0, len1, len_out;
	slim_int type0, type1, type_out;

	SLIM_ASSERT(TFXPCode_IsValid(in_ccls, in_v0) && TFXPCode_IsValid(in_ccls, in_v1));

	TFXPCodeIterator_Initialize(&iter0, in_ccls, in_v0);
	TFXPCodeIterator_Initialize(&iter1, in_ccls, in_v1);
	TFXPCodeIterator_Initialize(&iter_out, in_ccls, out_val);

	while (TFXPCodeIterator_Next(&iter0)) {
		slim_int i;

		ok = TFXPCodeIterator_Next(&iter1);
		ok = ok & TFXPCodeIterator_Next(&iter_out);
		if (!ok) {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
			break;
		}

		type0 = TFXPCodeIterator_ItemType(&iter0);
		p0    = TFXPCodeIterator_Param(&iter0);
		len0  = TFXPCodeIterator_ParamLength(&iter0);

		type1 = TFXPCodeIterator_ItemType(&iter1);
		p1    = TFXPCodeIterator_Param(&iter1);
		len1  = TFXPCodeIterator_ParamLength(&iter1);

		type_out = TFXPCodeIterator_ItemType(&iter_out);
		p_out    = TFXPCodeIterator_Param(&iter_out);
		len_out  = TFXPCodeIterator_ParamLength(&iter_out);

		if ((type0 != type1) || (type1 != type_out)) {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
			break;
		}
		if ((len0 != len1) || (len1 != len_out)) {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
			break;
		}

		for (i = 0; i < len_out; i++) {
			TSVGValue sv0, sv1, sv2;
			sv0.uNumber = p0[i];
			sv1.uNumber = p1[i];
			sv2.uNumber = p_out[i];

			err = SVGValue_Interpolate(in_ccls, SLIM_SVG_VALUE_TYPE_NUMBER, &sv0, &sv1, &sv2, in_numor, in_denom);
			if (SLIM_E_OK != err) {
				break;
			}
			p_out[i] = sv2.uNumber;
		}
	}

	TFXPCodeIterator_Finalize(&iter0);
	TFXPCodeIterator_Finalize(&iter1);
	TFXPCodeIterator_Finalize(&iter_out);

	return err;
}

slim_int
TFXPCode_Add(TFXPCodeClass* in_ccls, TFXPCode* in_v0, TFXPCode* in_v1, TFXPCode* out_val)
{
	slim_int err;
	slim_bool ok;
	TFXPCodeIterator iter0, iter1, iter_out;
	slim_fxp* p0, *p1, *p_out;
	slim_int len0, len1, len_out;
	slim_int type0, type1, type_out;

	SLIM_ASSERT(TFXPCode_IsValid(in_ccls, in_v0) && TFXPCode_IsValid(in_ccls, in_v1));

	if (TFXPCode_IsEmpty(in_v0)) {
		*out_val = *in_v1;
		return SLIM_E_OK;
	}
	if (TFXPCode_IsEmpty(in_v1)) {
		*out_val = *in_v0;
		return SLIM_E_OK;
	}

	TFXPCodeIterator_Initialize(&iter0, in_ccls, in_v0);
	TFXPCodeIterator_Initialize(&iter1, in_ccls, in_v1);
	TFXPCodeIterator_Initialize(&iter_out, in_ccls, out_val);

	err = SLIM_E_OK;
	while (TFXPCodeIterator_Next(&iter_out)) {
		slim_int i;

		ok = TFXPCodeIterator_Next(&iter0);
		ok = ok & TFXPCodeIterator_Next(&iter1);
		if (!ok) {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
			break;
		}

		type0 = TFXPCodeIterator_ItemType(&iter0);
		p0    = TFXPCodeIterator_Param(&iter0);
		len0  = TFXPCodeIterator_ParamLength(&iter0);

		type1 = TFXPCodeIterator_ItemType(&iter1);
		p1    = TFXPCodeIterator_Param(&iter1);
		len1  = TFXPCodeIterator_ParamLength(&iter1);

		type_out = TFXPCodeIterator_ItemType(&iter_out);
		p_out    = TFXPCodeIterator_Param(&iter_out);
		len_out  = TFXPCodeIterator_ParamLength(&iter_out);

		if ((type0 != type1) || (type1 != type_out)) {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
			break;
		}
		if ((len0 != len1) || (len1 != len_out)) {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
			break;
		}

		for (i = 0; i < len_out; i++) {
			TSVGValue sv0, sv1, sv2;
			sv0.uNumber = p0[i];
			sv1.uNumber = p1[i];
			sv2.uNumber = p_out[i];

			SVGValue_Add(in_ccls, SLIM_SVG_VALUE_TYPE_NUMBER, &sv0, &sv1, &sv2);
			err = SLIM_E_OK;
			p_out[i] = sv2.uNumber;
		}
	}

	TFXPCodeIterator_Finalize(&iter0);
	TFXPCodeIterator_Finalize(&iter1);
	TFXPCodeIterator_Finalize(&iter_out);

	return err;
}

void
SVGValue_Add(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1, TSVGValue* out_val)
{

	SLIM_ASSERT(SVGValue_AdditionDefined(in_type));

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		SLIM_FXP_ADD(out_val->uNumber, in_v0->uNumber, in_v1->uNumber);
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		out_val->uColor = TColor_SVG_SafeAdd(in_v0->uColor, in_v1->uColor);
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		if (in_v0->uQuantity.fUnit == in_v1->uQuantity.fUnit) {
			SLIM_FXP_ADD(out_val->uQuantity.fNum, in_v0->uQuantity.fNum, in_v1->uQuantity.fNum);
		} else {
			*out_val = *in_v0; /* no reason to do this... */
		}
		out_val->uQuantity.fUnit = in_v0->uQuantity.fUnit;
		break;
	case SLIM_SVG_VALUE_TYPE_PAINT:
		if (in_v0->uPaint.fType == SLIM_SVG_PAINT_TYPE_COLOR &&
			in_v1->uPaint.fType == SLIM_SVG_PAINT_TYPE_COLOR) {
			out_val->uPaint.fVal.uColor = TColor_SVG_SafeAdd(in_v0->uPaint.fVal.uColor, in_v1->uPaint.fVal.uColor);
		} else {
			*out_val = *in_v0; /* no reason to do this... */
		}
		out_val->uPaint.fType = SLIM_SVG_PAINT_TYPE_COLOR;
		break;
	case SLIM_SVG_VALUE_TYPE_POINTS:
		TFXPCode_Add(in_ccls, &(in_v0->uPoints), &(in_v1->uPoints), &(out_val->uPoints));
		break;
	default:
		*out_val = *in_v0; /* no reason to do this... */
		break;
	}

	return;
}

void
SVGValue_Sub(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1, TSVGValue* out_val)
{
	SLIM_ASSERT(SVGValue_AdditionDefined(in_type));

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		SLIM_FXP_SUB(out_val->uNumber, in_v0->uNumber, in_v1->uNumber);
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		out_val->uColor = TColor_SVG_SafeSub(in_v0->uColor, in_v1->uColor);
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		if (in_v0->uQuantity.fUnit == in_v1->uQuantity.fUnit) {
			SLIM_FXP_SUB(out_val->uQuantity.fNum, in_v0->uQuantity.fNum, in_v1->uQuantity.fNum);
		} else {
			*out_val = *in_v0; /* no reason to do this... */
		}
		out_val->uQuantity.fUnit = in_v0->uQuantity.fUnit;
		break;
	case SLIM_SVG_VALUE_TYPE_PAINT:
		if (in_v0->uPaint.fType == SLIM_SVG_PAINT_TYPE_COLOR &&
			in_v1->uPaint.fType == SLIM_SVG_PAINT_TYPE_COLOR) {
			out_val->uPaint.fVal.uColor = TColor_SVG_SafeSub(in_v0->uPaint.fVal.uColor, in_v1->uPaint.fVal.uColor);
		} else {
			*out_val = *in_v0; /* no reason to do this... */
		}
		out_val->uPaint.fType = SLIM_SVG_PAINT_TYPE_COLOR;
		break;
	default:
		*out_val = *in_v0; /* no reason to do this... */
		break;
	}

	return;
}

void
SVGValue_IMul(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_val, slim_int in_int, TSVGValue* out_val)
{

	SLIM_ASSERT(SVGValue_AdditionDefined(in_type));

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		SLIM_FXP_IMUL(out_val->uNumber, in_val->uNumber, in_int);
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		out_val->uColor = TColor_SVG_SafeIMul(in_val->uColor, in_int);
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		SLIM_FXP_IMUL(out_val->uQuantity.fNum, in_val->uQuantity.fNum, in_int);
		out_val->uQuantity.fUnit = in_val->uQuantity.fUnit;
		break;
	case SLIM_SVG_VALUE_TYPE_PAINT:
		if (in_val->uPaint.fType == SLIM_SVG_PAINT_TYPE_COLOR) {
			out_val->uPaint.fVal.uColor = TColor_SVG_SafeIMul(in_val->uPaint.fVal.uColor, in_int);
		} else {
			*out_val = *in_val; /* no reason to do this... */
		}
		out_val->uPaint.fType = SLIM_SVG_PAINT_TYPE_COLOR;
		break;
	default:
		*out_val = *in_val; /* no reason to do this... */
		break;
	}

	return;
}

static void
FXPQuantity_Interpolate(TFXPQuantity* in_v0, TFXPQuantity* in_v1, TFXPQuantity* out_val, slim_int in_numor, slim_int in_denom)
{
	slim_bool round;
	slim_int  s,  t;
	slim_fxp  n0, n1;
	TFXPQuantity q0;

	slim_int unit;
	TFXPQuantity q_from, q_to;

	TFXPQuantity_SetFrac(&q0, 0, 1, SLIM_FXP_Q_UNIT_NONE);

	round = (in_numor < in_denom);
	
	s = in_numor;
	t = in_denom - in_numor;

	if (TFXPQuantity_IsNil(in_v0) && TFXPQuantity_IsNil(in_v1)) {
		TFXPQuantity_SetNil(out_val);
		return;
	}

	if (TFXPQuantity_IsNil(in_v0))
		q_from = q0; /* as default */
	else
		q_from = *in_v0;
	if (TFXPQuantity_IsNil(in_v1))
		q_to = q0; /* as default */
	else
		q_to = *in_v1;

	if (in_v0->fUnit == in_v1->fUnit) {
		unit = in_v0->fUnit;
	} else if (TFXPQuantity_Equals(&q_from, &q0) && !TFXPQuantity_Equals(&q_to, &q0)) {
		/* when one side value is 0 with no unit, adapt its unit to another one */
		unit = in_v1->fUnit;
	} else if (!TFXPQuantity_Equals(&q_from, &q0) && TFXPQuantity_Equals(&q_to, &q0)) {
		/* same as avobe. adapt unit to another one */
		unit = in_v0->fUnit;
	} else {
		/* treat as discrete */
		if (round) {
			s = 0;
			t = in_denom;
		} else {
			s = in_denom;
			t = 0;
		}
		unit = in_v0->fUnit;
	}

	SLIM_FXP_IMULDIV_SAFE(n0, q_from.fNum, t, in_denom);
	SLIM_FXP_IMULDIV_SAFE(n1, q_to.fNum, s, in_denom);
	SLIM_FXP_ADD(out_val->fNum, n0, n1);
	out_val->fUnit = unit;
}

static void
PaintInfo_Interpolate(TPaintInfo* in_v0, TPaintInfo* in_v1, TPaintInfo* out_val, slim_int in_numor, slim_int in_denom)
{
	slim_bool round;

	round = (in_numor < in_denom);
	
	if (in_v0->fType == SLIM_SVG_PAINT_TYPE_COLOR &&
		in_v1->fType == SLIM_SVG_PAINT_TYPE_COLOR) {
		/* solid color is interpolatable */
		out_val->fVal.uColor = TColor_SVG_Interpolate(in_v0->fVal.uColor, in_v1->fVal.uColor, in_numor, in_denom);
		out_val->fType = SLIM_SVG_PAINT_TYPE_COLOR;
	} else {
		/* treat as discrete */
		if (round) {
			*out_val = *in_v0;
		} else {
			*out_val = *in_v1;
		}
	}
}

slim_int
SVGValue_Interpolate(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1, TSVGValue* out_val, slim_int in_numor, slim_int in_denom)
{
	slim_int  err;
	slim_bool round;
	slim_int  s,  t;
	slim_fxp  n0, n1;
	TFXPQuantity q0;
	TFXPQuantity_SetFrac(&q0, 0, 1, SLIM_FXP_Q_UNIT_NONE);

	err  = SLIM_E_OK;
	round = (in_numor < in_denom);
	
	s = in_numor;
	t = in_denom - in_numor;

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NONE:
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
	case SLIM_SVG_VALUE_TYPE_REF:
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
	case SLIM_SVG_VALUE_TYPE_PAR:
		if (round) {
			*out_val = *in_v0;
		} else {
			*out_val = *in_v1;
		}
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		SLIM_FXP_IMULDIV_SAFE(n0, in_v0->uNumber, t, in_denom);
		SLIM_FXP_IMULDIV_SAFE(n1, in_v1->uNumber, s, in_denom);
		SLIM_FXP_ADD(out_val->uNumber, n0, n1);
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		out_val->uColor = TColor_SVG_Interpolate(in_v0->uColor, in_v1->uColor, in_numor, in_denom);
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		FXPQuantity_Interpolate(&in_v0->uQuantity, &in_v1->uQuantity, &out_val->uQuantity, in_numor, in_denom);
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_PAINT:
		PaintInfo_Interpolate(&in_v0->uPaint, &in_v1->uPaint, &out_val->uPaint, in_numor, in_denom);
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_POINTS:
	case SLIM_SVG_VALUE_TYPE_PATH:
		err = TFXPCode_Interpolate(in_ccls, &in_v0->uPath, &in_v1->uPath, &out_val->uPath, in_numor, in_denom);
		break;
	case SLIM_SVG_VALUE_TYPE_RECT:
		err = TFXPCode_Interpolate(in_ccls, &in_v0->uRect, &in_v1->uRect, &out_val->uRect, in_numor, in_denom);
		break;
	case SLIM_SVG_VALUE_TYPE_TRANSFORM:
	case SLIM_SVG_VALUE_TYPE_MOTION:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

	return err;
}

slim_bool
SVGValue_Equals(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_v0, TSVGValue* in_v1)
{
	slim_bool ok;
	TFXPCode* code0;
	TFXPCode* code1;

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NONE:
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
	case SLIM_SVG_VALUE_TYPE_NUMBER:
	case SLIM_SVG_VALUE_TYPE_COLOR:
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
	case SLIM_SVG_VALUE_TYPE_REF:
	case SLIM_SVG_VALUE_TYPE_PAINT:
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
	case SLIM_SVG_VALUE_TYPE_PAR:
		ok = (0 == slim_memcmp(in_v0, in_v1, sizeof(TSVGValue)));
		return ok;
	}

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_POINTS:
		code0 = &in_v0->uPoints;
		code1 = &in_v1->uPoints;
		break;
	case SLIM_SVG_VALUE_TYPE_PATH:
		code0 = &in_v0->uPath;
		code1 = &in_v1->uPath;
		break;
	case SLIM_SVG_VALUE_TYPE_RECT:
		code0 = &in_v0->uRect;
		code1 = &in_v1->uRect;
		break;
	case SLIM_SVG_VALUE_TYPE_TRANSFORM:
		code0 = &in_v0->uTransform;
		code1 = &in_v1->uTransform;
		break;
	case SLIM_SVG_VALUE_TYPE_MOTION:
		code0 = &in_v0->uMotion;
		code1 = &in_v1->uMotion;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	ok = FXPCode_Equals(in_ccls, code0, in_ccls, code1, slim_true);

	return ok;
}

slim_int
SVGValue_Set(TFXPCodeClass* in_ccls, slim_int in_type, TSVGValue* in_src, TSVGValue* in_dest)
{
	slim_int err;
	TFXPCode* code0;
	TFXPCode* code1;
	TFXPCode old_code;

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_NONE:
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
	case SLIM_SVG_VALUE_TYPE_NUMBER:
	case SLIM_SVG_VALUE_TYPE_COLOR:
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
	case SLIM_SVG_VALUE_TYPE_REF:
	case SLIM_SVG_VALUE_TYPE_PAINT:
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
	case SLIM_SVG_VALUE_TYPE_PAR:
		slim_memcpy(in_dest, in_src, sizeof(TSVGValue));
		return SLIM_E_OK;
	}

	switch (in_type) {
	case SLIM_SVG_VALUE_TYPE_POINTS:
		code0 = &in_src->uPoints;
		code1 = &in_dest->uPoints;
		break;
	case SLIM_SVG_VALUE_TYPE_PATH:
		code0 = &in_src->uPath;
		code1 = &in_dest->uPath;
		break;
	case SLIM_SVG_VALUE_TYPE_RECT:
		code0 = &in_src->uRect;
		code1 = &in_dest->uRect;
		break;
	case SLIM_SVG_VALUE_TYPE_TRANSFORM:
		code0 = &in_src->uTransform;
		code1 = &in_dest->uTransform;
		break;
	case SLIM_SVG_VALUE_TYPE_MOTION:
		code0 = &in_src->uMotion;
		code1 = &in_dest->uMotion;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if (in_type == SLIM_SVG_VALUE_TYPE_PATH) {
		old_code = *code1;
		err = FXPCode_Copy(in_ccls, code0, in_ccls, code1, slim_true);
		FXPCode_Free(in_ccls, &old_code);
		FXPCode_ReuseFreeList(in_ccls, code1);
	} else {
		err = FXPCode_Assign(in_ccls, code0, in_ccls, code1);
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

slim_int
slim_svg_prepare_rect_path(TShape_Rect *in_rect, TFXPCodeBuilder* inout_builder)
{
	slim_int   err;
	slim_short flag;

	/* M */
	flag = 0;
	if (TFXPQuantity_IsPercent(&(in_rect->fX))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_rect->fY))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/*
	 * draw rectangle
	 * FIXME: don't ignore units of rx and ry
	 */
	flag = SLIM_FXP_CODE_FLAG_RELATIVE;
	if (TFXPQuantity_IsPercent(&(in_rect->fWidth))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_rect->fHeight))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }

	/* v (to down) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* a (top left corner) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_A, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 7);
	if (SLIM_E_OK != err) { return err; }

	/* h (right top edge) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_H, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 1);
	if (SLIM_E_OK != err) { return err; }

	/* a (top right corner) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_A, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 7);
	if (SLIM_E_OK != err) { return err; }

	/* v (down left edge) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_V, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 1);
	if (SLIM_E_OK != err) { return err; }

	/* a (down bottom left corner) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_A, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 7);
	if (SLIM_E_OK != err) { return err; }

	/* h (left along bottom edge) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_H, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 1);
	if (SLIM_E_OK != err) { return err; }

	/* a (up bottom right corner) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_A, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 7);
	if (SLIM_E_OK != err) { return err; }

	/* z */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_Z, 0);
	if (SLIM_E_OK != err) { return err; }

	return SLIM_E_OK;
}

slim_int
slim_svg_set_rect_path(TShape_Rect* in_rect, TFXPCodeClass* in_cls, TFXPCode* in_target)
{
	slim_bool ok;
	TFXPCodeIterator iter;
	slim_fxp* p;
	slim_int  len;
	slim_short flag;
	slim_fxp num;
	slim_fxp x, y, rx, ry, w, h, lw, lh;

	TFXPCodeIterator_Initialize(&iter, in_cls, in_target);

	/*
	 * draw rectangle
	 * FIXME: don't ignore units of rx and ry
	 */
	flag = SLIM_FXP_CODE_FLAG_RELATIVE;

	if (TFXPQuantity_IsNil(&in_rect->fX))
		x = cSlim_fxp_zero;
	else
		TFXPQuantity_Resolve(&(in_rect->fX), &x);
	if (TFXPQuantity_IsNil(&in_rect->fY))
		y = cSlim_fxp_zero;
	else
		TFXPQuantity_Resolve(&(in_rect->fY), &y);

	if (SLIM_FXP_GEZ(in_rect->fWidth.fNum) && SLIM_FXP_GEZ(in_rect->fHeight.fNum)
		&& SLIM_FXP_GEZ(in_rect->fRX.fNum) && SLIM_FXP_GEZ(in_rect->fRY.fNum)
		&& !TFXPQuantity_IsNil(&in_rect->fWidth)
		&& !TFXPQuantity_IsNil(&in_rect->fHeight)) {
		if (TFXPQuantity_IsPercent(&(in_rect->fWidth)))
			flag |= SLIM_FXP_CODE_FLAG_PERCENT_X;
		if (TFXPQuantity_IsPercent(&(in_rect->fHeight)))
			flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y;

		if (TFXPQuantity_IsNil(&in_rect->fRX) && TFXPQuantity_IsNil(&in_rect->fRY)) {
			rx = ry = cSlim_fxp_zero;
		} else if (TFXPQuantity_IsNil(&in_rect->fRX)) {
			TFXPQuantity_Resolve(&(in_rect->fRY), &ry);
			rx = ry;
		} else if (TFXPQuantity_IsNil(&in_rect->fRY)) {
			TFXPQuantity_Resolve(&(in_rect->fRX), &rx);
			ry = rx;
		} else {
			TFXPQuantity_Resolve(&(in_rect->fRX), &rx);
			TFXPQuantity_Resolve(&(in_rect->fRY), &ry);
		}

		TFXPQuantity_Resolve(&(in_rect->fWidth), &w);
		TFXPQuantity_Resolve(&(in_rect->fHeight), &h);

		/* rx, ry */
		SLIM_FXP_IDIV(num, w, 2);
		if (SLIM_FXP_GT(rx, num))
			SLIM_FXP_SET(rx, num);
		SLIM_FXP_IDIV(num, h, 2);
		if (SLIM_FXP_GT(ry, num))
			SLIM_FXP_SET(ry, num);

		/* get lw, lh */
		SLIM_FXP_IMUL(num, rx, 2);
		SLIM_FXP_SUB(lw, w, num);
		SLIM_FXP_IMUL(num, ry, 2);
		SLIM_FXP_SUB(lh, h, num);
	} else {
		rx = ry = lw = lh = cSlim_fxp_zero;
	}

	SLIM_ASSERT(SLIM_FXP_GEZ(rx));
	SLIM_ASSERT(SLIM_FXP_GEZ(ry));
	SLIM_ASSERT(SLIM_FXP_GEZ(lw));
	SLIM_ASSERT(SLIM_FXP_GEZ(lh));

	/* M */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	p[0] = x;
	p[1] = y;

	/* m (to down) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	p[0] = cSlim_fxp_zero;
	p[1] = ry;

	/* a (top left corner) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_A);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 7);
	p[0] = rx;             /* rx */
	p[1] = ry;             /* ry */
	p[2] = cSlim_fxp_zero; /* x-axis-rotation = 0 */
	p[3] = cSlim_fxp_zero; /* large-arc-flag = 0 */
	p[4] = cSlim_fxp_one;  /* sweep-flag = 1 */
	p[5] = rx;             /* x = rx */
	SLIM_FXP_NEG(num, ry);
	p[6] = num;            /* y = -ry */

	/* h (right top edge) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_H);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 1);
	p[0] = lw;

	/* a (top right corner) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_A);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 7);
	p[0] = rx;             /* rx */
	p[1] = ry;             /* ry */
	p[2] = cSlim_fxp_zero; /* x-axis-rotation = 0 */
	p[3] = cSlim_fxp_zero; /* large-arc-flag = 0 */
	p[4] = cSlim_fxp_one;  /* sweep-flag = 1 */
	p[5] = rx;             /* x = rx */
	p[6] = ry;             /* y = ry */

	/* v (down left edge) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_V);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 1);
	p[0] = lh;

	/* a (down bottom left corner) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_A);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 7);
	p[0] = rx;             /* rx */
	p[1] = ry;             /* ry */
	p[2] = cSlim_fxp_zero; /* x-axis-rotation = 0 */
	p[3] = cSlim_fxp_zero; /* large-arc-flag = 0 */
	p[4] = cSlim_fxp_one;  /* sweep-flag = 1 */
	SLIM_FXP_NEG(num, rx);
	p[5] = num;            /* x = -rx */
	p[6] = ry;             /* y = ry */

	/* h (left along bottom edge) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_H);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 1);
	SLIM_FXP_NEG(num, lw);
	p[0] = num;

	/* a (up bottom right corner) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_A);
	SLIM_ASSERT(TFXPCodeIterator_IsItemRelative(&iter));
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 7);
	p[0] = rx;             /* rx */
	p[1] = ry;             /* ry */
	p[2] = cSlim_fxp_zero; /* x-axis-rotation = 0 */
	p[3] = cSlim_fxp_zero; /* large-arc-flag = 0 */
	p[4] = cSlim_fxp_one;  /* sweep-flag = 1 */
	SLIM_FXP_NEG(num, rx);
	p[5] = num;            /* x = -rx */
	SLIM_FXP_NEG(num, ry);
	p[6] = num;            /* y = -ry */

#ifdef SLIM_CONFIG_DEBUG
	/* z */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 0);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_Z);
#endif

	TFXPCodeIterator_Finalize(&iter);

	return SLIM_E_OK;
}

slim_int
slim_svg_build_rect_path(TShape_Rect* in_rect, TFXPCodeBuilder* inout_builder)
{
	slim_int err;

	err = slim_svg_prepare_rect_path(in_rect, inout_builder);
	if (SLIM_E_OK != err) { return err; }
	TFXPCodeBuilder_Flush(inout_builder);

	return slim_svg_set_rect_path(in_rect, TFXPCodeBuilder_CodeClass(inout_builder), TFXPCodeBuilder_Target(inout_builder));
}

static slim_int
slim_svg_prepare_line_path(TShape_Line* in_line, TFXPCodeBuilder* inout_builder)
{
	slim_int   err;
	slim_short flag;

	/* M */
	flag = 0;
	if (TFXPQuantity_IsPercent(&(in_line->fBeginX))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_line->fBeginY))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, flag);
	if (SLIM_E_OK != err) { return err; }
	
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	flag = 0;
	if (TFXPQuantity_IsPercent(&(in_line->fEndX))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_line->fEndY))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }

	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	return SLIM_E_OK;
}

slim_int
slim_svg_set_line_path(TShape_Line* in_line, TFXPCodeClass* in_cls, TFXPCode* in_target)
{
	slim_bool ok;
	TFXPCodeIterator iter;
	slim_fxp* p;
	slim_int  len;
	slim_fxp num;

	TFXPCodeIterator_Initialize(&iter, in_cls, in_target);

	/* M */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	TFXPQuantity_Resolve(&(in_line->fBeginX), &num);
	p[0] = num;
	TFXPQuantity_Resolve(&(in_line->fBeginY), &num);
	p[1] = num;

	/* L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	TFXPQuantity_Resolve(&(in_line->fEndX), &num);
	p[0] = num;
	TFXPQuantity_Resolve(&(in_line->fEndY), &num);
	p[1] = num;

#ifdef SLIM_CONFIG_DEBUG
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(!ok);
#endif

	TFXPCodeIterator_Finalize(&iter);

	return SLIM_E_OK;
}

slim_int
slim_svg_build_line_path(TShape_Line* in_line, TFXPCodeBuilder* inout_builder)
{
	slim_int err;

	err = slim_svg_prepare_line_path(in_line, inout_builder);
	if (SLIM_E_OK != err) { return err; }
	TFXPCodeBuilder_Flush(inout_builder);

	return slim_svg_set_line_path(in_line, TFXPCodeBuilder_CodeClass(inout_builder), TFXPCodeBuilder_Target(inout_builder));
}

static slim_int
slim_svg_prepare_ellipse_path_x(TShape_Ellipse* in_ellipse, slim_bool in_is_circle, TFXPCodeBuilder* inout_builder)
{
	slim_int   err;
	slim_short flag;

	/* M to center. (cx, cy) */
	flag = 0;
	if (TFXPQuantity_IsPercent(&(in_ellipse->fCX))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_ellipse->fCY))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* m to right by (rx, 0). (cx+rx, cy) */
	flag = SLIM_FXP_CODE_FLAG_RELATIVE;
	if (TFXPQuantity_IsPercent(&(in_ellipse->fRX))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_ellipse->fRY))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* a (-rx, ry) */
	flag = SLIM_FXP_CODE_FLAG_RELATIVE;
	if (in_is_circle && TFXPQuantity_IsPercent(&(in_ellipse->fRX))) {
		SLIM_ASSERT(TFXPQuantity_IsPercent(&(in_ellipse->fRX)));
		flag = SLIM_FXP_CODE_FLAG_PERCENT_CIRCLE;
	}

	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_A, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 7);
	if (SLIM_E_OK != err) { return err; }

	/* a (rx, -ry) */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_A, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 7);
	if (SLIM_E_OK != err) { return err; }

	/* z */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_Z, 0);
	if (SLIM_E_OK != err) { return err; }

	return SLIM_E_OK;
}

static slim_int
slim_svg_prepare_ellipse_path(TShape_Ellipse* in_ellipse, TFXPCodeBuilder* inout_builder)
{
	return slim_svg_prepare_ellipse_path_x(in_ellipse, slim_false, inout_builder);
}

static slim_int
slim_svg_set_ellipse_path_x(TShape_Ellipse* in_ellipse, slim_bool in_is_circle, TFXPCodeClass* in_cls, TFXPCode *in_target)
{
	slim_bool ok;
	TFXPCodeIterator iter;
	slim_fxp* p;
	slim_int len;
	slim_fxp num, rx, ry;

	TFXPCodeIterator_Initialize(&iter, in_cls, in_target);

	if (!TFXPQuantity_IsNil(&in_ellipse->fRX) && SLIM_FXP_GEZ(in_ellipse->fRX.fNum))
		TFXPQuantity_Resolve(&(in_ellipse->fRX), &rx);
	else
		rx = cSlim_fxp_zero;
	if (!TFXPQuantity_IsNil(&in_ellipse->fRY) && SLIM_FXP_GEZ(in_ellipse->fRY.fNum))
		TFXPQuantity_Resolve(&(in_ellipse->fRY), &ry);
	else
		ry = cSlim_fxp_zero;

	/* M to center. (cx, cy) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	TFXPQuantity_Resolve(&(in_ellipse->fCX), &num);
	p[0] = num;
	TFXPQuantity_Resolve(&(in_ellipse->fCY), &num);
	p[1] = num;

	/* m to up by (0, -ry). (cx, cy-ry) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	SLIM_ASSERT(TFXPCodeIterator_ItemFlag(&iter) && SLIM_FXP_CODE_FLAG_RELATIVE);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	p[0] = cSlim_fxp_zero;
	SLIM_FXP_NEG(num, ry);
	p[1] = num;

	/* a (rx, ry) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_A);
#ifdef SLIM_CONFIG_DEBUG
	if (in_is_circle && TFXPQuantity_IsPercent(&(in_ellipse->fRX))) {
		SLIM_ASSERT(TFXPCodeIterator_ItemFlag(&iter) && SLIM_FXP_CODE_FLAG_PERCENT_CIRCLE);
	}
#endif
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 7);
	p[0] = rx;             /* rx */
	p[1] = ry;             /* ry */
	p[2] = cSlim_fxp_zero; /* x-axis-rotation = 0 */
	p[3] = cSlim_fxp_zero; /* large-arc-flag = 0 */
	p[4] = cSlim_fxp_one;  /* sweep-flag = 1 */
	p[5] = rx;             /* x = rx */
	p[6] = ry;             /* y = ry */

	/* a (-rx, -ry) */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_A);
#ifdef SLIM_CONFIG_DEBUG
	if (in_is_circle && TFXPQuantity_IsPercent(&(in_ellipse->fRX))) {
		SLIM_ASSERT(TFXPCodeIterator_ItemFlag(&iter) && SLIM_FXP_CODE_FLAG_PERCENT_CIRCLE);
	}
#endif
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 7);
	p[0] = rx;             /* rx */
	p[1] = ry;             /* ry */
	p[2] = cSlim_fxp_zero; /* x-axis-rotation = 0 */
	p[3] = cSlim_fxp_one;  /* large-arc-flag = 1 */
	p[4] = cSlim_fxp_one;  /* sweep-flag = 1 */
	SLIM_FXP_NEG(num, rx);
	p[5] = num;            /* x = -rx */
	SLIM_FXP_NEG(num, ry);
	p[6] = num;            /* y = -ry */

#ifdef SLIM_CONFIG_DEBUG
	/* z */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_Z);
#endif

	TFXPCodeIterator_Finalize(&iter);

	return SLIM_E_OK;
}

slim_int
slim_svg_set_ellipse_path(TShape_Ellipse* in_ellipse, TFXPCodeClass* in_cls, TFXPCode* in_target)
{
	return slim_svg_set_ellipse_path_x(in_ellipse, slim_true, in_cls, in_target);
}

slim_int
slim_svg_build_ellipse_path(TShape_Ellipse* in_ellipse, TFXPCodeBuilder* inout_builder)
{
	slim_int err;

	err = slim_svg_prepare_ellipse_path(in_ellipse, inout_builder);
	if (SLIM_E_OK != err) { return err; }
	TFXPCodeBuilder_Flush(inout_builder);

	return slim_svg_set_ellipse_path(in_ellipse, TFXPCodeBuilder_CodeClass(inout_builder), TFXPCodeBuilder_Target(inout_builder));
}

static slim_int
slim_svg_prepare_circle_path(TShape_Circle* in_circle, TFXPCodeBuilder* inout_builder)
{
	TShape_Ellipse ellipse;

	TShape_Ellipse_Set(&ellipse, &in_circle->fCX, &in_circle->fCY, &in_circle->fRadius, &in_circle->fRadius);
	return slim_svg_prepare_ellipse_path_x(&ellipse, slim_true, inout_builder);
}

slim_int
slim_svg_set_circle_path(TShape_Circle* in_circle, TFXPCodeClass* in_cls, TFXPCode *in_target)
{
	TShape_Ellipse ellipse;

	TShape_Ellipse_Set(&ellipse, &in_circle->fCX, &in_circle->fCY, &in_circle->fRadius, &in_circle->fRadius);
	return slim_svg_set_ellipse_path_x(&ellipse, slim_true, in_cls, in_target);
}

slim_int
slim_svg_build_circle_path(TShape_Circle* in_circle, TFXPCodeBuilder* inout_builder)
{
	slim_int err;

	err = slim_svg_prepare_circle_path(in_circle, inout_builder);
	if (SLIM_E_OK != err) { return err; }
	TFXPCodeBuilder_Flush(inout_builder);

	return slim_svg_set_circle_path(in_circle, TFXPCodeBuilder_CodeClass(inout_builder), TFXPCodeBuilder_Target(inout_builder));
}

static slim_int
slim_svg_prepare_star_path(TShape_Star* in_star, TFXPCodeBuilder* inout_builder)
{
	slim_int   err;
	slim_short flag;

	/* M to center. (cx, cy) */
	flag = 0;
	if (TFXPQuantity_IsPercent(&(in_star->fCX))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_X; }
	if (TFXPQuantity_IsPercent(&(in_star->fCY))) { flag |= SLIM_FXP_CODE_FLAG_PERCENT_Y; }
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* L */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_L, flag);
	if (SLIM_E_OK != err) { return err; }
	err = TFXPCodeBuilder_AppendEmptyParams(inout_builder, 2);
	if (SLIM_E_OK != err) { return err; }

	/* z */
	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_Z, 0);
	if (SLIM_E_OK != err) { return err; }

	return SLIM_E_OK;
}


slim_int
slim_svg_set_star_path(TShape_Star* in_star, TFXPCodeClass* in_cls, TFXPCode *in_target)
{
	slim_bool ok;
	TFXPCodeIterator iter;
	slim_fxp* p;
	slim_int  len;
	slim_fxp num;
	slim_fxp_h hnum;
	slim_fxp x, y,or,ir;
	slim_fxp_h hx,hy,hor,hir,r;
	slim_fxp angle;
	slim_fxp_h fsin,fcos;

	TFXPCodeIterator_Initialize(&iter, in_cls, in_target);
	
	if (TFXPQuantity_IsNil(&in_star->fCX))
		x = cSlim_fxp_zero;
	else
		TFXPQuantity_Resolve(&(in_star->fCX),&x);

	if (TFXPQuantity_IsNil(&in_star->fCY))
		y = cSlim_fxp_zero;
	else
		TFXPQuantity_Resolve(&(in_star->fCY),&y);

	if ( !TFXPQuantity_IsNil(&in_star->fOutRadius) && !TFXPQuantity_IsNil(&in_star->fInRadius)) {
		TFXPQuantity_Resolve(&(in_star->fOutRadius),&or);
		TFXPQuantity_Resolve(&(in_star->fInRadius),&ir);
		if (!SLIM_FXP_GEZ(or)) {
			or = cSlim_fxp_zero;
		}
		if (!SLIM_FXP_GEZ(ir)) { 
			ir = cSlim_fxp_zero;
		}
	} else {
		or = ir = cSlim_fxp_zero;
	}

	SLIM_FXP_H_SET_FXP (hx,x);
	SLIM_FXP_H_SET_FXP (hy,y);
	SLIM_FXP_H_SET_FXP (hir,ir);
	SLIM_FXP_H_SET_FXP (hor,or);

	/* M */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/5 * 1);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hor,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hor,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/*L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/10 * 3);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hir,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hir,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/* L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/5 * 2);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hor,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hor,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/*L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/10 * 5);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hir,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hir,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/* L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/5 * 3);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hor,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hor,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/*L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/10 * 7);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hir,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hir,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

		/* L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/5 * 4);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hor,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hor,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/*L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/10 * 9);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hir,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hir,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

		/* L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/5 * 5);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hor,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hor,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;

	/*L */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(!TFXPCodeIterator_IsItemRelative(&iter));
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_L);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 2);
	SLIM_FXP_SET_INT(angle,360/10 * 11);
	slim_trig_sin_cos(angle,&fsin,&fcos);
	SLIM_FXP_H_MUL(r,hir,fsin);
	SLIM_FXP_H_ADD(hnum,hx,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[0] = num;
	SLIM_FXP_H_MUL(r,hir,fcos);
	SLIM_FXP_H_ADD(hnum,hy,r);
	SLIM_FXP_SET_FXP_H(num,hnum);
	p[1] = num;




#ifdef SLIM_CONFIG_DEBUG
	/* z */
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(len == 0);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_Z);
#endif

	TFXPCodeIterator_Finalize(&iter);

	return SLIM_E_OK;
}

slim_int
slim_svg_build_star_path(TShape_Star* in_star, TFXPCodeBuilder* inout_builder)
{
	slim_int err;

	err = slim_svg_prepare_star_path(in_star, inout_builder);
	if (SLIM_E_OK != err) { return err; }
	TFXPCodeBuilder_Flush(inout_builder);

	return slim_svg_set_star_path(in_star, TFXPCodeBuilder_CodeClass(inout_builder), TFXPCodeBuilder_Target(inout_builder));
}

void
TSVGFontInfo_Set(TSVGFontInfo* self, slim_fxp in_hox, slim_fxp in_hoy, slim_fxp in_ha, slim_fxp in_vox, slim_fxp in_voy, slim_fxp in_va)
{
	self->fHorizOriginX = in_hox;
	self->fHorizOriginY = in_hoy;
	self->fHorizAdv     = in_ha;
	self->fVertOriginX = in_vox;
	self->fVertOriginY = in_voy;
	self->fVertAdv     = in_va;
}

void
TSVGFontFaceInfo_Set(TSVGFontFaceInfo* self, slim_offlen* in_family, slim_fxp in_size, slim_fxp in_adjust, slim_byte in_stretch, slim_byte in_style, slim_byte in_variant, slim_byte in_weight, slim_fxp in_units)
{
	self->fFontFamily = *in_family;
	self->fFontSize   =  in_size;
	self->fFontSizeAdjust =  in_adjust;
	self->fFontStretch = in_stretch;
	self->fFontStyle = in_style;
	self->fFontVariant = in_variant;
	self->fFontWeight = in_weight;
	self->fUnits = in_units;
}
 
void
TSVGFontGlyphInfo_Set(TSVGFontGlyphInfo* self, slim_offlen* in_name, slim_offlen* in_str, slim_fxp in_ha, slim_fxp in_vox, slim_fxp in_voy, slim_fxp in_va)
{
	self->fName   = *in_name;
	self->fString = *in_str;
	self->fHorizAdv    = in_ha;
	self->fVertOriginX = in_vox;
	self->fVertOriginY = in_voy;
	self->fVertAdv     = in_va;
}

void
TSVGFontKernInfo_SetAttr(TSVGFontKernInfo* self, slim_offlen* in_u1, slim_offlen* in_u2, slim_offlen *in_g1, slim_offlen *in_g2, slim_fxp in_kern)
{
	self->fU1 = *in_u1;
	self->fU2 = *in_u2;
	self->fG1 = *in_g1;
	self->fG2 = *in_g2;
	self->fKern = in_kern;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
