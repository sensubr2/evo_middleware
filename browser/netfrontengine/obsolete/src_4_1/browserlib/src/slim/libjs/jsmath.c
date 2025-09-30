/*
	jsmath.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

slim_char *
TJSMathObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Math;
}

void
TJSMathObject_abs(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	switch(TJSValue_Type(&v)) {
/*	case JS_PRM_NAN:
		break;*/
	case JS_PRM_MINUSZERO:
		TJSValue_SetInt(&v, 0);
		break;
	case JS_PRM_INT:
		v.uInt.fInt = js_abs(v.uInt.fInt);
		break;
	case JS_PRM_DOUBLE:
		v.uDouble.fDouble = js_fabs(v.uDouble.fDouble);
		break;
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetPositiveInfinity(&v);
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_ceil(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_double dbl;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	if (TJSValue_IsDouble(&v)) {
		dbl = TJSValue_Double(&v);
		if (dbl > JS_DBL(-1) && dbl < JS_DBL(0)) {
			TJSValue_SetMinusZero(&v);
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_ceil(dbl));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_floor(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	TJSValue_floor(&v, TJSThread_Context(in_thrd), &v);
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_max(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v, vb, *vp;
	slim_int i, len;
	TJSRegArrayVisit visit;

	len = TJSRegArray_Length(in_reg);
	for(i = 0; i < len; i++) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, i, slim_nil))
			return;
	}

	TJSValue_SetNegativeInfinity(&v);
	len = TJSRegArray_BeginVisit(in_reg, 0, &visit);
	for(i = 0; i < len; i++) {
		vp = TJSRegArray_VisitAt(in_reg, i, &visit);
		SLIM_ASSERT(TJSValue_IsNumber(vp));
		if (TJSValue_IsNaN(vp)) {
			TJSValue_SetNaN(&v);
			break;
		}
		TJSValue_abstractLess(in_thrd, &v, vp, TJSThread_Context(in_thrd), &vb);
		if (TJSValue_IsTrue(&vb) || (TJSValue_IsMinusZero(&v) && TJSValue_IsPlusZero(vp)))
			v = *vp;
	}
	if (len > 0)
		TJSRegArray_EndVisit(in_reg, &visit);
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_min(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v, v1, vb;
	slim_int i, len;

	len = TJSRegArray_Length(in_reg);
	for(i = 0; i < len; i++) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, i, slim_nil))
			return;
	}

	TJSValue_SetPositiveInfinity(&v);
	for(i = 0; i < len; i++) {
		TJSRegArray_GetItem(in_reg, i, &v1);
		if (TJSValue_IsNaN(&v1)) {
			TJSValue_SetNaN(&v);
			break;
		}
		TJSValue_abstractLess(in_thrd, &v1, &v, TJSThread_Context(in_thrd), &vb);
		if (TJSValue_IsTrue(&vb) || (TJSValue_IsMinusZero(&v1) && TJSValue_IsPlusZero(&v)))
			v = v1;
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_random(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_int len, val;

	len = TJSRegArray_Length(in_reg);

	if (len >= 1 && TJSThread_CheckSupportESMP(in_thrd)) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
			return;
		val = TJSValue_ToInt32(&v, TJSThread_Context(in_thrd));
		if (val >= 0) {
			TJSValue_SetInt(&v, slim_random(val));
		} else {
			TJSThread_SetRangeError(in_thrd);
			return;
		}
	} else {
		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, (slim_double)js_random() / JS_RAND_MAX);
	}

	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_round(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_double dbl;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	if (TJSValue_IsDouble(&v)) {
		dbl = TJSValue_Double(&v);
		if (dbl > JS_DBL(0) && dbl < JS_CNST_1_DIV_2) {
			TJSValue_SetInt(&v, 0);
		} else if (dbl >= -JS_CNST_1_DIV_2 && dbl < JS_DBL(0)) {
			TJSValue_SetMinusZero(&v);
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_round(dbl));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_acos(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_double dbl;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	switch(TJSValue_Type(&v)) {
/*	case JS_PRM_NAN:
		break; */
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetNaN(&v);
		break;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
	case JS_PRM_DOUBLE:
		dbl = TJSValue_ToDouble(&v);
		if (dbl < -1 || dbl > 1) {
			TJSValue_SetNaN(&v);
		} else if (dbl == 1) {
			TJSValue_SetInt(&v, 0); /* +0 */
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_acos(dbl));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_asin(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_double dbl;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	switch(TJSValue_Type(&v)) {
/*	case JS_PRM_NAN:
	case JS_PRM_MINUSZERO:
		break;*/
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetNaN(&v);
		break;
	case JS_PRM_INT:
	case JS_PRM_DOUBLE:
		dbl = TJSValue_ToDouble(&v);
		if (dbl < -1 || dbl > 1) {
			TJSValue_SetNaN(&v);
		} else if (dbl == 0) {
			TJSValue_SetInt(&v, 0); /* +0 */
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_asin(dbl));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_atan(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_double dbl;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	switch(TJSValue_Type(&v)) {
/*	case JS_PRM_NAN:
	case JS_PRM_MINUSZERO:
		break;*/
	case JS_PRM_POSITIVEINFINITY:
		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, JS_CNST_PI_DIV_2);
		break;
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, -JS_CNST_PI_DIV_2);
		break;
	case JS_PRM_INT:
	case JS_PRM_DOUBLE:
		dbl = TJSValue_ToDouble(&v);
		if (dbl == JS_DBL(0)) {
			TJSValue_SetInt(&v, 0); /* +0 */
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_atan(dbl));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_atan2(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					TJSRegArray *in_reg)
{
	TJSValue v0, v1;
	slim_double dbl0;
	slim_bool pos0;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v0) ||
		!TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v1))
		return;

	pos0 = TJSValue_IsPositive(&v0);

	if (TJSValue_IsNaN(&v0) || TJSValue_IsNaN(&v1)) {
		TJSValue_SetNaN(&v0);
	} else if (!TJSValue_IsZero(&v0) && TJSValue_IsZero(&v1)) {
		TJSValue_FromDouble(&v0, JS_PRM_DOUBLE, (pos0) ? JS_CNST_PI_DIV_2 : -JS_CNST_PI_DIV_2);
	} else if (!TJSValue_IsZero(&v0) && !TJSValue_IsZero(&v1) && TJSValue_IsFinite(&v1)) {
		if (TJSValue_IsFinite(&v0)) {
			dbl0 = js_atan2(TJSValue_ToDouble(&v0), TJSValue_ToDouble(&v1));
			TJSValue_FromDouble(&v0, JS_PRM_DOUBLE, dbl0);
		} else {
			TJSValue_FromDouble(&v0, JS_PRM_DOUBLE, (pos0) ? JS_CNST_PI_DIV_2 : -JS_CNST_PI_DIV_2);
		}
	} else if (!TJSValue_IsFinite(&v0) && !TJSValue_IsFinite(&v1)) {
		SLIM_ASSERT(!TJSValue_IsFinite(&v0));
		dbl0 = (TJSValue_IsPositive(&v1)) ? JS_CNST_PI_DIV_4 : JS_CNST_PI_3_DIV_4;
		TJSValue_FromDouble(&v0, JS_PRM_DOUBLE, (pos0) ? dbl0 : -dbl0);
	} else {
		dbl0 = (TJSValue_IsPositive(&v1)) ? JS_DBL(0) : JS_CNST_PI;
		TJSValue_FromDouble(&v0, JS_PRM_DOUBLE, (pos0) ? dbl0 : -dbl0);
	}
	TJSThread_ReturnSet(in_thrd, &v0);
}

void
TJSMathObject_cos(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	if (!TJSValue_IsFinite(&v)) {
		TJSValue_SetNaN(&v);
	} else if (TJSValue_IsZero(&v)) {
		TJSValue_SetInt(&v, 1);
	} else {
		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_cos(TJSValue_ToDouble(&v)));
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_exp(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	switch(TJSValue_Type(&v)) {
/*	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
		break;*/
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetInt(&v, 0);
		break;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
	case JS_PRM_DOUBLE:
		if (TJSValue_IsZero(&v)) {
			TJSValue_SetInt(&v, 1);
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_exp(TJSValue_ToDouble(&v)));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_log(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;
	slim_double dbl;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	switch(TJSValue_Type(&v)) {
/*	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
		break;*/
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetNaN(&v);
		break;
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		dbl = TJSValue_ToDouble(&v);
		if (dbl < 0) {
			TJSValue_SetNaN(&v);
		} else if (dbl == 0) {
			TJSValue_SetNegativeInfinity(&v);
		} else if (dbl == JS_DBL(1)) {
			TJSValue_SetInt(&v, 0);/* +0 */
		} else {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_log(dbl));
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_pow(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v0, v1, v;
	slim_double dbl0, dbl1;
	slim_int abs1;
	slim_bool pos;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v0) ||
		!TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v1))
		return;

	if (TJSValue_IsZero(&v1)) {
		TJSValue_SetInt(&v, 1);
	} else if (TJSValue_IsNaN(&v0) || TJSValue_IsNaN(&v1)) {
		TJSValue_SetNaN(&v);
	} else if (!TJSValue_IsFinite(&v0) || TJSValue_IsZero(&v0) ||
		!TJSValue_IsFinite(&v1)) {/* +/- Infinity */
		abs1 = TJSValue_abs1(&v0);
		if (abs1 == 0) {
			/* abs(v0) == 1 && (v1 == +Inf || v1 == -Inf) */
			TJSValue_SetNaN(&v);
		} else {
			pos = TJSValue_IsPositive(&v1);
			if ((abs1 > 0 && pos) || (abs1 < 0 && !pos)) {
				TJSValue_SetPositiveInfinity(&v);
			} else {
				TJSValue_SetInt(&v, 0);
			}
		}
		if (!TJSValue_IsPositive(&v0) && TJSValue_IsOddInteger(&v1))
			TJSValue_unaryMinus(&v, TJSThread_Context(in_thrd), &v);
	} else if (!TJSValue_IsPositive(&v0) && !TJSValue_IsInteger(&v1)) {
		TJSValue_SetNaN(&v);
	} else {
		dbl0 = TJSValue_ToDouble(&v0);
		dbl1 = TJSValue_ToDouble(&v1);

		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_pow(dbl0, dbl1));
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_sin(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	if (!TJSValue_IsFinite(&v)) {
		TJSValue_SetNaN(&v);
	} else if (!TJSValue_IsZero(&v)) {
		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_sin(TJSValue_ToDouble(&v)));
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_sqrt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	if (!TJSValue_IsFinite(&v)) {
		if (TJSValue_IsNegativeInfinity(&v))
			TJSValue_SetNaN(&v);
	} else if (!TJSValue_IsZero(&v)) {
		if (TJSValue_IsPositive(&v)) {
			TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_sqrt(TJSValue_ToDouble(&v)));
		} else {
			TJSValue_SetNaN(&v);
		}
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSMathObject_tan(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
				  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	if (!TJSValue_IsFinite(&v)) {
		TJSValue_SetNaN(&v);
	} else if (!TJSValue_IsZero(&v)) {
		TJSValue_FromDouble(&v, JS_PRM_DOUBLE, js_tan(TJSValue_ToDouble(&v)));
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

TJSObject
JSMathObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject self, object_prototype;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (!self)
		return self;
	TJSObject_SetPrototype(classe, self, object_prototype);
	TJSObject_SetClass(classe, self, classe->fJSMathObjectClass);

	TJSValue_SetDouble(&v, JS_CNST_E);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_E, SLIM_TKLEN_JSTOKEN_E, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_LN10);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_LN10, SLIM_TKLEN_JSTOKEN_LN10, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_LN2);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_LN2, SLIM_TKLEN_JSTOKEN_LN2, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_LOG2E);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_LOG2E, SLIM_TKLEN_JSTOKEN_LOG2E, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_LOG10E);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_LOG10E, SLIM_TKLEN_JSTOKEN_LOG10E, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_PI);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_PI, SLIM_TKLEN_JSTOKEN_PI, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_SQRT1_2);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_SQRT1_2, SLIM_TKLEN_JSTOKEN_SQRT1_2, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	TJSValue_SetDouble(&v, JS_CNST_SQRT2);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_SQRT2, SLIM_TKLEN_JSTOKEN_SQRT2, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		goto memory_error;

	if (TJSThread_CheckSupportESMP(in_thrd)) {
		if (!TJSObject_PutSS_SS(in_thrd, self, SLIM_T("version"), 7, SLIM_T("1.1.1.1"), 7, JS_A_READONLY))
			goto memory_error;
	}

	if (!TJSObject_PutDelayCCodeObj(in_thrd, self, in_context_object, classe->fJSMathObject_BindFunction,
		classe->fJSMathObject_Size_BindFunction))
		goto memory_error;
	return self;

memory_error:
	TJSObject_GCUnlock(classe, self);
	return js_obj_nil;
}

slim_bool
JSMathObject_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)classe->fJSDelayObject_Math);
	return TJSObject_PutSS(in_thrd, in_obj, SLIM_TKNAM_JSTOKEN_Math, SLIM_TKLEN_JSTOKEN_Math, &v, JS_A_DONTENUM);
}
#endif /* end !SLIM_CONFIG_LOOM */
