/*
	slim_svg_side_effect.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgse.h>
#include <slim/private/www/ml/svg/svgatid.h>
#include <slim/private/www/ml/svg/svgkwid.h>
#include <slim/private/www/ml/svg/svgread.h>
#include <slim/private/www/ml/svg/svgdoc.h>

#ifdef  SLIM_CONFIG_USE_SVG

void
TAnimateItem_Clear(TSideEffectClass* in_cls, TAnimateItem* self)
{
	slim_memset(self, 0, sizeof(TAnimateItem));

	self->fValueType = SLIM_SVG_VALUE_TYPE_NONE;
	self->fTarget    = slim_pix_nil;

	self->fFuncValues.off = -1;
	self->fFuncValues.len = 0;
	self->fKeyTimes.off = -1;
	self->fKeyTimes.len = 0;
	self->fKeyPoints.off = -1;
	self->fKeyPoints.len = 0;
}

slim_bool
TAnimateItem_AppendValue(TSideEffectClass* in_cls, TAnimateItem* self, TSVGValue* in_val)
{
	slim_bool  ok;

	ok = TLinearArray_Append(&(in_cls->fValues), in_val);
	if (!ok) {
		return slim_false;
	}

	return slim_true;
}

slim_bool
TAnimateItem_AppendValueOfflen(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_off, slim_int in_len)
{
	TSVGValue val;

	val.uOfflen.off = in_off;
	val.uOfflen.len = in_len;

	return TAnimateItem_AppendValue(in_cls, self, &val);
}

void
TAnimateItem_StartAppendFuncValues(TSideEffectClass* in_cls, TAnimateItem* self)
{
	self->fFuncValues.off = TLinearArray_Length(&(in_cls->fValues));
	self->fFuncValues.len = 0;
}

void
TAnimateItem_EndAppendFuncValues(TSideEffectClass* in_cls, TAnimateItem* self)
{
	/* do nothing */
}

slim_bool
TAnimateItem_AppendFuncValOfflen(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_off, slim_int in_len)
{
	slim_bool ok;

	ok = TAnimateItem_AppendValueOfflen(in_cls, self, in_off, in_len);
	if (!ok) {
		return slim_false;
	}

	self->fFuncValues.len++;
	return slim_true;
}

void
TAnimateItem_StartAppendTRFMCode(TSideEffectClass* in_secls, TAnimateItem* self)
{
	self->fFuncValues.off = TLinearArray_Length(&(in_secls->fValues));
	self->fFuncValues.len = 0;
}

void
TAnimateItem_EndAppendTRFMCode(TSideEffectClass* in_secls, TAnimateItem* self)
{
	/* do nothing */
}

slim_bool
TAnimateItem_AppendTRFMCode(TSideEffectClass* in_secls, TAnimateItem* self, TFXPCodeClass*   in_ccls, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	slim_bool ok;
	TFXPCodeBuilder builder;
	TSVGValue val;
	slim_split_ss ss[2];
	slim_bool split;

	SLIM_ASSERT(SLIM_FXP_CODE_TRFM_TRANSLATE == self->fType ||
				SLIM_FXP_CODE_TRFM_SCALE     == self->fType ||
				SLIM_FXP_CODE_TRFM_ROTATE    == self->fType ||
				SLIM_FXP_CODE_TRFM_SKEWX     == self->fType ||
				SLIM_FXP_CODE_TRFM_SKEWY     == self->fType);

	err      = SLIM_E_OK;
	ss[0].s   = in_s;
	ss[0].len = in_len;

	do {
		/* code is similar to slim_svg_read_points() ... */

		split = slim_spltoken_delim(ss, SLIM_T(";"));
		if (!split) {
			break;
		}
		
		if (0 == ss[1].len) {
			SLIM_SVG_TRACE();
			return slim_false;
		}

		TFXPCodeBuilder_Initialize(&builder, in_ccls, &val.uTransform);
		err = slim_svg_read_transform_code(ss[1].s, ss[1].len, self->fType, &builder, 0);
		TFXPCodeBuilder_Finalize(&builder);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
		ok = TAnimateItem_AppendValue(in_secls, self, &val);
		if (!ok) {
			SLIM_SVG_TRACE();
			/* return SLIM_E_NOMEM; */
			return slim_false;
		}
		self->fFuncValues.len++;
	} while (split);

	return slim_true;
}

void*
TAnimateItem_LockValues(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_offset)
{
	TSVGValue* head;
	head = TLinearArray_LockBuffer(&(in_cls->fValues));
	return head + in_offset;
}

void
TAnimateItem_UnlockValues(TSideEffectClass* in_cls, TAnimateItem* self)
{
	TLinearArray_UnlockBuffer(&(in_cls->fValues));
}

slim_bool
TAnimateItem_IsInterpolatable(TAnimateItem *self)
{
	if (self->fAnimation.fType == SLIM_SMIL_ANIMATION_TYPE_ANIMATETRANSFORM ||
		self->fAnimation.fType == SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION)
		return slim_true;
	if (slim_svg_value_type_interpolatable(self->fValueType))
		return slim_true;
	return slim_false;
}

static void
TAnimateItem_GetCurrentKeyTimes(TSideEffectClass* in_cls, TAnimateItem* self, TAnimateCursor* in_cursor, slim_fxp* out_curr_key, slim_fxp* out_next_key, slim_int* out_curr_index, slim_int* out_next_index)
{
	TSVGValue* keyTimes;
	slim_int i;
	slim_fxp prog;
	slim_int index_curr, index_next;
	slim_fxp key;
	slim_fxp key_prev;

	SLIM_ASSERT(self->fKeyTimes.off > 0 && self->fKeyTimes.len > 0);
	SLIM_FXP_SET_FRAC(prog, in_cursor->fProgress, in_cursor->fDuration);

	keyTimes = TAnimateItem_LockValues(in_cls, self, self->fKeyTimes.off);
	key = cSlim_fxp_zero;

	if (SLIM_FXP_EQL(prog, cSlim_fxp_one)) {
		index_curr = self->fKeyTimes.len - 1;
	} else {
		index_curr = self->fKeyTimes.len - 1;
		for (i = 0; i <= (self->fKeyTimes.len - 2); i++) {
			key_prev = keyTimes[i].uNumber;
			key = keyTimes[i + 1].uNumber;
			if (SLIM_FXP_LE(key, key_prev)) {
				/* invalid case. keyTimes must be monotonically increasing.
				   just ignore the keyTime. */
				SLIM_SVG_TRACE();
				continue;
			}
			if (SLIM_FXP_GE(key, prog)) {
				index_curr = i;
				break;
			}
		}
	}
	index_next = SLIM_MIN(index_curr + 1, self->fKeyTimes.len - 1);
	SLIM_ASSERT(0 <= index_curr && index_curr < self->fKeyTimes.len);
	SLIM_ASSERT(0 <= index_next && index_next < self->fKeyTimes.len);

	*out_curr_index = index_curr;
	*out_next_index = index_next;
	*out_curr_key = keyTimes[index_curr].uNumber;
	*out_next_key = keyTimes[index_next].uNumber;
	TAnimateItem_UnlockValues(in_cls, self);
}

static slim_int
TAnimateItem_GetValuesProgress(TSideEffectClass* in_cls, TAnimateItem* self, TAnimateCursor* in_cursor, slim_int* out_from_idx, slim_int* out_to_idx, slim_int* out_numor, slim_int* out_denom)
{
	slim_int  vlen;

	vlen  = TAnimateItem_FuncValueLength(self);
	SLIM_ASSERT(SLIM_SMIL_ANIMATION_TYPE_VALUES == self->fAnimation.fAnimateType);
	SLIM_ASSERT(1 <= vlen);

	if (1 == vlen) {
		*out_from_idx = 0;
		*out_to_idx = 0;
		*out_numor = 0;
		*out_denom = in_cursor->fDuration;
		return SLIM_E_OK;
	}

	if (self->fKeyTimes.len > 0 && TSMILAnimationItem_CalcMode(&self->fAnimation) != SLIM_SMIL_ANIMATION_CALCMODE_PACED) {
		if (self->fKeyTimes.len == self->fFuncValues.len) {
			slim_int index_prev, index_next;
			slim_fxp key;
			slim_fxp key_prev;
			slim_fxp prog;
			slim_int numor, denom;
			slim_fxp denom_std, numor_std;
			slim_fxp ret;

			TAnimateItem_GetCurrentKeyTimes(in_cls, self, in_cursor, &key_prev, &key, &index_prev, &index_next);
			SLIM_ASSERT(0 <= index_prev && index_prev < self->fKeyTimes.len);
			SLIM_ASSERT(0 <= index_next && index_next < self->fKeyTimes.len);
			SLIM_FXP_SET_FRAC(prog, in_cursor->fProgress, in_cursor->fDuration);

			SLIM_FXP_SUB(denom_std, key, key_prev);
			SLIM_FXP_SUB(numor_std, prog, key_prev);
			if (SLIM_FXP_EQL(denom_std, cSlim_fxp_zero)) {
				numor = in_cursor->fDuration;
				denom = in_cursor->fDuration;
			} else {
				SLIM_FXP_IMUL(ret, numor_std, in_cursor->fDuration);
				SLIM_FXP_DIV_SAFE(ret, ret, denom_std);
				numor = SLIM_FXP_INT(ret);
				denom = in_cursor->fDuration;
			}
			*out_from_idx = index_prev;
			*out_to_idx = index_next;
			*out_numor = numor;
			*out_denom = denom;
			return SLIM_E_OK;
		} else {
			/* invalid keyTimes, ignored */
			SLIM_SVG_TRACE();
		}
	}

	SLIM_ASSERT(2 <= vlen);
	if (TSMILAnimationItem_CalcMode(&self->fAnimation) == SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE) {
		if (in_cursor->fProgress < in_cursor->fDuration) {
			*out_from_idx = ((in_cursor->fProgress * vlen) / in_cursor->fDuration);
		} else {
			*out_from_idx = vlen - 1;
		}
		SLIM_ASSERT(0 <= *out_from_idx && vlen > *out_from_idx);
		*out_to_idx =  *out_from_idx;
		*out_numor =  0;
		*out_denom =  in_cursor->fDuration;
		return SLIM_E_OK;
	}
	*out_from_idx = ((vlen - 1) * in_cursor->fProgress) / in_cursor->fDuration;
	*out_to_idx =  SLIM_MIN((*out_from_idx) + 1, vlen - 1);
	*out_denom =  SLIM_MAX(1, in_cursor->fDuration / (vlen - 1));
	*out_numor =  in_cursor->fProgress - (*out_from_idx) * (*out_denom);

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_UpdateCurrent(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSVGValue* in_org, TSVGValue* inout_curr)
{
	TSVGValue* vals;
	slim_int  err;
	slim_int  valtype;
	slim_int  len, i, j;
	slim_bool rep;
	slim_int  numor, denom;
	TSVGValue *from, *to;
	TSVGValue  v0, v1;
	TSVGValue curr;

	valtype = self->fValueType;
	numor   = in_cursor->fProgress;
	denom   = in_cursor->fDuration;
	rep  = (SLIM_SMIL_ANIMATION_ADDITIVE_REPLACE == TSMILAnimationItem_Additive(&(self->fAnimation)));

	if (in_cursor->fState == SLIM_SVG_SIDEEFFECT_STATE_POSTACTIVE) {
		if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_REMOVED) {
			return SLIM_E_OK;
		} else if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_FROZEN) {
			/* nothing to do here */
		}
	}

	len  = TAnimateItem_FuncValueLength(self);
	vals = TAnimateItem_LockValues(in_cls, self, self->fFuncValues.off);

	if (rep) {
		curr = *in_org;
	} else {
		curr = *inout_curr;
	}

	err = SLIM_E_OK;
	switch (self->fAnimation.fAnimateType) {
	case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
		SLIM_ASSERT(2 == len);
		if (rep) {
			from = &vals[0];
			to   = &vals[1];
		} else {
			SVGValue_Add(in_ccls, valtype, &vals[0], &curr, &v0);
			SVGValue_Add(in_ccls, valtype, &vals[1], &curr, &v1);
			from = &v0;
			to   = &v1;
		}
		break;
	case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
		SLIM_ASSERT(2 == len);
		if (rep) {
			SVGValue_Add(in_ccls, valtype, &vals[0], &vals[1], &v1);
			from = &vals[0];
			to   = &v1;
		} else {
			SVGValue_Add(in_ccls, valtype, &vals[0], &curr, &v0);
			SVGValue_Add(in_ccls, valtype, &vals[1], &v0, &v1);
			from = &v0;
			to   = &v1;
		}
		break;
	case SLIM_SMIL_ANIMATION_TYPE_TO:
		SLIM_ASSERT(1 == len);
		if (rep) {
			from = &curr;
			to   = &vals[0];
		} else {
			from = &curr;
			to   = &vals[0];
		}
		break;
	case SLIM_SMIL_ANIMATION_TYPE_BY:
		SLIM_ASSERT(1 == len);
		SVGValue_Add(in_ccls, valtype, &vals[0], &curr, &v1);
		from = &curr;
		to   = &v1;
		break;
	case SLIM_SMIL_ANIMATION_TYPE_VALUES:
		SLIM_ASSERT(1 <= len);
		err = TAnimateItem_GetValuesProgress(in_cls, self, in_cursor, &i, &j, &numor, &denom);
		if (rep) {
			from = &vals[i];
			to   = &vals[j];
		} else {
			SVGValue_Add(in_ccls, valtype, &vals[i], &curr, &v0);
			SVGValue_Add(in_ccls, valtype, &vals[j], &curr, &v1);
			from = &v0;
			to   = &v1;
		}

		break;
	default:
		SLIM_ASSERT(slim_false);
		from = to = &vals[0];
		break;
	}

	if (SLIM_E_OK != err) {
		TAnimateItem_UnlockValues(in_cls, self);
		SLIM_SVG_TRACE();
		return err;
	}

	if (SLIM_SMIL_ANIMATION_TYPE_SET == self->fAnimation.fType) {
		err = SVGValue_Set(in_ccls, valtype, to, inout_curr);
	} else {
		switch (TSMILAnimationItem_CalcMode(&self->fAnimation)) {
		case SLIM_SMIL_ANIMATION_CALCMODE_PACED:
		case SLIM_SMIL_ANIMATION_CALCMODE_SPLINE:
			/* not supported, treat as linear. go through */
		case SLIM_SMIL_ANIMATION_CALCMODE_LINEAR:
			err = SVGValue_Interpolate(in_ccls, valtype, from, to, inout_curr, numor, denom);
			break;
		case SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE:
			if (SLIM_SMIL_ANIMATION_TYPE_VALUES == self->fAnimation.fAnimateType) {
				err = SVGValue_Set(in_ccls, valtype, from, inout_curr);
			} else {
				numor = (numor < (denom / 2)) ? 0 : denom;
				err = SVGValue_Interpolate(in_ccls, valtype, from, to, inout_curr, numor, denom);
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_INVAL;
		}
	}

	if (SLIM_E_OK != err) {
		TAnimateItem_UnlockValues(in_cls, self);
		SLIM_SVG_TRACE();
		return err;
	}

	if (SLIM_SMIL_ANIMATION_ACCUMULATE_SUM == TSMILAnimationItem_Accumulate(&self->fAnimation)) {
		if (SVGValue_AdditionDefined(valtype) && in_cursor->fRepeat > 0) {
			TSVGValue acc;
			slim_int iter;

			iter = in_cursor->fRepeat;
			switch (self->fAnimation.fAnimateType) {
			case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
				SVGValue_IMul(in_ccls, valtype, &vals[1], iter, &acc);
				SVGValue_Add(in_ccls, valtype, &acc, inout_curr, inout_curr);
				break;
			case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
				SVGValue_IMul(in_ccls, valtype, &vals[1], iter, &acc);
				SVGValue_Add(in_ccls, valtype, &acc, inout_curr, inout_curr);
				break;
			case SLIM_SMIL_ANIMATION_TYPE_TO:
				/* accumulate ignored */
				break;
			case SLIM_SMIL_ANIMATION_TYPE_BY:
				SVGValue_IMul(in_ccls, valtype, &vals[0], iter, &acc);
				SVGValue_Add(in_ccls, valtype, &acc, inout_curr, inout_curr);
				break;
			case SLIM_SMIL_ANIMATION_TYPE_VALUES:
				SLIM_ASSERT(len >= 1);
				SVGValue_IMul(in_ccls, valtype, &vals[len - 1], iter, &acc);
				SVGValue_Add(in_ccls, valtype, &acc, inout_curr, inout_curr);
				break;
			}
		}
	}

	TAnimateItem_UnlockValues(in_cls, self);

	return err;
}

static slim_int
TAnimateItem_UpdateValue(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Value* inout_item)
{
	slim_int err;

	if (in_cursor->fState == SLIM_SVG_SIDEEFFECT_STATE_POSTACTIVE) {
		if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_REMOVED) {
			return SLIM_E_OK;
		}
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, &(inout_item->fOriginal), &(inout_item->fCurrent));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->fUpdateCount++;
	return SLIM_E_OK;
}

static slim_int
TAnimateItem_UpdateRectInfo(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_RectInfo* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_x:
		org  = (TSVGValue*)&(inout_item->fOriginal.fX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fX);
		break;
	case SLIM_TKID_SVGAT_y:
		org  = (TSVGValue*)&(inout_item->fOriginal.fY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fY);
		break;
	case SLIM_TKID_SVGAT_width:
		org  = (TSVGValue*)&(inout_item->fOriginal.fWidth);
		curr = (TSVGValue*)&(inout_item->fCurrent.fWidth);
		break;
	case SLIM_TKID_SVGAT_height:
		org  = (TSVGValue*)&(inout_item->fOriginal.fHeight);
		curr = (TSVGValue*)&(inout_item->fCurrent.fHeight);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		return err;
	}

	return err;
}

static slim_int
TAnimateItem_UpdateViewbox(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Viewbox* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	SLIM_ASSERT(SLIM_TKID_SVGAT_viewBox == self->fAttr);

	org  = (TSVGValue*)&(inout_item->fOriginal);
	curr = (TSVGValue*)&(inout_item->fCurrent);
	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return err;
}

static void
TFXPCode_GetTransformParams(TFXPCodeClass* in_ccls, TFXPCode* self, slim_fxp* out_param, slim_int* out_len)
{
	slim_int type;
	slim_bool ok;
	slim_fxp* p;
	slim_int  len;
	TFXPCodeIterator iter;
	slim_int i;

	TFXPCodeIterator_Initialize(&iter, in_ccls, self);
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	type = TFXPCodeIterator_ItemType(&iter);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	for (i = 0; i < len; i++) {
		out_param[i] = p[i];
	}
	TFXPCodeIterator_Finalize(&iter);

	switch (type) {
	case SLIM_FXP_CODE_TRFM_TRANSLATE:
		break;
	case SLIM_FXP_CODE_TRFM_SCALE:
		if (1 == len) {
			out_param[1] = out_param[0];
			len = 2;
		}
		break;
	case SLIM_FXP_CODE_TRFM_ROTATE:
		if (1 == len) {
			out_param[1] = cSlim_fxp_zero;
			out_param[2] = cSlim_fxp_zero;
			len = 3;
		}
		break;
	case SLIM_FXP_CODE_TRFM_SKEWX:
	case SLIM_FXP_CODE_TRFM_SKEWY:
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	*out_len = len;
}

static void
AnimateItem_TransformIMul(slim_int in_type, slim_fxp* in_param, slim_int in_len, slim_int in_int, slim_fxp* out_param)
{
	slim_int i;

	for (i = 0; i < in_len; i++) {
		SLIM_FXP_IMUL(out_param[i], in_param[i], in_int);
	}
}

static void
AnimateItem_ClearTransformParam(slim_fxp* self, slim_int in_type) {
	switch (in_type) {
	case SLIM_FXP_CODE_TRFM_TRANSLATE:
		self[0] = self[1] = cSlim_fxp_zero;
		break;
	case SLIM_FXP_CODE_TRFM_SCALE:
		self[0] = self[1] = cSlim_fxp_one;
		break;
	case SLIM_FXP_CODE_TRFM_ROTATE:
		self[0] = self[1] = self[2] = cSlim_fxp_zero;
		break;
	case SLIM_FXP_CODE_TRFM_SKEWX:
	case SLIM_FXP_CODE_TRFM_SKEWY:
		self[0] = cSlim_fxp_zero;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

slim_int
TAnimateItem_UpdateTransform(TSideEffectClass* in_secls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Transform* inout_item)
{
	slim_int err;
	TFXPTransform* org, *curr, *accum;
	TSVGValue* vals;
	slim_int len;
	slim_fxp params0[6];
	slim_fxp params1[6];
	slim_fxp params_out[6];
	slim_int plen0, plen1;
	slim_int i, j;
	slim_bool rep;
	TFXPTransform trans;
	slim_int  numor, denom;
	TTransformBuilder builder;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(params0, 0, sizeof(slim_fxp)*6);
	slim_memset(params1, 0, sizeof(slim_fxp)*6);
	slim_memset(params_out, 0, sizeof(slim_fxp)*6);
	plen0 = 0;
#endif

	SLIM_INT_UNINITIALIZE(plen0);
	SLIM_INT_UNINITIALIZE(plen1);

	SLIM_ASSERT(self->fAttr == SLIM_TKID_SVGAT_transform);

	org = &inout_item->fOriginal;
	curr = &inout_item->fCurrent;
	accum = &inout_item->fAccumlatedTransform;
	len  = TAnimateItem_FuncValueLength(self);
	numor = in_cursor->fProgress;
	denom = in_cursor->fDuration;
	rep  = (SLIM_SMIL_ANIMATION_ADDITIVE_REPLACE == TSMILAnimationItem_Additive(&(self->fAnimation)));

	if (in_cursor->fState == SLIM_SVG_SIDEEFFECT_STATE_POSTACTIVE) {
		if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_REMOVED) {
			return SLIM_E_OK;
		} else if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_FROZEN) {
			/* nothing to do here */
		}
	}

	vals = TAnimateItem_LockValues(in_secls, self, self->fFuncValues.off);

	if (rep) {
		*curr = *org;
	}

	switch (self->fAnimation.fAnimateType) {
	case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
		TFXPCode_GetTransformParams(in_ccls, &vals[0].uTransform, &params0[0], &plen0);
		TFXPCode_GetTransformParams(in_ccls, &vals[1].uTransform, &params1[0], &plen1);
		SLIM_ASSERT(plen0 == plen1);
		break;
	case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
		TFXPCode_GetTransformParams(in_ccls, &vals[0].uTransform, &params0[0], &plen0);
		TFXPCode_GetTransformParams(in_ccls, &vals[1].uTransform, &params1[0], &plen1);
		for (i = 0; i < plen0; i++)
			SVGValue_Add(in_ccls, SLIM_SVG_VALUE_TYPE_NUMBER, (TSVGValue *) &params0[i], (TSVGValue *) &params1[i], (TSVGValue *) &params1[i]);
		SLIM_ASSERT(plen0 == plen1);
		break;
	case SLIM_SMIL_ANIMATION_TYPE_TO:
		/* treat as discrete (like) */
		TFXPCode_GetTransformParams(in_ccls, &vals[0].uTransform, &params0[0], &plen0);
		TFXPCode_GetTransformParams(in_ccls, &vals[0].uTransform, &params1[0], &plen1);
		SLIM_ASSERT(plen0 == plen1);
		break;
	case SLIM_SMIL_ANIMATION_TYPE_BY:
		AnimateItem_ClearTransformParam(params0, self->fType);
		TFXPCode_GetTransformParams(in_ccls, &vals[0].uTransform, &params1[0], &plen1);
		plen0 = plen1;
		break;
	case SLIM_SMIL_ANIMATION_TYPE_VALUES:
		err = TAnimateItem_GetValuesProgress(in_secls, self, in_cursor, &i, &j, &numor, &denom);
		if (SLIM_E_OK != err) {
			TAnimateItem_UnlockValues(in_secls, self);
			SLIM_SVG_TRACE();
			return err;
		}
		TFXPCode_GetTransformParams(in_ccls, &vals[i].uTransform, &params0[0], &plen0);
		TFXPCode_GetTransformParams(in_ccls, &vals[j].uTransform, &params1[0], &plen1);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	for (i = 0; i < plen0; i++) {
		TSVGValue sval0, sval1;
		TSVGValue sval_curr;
		sval0.uNumber = params0[i];
		sval1.uNumber = params1[i];
		sval_curr.uNumber = cSlim_fxp_zero;
		switch (TSMILAnimationItem_CalcMode(&self->fAnimation)) {
		case SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE:
			if (SLIM_SMIL_ANIMATION_TYPE_VALUES == self->fAnimation.fAnimateType) {
				sval_curr = sval0;
				err = SLIM_E_OK;
			} else {
				numor = (numor < (denom / 2)) ? 0 : denom;
				err = SVGValue_Interpolate(in_ccls, SLIM_SVG_VALUE_TYPE_NUMBER, &sval0, &sval1, &sval_curr, numor, denom);
			}
			break;
		case SLIM_SMIL_ANIMATION_CALCMODE_LINEAR:
		case SLIM_SMIL_ANIMATION_CALCMODE_PACED:
		case SLIM_SMIL_ANIMATION_CALCMODE_SPLINE:
			err = SVGValue_Interpolate(in_ccls, SLIM_SVG_VALUE_TYPE_NUMBER, &sval0, &sval1, &sval_curr, numor, denom);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_INVAL;
		}
		if (SLIM_E_OK != err) {
			TAnimateItem_UnlockValues(in_secls, self);
			SLIM_SVG_TRACE();
			return err;
		}
		params_out[i] = sval_curr.uNumber;
	}

	TFXPTransform_SetIdentity(&trans);
	TTransformBuilder_Initialize(&builder, &trans);
	err = TTransformBuilder_Append(&builder, self->fType, params_out, plen0);
	TTransformBuilder_Finalize(&builder);
	if (rep) {
		switch (self->fAnimation.fAnimateType) {
		case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
		case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
		case SLIM_SMIL_ANIMATION_TYPE_VALUES:
			*curr = trans;
			*accum = trans;
			break;
		default:
			TFXPTransform_SetAccumulate(curr, curr, &trans);
			TFXPTransform_SetAccumulate(accum, accum, &trans);
			break;
		}
	} else {
		TFXPTransform_SetAccumulate(curr, curr, &trans);
		TFXPTransform_SetAccumulate(accum, accum, &trans);
	}

	if (SLIM_SMIL_ANIMATION_ACCUMULATE_SUM == TSMILAnimationItem_Accumulate(&self->fAnimation)) {
		if (in_cursor->fRepeat > 0) {
			slim_int iter;
			slim_fxp acc[6];

			iter = in_cursor->fRepeat;
			switch (self->fAnimation.fAnimateType) {
			case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
			case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
				AnimateItem_TransformIMul(self->fAnimation.fAnimateType, params1, plen1, iter, acc);
				TFXPTransform_SetIdentity(&trans);
				TTransformBuilder_Initialize(&builder, &trans);
				err = TTransformBuilder_Append(&builder, self->fType, acc, plen1);
				TTransformBuilder_Finalize(&builder);
				TFXPTransform_SetAccumulate(curr, curr, &trans);
				TFXPTransform_SetAccumulate(accum, accum, &trans);
				break;
			case SLIM_SMIL_ANIMATION_TYPE_TO:
				/* accumulate ignored */
				break;
			case SLIM_SMIL_ANIMATION_TYPE_BY:
				AnimateItem_TransformIMul(self->fAnimation.fAnimateType, params1, plen1, iter, acc);
				TFXPTransform_SetIdentity(&trans);
				TTransformBuilder_Initialize(&builder, &trans);
				err = TTransformBuilder_Append(&builder, self->fType, acc, plen1);
				TTransformBuilder_Finalize(&builder);
				TFXPTransform_SetAccumulate(curr, curr, &trans);
				TFXPTransform_SetAccumulate(accum, accum, &trans);
				break;
			case SLIM_SMIL_ANIMATION_TYPE_VALUES:
				TFXPCode_GetTransformParams(in_ccls, &vals[len - 1].uTransform, params1, &plen1);
				AnimateItem_TransformIMul(self->fAnimation.fAnimateType, params1, plen1, iter, acc);
				TFXPTransform_SetIdentity(&trans);
				TTransformBuilder_Initialize(&builder, &trans);
				err = TTransformBuilder_Append(&builder, self->fType, acc, plen1);
				TTransformBuilder_Finalize(&builder);
				TFXPTransform_SetAccumulate(curr, curr, &trans);
				TFXPTransform_SetAccumulate(accum, accum, &trans);
				break;
			}
		}
	}

	TAnimateItem_UnlockValues(in_secls, self);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

slim_int
TAnimateItem_UpdatePath(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls,TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Path* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	SLIM_ASSERT(SLIM_TKID_SVGAT_d == self->fAttr || SLIM_TKID_SVGAT_points == self->fAttr);

	org  = (TSVGValue*)&(inout_item->fOriginal);
	curr = (TSVGValue*)&(inout_item->fCurrent);

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_UpdateRect(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Rect* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_x:
		org  = (TSVGValue*)&(inout_item->fOriginal.fX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fX);
		break;
	case SLIM_TKID_SVGAT_y:
		org  = (TSVGValue*)&(inout_item->fOriginal.fY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fY);
		break;
	case SLIM_TKID_SVGAT_rx:
		org  = (TSVGValue*)&(inout_item->fOriginal.fRX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fRX);
		break;
	case SLIM_TKID_SVGAT_ry:
		org  = (TSVGValue*)&(inout_item->fOriginal.fRY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fRY);
		break;
	case SLIM_TKID_SVGAT_width:
		org  = (TSVGValue*)&(inout_item->fOriginal.fWidth);
		curr = (TSVGValue*)&(inout_item->fCurrent.fWidth);
		break;
	case SLIM_TKID_SVGAT_height:
		org  = (TSVGValue*)&(inout_item->fOriginal.fHeight);
		curr = (TSVGValue*)&(inout_item->fCurrent.fHeight);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		return err;
	}

	return err;
}

static slim_int
TAnimateItem_UpdateLine(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Line* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_x1:
		org  = (TSVGValue*)&(inout_item->fOriginal.fBeginX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fBeginX);
		break;
	case SLIM_TKID_SVGAT_y1:
		org  = (TSVGValue*)&(inout_item->fOriginal.fBeginY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fBeginY);
		break;
	case SLIM_TKID_SVGAT_x2:
		org  = (TSVGValue*)&(inout_item->fOriginal.fEndX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fEndX);
		break;
	case SLIM_TKID_SVGAT_y2:
		org  = (TSVGValue*)&(inout_item->fOriginal.fEndY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fEndY);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		return err;
	}

	return err;
}

static slim_int
TAnimateItem_UpdateEllipse(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Ellipse* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_cx:
		org  = (TSVGValue*)&(inout_item->fOriginal.fCX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fCX);
		break;
	case SLIM_TKID_SVGAT_cy:
		org  = (TSVGValue*)&(inout_item->fOriginal.fCY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fCY);
		break;
	case SLIM_TKID_SVGAT_rx:
		org  = (TSVGValue*)&(inout_item->fOriginal.fRX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fRX);
		break;
	case SLIM_TKID_SVGAT_ry:
		org  = (TSVGValue*)&(inout_item->fOriginal.fRY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fRY);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		return err;
	}

	return err;
}

static slim_int
TAnimateItem_UpdateCircle(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Circle* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_cx:
		org  = (TSVGValue*)&(inout_item->fOriginal.fCX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fCX);
		break;
	case SLIM_TKID_SVGAT_cy:
		org  = (TSVGValue*)&(inout_item->fOriginal.fCY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fCY);
		break;
	case SLIM_TKID_SVGAT_r:
		org  = (TSVGValue*)&(inout_item->fOriginal.fRadius);
		curr = (TSVGValue*)&(inout_item->fCurrent.fRadius);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		return err;
	}

	return err;
}

static slim_int
TAnimateItem_UpdateStar(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Star* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_cx:
		org  = (TSVGValue*)&(inout_item->fOriginal.fCX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fCX);
		break;
	case SLIM_TKID_SVGAT_cy:
		org  = (TSVGValue*)&(inout_item->fOriginal.fCY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fCY);
		break;
	case SLIM_TKID_SVGAT_or:
		org  = (TSVGValue*)&(inout_item->fOriginal.fOutRadius);
		curr = (TSVGValue*)&(inout_item->fCurrent.fOutRadius);
		break;
	case SLIM_TKID_SVGAT_ir:
		org  = (TSVGValue*)&(inout_item->fOriginal.fInRadius);
		curr = (TSVGValue*)&(inout_item->fCurrent.fInRadius);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

static slim_int
TAnimateItem_UpdateText(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Text* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	switch (self->fAttr) {
	case SLIM_TKID_SVGAT_x:
		org  = (TSVGValue*)&(inout_item->fOriginal.fX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fX);
		break;
	case SLIM_TKID_SVGAT_y:
		org  = (TSVGValue*)&(inout_item->fOriginal.fY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fY);
		break;
	case SLIM_TKID_SVGAT_dx:
		org  = (TSVGValue*)&(inout_item->fOriginal.fDX);
		curr = (TSVGValue*)&(inout_item->fCurrent.fDX);
		break;
	case SLIM_TKID_SVGAT_dy:
		org  = (TSVGValue*)&(inout_item->fOriginal.fDY);
		curr = (TSVGValue*)&(inout_item->fCurrent.fDY);
		break;
	case SLIM_TKID_SVGAT_rotate:
		org  = (TSVGValue*)&(inout_item->fOriginal.fRotate);
		curr = (TSVGValue*)&(inout_item->fCurrent.fRotate);
		break;
	default:
		SLIM_ASSERT(slim_false);
		org = slim_nil;
		curr = slim_nil;
		break;
	}

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return err;
}

void
AnimateItem_GetVertsLength(TFXPCodeClass* in_ccls, TFXPCode* in_vcode, slim_fxp* out_len)
{
	slim_int type;
	slim_int  len;
	TFXPCodeIterator iter;
	slim_fxp dist, dist_acc;

	dist_acc = cSlim_fxp_zero;
	TFXPCodeIterator_Initialize(&iter, in_ccls, in_vcode);
	while (TFXPCodeIterator_Next(&iter)) {
		TFXPVertex* v;
		slim_int i;
		TFXPTuple tuple0, tuple1;
		slim_int plen;

		type = TFXPCodeIterator_ItemType(&iter);
		SLIM_ASSERT(type == SLIM_FXP_CODE_VERT);
		v   = (TFXPVertex*)TFXPCodeIterator_Param(&iter);
		plen = TFXPCodeIterator_ParamLength(&iter);
		SLIM_ASSERT(0 == (plen % 4));
		len = plen / 4;

		PathLiner_ZapDuplicate(&v, &len);
		if (2 <= len) {
			for (i = 0; i < (len - 1); i++) {
				tuple0 = v[i].fPosition;
				tuple1 = v[i + 1].fPosition;
				FXPTuple_MDistance(&tuple0, &tuple1, &dist);
				SLIM_FXP_ADD(dist_acc, dist_acc, dist);
			}
		}
	}
	TFXPCodeIterator_Finalize(&iter);

	*out_len = dist_acc;
}

static void
AnimateItem_GetVertexAt(TFXPCodeClass* in_ccls, TFXPCode* in_vcode, slim_fxp* in_dist, TFXPVertex* out_vert)
{
	slim_int type;
	slim_int len;
	TFXPCodeIterator iter;
	slim_fxp dist, dist_acc, dist_next;
	TFXPVertex vert0, vert1;

	dist_acc = cSlim_fxp_zero;
	TFXPCodeIterator_Initialize(&iter, in_ccls, in_vcode);
	while (TFXPCodeIterator_Next(&iter)) {
		TFXPVertex* v;
		slim_int i;
		TFXPTuple tuple0, tuple1;

		slim_int plen;
		type = TFXPCodeIterator_ItemType(&iter);
		SLIM_ASSERT(type == SLIM_FXP_CODE_VERT);
		v   = (TFXPVertex*)TFXPCodeIterator_Param(&iter);
		plen = TFXPCodeIterator_ParamLength(&iter);
		SLIM_ASSERT(0 == (plen % 4));
		len = plen / 4;

		PathLiner_ZapDuplicate(&v, &len);
		if (2 <= len) {
			for (i = 0; i < len - 1; i++) {
				tuple0 = v[i].fPosition;
				tuple1 = v[i + 1].fPosition;
				FXPTuple_MDistance(&tuple0, &tuple1, &dist);
				SLIM_FXP_ADD(dist_acc, dist_acc, dist);
				if (SLIM_FXP_LE(*in_dist, dist_acc)) {
					slim_fxp x, y;
					slim_fxp xd, yd;
					slim_fxp d;
					slim_fxp dist_rem;

					SLIM_FXP_SUB(dist_next, dist_acc, *in_dist);
					vert0 = v[i];
					vert1 = v[i + 1];

					FXPTuple_MDistance(&vert0.fPosition, &vert1.fPosition, &d);
					SLIM_FXP_SUB(xd, vert1.fPosition.fX, vert0.fPosition.fX);
					SLIM_FXP_SUB(yd, vert1.fPosition.fY, vert0.fPosition.fY);

					if (SLIM_FXP_EQL(d, cSlim_fxp_zero)) {
						*out_vert = vert0;
						TFXPCodeIterator_Finalize(&iter);
						return;
					}
					/* x = xd * (d - dist_next) / d */
					SLIM_FXP_SUB(dist_rem, d, dist_next);
					SLIM_FXP_MULDIV_SAFE(x, xd, dist_rem, d);
					SLIM_FXP_MULDIV_SAFE(y, yd, dist_rem, d);

					SLIM_FXP_ADD(out_vert->fPosition.fX, x, vert0.fPosition.fX);
					SLIM_FXP_ADD(out_vert->fPosition.fY, y, vert0.fPosition.fY);
					TFXPTuple_SetEdgeNormal(&out_vert->fNormal, &vert0.fPosition, &vert1.fPosition);
					TFXPCodeIterator_Finalize(&iter);
					return;
				}
			}
		}
		*out_vert = v[len - 1];
	} /* while */
	TFXPCodeIterator_Finalize(&iter);
}

static slim_int
AnimateItem_GetVertListByIndex(TFXPCodeIterator* in_iter, slim_int in_index, TFXPVertex** out_verts, slim_int* out_len)
{
	slim_int i;
	TFXPVertex* v;
	slim_int vlen;
	slim_int plen;

	i = 0;
	while (TFXPCodeIterator_Next(in_iter)) {
		if (in_index == i)
			break;
		i++;
	}

	SLIM_ASSERT(SLIM_FXP_CODE_VERT == TFXPCodeIterator_ItemType(in_iter));
	v = (TFXPVertex*)TFXPCodeIterator_Param(in_iter);
	plen = TFXPCodeIterator_ParamLength(in_iter);
	SLIM_ASSERT(0 == (plen % 4));
	vlen = plen / 4;
	PathLiner_ZapDuplicate(&v, &vlen);

	*out_verts = v;
	*out_len = vlen;

	return SLIM_E_OK;
}

static void
AnimateItem_GetVertListLength(TFXPVertex* in_verts, slim_int in_num_verts, slim_fxp* out_dist)
{
	TFXPTuple tuple0, tuple1;
	slim_fxp dist_acc, dist;
	slim_int i;

	SLIM_ASSERT(in_num_verts >= 2);
	dist_acc = cSlim_fxp_zero;
	for (i = 0; i < (in_num_verts - 1); i++) {
		tuple0 = in_verts[i].fPosition;
		tuple1 = in_verts[i + 1].fPosition;
		FXPTuple_MDistance(&tuple0, &tuple1, &dist);
		SLIM_FXP_ADD(dist_acc, dist_acc, dist);
	}
	*out_dist = dist_acc;
}

static void
TAnimateItem_GetCurrDist_KeyPoints(TSideEffectClass* in_cls, TAnimateItem* self, TFXPCodeClass* in_ccls, TFXPCode* in_vcode, TAnimateCursor* in_cursor, slim_fxp* out_dist)
{
	slim_fxp verts_len;
	slim_fxp curr_dist;
	TSVGValue* vals;
	slim_int index1, index2;
	slim_fxp keytime1, keytime2;
	slim_fxp keypoint1, keypoint2;

	SLIM_ASSERT((self->fKeyPoints.len > 0) && (self->fKeyPoints.len == self->fKeyTimes.len));

	AnimateItem_GetVertsLength(in_ccls, in_vcode, &verts_len);
	TAnimateItem_GetCurrentKeyTimes(in_cls, self, in_cursor, &keytime1, &keytime2, &index1, &index2);
	SLIM_ASSERT(index1 < self->fKeyTimes.len);
	SLIM_ASSERT(index1 < self->fKeyPoints.len);
	SLIM_ASSERT(index2 < self->fKeyTimes.len);
	SLIM_ASSERT(index2 < self->fKeyPoints.len);
	SLIM_ASSERT(index1 <= index2);

	vals = TAnimateItem_LockValues(in_cls, self, self->fKeyPoints.off);
	keypoint1 = vals[index1].uNumber;
	keypoint2 = vals[index2].uNumber;

	if (SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE == TSMILAnimationItem_CalcMode(&self->fAnimation)) {
		SLIM_FXP_MUL_SAFE(curr_dist, keypoint1, verts_len);
		*out_dist = curr_dist;
	} else {
		slim_fxp prog;
		slim_int numor, denom;
		slim_fxp denom_std, numor_std;
		slim_fxp ret;
		slim_fxp seg_start, seg_end;
		slim_fxp seg_len;

		SLIM_FXP_SET_FRAC(prog, in_cursor->fProgress, in_cursor->fDuration);

		SLIM_FXP_SUB(denom_std, keytime2, keytime1);
		SLIM_FXP_SUB(numor_std, prog, keytime1);
		SLIM_FXP_IMUL(ret, numor_std, in_cursor->fDuration);
		if (SLIM_FXP_EQL(denom_std, cSlim_fxp_zero)) {
			numor = denom = in_cursor->fDuration;
		} else {
			SLIM_FXP_DIV_SAFE(ret, ret, denom_std);
			numor = SLIM_FXP_INT(ret);
			denom = in_cursor->fDuration;
		}

		SLIM_FXP_MUL_SAFE(seg_start, keypoint1, verts_len);
		SLIM_FXP_MUL_SAFE(seg_end, keypoint2, verts_len);
		SLIM_FXP_SUB(seg_len, seg_end, seg_start);

		SLIM_FXP_IMULDIV_SAFE(ret, seg_len, numor, denom);
		SLIM_FXP_ADD(ret, ret, seg_start);

		*out_dist = ret;
	}

	TAnimateItem_UnlockValues(in_cls, self);
}

static slim_int
AnimateItem_GetVertexByDistance(TFXPVertex* in_verts, slim_int in_num_verts, slim_fxp* in_dist, TFXPVertex* out_vert)
{
	TFXPCodeIterator iter;
	slim_int i;
	slim_fxp dist_acc;
	TFXPTuple tuple0, tuple1;
	slim_fxp dist;

	dist_acc = cSlim_fxp_zero;
	for (i = 0; i < (in_num_verts - 1); i++) {
		tuple0 = in_verts[i].fPosition;
		tuple1 = in_verts[i + 1].fPosition;
		FXPTuple_MDistance(&tuple0, &tuple1, &dist);
		SLIM_FXP_ADD(dist_acc, dist_acc, dist);

		if (SLIM_FXP_LE(*in_dist, dist_acc)) {
			slim_fxp x, y;
			slim_fxp xd, yd;
			slim_fxp d;
			slim_fxp dist_rem, dist_next;
			TFXPVertex vert0, vert1;

			SLIM_FXP_SUB(dist_next, dist_acc, *in_dist);
			vert0 = in_verts[i];
			vert1 = in_verts[i + 1];

			FXPTuple_MDistance(&vert0.fPosition, &vert1.fPosition, &d);
			SLIM_FXP_SUB(xd, vert1.fPosition.fX, vert0.fPosition.fX);
			SLIM_FXP_SUB(yd, vert1.fPosition.fY, vert0.fPosition.fY);

			if (SLIM_FXP_EQL(d, cSlim_fxp_zero)) {
				*out_vert = vert0;
				TFXPCodeIterator_Finalize(&iter);
				return SLIM_E_OK;
			}
			/* x = xd * (d - dist_next) / d */
			SLIM_FXP_SUB(dist_rem, d, dist_next);
			SLIM_FXP_MULDIV_SAFE(x, xd, dist_rem, d);
			SLIM_FXP_MULDIV_SAFE(y, yd, dist_rem, d);

			SLIM_FXP_ADD(out_vert->fPosition.fX, x, vert0.fPosition.fX);
			SLIM_FXP_ADD(out_vert->fPosition.fY, y, vert0.fPosition.fY);
			TFXPTuple_SetEdgeNormal(&out_vert->fNormal, &vert0.fPosition, &vert1.fPosition);
			return SLIM_E_OK;
		}
	}

	*out_vert = in_verts[in_num_verts - 1];
	return SLIM_E_OK;
}

static slim_int
AnimateItem_GetCurSegmentProgress(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_prog_numor, slim_int in_prog_denom, slim_int in_numsegs, slim_int* out_index, slim_int* out_numor, slim_int* out_denom)
{
	slim_int index;
	slim_int seg_denom, seg_numor;
	TSVGValue* keyTimes;

	if (1 == in_numsegs) {
		if (TSMILAnimationItem_CalcMode(&self->fAnimation) == SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE) {
			*out_index = 0;
			*out_denom = in_prog_denom;
			*out_numor = (in_prog_numor < (in_prog_denom / 2)) ? 0 : in_prog_denom;
			return SLIM_E_OK;
		}
		*out_index = 0;
		*out_denom = in_prog_denom;
		*out_numor = in_prog_numor;
		return SLIM_E_OK;
	}

	if (self->fKeyTimes.len > 0 && (self->fKeyTimes.len == (in_numsegs + 1)) && TSMILAnimationItem_CalcMode(&self->fAnimation) != SLIM_SMIL_ANIMATION_CALCMODE_PACED) {
		slim_int i;
		slim_fxp key;
		slim_fxp prog;
		slim_int numor, denom;
		slim_int from_idx, to_idx;

		SLIM_FXP_SET_FRAC(prog, in_prog_numor, in_prog_denom);
		keyTimes = TAnimateItem_LockValues(in_cls, self, self->fKeyTimes.off);
		key = cSlim_fxp_zero;
		from_idx = to_idx = 0;
		numor = denom = in_prog_denom;
		for (i = 1; i < self->fKeyTimes.len; i++) {
			key = keyTimes[i].uNumber;
			if (SLIM_FXP_GE(key, prog)) {
				slim_fxp denom_std, numor_std;
				slim_fxp ret;

				from_idx = i - 1;
				to_idx = i;

				/*
				  denom = keyTimes[to_idx] - keyTimes[from_idx];
				  numor = key - prog;
				*/
				SLIM_FXP_SUB(denom_std, keyTimes[to_idx].uNumber, keyTimes[from_idx].uNumber);
				SLIM_FXP_SUB(numor_std, prog, keyTimes[from_idx].uNumber);
				SLIM_FXP_IMUL(ret, numor_std, in_prog_denom);
				SLIM_FXP_DIV_SAFE(ret, ret, denom_std);
				numor = SLIM_FXP_INT(ret);
				denom = in_prog_denom;
				break;
			}
		}
		TAnimateItem_UnlockValues(in_cls, self);

		*out_index = from_idx;
		*out_denom = denom;
		*out_numor = numor;

		return SLIM_E_OK;
	}

	SLIM_ASSERT(in_numsegs >= 2);
	if (TSMILAnimationItem_CalcMode(&self->fAnimation) == SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE) {
		if (in_prog_numor < in_prog_denom) {
			slim_int vert_index;
			vert_index = (in_prog_numor * (in_numsegs + 1) / in_prog_denom);
			SLIM_ASSERT(vert_index <= in_numsegs);
			if (vert_index < in_numsegs) {
				*out_denom = in_prog_denom;
				*out_numor = 0;
				*out_index = vert_index;
			} else {
				SLIM_ASSERT(vert_index == in_numsegs);
				*out_denom = in_prog_denom;
				*out_numor = in_prog_denom;
				*out_index = in_numsegs - 1;
			}
		} else {
			SLIM_ASSERT(in_prog_numor == in_prog_denom);
			*out_numor = in_prog_denom;
			*out_denom = in_prog_denom;
			*out_index = in_numsegs - 1;
		}
		return SLIM_E_OK;
	}

	seg_denom = SLIM_MAX(1, in_prog_denom / in_numsegs);
	index = SLIM_MIN((in_prog_numor / seg_denom), (in_numsegs - 1));
	seg_numor = in_prog_numor - seg_denom * index;

	*out_index = index;
	*out_denom = seg_denom;
	*out_numor = seg_numor;

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_GetCurrentVert_KeyPoints(TSideEffectClass* in_cls, TAnimateItem* self, TFXPCodeClass* in_ccls, TFXPCode* in_vcode, TAnimateCursor* in_cursor, TFXPVertex* out_vert)
{
	slim_fxp curr_dist;
	slim_int num_segs;
	TFXPVertex curr_vert;
	slim_fxp verts_len;

	num_segs = TFXPCode_Items(in_vcode);
	SLIM_ASSERT(1 <= num_segs);
	SLIM_ASSERT((self->fKeyPoints.len > 0) && (self->fKeyPoints.len == self->fKeyTimes.len));

	AnimateItem_GetVertsLength(in_ccls, in_vcode, &verts_len);
	TAnimateItem_GetCurrDist_KeyPoints(in_cls, self, in_ccls, in_vcode, in_cursor, &curr_dist);
	AnimateItem_GetVertexAt(in_ccls, in_vcode, &curr_dist, &curr_vert);
	*out_vert = curr_vert;

	if (SLIM_FXP_EQL(cSlim_fxp_zero, verts_len)) {
		slim_fxp neg_one;
		out_vert->fNormal.fX = cSlim_fxp_zero;
		SLIM_FXP_NEG(neg_one, cSlim_fxp_one);
		out_vert->fNormal.fY = neg_one;
		return SLIM_E_OK;
	}

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_GetCurrentVert_NoKeyPoints(TSideEffectClass* in_cls, TAnimateItem* self, TFXPCodeClass* in_ccls, TFXPCode* in_vcode, TAnimateCursor* in_cursor, TFXPVertex* out_vert)
{
	slim_int err;
	slim_int seg_index;
	TFXPCodeIterator iter;
	TFXPVertex* verts;
	slim_int num_verts;
	slim_fxp curr_dist;
	slim_int num_segs;
	slim_int seg_numor, seg_denom;
	TSVGValue from, to, curr;
	TFXPCodeClass dummy_cls;
	slim_fxp verts_len;

	num_segs = TFXPCode_Items(in_vcode);
	SLIM_ASSERT(1 <= num_segs);

	err = AnimateItem_GetCurSegmentProgress(in_cls, self, in_cursor->fProgress, in_cursor->fDuration, num_segs, &seg_index, &seg_numor, &seg_denom);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPCodeIterator_Initialize(&iter, in_ccls, in_vcode);
	err = AnimateItem_GetVertListByIndex(&iter, seg_index, &verts, &num_verts);
	if (SLIM_E_OK != err) {
		TFXPCodeIterator_Finalize(&iter);
		SLIM_SVG_TRACE();
		return err;
	}
	if (num_verts < 2) {
		slim_fxp neg_one;
		SLIM_ASSERT(1 == num_verts);
		*out_vert = verts[0];
		out_vert->fNormal.fX = cSlim_fxp_zero;
		SLIM_FXP_NEG(neg_one, cSlim_fxp_one);
		out_vert->fNormal.fY = neg_one;
		TFXPCodeIterator_Finalize(&iter);
		return SLIM_E_OK;
	}

	AnimateItem_GetVertListLength(verts, num_verts, &verts_len);
	if (SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE == TSMILAnimationItem_CalcMode(&self->fAnimation)) {
		if (seg_numor < seg_denom)
			curr_dist = cSlim_fxp_zero;
		else
			curr_dist = verts_len; /* last point */
	} else {
		from.uNumber = cSlim_fxp_zero;
		to.uNumber = verts_len;
		err = SVGValue_Interpolate(&dummy_cls, SLIM_SVG_VALUE_TYPE_NUMBER, &from, &to, &curr, seg_numor, seg_denom);
		if (SLIM_E_OK != err) {
			TFXPCodeIterator_Finalize(&iter);
			SLIM_SVG_TRACE();
			return err;
		}
		curr_dist = curr.uNumber;
	}

	err = AnimateItem_GetVertexByDistance(verts, num_verts, &curr_dist, out_vert);
	TFXPCodeIterator_Finalize(&iter);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_GetCurrentVert_Segment(TSideEffectClass* in_cls, TAnimateItem* self, TFXPCodeClass* in_ccls, TFXPCode* in_vcode, TAnimateCursor* in_cursor, TFXPVertex* out_vert)
{
	slim_int err;

	SLIM_ASSERT(1 <= TFXPCode_Items(in_vcode));
	if ((self->fKeyPoints.len > 0) && (self->fKeyPoints.len == self->fKeyTimes.len)) {
		err = TAnimateItem_GetCurrentVert_KeyPoints(in_cls, self, in_ccls, in_vcode, in_cursor, out_vert);
	} else {
		err = TAnimateItem_GetCurrentVert_NoKeyPoints(in_cls, self, in_ccls, in_vcode, in_cursor, out_vert);
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

static slim_int
TAnimateItem_GetCurrentVert_Paced(TSideEffectClass* in_cls, TAnimateItem* self, TFXPCodeClass* in_ccls, TFXPCode* in_vcode, slim_int in_numor, slim_int in_denom, TFXPVertex* out_vert)
{
	slim_int err;
	slim_fxp len, curr_dist;
	TFXPVertex curr_vert;
	TSVGValue from, to;
	TSVGValue curr;

	AnimateItem_GetVertsLength(in_ccls, in_vcode, &len);

	from.uNumber = cSlim_fxp_zero;
	to.uNumber = len;
	err = SVGValue_Interpolate(in_ccls, SLIM_SVG_VALUE_TYPE_NUMBER, &from, &to, &curr, in_numor, in_denom);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	curr_dist = curr.uNumber;
	AnimateItem_GetVertexAt(in_ccls, in_vcode, &curr_dist, &curr_vert);
	*out_vert = curr_vert;

	if (SLIM_FXP_EQL(cSlim_fxp_zero, len)) {
		slim_fxp neg_one;
		out_vert->fNormal.fX = cSlim_fxp_zero;
		SLIM_FXP_NEG(neg_one, cSlim_fxp_one);
		out_vert->fNormal.fY = neg_one;
		return SLIM_E_OK;
	}

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_GetLastVert(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TFXPVertex* out_vert)
{
	slim_int err;
	TFXPCodeClass vcls;
	TFXPCode vcode;
	TFXPVertex last_vert;
	slim_int  numor, denom;
	TFXPCode path;
	slim_int len;
	TSVGValue* vals;

	SLIM_STRUCT_UNINITIALIZE(last_vert);

	len = TAnimateItem_FuncValueLength(self);
	SLIM_ASSERT(len > 1);
	vals = TAnimateItem_LockValues(in_cls, self, self->fFuncValues.off);
	path = vals[len - 1].uPath;
	TAnimateItem_UnlockValues(in_cls, self);

	denom = numor = in_cursor->fDuration;

	switch (TSMILAnimationItem_CalcMode(&self->fAnimation)) {
	case SLIM_SMIL_ANIMATION_CALCMODE_LINEAR:
	case SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE:
		err = PathLiner_MakePathVerts(&in_cls->fLinerClass, in_ccls, &path, slim_true, &vcls, &vcode);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		err = TAnimateItem_GetCurrentVert_Segment(in_cls, self, &vcls, &vcode, in_cursor, &last_vert);
		PathLiner_DeletePathVerts(&in_cls->fLinerClass, &vcls, &vcode);
		break;
	case SLIM_SMIL_ANIMATION_CALCMODE_SPLINE:
		/* not supported, treat as paced. go through */
	case SLIM_SMIL_ANIMATION_CALCMODE_PACED:
		err = PathLiner_MakePathVerts(&in_cls->fLinerClass, in_ccls, &path, slim_false, &vcls, &vcode);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		err = TAnimateItem_GetCurrentVert_Paced(in_cls, self, &vcls, &vcode, numor, denom, &last_vert);
		PathLiner_DeletePathVerts(&in_cls->fLinerClass, &vcls, &vcode);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	*out_vert = last_vert;
	return SLIM_E_OK;
}

static slim_int
TAnimateItem_MakePathVerts(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TFXPCodeClass* out_vcls, TFXPCode* out_verts)
{
	slim_int err;
	TFXPCode path;
	TSVGValue* vals;
	slim_int len;

	len = TAnimateItem_FuncValueLength(self);
	SLIM_ASSERT(len >= 1);
	vals = TAnimateItem_LockValues(in_cls, self, self->fFuncValues.off);
	path = vals[len - 1].uPath;
	TAnimateItem_UnlockValues(in_cls, self);

	switch (TSMILAnimationItem_CalcMode(&self->fAnimation)) {
	case SLIM_SMIL_ANIMATION_CALCMODE_LINEAR:
		err = PathLiner_MakePathVerts(&in_cls->fLinerClass, in_ccls, &path, slim_true, out_vcls, out_verts);
		break;
	case SLIM_SMIL_ANIMATION_CALCMODE_SPLINE:
		/* not supported, treat as paced. go through */
	case SLIM_SMIL_ANIMATION_CALCMODE_PACED:
		err = PathLiner_MakePathVerts(&in_cls->fLinerClass, in_ccls, &path, slim_false, out_vcls, out_verts);
		break;
	case SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE:
		err = PathLiner_MakePathVerts(&in_cls->fLinerClass, in_ccls, &path, slim_true, out_vcls, out_verts);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
TAnimateItem_GetCurrentVert(TSideEffectClass* in_cls, TAnimateItem* self, TFXPCodeClass* in_vcls, TFXPCode* in_vcode, TAnimateCursor* in_cursor, TFXPVertex* out_vert)
{
	slim_int err;
	slim_int  numor, denom;

	numor = in_cursor->fProgress;
	denom = in_cursor->fDuration;

	switch (TSMILAnimationItem_CalcMode(&self->fAnimation)) {
	case SLIM_SMIL_ANIMATION_CALCMODE_LINEAR:
	case SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE:
		err = TAnimateItem_GetCurrentVert_Segment(in_cls, self, in_vcls, in_vcode, in_cursor, out_vert);
		break;
	case SLIM_SMIL_ANIMATION_CALCMODE_SPLINE:
		/* not supported, treat as paced. go through */
	case SLIM_SMIL_ANIMATION_CALCMODE_PACED:
		err = TAnimateItem_GetCurrentVert_Paced(in_cls, self, in_vcls, in_vcode, numor, denom, out_vert);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static void
TFXPCode_FirstVertex(TFXPCodeClass* in_ccls, TFXPCode* in_code, TFXPVertex* out_vert)
{
	slim_bool ok;
	TFXPCodeIterator iter;
	TFXPVertex *vert;

	TFXPCodeIterator_Initialize(&iter, in_ccls, in_code);
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok); /* should have at least 1 item */
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_VERT);
	vert = (TFXPVertex*)TFXPCodeIterator_Param(&iter);
	SLIM_ASSERT(4 <= TFXPCodeIterator_ParamLength(&iter));
	*out_vert = vert[0];
	TFXPCodeIterator_Finalize(&iter);
}

static slim_int
TAnimateItem_UpdateMotion(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Motion* inout_item)
{
	slim_int err;
	TFXPCodeClass vcls;
	TFXPCode vcode;
	TFXPVertex curr_vert;
	slim_bool rep;
	TFXPTransform trans;
	slim_int len;
	slim_fxp vlen;

	len = TAnimateItem_FuncValueLength(self);
	SLIM_ASSERT(len >= 1);

	rep  = (SLIM_SMIL_ANIMATION_ADDITIVE_REPLACE == TSMILAnimationItem_Additive(&(self->fAnimation)));

	if (in_cursor->fState == SLIM_SVG_SIDEEFFECT_STATE_POSTACTIVE) {
		if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_REMOVED) {
			return SLIM_E_OK;
		} else if (in_cursor->fFill == SLIM_SVG_SIDEEFFECT_FILL_FROZEN) {
			/* nothing to do here */
		}
	}
	if (rep) {
		inout_item->fCurrent = inout_item->fOriginal;
	}

	err = TAnimateItem_MakePathVerts(in_cls, in_ccls, self, &vcls, &vcode);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	AnimateItem_GetVertsLength(&vcls, &vcode, &vlen);
	if (1 > TFXPCode_Items(&vcode)) {
		/* empty path */
		TFXPTransform_SetIdentity(&trans);
		TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &trans);
		PathLiner_DeletePathVerts(&in_cls->fLinerClass, &vcls, &vcode);
		return SLIM_E_OK;
	}

	if (SLIM_FXP_LE(vlen, cSlim_fxp_zero)) {
		/* identity-path : move from a point to same point */
		TFXPVertex vert;
		TFXPCode_FirstVertex(&vcls, &vcode, &vert);
		TFXPTransform_SetTranslate(&trans, vert.fPosition.fX, vert.fPosition.fY);
		TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &trans);
		PathLiner_DeletePathVerts(&in_cls->fLinerClass, &vcls, &vcode);
		return SLIM_E_OK;
	}

	err = TAnimateItem_GetCurrentVert(in_cls, self, &vcls, &vcode, in_cursor, &curr_vert);
	PathLiner_DeletePathVerts(&in_cls->fLinerClass, &vcls, &vcode);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (SLIM_SMIL_ANIMATION_ACCUMULATE_SUM == TSMILAnimationItem_Accumulate(&self->fAnimation)) {
		if (in_cursor->fRepeat > 0) {
			TFXPVertex last_vert;
			slim_int iter;
			TFXPTransform last_trans;
			TFXPTransform acc;
			slim_int i;

			err = TAnimateItem_GetLastVert(in_cls, in_ccls, self, in_cursor, &last_vert);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				return err;
			}
			TFXPTransform_SetTranslate(&last_trans, last_vert.fPosition.fX, last_vert.fPosition.fY);

			iter = in_cursor->fRepeat;
			TFXPTransform_SetIdentity(&acc);
			for (i = 0; i < iter; i++) {
				TFXPTransform_SetAccumulate(&acc, &acc, &last_trans);
			}
			TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &acc);
		}
	}

#if 0
	{
		slim_int  numor, denom;
		numor = in_cursor->fProgress;
		denom = in_cursor->fDuration;

		SLIM_DP(("%0x %d/%d, posX: %0x", self, numor, denom, curr_vert.fPosition.fX.n));
		SLIM_DP(("%0x %d/%d, posY: %0x", self, numor, denom, curr_vert.fPosition.fY.n));
		SLIM_DP(("%0x %d/%d, norX: %0x", self, numor, denom, curr_vert.fNormal.fX.n));
		SLIM_DP(("%0x %d/%d, norY: %0x", self, numor, denom, curr_vert.fNormal.fY.n));
	}
#endif

	TFXPTransform_SetTranslate(&trans, curr_vert.fPosition.fX, curr_vert.fPosition.fY);
	TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &trans);

	if (SLIM_SVG_VALUE_TYPE_NONE != self->fRotateType) {
		TFXPTransform trans;
		slim_fxp_h sin, cos, nsin;
		slim_fxp_h x, y, ny;
		switch (self->fRotateType) {
		case SLIM_SVG_VALUE_TYPE_SYMBOL:
			SLIM_ASSERT(SLIM_TKID_SVGKW_auto == self->fRotate.uID || SLIM_TKID_SVGKW_auto_reverse == self->fRotate.uID);
			SLIM_FXP_H_SET_FXP(x, curr_vert.fNormal.fX);
			SLIM_FXP_H_SET_FXP(y, curr_vert.fNormal.fY);
			SLIM_FXP_H_NEG(ny, y);

			SLIM_FXP_H_SET(cos, ny);
			SLIM_FXP_H_SET(sin, x);
			SLIM_FXP_H_NEG(nsin, sin);

			TFXPTransform_Set(&trans, 0, 0,  cos);
			TFXPTransform_Set(&trans, 0, 1, nsin);
			TFXPTransform_Set(&trans, 0, 2, cSlim_fxp_h_zero);
			TFXPTransform_Set(&trans, 1, 0,  sin);
			TFXPTransform_Set(&trans, 1, 1,  cos);
			TFXPTransform_Set(&trans, 1, 2, cSlim_fxp_h_zero);
			TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &trans);
			if (SLIM_TKID_SVGKW_auto_reverse == self->fRotate.uID) {
				TFXPTransform_SetRotateInt(&trans, 180);
				TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &trans);
			}
			break;
		case SLIM_SVG_VALUE_TYPE_NUMBER:
			TFXPTransform_SetRotate(&trans, self->fRotate.uNumber);
			TFXPTransform_SetAccumulate(&inout_item->fCurrent, &inout_item->fCurrent, &trans);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_INVAL;
		}
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

static slim_int
TAnimateItem_UpdateOfflen(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor, TSideEffectItem_Offlen* inout_item)
{
	slim_int err;
	TSVGValue *org, *curr;

	org  = (TSVGValue*)&(inout_item->fOriginal);
	curr = (TSVGValue*)&(inout_item->fCurrent);

	err = TAnimateItem_UpdateCurrent(in_cls, in_ccls, self, in_cursor, org, curr);
	if (SLIM_E_OK != err) {
		return err;
	}

	return err;
}

slim_int
TAnimateItem_Update(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* self, TAnimateCursor* in_cursor)
{
	slim_int err;
	TSideEffectItem* item;

	item = TSideEffect_LockItem(in_cls, self, self->fSEItem);

	switch (item->uBase.fType) {
	case SLIM_SVG_SEITEM_TYPE_VALUE:
#if 1
		err = TAnimateItem_UpdateValue(in_cls, in_ccls, self, in_cursor, &(item->uValue));
#else
		err = TAnimateItem_UpdateValue(in_cls, in_ccls, self, in_cursor, &(item->uValue.fOriginal), &(item->uValue.fCurrent));
#endif
		break;
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
		err = TAnimateItem_UpdateRectInfo(in_cls, in_ccls, self, in_cursor, &(item->uRectInfo));
		break;
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
		err = TAnimateItem_UpdateViewbox(in_cls, in_ccls, self, in_cursor, &(item->uViewbox));
		break;
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
		err = TAnimateItem_UpdateTransform(in_cls, in_ccls, self, in_cursor, &(item->uTransform));
		break;
	case SLIM_SVG_SEITEM_TYPE_PATH:
		err = TAnimateItem_UpdatePath(in_cls, in_ccls, self, in_cursor, &(item->uPath));
		break;
	case SLIM_SVG_SEITEM_TYPE_RECT:
		err = TAnimateItem_UpdateRect(in_cls, in_ccls, self, in_cursor, &(item->uRect));
		break;
	case SLIM_SVG_SEITEM_TYPE_LINE:
		err = TAnimateItem_UpdateLine(in_cls, in_ccls, self, in_cursor, &(item->uLine));
		break;
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
		err = TAnimateItem_UpdateCircle(in_cls, in_ccls, self, in_cursor, &(item->uCircle));
		break;
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
		err = TAnimateItem_UpdateEllipse(in_cls, in_ccls, self, in_cursor, &(item->uEllipse));
		break;
	case SLIM_SVG_SEITEM_TYPE_STAR:
		err = TAnimateItem_UpdateStar(in_cls, in_ccls, self, in_cursor, &(item->uStar));
		break;
	case SLIM_SVG_SEITEM_TYPE_TEXT:
		err = TAnimateItem_UpdateText(in_cls, in_ccls, self, in_cursor, &(item->uText));
		break;
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		err = TAnimateItem_UpdateMotion(in_cls, in_ccls, self, in_cursor, &(item->uMotion));
		break;
	case SLIM_SVG_SEITEM_TYPE_OFFLEN:
		err = TAnimateItem_UpdateOfflen(in_cls, in_ccls, self, in_cursor, &(item->uOfflen));
		break;
	case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
		/* do nothing */
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false); /* TODO: impl other types */
		err = SLIM_E_GENERIC;
		break;
	}
	TSideEffect_UnlockItem(in_cls, self, self->fSEItem);

	return err;
}



slim_bool
SideEffect_Initialize(TSideEffectClass* in_cls)
{
	slim_bool ok;
	slim_fxp  vdist;
	slim_int  depth_limit;

	in_cls->fRoot = slim_pix_nil;

	ok = TTree_Initialize(&(in_cls->fAllocator));
	if (!ok) {
		return slim_false;
	}

	ok = TLinearArray_Initialize(&(in_cls->fValues), sizeof(TSVGValue));
	if (!ok) {
		TTree_Finalize(&(in_cls->fAllocator));
		return slim_false;
	}

	SLIM_FXP_SET_INT(vdist, 2);
	depth_limit = 6;
	ok = PathLiner_Initialize(&(in_cls->fLinerClass), depth_limit, vdist);
	if (!ok) {
		TTree_Finalize(&(in_cls->fAllocator));
		TLinearArray_Finalize(&(in_cls->fValues));
		SLIM_SVG_TRACE();
		return slim_false;
	}

	return slim_true;
}

static void
SideEffect_FinalizeItems(TSideEffectClass *in_cls)
{
	slim_pix se, ipix;
	TSideEffectItem* item;

	if (slim_pix_nil == in_cls->fRoot)
		return;
	se = TTree_FirstChild(&(in_cls->fAllocator), in_cls->fRoot);
	while (slim_pix_nil != se) {
		ipix = TTree_FirstChild(&(in_cls->fAllocator), se);
		while (slim_pix_nil != ipix) {
			item = TTree_LockItem(&(in_cls->fAllocator), ipix);
			if (item->uBase.fType == SLIM_SVG_SEITEM_TYPE_OFFLEN) {
				if (item->uOfflen.fCurrentString) {
					TFixedString_Delete(item->uOfflen.fCurrentString);
					item->uOfflen.fCurrentString = slim_nil;
				}
			}
			TTree_UnlockItem(&(in_cls->fAllocator), ipix);
			ipix = TTree_Next(&(in_cls->fAllocator), ipix);
		}
		se = TTree_Next(&(in_cls->fAllocator), se);
	}
}

void
SideEffect_Finalize(TSideEffectClass* in_cls)
{
	SideEffect_FinalizeItems(in_cls);
	TLinearArray_Finalize(&(in_cls->fValues));
	TTree_Finalize(&(in_cls->fAllocator));
	PathLiner_Finalize(&(in_cls->fLinerClass));
}

slim_pix
SideEffect_NewAnimateItem(TSideEffectClass* in_cls)
{
	slim_pix pix;
	TAnimateItem* item;

	pix = TTree_ZeroNewItem(&(in_cls->fAllocator), sizeof(TAnimateItem));
	if (!pix) {
		return slim_pix_nil;
	}

	item = TTree_LocateItem(&(in_cls->fAllocator), pix);
	TAnimateItem_Clear(in_cls, item);
	TTree_UnlocateItem(&(in_cls->fAllocator), pix);

	return pix;
}


slim_int
SideEffect_ItemSize(slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_SEITEM_TYPE_VALUE:
		return sizeof(TSideEffectItem_Value);
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
		return sizeof(TSideEffectItem_RectInfo);
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
		return sizeof(TSideEffectItem_Viewbox);
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
		return sizeof(TSideEffectItem_Transform);
	case SLIM_SVG_SEITEM_TYPE_RECT:
		return sizeof(TSideEffectItem_Rect);
	case SLIM_SVG_SEITEM_TYPE_LINE:
		return sizeof(TSideEffectItem_Line);
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
		return sizeof(TSideEffectItem_Circle);
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
		return sizeof(TSideEffectItem_Ellipse);
	case SLIM_SVG_SEITEM_TYPE_STAR:
		return sizeof(TSideEffectItem_Star);
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		return sizeof(TSideEffectItem_Motion);
	case SLIM_SVG_SEITEM_TYPE_PATH:
		return sizeof(TSideEffectItem_Path);
	case SLIM_SVG_SEITEM_TYPE_TEXT:
		return sizeof(TSideEffectItem_Text);
	case SLIM_SVG_SEITEM_TYPE_OFFLEN:
		return sizeof(TSideEffectItem_Offlen);
	case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
		return sizeof(TSideEffectItem_Base);
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}

static slim_bool
SideEffect_TypeIsShape(slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_SEITEM_TYPE_PATH:
	case SLIM_SVG_SEITEM_TYPE_RECT:
	case SLIM_SVG_SEITEM_TYPE_LINE:
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
	case SLIM_SVG_SEITEM_TYPE_STAR:
		return slim_true;
	default:
		return slim_false;
	}
}

static slim_bool
SideEffect_TypeIsUnique(slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
	case SLIM_SVG_SEITEM_TYPE_SHAPE:
	case SLIM_SVG_SEITEM_TYPE_RECT:
	case SLIM_SVG_SEITEM_TYPE_LINE:
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
	case SLIM_SVG_SEITEM_TYPE_STAR:
	case SLIM_SVG_SEITEM_TYPE_PATH:
	case SLIM_SVG_SEITEM_TYPE_TEXT:
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		return slim_true;
	default:
		return slim_false;
	}
}

static slim_bool
TSideEffectItem_ItemTypeMatch(TSideEffectItem* self, slim_int in_type)
{
	if (SLIM_SVG_SEITEM_TYPE_SHAPE == in_type) {
		/* handle abstract "shape" type */
		return SideEffect_TypeIsShape(self->uBase.fType);
	} else {
		return (in_type == self->uBase.fType);
	}
}

static slim_bool
TSideEffectItem_ItemNameMatch(TSideEffectItem* self, slim_int in_name)
{
	return (in_name == self->uBase.fName);
}

static slim_bool
TSideEffectItem_ItemTypeUnique(TSideEffectItem* self)
{
	return SideEffect_TypeIsUnique(self->uBase.fType);
}


slim_pix
TSideEffect_LookUpSEItemByType(TSideEffectClass* in_cls, TSideEffect* self, slim_int in_type)
{
	slim_pix pix;
	TSideEffectItem* item;

	SLIM_ASSERT(SideEffect_TypeIsUnique(in_type));

	pix = TSideEffect_FirstItem(in_cls, self);

	while (pix) {
		slim_bool found;

		item = TSideEffect_LocateItem(in_cls, self, pix);
		found = TSideEffectItem_ItemTypeMatch(item, in_type);
		TSideEffect_UnlocateItem(in_cls, self, pix);

		if (found) {
			break; 
		}

		pix = TSideEffect_NextItem(in_cls, self, pix);
	}

	return pix;
}

slim_pix
TSideEffect_LookUpSEItem(TSideEffectClass* in_cls, TSideEffect* self, slim_int in_type, slim_int in_name)
{
	slim_pix pix;
	TSideEffectItem* item;
	
	pix = TSideEffect_FirstItem(in_cls, self);

	while (pix) {
		slim_bool found;

		item = TSideEffect_LocateItem(in_cls, self, pix);
		found = TSideEffectItem_ItemTypeMatch(item, in_type) && 
			(TSideEffectItem_ItemTypeUnique(item) || TSideEffectItem_ItemNameMatch(item, in_name));
		TSideEffect_UnlocateItem(in_cls, self, pix);

		if (found) {
			break; 
		}

		pix = TSideEffect_NextItem(in_cls, self, pix);
	}

	return pix;
}
slim_int
SideEffect_ItemType(slim_int in_elm_id, slim_int in_attr_id)
{
	slim_int type;

	if (SLIM_TKID_SVGAT_transform == in_attr_id){
		return SLIM_SVG_SEITEM_TYPE_TRANSFORM;
	}

	type = slim_svg_value_type(in_elm_id, in_attr_id);
	if (SLIM_SVG_VALUE_TYPE_PAINT == type || SLIM_SVG_VALUE_TYPE_COLOR == type){
		return SLIM_SVG_SEITEM_TYPE_VALUE;
	}

	switch (in_elm_id) {
	case SLIM_TKID_SVGEL_rect:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_width:
		case SLIM_TKID_SVGAT_height:
		case SLIM_TKID_SVGAT_x:
		case SLIM_TKID_SVGAT_y:
		case SLIM_TKID_SVGAT_rx:
		case SLIM_TKID_SVGAT_ry:
			return SLIM_SVG_SEITEM_TYPE_RECT;
		}
		break;
	case SLIM_TKID_SVGEL_line:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x1:
		case SLIM_TKID_SVGAT_y1:
		case SLIM_TKID_SVGAT_x2:
		case SLIM_TKID_SVGAT_y2:
			return SLIM_SVG_SEITEM_TYPE_LINE;
		}
		break;
	case SLIM_TKID_SVGEL_circle:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_cx:
		case SLIM_TKID_SVGAT_cy:
		case SLIM_TKID_SVGAT_r:
			return SLIM_SVG_SEITEM_TYPE_CIRCLE;
		}
		break;
	case SLIM_TKID_SVGEL_ellipse:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_cx:
		case SLIM_TKID_SVGAT_cy:
		case SLIM_TKID_SVGAT_rx:
		case SLIM_TKID_SVGAT_ry:
			return SLIM_SVG_SEITEM_TYPE_ELLIPSE;
		}
		break;
	case SLIM_TKID_SVGEL_star:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_cx:
		case SLIM_TKID_SVGAT_cy:
		case SLIM_TKID_SVGAT_or:
		case SLIM_TKID_SVGAT_ir:
			return SLIM_SVG_SEITEM_TYPE_STAR;
		}
		break;
	case SLIM_TKID_SVGEL_path:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_d:
			return SLIM_SVG_SEITEM_TYPE_PATH;
		}
		break;
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_polyline:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_points:
			return SLIM_SVG_SEITEM_TYPE_PATH;
		}
		break;
	case SLIM_TKID_SVGEL_text:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x:
		case SLIM_TKID_SVGAT_y:
		case SLIM_TKID_SVGAT_dx:
		case SLIM_TKID_SVGAT_dy:
		case SLIM_TKID_SVGAT_rotate:
			return SLIM_SVG_SEITEM_TYPE_TEXT;
		case SLIM_TKID_SVGAT_text:
			return SLIM_SVG_SEITEM_TYPE_OFFLEN;
		}
		break;
	case SLIM_TKID_SVGEL_svg:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x:
		case SLIM_TKID_SVGAT_y:
		case SLIM_TKID_SVGAT_width:
		case SLIM_TKID_SVGAT_height:
			return SLIM_SVG_SEITEM_TYPE_RECTINFO;
		case SLIM_TKID_SVGAT_viewBox:
			return SLIM_SVG_SEITEM_TYPE_VIEWBOX;
		}
		break;
	case SLIM_TKID_SVGEL_a:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_href:
		case SLIM_TKID_SVGAT_xlink_href:
		case SLIM_TKID_SVGAT_target:
			return SLIM_SVG_SEITEM_TYPE_OFFLEN;
		}
		break;
	case SLIM_TKID_SVGEL_image:
	case SLIM_TKID_SVGEL_use:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x:
		case SLIM_TKID_SVGAT_y:
		case SLIM_TKID_SVGAT_width:
		case SLIM_TKID_SVGAT_height:
			return SLIM_SVG_SEITEM_TYPE_RECTINFO;
		case SLIM_TKID_SVGAT_href:
		case SLIM_TKID_SVGAT_xlink_href:
			return SLIM_SVG_SEITEM_TYPE_OFFLEN;
		}
		break;
	default:
		/* TODO: imple other shapes */
		;
	}

	/* ? is_attr_animatable contains is_attr_animatable_prop.. */
	if (slim_svg_is_attr_animatable_prop(in_elm_id, in_attr_id) || slim_svg_is_attr_animatable(in_elm_id, in_attr_id)) {
		return SLIM_SVG_SEITEM_TYPE_VALUE;
	}

	return SLIM_SVG_SEITEM_TYPE_UNKNOWN;
}

slim_int
SideEffect_ItemTypeByAnimateType(slim_int in_anim_type, slim_int in_elm_id, slim_int in_attr_id, slim_int* out_type)
{
	slim_int type;

	switch (in_anim_type) {
	case SLIM_SMIL_ANIMATION_TYPE_ANIMATETRANSFORM:
		if (SLIM_TKID_SVGAT_transform == in_attr_id) {
			*out_type = SLIM_SVG_SEITEM_TYPE_TRANSFORM;
			return SLIM_E_OK;
		}
		return SLIM_E_INVAL;
	case SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION:
		*out_type = SLIM_SVG_SEITEM_TYPE_MOTION;
		return SLIM_E_OK;
	case SLIM_SMIL_ANIMATION_TYPE_ANIMATECOLOR:
		type = slim_svg_value_type(in_elm_id, in_attr_id);
		if (SLIM_SVG_VALUE_TYPE_PAINT != type && SLIM_SVG_VALUE_TYPE_COLOR != type)
			return SLIM_E_INVAL;
		*out_type = SLIM_SVG_SEITEM_TYPE_VALUE;
		return SLIM_E_OK;
	case SLIM_SMIL_ANIMATION_TYPE_ANIMATE:
	case SLIM_SMIL_ANIMATION_TYPE_SET:
		if (SLIM_TKID_SVGAT_transform == in_attr_id) /* TODO: check other attributes */
			return SLIM_E_INVAL;
		*out_type =  SideEffect_ItemType(in_elm_id, in_attr_id);
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}
}

#include "slim_svg_side_effect_switchs.inl"

void
TSideEffect_ItemSetColor(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TColor in_color)
{
	TSideEffectItem* item;

	item = TSideEffect_LocateItem(in_cls, self, in_ipix);
	item->uValue.fCurrent.uColor = in_color;
	item->uValue.fUpdateCount++;
	TSideEffect_UnlocateItem(in_cls, self, in_ipix);
}

void
TSideEffect_ItemSetPaint(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TPaintInfo *in_val)
{
	TSideEffectItem* item;

	item = TSideEffect_LocateItem(in_cls, self, in_ipix);
	item->uValue.fCurrent.uPaint = *in_val;
	item->uValue.fUpdateCount++;
	TSideEffect_UnlocateItem(in_cls, self, in_ipix);
}

void
TSideEffect_ItemSetValue(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TSVGValue *in_val)
{
	TSideEffectItem* item;

	item = TSideEffect_LocateItem(in_cls, self, in_ipix);
	item->uValue.fCurrent= *in_val;
	item->uValue.fUpdateCount++;
	TSideEffect_UnlocateItem(in_cls, self, in_ipix);
}

void
TSideEffect_ItemSetViewbox(TSideEffectClass *in_cls, TSideEffect *self, TFXPCodeClass *in_ccls, slim_pix in_ipix, TFXPRect *in_r)
{
	TSideEffectItem* item;
	item = TSideEffect_LocateItem(in_cls, self, in_ipix);
	slim_svg_set_fxprect_code(in_r, &item->uViewbox.fCurrent, in_ccls);
	TSideEffect_UnlocateItem(in_cls, self, in_ipix);
}

void
TSideEffect_ItemSetTransform(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TFXPTransform *in_trans)
{
	TSideEffectItem* item;
	item = TSideEffect_LocateItem(in_cls, self, in_ipix);
	item->uTransform.fCurrent = *in_trans;
	TSideEffect_UnlocateItem(in_cls, self, in_ipix);
}

slim_int
TSideEffectItem_OfflenSetCurrentStringSS(TSideEffectItem *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TFixedString newstr;

	err = SLIM_E_OK;
	SLIM_ASSERT(self->uBase.fType == SLIM_SVG_SEITEM_TYPE_OFFLEN);
	newstr = FixedString_NewSS(in_s, in_len);
	if (!newstr)
		return SLIM_E_NOMEM;
	if (self->uOfflen.fCurrentString)
		TFixedString_Delete(self->uOfflen.fCurrentString);
	self->uOfflen.fCurrentString = newstr;
	self->uOfflen.fNeedApply = slim_true;
	return err;
}

slim_int
TSideEffect_ItemSetCurrentStringSS(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, slim_char *in_s, slim_int in_len)
{
	TSideEffectItem* item;
	slim_int err;

	item = TSideEffect_LockItem(in_cls, self, in_ipix);
	err = TSideEffectItem_OfflenSetCurrentStringSS(item, in_s, in_len);
	TSideEffect_UnlockItem(in_cls, self, in_ipix);
	return err;
}

void
TSideEffect_ItemSetFXPToCode(TSideEffectClass *in_cls, TSideEffect *self, TFXPCodeClass *in_ccls, slim_pix in_ipix, slim_int in_elem_id, slim_int in_attr_id, slim_fxp in_q)
{
	TSideEffectItem* item;

	SLIM_ASSERT(in_elem_id == SLIM_TKID_SVGEL_text);
	item = TSideEffect_LocateItem(in_cls, self, in_ipix);
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_x:
		TTextPosition_SetXAt(&item->uText.fCurrent, in_ccls, 0, in_q);
		break;
	case SLIM_TKID_SVGAT_y:
		TTextPosition_SetYAt(&item->uText.fCurrent, in_ccls, 0, in_q);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TSideEffect_UnlocateItem(in_cls, self, in_ipix);
}

void
TSideEffect_ItemSetOfflen(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, slim_int in_off, slim_int in_len)
{
	TSideEffectItem* item;

	item = TSideEffect_LockItem(in_cls, self, in_ipix);
	item->uOfflen.fCurrent.off = in_off;
	item->uOfflen.fCurrent.len = in_len;
	item->uOfflen.fNeedApply = slim_true;
	TSideEffect_UnlockItem(in_cls, self, in_ipix);
}




static slim_bool
SideEffect_SideEffectSetup(TSideEffectClass* in_cls, TSideEffect* self)
{
	TTree* tree;

	tree = &(in_cls->fAllocator);

	if (slim_pix_nil == in_cls->fRoot) {
		in_cls->fRoot = TTree_NewItem(tree, 1);
		if (slim_pix_nil == in_cls->fRoot) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}

	if (!self->fList) {
		self->fList = TTree_NewItem(tree, 1);
		if (!self->fList) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
		TTree_ChainChildLast(tree, in_cls->fRoot, self->fList);
	}

	return slim_true;
}

/* TOOD: rename */
slim_pix
TSideEffect_NewItem(TSideEffectClass* in_cls, TSideEffect* self, slim_int in_type, slim_int in_name)
{
	slim_bool ok;
	slim_pix pix;

	TSideEffectItem* item;
	TTree* tree;

	ok = SideEffect_SideEffectSetup(in_cls, self);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	tree = &(in_cls->fAllocator);

	pix = TTree_NewItem(tree, SideEffect_ItemSize(in_type));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	TTree_ChainChildLast(tree, self->fList, pix);

	item = TSideEffect_LocateItem(in_cls, self, pix);
	item->uBase.fType = in_type;
	item->uBase.fName = in_name;
	TSideEffect_UnlocateItem(in_cls, self, pix);

	return pix;
}

void
TSideEffect_RemoveItem(TSideEffectClass* in_cls, TSideEffect* self, slim_pix in_pix)
{
	TTree_Remove(&(in_cls->fAllocator), in_pix);
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
