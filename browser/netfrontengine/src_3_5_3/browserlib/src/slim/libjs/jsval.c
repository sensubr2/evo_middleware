/*
	jsval.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>

#define JS_SHIFTMASK 0x1f

static void TJSValue_subtraction(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst);
static void TJSValue_multiplication(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst);
static void TJSValue_division(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst);

/* type */

static slim_int
TJSValue_NumberType(TJSValue *self)
{
	switch(TJSValue_Type(self)) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		return JS_TYPE_NUMBER;
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_BOOL:
	case JS_PRM_OBJECT:
		return TJSValue_Type(self);
	case JS_PRM_STRING:
		return JS_PRM_STRING;
	}
	SLIM_ASSERT(slim_false);
	return -1;
}

slim_char *
TJSValue_TypeCSLength(TJSValue *self, slim_int *out_len)
{
	TJSClass *classe;
	TJSObject obj;
	slim_int type;

	type = TJSValue_Type(self);
	switch(type) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		if (out_len) {
			*out_len = SLIM_TKLEN_JSTOKEN_number;
		}
		return SLIM_TKNAM_JSTOKEN_number;
	case JS_PRM_UNDEFINED:
	case JS_PRM_BOOL:
	case JS_PRM_STRING:
		if (out_len) {
			*out_len = JSPRM_GetItemNameLen(type);
		}
		return JSPRM_GetItemName(type);
	case JS_PRM_NULL:
		if (out_len) {
			*out_len = SLIM_TKLEN_JSTOKEN_object;
		}
		return SLIM_TKNAM_JSTOKEN_object;
	case JS_PRM_OBJECT:
		classe = TJSValue_ObjClass(self);
		obj = TJSValue_Obj(self);
		return (*TJSObject_Class(classe, obj)->fTypeofProc)(classe, obj, out_len);
	}
	SLIM_ASSERT(slim_false);
	if (out_len) {
		*out_len = SLIM_TKLEN_JSTOKEN_undefined;
	}
	return SLIM_TKNAM_JSTOKEN_undefined;
}

/* double */

void
TJSValue_FromDouble(TJSValue *out_dst, slim_int in_type, slim_double in_dbl)
{
	switch(in_type) {
	case JS_PRM_INT:
		if (in_dbl >= JS_INT_MIN && in_dbl <= JS_INT_MAX) {
			TJSValue_SetInt(out_dst, js_dtoi(in_dbl));
			return;
		}
	case JS_PRM_DOUBLE:
		if (in_dbl > JS_DBL_MAX) {
			TJSValue_SetPositiveInfinity(out_dst);
			return;
		} else if (in_dbl < -JS_DBL_MAX) {
			TJSValue_SetNegativeInfinity(out_dst);
			return;
		} else if (in_dbl == JS_DBL(0)) {
			TJSValue_SetInt(out_dst, 0);
			return;
		}
		TJSValue_SetDouble(out_dst, in_dbl);
		return;
	case JS_PRM_MINUSZERO:
		out_dst->uInt.fInt = 0;
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_NAN:
		out_dst->uBase.fType = in_type;
		return;
	}
	TJSValue_SetUndefined(out_dst);
	SLIM_ASSERT(slim_false);
}

/* input is a finite number */
slim_double
TJSValue_ToDouble(TJSValue *in_v)
{
	SLIM_ASSERT(TJSValue_IsFinite(in_v));
	switch(TJSValue_Type(in_v)) {
	case JS_PRM_DOUBLE:
		return TJSValue_Double(in_v);
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		return (slim_double)TJSValue_Int(in_v);
	}
	return 0;
}

/*
	in_s must be a number.
	If in_s is +0, this function returns slim_true, 
	and if in_s is -0, it returns slim_false. 
*/
slim_bool
TJSValue_IsPositive(TJSValue *in_s)
{
	switch(TJSValue_Type(in_s)) {
	case JS_PRM_NAN:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
		return slim_false;
	case JS_PRM_INT:
		return TJSValue_Int(in_s) >= 0;
	case JS_PRM_DOUBLE:
		return TJSValue_Double(in_s) >= JS_DBL(0);
	case JS_PRM_POSITIVEINFINITY:
		return slim_true;
	}
	SLIM_ASSERT(slim_false);
	return slim_false;
}

slim_int
TJSValue_Sign(TJSValue *in_s, TJSContext in_cnt)
{
	TJSValue v;

	TJSValue_ToNumber(in_s, in_cnt, &v);
	switch(TJSValue_Type(&v)) {
	case JS_PRM_NAN:
		return 0;
	case JS_PRM_POSITIVEINFINITY:
		return 1;
	case JS_PRM_NEGATIVEINFINITY:
		return -1;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		return js_sign(TJSValue_Int(&v));
	case JS_PRM_DOUBLE:
		return js_sign(TJSValue_Double(&v));
	}
	SLIM_ASSERT(slim_false);
	return 0;
}

/* convert number type */

void
TJSValue_ToNumber(TJSValue *in_s, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_int len, charset;
	slim_char *str;
	TJSString js;
	slim_bool b;

	switch(TJSValue_Type(in_s)) {
	case JS_PRM_DOUBLE:
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
	case JS_PRM_INT:
		*out_dst = *in_s;
		return ;
	case JS_PRM_UNDEFINED:
	case JS_PRM_OBJECT:
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_NULL:
		TJSValue_SetInt(out_dst, 0);
		return;
	case JS_PRM_BOOL:
		b = TJSValue_Bool(in_s);
		TJSValue_SetInt(out_dst, b ? 1 : 0);
		return;
	case JS_PRM_STRING:
		js = TJSValue_JS(in_s);
		str = TJSString_Lock(js);
		len = TJSString_Length(js);
		charset = TJSContext_CharSet(in_cnt);
		js_util_tonumber(str, len, in_cnt, &str, &len, out_dst);
		js_i18n_skipspace(&str, &len, charset);
		TJSString_Unlock(js);
		if (len > 0) {
			TJSValue_SetNaN(out_dst);
		}
		return;
	}
	SLIM_ASSERT(slim_false);
}

/* integer */

void
TJSValue_ToInteger(TJSValue *in_s, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_ToNumber(in_s, in_cnt, out_dst);
	if (TJSValue_IsNaN(out_dst)) {
		TJSValue_SetInt(out_dst, 0);
	} else if (TJSValue_IsDouble(out_dst)) {
		TJSValue_FromDouble(out_dst, JS_PRM_INT,
			js_double_tointeger(TJSValue_Double(out_dst)));
	}
}

slim_bool
TJSValue_IsInteger(TJSValue *in_s)
{
	switch(TJSValue_Type(in_s)) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		return slim_false;/* ????? */
	case JS_PRM_DOUBLE:
		return js_double_tointeger(TJSValue_Double(in_s)) == TJSValue_Double(in_s);
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		return slim_true;
	}
	SLIM_ASSERT(slim_false);
	return slim_false;
}

slim_bool
TJSValue_IsOddInteger(TJSValue *in_s)
{
	switch(TJSValue_Type(in_s)) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		return slim_false;
	case JS_PRM_DOUBLE:
		return js_fmod(js_fabs(TJSValue_Double(in_s)), JS_DBL(2)) == JS_DBL(1);
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		return (TJSValue_Int(in_s) & 1) != 0;
	}
	SLIM_ASSERT(slim_false);
	return slim_false;
}

/*
	v1 = v1 modulo in_i;
	v0 += floor(v1 / in_i);
*/

void
TJSValue_AdjustInt(TJSValue *inout_v0, TJSValue *inout_v1, slim_int in_i, TJSContext in_cnt)
{
	TJSValue i, v;
	slim_int v1, quot, rem;

	if (!TJSContext_CheckUseDouble(in_cnt) && (TJSValue_IsInt(inout_v1) || TJSValue_IsMinusZero(inout_v1))) {
		v1 = TJSValue_Int(inout_v1);
		SLIM_ASSERT(in_i >= 1);
		quot = v1 / in_i;
		rem = v1 % in_i;
		/* round to -infinity */
		if (rem < 0) {
			quot--;
			rem += in_i;
		}
		SLIM_ASSERT(v1 == in_i * quot + rem);
		TJSValue_SetInt(inout_v1, rem);
		TJSValue_SetInt(&v, quot);
		TJSValue_additionNumber(inout_v0, &v, in_cnt, inout_v0);
		return;
	}

	TJSValue_SetInt(&i, in_i);
	TJSValue_division(inout_v1, &i, in_cnt, &v);
	TJSValue_floor(&v, in_cnt, &v);
	TJSValue_additionNumber(inout_v0, &v, in_cnt, inout_v0);
	TJSValue_multiplication(&v, &i, in_cnt, &v);
	TJSValue_subtraction(inout_v1, &v, in_cnt, inout_v1);
}

slim_int
TJSValue_ToInt32(TJSValue *in_s, TJSContext in_cnt)
{
	TJSValue v;
	slim_double dbl;

	TJSValue_ToNumber(in_s, in_cnt, &v);
	switch(TJSValue_Type(&v)) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
		return 0;
	case JS_PRM_INT:
		return TJSValue_Int(&v);
	case JS_PRM_DOUBLE:
		dbl = js_double_tointeger(TJSValue_Double(&v));
		dbl = js_fmod(dbl, JS_POW_2_32);
		if (dbl < 0)
			dbl += JS_POW_2_32;
		if (dbl >= JS_POW_2_31)
			dbl -= JS_POW_2_32;
		SLIM_ASSERT(dbl <= JS_INT_MAX && dbl >= JS_INT_MIN);
		return js_dtoi(dbl);
	}
	SLIM_ASSERT(slim_false);
	return 0;
}

/* in_v must be a number type. */

slim_bool
TJSValue_ClipInt32(TJSValue *in_v, slim_int *out_i)
{
	switch(TJSValue_Type(in_v)) {
	case JS_PRM_NAN:
		*out_i = 0;
		return slim_false;
	case JS_PRM_POSITIVEINFINITY:
		*out_i = JS_INT_MAX;
		return slim_false;
	case JS_PRM_NEGATIVEINFINITY:
		*out_i = JS_INT_MIN;
		return slim_false;
	case JS_PRM_DOUBLE:
		if (in_v->uDouble.fDouble >= JS_INT_MIN && in_v->uDouble.fDouble <= JS_INT_MAX) {
			if (out_i) *out_i = js_dtoi(in_v->uDouble.fDouble);
			return slim_true;
		}
		*out_i = (in_v->uDouble.fDouble > 0) ? JS_INT_MAX : JS_INT_MIN;
		return slim_false;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		if (out_i) *out_i = TJSValue_Int(in_v);
		return slim_true;
	default:;
		SLIM_ASSERT(slim_false);
	}
	*out_i = 0;
	return slim_false;
}

slim_word
TJSValue_ToUint32(TJSValue *in_v, TJSContext in_cnt)
{
	return (slim_word)TJSValue_ToInt32(in_v, in_cnt);
}

slim_int
TJSValue_ToUint16(TJSValue *in_v, TJSContext in_cnt)
{
	return TJSValue_ToUint32(in_v, in_cnt) & ((1 << 16) - 1);
}

/*
	array.length
 */

void
TJSValue_SetLength(TJSValue *self, slim_word in_len, TJSContext in_cnt)
{
	if (in_len <= JS_INT_MAX) {
		TJSValue_SetInt(self, (slim_int)in_len);
	} else if (!TJSContext_CheckUseDouble(in_cnt)) {
		TJSValue_SetInt(self, (slim_int)(in_len & 0x7fffffff));
	} else {
		TJSValue_SetDouble(self, (slim_double)in_len);
	}
}

slim_bool
TJSValue_ToLength(TJSValue *in_v, TJSContext in_cnt, slim_word *out_len)
{
	TJSValue v, v2;
	slim_word len;

	TJSValue_ToNumber(in_v, in_cnt, &v);
	len = TJSValue_ToUint32(&v, in_cnt);
	TJSValue_SetLength(&v2, len, in_cnt);
	if (out_len) *out_len = len;
	return TJSValue_strictEqual(&v, &v2, slim_nil);
}

/*
	array[index]
	in_v == -1	->	set in_v = in_l - 1,
	in_v == -2	->	set in_v = in_l - 2, etc. 
 */

slim_word
TJSValue_NormalizeIndex(TJSValue *in_v, slim_word in_l)
{
	slim_double dbl;
	slim_int i;
	slim_word abs;

	switch(TJSValue_Type(in_v)) {
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		i = TJSValue_Int(in_v);
		if (i < 0) {
			abs = (slim_word)(-i);
			if (in_l > abs)
				return in_l - abs;
			else
				return 0;
		} else {
			return SLIM_MIN((slim_word)i, in_l);
		}
	case JS_PRM_DOUBLE:
		dbl = TJSValue_Double(in_v);
		return (dbl < 0) ? (slim_word)(SLIM_MAX(dbl + in_l, 0)) : (slim_word)(SLIM_MIN(dbl, in_l));
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}

slim_word
TJSValue_NormalizeLength(TJSValue *in_v, slim_word in_max)
{
	slim_double dbl;
	slim_int i;
	SLIM_ASSERT(TJSValue_IsFinite(in_v));

	switch(TJSValue_Type(in_v)) {
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		i = TJSValue_Int(in_v);
		if (i < 0)
			return 0;
		else
			return SLIM_MIN((slim_word)i, in_max);
	case JS_PRM_DOUBLE:
		dbl = TJSValue_Double(in_v);
		dbl = SLIM_MAX(dbl, 0);
		return (slim_word)SLIM_MIN(dbl, in_max);
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}

/* boolean */

slim_bool
TJSValue_ToBoolean(TJSValue *in_s)
{
	slim_bool b;
	switch(TJSValue_Type(in_s)) {
	case JS_PRM_NAN:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
		b = slim_false;
		break;
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		b = slim_true;
		break;
	case JS_PRM_OBJECT:
		/* if (object) {} */
		if (TJSObject_InvokeIsUndetectable(TJSValue_ObjClass(in_s), TJSValue_Obj(in_s)))
			b = slim_false;
		else
			b = slim_true;
		break;
	case JS_PRM_DOUBLE:
		b = (TJSValue_Double(in_s) != JS_DBL(0));
		break;
	case JS_PRM_INT:
		b = (TJSValue_Int(in_s) != 0);
		break;
	case JS_PRM_BOOL:
		b = TJSValue_Bool(in_s);
		break;
	case JS_PRM_STRING:
		b = TJSString_Length(TJSValue_JS(in_s)) > 0;
		break;
	default:
		SLIM_ASSERT(slim_false);
		b = slim_false;
	}
	return b;
}

/* string */

TJSString
TJSValue_MakeString(TJSValue *in_v)
{
	TJSStringFormatCookie cookie;
	TJSString s;
	slim_bool b;

	s = JSString_NewSS(slim_nil, 0);
	if (!s)
		return slim_nil;
	TJSString_StartFormat(s, &cookie);
	b = TJSString_FormatTJSValue(s, &cookie, in_v);
	TJSString_EndFormat(s, &cookie);
	if (b)
		return s;

	TJSString_Delete(s);
	return slim_nil;
}

TJSString
TJSValue_ToString(TJSValue *in_v)
{
	TJSString str;

	if (TJSValue_IsString(in_v)) {
		str = JSString_NewJS(TJSValue_JS(in_v));
	} else {
		str = TJSValue_MakeString(in_v);
	}

	return str;
}

#ifdef SLIM_CONFIG_USE_HBBTV
TString
TJSValueString_ToTString(TJSValue *in_v)
{
	TString str;
	slim_char* s;
	
	if (TJSValue_IsString(in_v)) {
		s = TJSString_Lock(in_v->uString.fString);
		str = String_NewCS(s);
		TJSString_Unlock(in_v->uString.fString);
	} else {
		return slim_nil;
	}
	
	return str;
}
#endif /* SLIM_CONFIG_USE_HBBTV */


/* nstring */

void
TJSValue_SetNTS(TJSValue *self, TJSString in_js)
{
	TJSString_SetRefCount(in_js, TJSString_GetRefCount(in_js)-1);
	TJSValue_SetJS(self, in_js);
}

slim_bool
TJSValue_DeleteNTS(TJSValue *self) {
	if (TJSValue_IsString(self)) {
		/* If self's ref-count equals 0, delete it. */
		if (TJSString_Use(TJSValue_JS(self), 0) == 0)
			return slim_true;
	}
	return slim_false;
}

/* function object */

TJSObject
TJSValue_FObj(TJSValue *in_s)
{
	TJSObject obj;

	if (!TJSValue_IsObj(in_s))
		return js_obj_nil;
	obj = TJSValue_Obj(in_s);
	return (TJSObject_IsFunction(TJSValue_ObjClass(in_s), obj)) ? obj : js_obj_nil;
}

/* copy and delete */
/*
	(in_item == out_item) is allowed. 

	return slim_true	-> succeed to new string, etc. 
	return slim_false	-> fail to new string, etc. 
 */

slim_bool
TJSValue_Use(TJSValue *in_item, TJSValue *out_item)
{
	TJSString ts;
	TFixedString id;
	SLIM_ASSERT(in_item && out_item);

	switch(TJSValue_Type(in_item)) {
	case JS_PRM_STRING:
		ts = JSString_NewJS(in_item->uString.fString);
		if (ts) {
			TJSValue_SetJS(out_item, ts);
			return slim_true;
		} else {
			TJSValue_SetUndefined(out_item);
			return slim_false;
		}
	case JS_PRM_LID:
		id = FixedString_NewFS(in_item->uID.fID);
		if (id) {
			out_item->uBase.fType = JS_PRM_LID;
			out_item->uID.fIDFlag = in_item->uID.fIDFlag;
			out_item->uID.fID = id;
			out_item->uID.fLocalIndex = in_item->uID.fLocalIndex;
			return slim_true;
		} else {
			TJSValue_SetUndefined(out_item);
			return slim_false;
		}
	case JS_PRM_DELAYOBJECT:
		break;
	default:
		SLIM_ASSERT(slim_false);
		TJSValue_SetUndefined(out_item);
		return slim_false;
	case JS_PRM_GETTERSETTER:
	case JS_PRM_OBJECT:
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_BOOL:
	case JS_PRM_CCODE:;
	}
	*out_item = *in_item;
	return slim_true;
}

void
TJSValue_Delete(TJSValue *in_item)
{
	switch(TJSValue_Type(in_item)) {
	case JS_PRM_STRING:
		TJSString_Delete(TJSValue_JS(in_item));
		return;
	case JS_PRM_LID:
		TFixedString_Delete(in_item->uID.fID);
		return;
	case JS_PRM_DELAYOBJECT:
		return;
	default:
		SLIM_ASSERT(slim_false);
		return;
	case JS_PRM_GETTERSETTER:
	case JS_PRM_OBJECT:
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_BOOL:
	case JS_PRM_CCODE:
		return;
	}
}

void
TJSValue_additionNumber(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_double dbl0, dbl1;
	slim_int min_tp, i0, i1, i;

	SLIM_ASSERT(TJSValue_IsNumber(in_s0) && TJSValue_IsNumber(in_s1));

	min_tp = SLIM_MIN(TJSValue_Type(in_s0), TJSValue_Type(in_s1));
	switch(min_tp) {
	case JS_PRM_NAN:/* == 0 */
	case JS_PRM_POSITIVEINFINITY:/* == 1 */
	case JS_PRM_NEGATIVEINFINITY:/* == 2 */
		if (TJSValue_Type(in_s0) + TJSValue_Type(in_s1) == JS_PRM_POSITIVEINFINITY + JS_PRM_NEGATIVEINFINITY) {
			TJSValue_SetNaN(out_dst);
		} else {
			out_dst->uBase.fType = min_tp;
		}
		return;
	case JS_PRM_DOUBLE:
		break;
	case JS_PRM_INT:
		i0 = TJSValue_Int(in_s0);
		i1 = TJSValue_Int(in_s1);
		i = i0 + i1;
		if (TJSContext_CheckUseDouble(in_cnt)) {
			if (i0 >= 0) {
				if (i < i1)
					break;	/* integer overflow */
			} else if (i >= i1)
				break;	/* integer underflow */
		}
		TJSValue_SetInt(out_dst, i);
		return;
	case JS_PRM_MINUSZERO:
		TJSValue_SetMinusZero(out_dst);
		return;
	default:
		SLIM_ASSERT(slim_false);
	}

	dbl0 = TJSValue_ToDouble(in_s0);
	dbl1 = TJSValue_ToDouble(in_s1);
	TJSValue_FromDouble(out_dst, JS_PRM_DOUBLE, dbl0 + dbl1);
}

/* operator */

/*
	return slim_true;	success
	return slim_false;	a memory error
 */

slim_bool
TJSValue_addition(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSValue *out_dst)
{
	TJSString str;
	TJSStringFormatCookie cookie;
	TJSValue s0, s1;
	TJSContext cnt;
	TJSString js0, js1;
	slim_char *str0, *str1;
	slim_int len0, len1;

	if (TJSValue_IsString(in_s0) || TJSValue_IsString(in_s1)) {
		if (TJSValue_IsString(in_s0) && TJSValue_IsString(in_s1)) {
			js0 = TJSValue_JS(in_s0);
			str0 = TJSString_Lock(js0);
			len0 = TJSString_Length(js0);
			js1 = TJSValue_JS(in_s1);
			str1 = TJSString_Lock(js1);
			len1 = TJSString_Length(js1);
			str = JSString_NewSSSS(str0, len0, str1, len1);
			TJSString_Unlock(js1);
			TJSString_Unlock(js0);
			if (!str) {
				TJSThread_SetMemoryError(in_thrd);
				return slim_false;
			}
			TJSValue_SetJS(out_dst, str);
			return slim_true;
		}
		if ((str = JSString_NewSS(slim_nil, 0)) != slim_nil) {
			TJSString_StartFormat(str, &cookie);
			if (TJSString_FormatTJSValue(str, &cookie, in_s0) &&
				TJSString_FormatTJSValue(str, &cookie, in_s1)) {
				TJSString_EndFormat(str, &cookie);
				TJSValue_SetJS(out_dst, str);
				return slim_true;
			}
			TJSString_EndFormat(str, &cookie);
			TJSString_Delete(str);
		}
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}

	cnt = TJSThread_Context(in_thrd);
	TJSValue_ToNumber(in_s0, cnt, &s0);
	TJSValue_ToNumber(in_s1, cnt, &s1);
	TJSValue_additionNumber(&s0, &s1, cnt, out_dst);
	return slim_true;
}

static void
TJSValue_subtraction(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue s0, s1;
	slim_int min_tp, i0, i1, i;
	slim_double dbl0, dbl1;

	TJSValue_ToNumber(in_s0, in_cnt, &s0);
	TJSValue_ToNumber(in_s1, in_cnt, &s1);

	if (TJSValue_Type(&s0) == JS_PRM_MINUSZERO) {
		if ((TJSValue_Type(&s1) == JS_PRM_INT && s1.uInt.fInt == 0) ||
			(TJSValue_Type(&s1) == JS_PRM_DOUBLE && s1.uDouble.fDouble  == JS_DBL(0))) {
			TJSValue_SetMinusZero(out_dst);
			return;
		}
	}

	min_tp = SLIM_MIN(TJSValue_Type(&s0), TJSValue_Type(&s1));
	switch(min_tp) {
	case JS_PRM_NAN:/* == 0 */
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_POSITIVEINFINITY:/* == 1 */
	case JS_PRM_NEGATIVEINFINITY:/* == 2 */
		out_dst->uBase.fType = (TJSValue_Type(&s0) < TJSValue_Type(&s1)) ? TJSValue_Type(&s0)
			: ((TJSValue_Type(&s0) == TJSValue_Type(&s1)) ? JS_PRM_NAN
			: (JS_PRM_POSITIVEINFINITY + JS_PRM_NEGATIVEINFINITY) - TJSValue_Type(&s1));
		return;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		i0 = TJSValue_Int(&s0);
		i1 = TJSValue_Int(&s1);
		i = i0 - i1;
		if (TJSContext_CheckUseDouble(in_cnt)) {
			if (i1 >= 0) {
				if (i > i0)
					break;	/* integer underflow */
			} else if (i <= i0) {
				break;	/* integer overflow */
			}
		}
		TJSValue_SetInt(out_dst, i);
		return;
	default:
		SLIM_ASSERT(slim_false);
	case JS_PRM_DOUBLE:;
	}

	dbl0 = TJSValue_ToDouble(&s0);
	dbl1 = TJSValue_ToDouble(&s1);
	TJSValue_FromDouble(out_dst, JS_PRM_DOUBLE, dbl0 - dbl1);
}

static void
TJSValue_multiplication(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue s0, s1;
	slim_int min_tp, tmp, i0, i1;
	slim_double dbl;

	TJSValue_ToNumber(in_s0, in_cnt, &s0);
	TJSValue_ToNumber(in_s1, in_cnt, &s1);

	min_tp = SLIM_MIN(TJSValue_Type(&s0), TJSValue_Type(&s1));
	switch(min_tp) {
	case JS_PRM_NAN:
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		if (TJSValue_IsZero(&s0) || TJSValue_IsZero(&s1)) {
			TJSValue_SetNaN(out_dst);
			return;
		}
		out_dst->uBase.fType = TJSValue_EqualSign(&s0, &s1)
			? JS_PRM_POSITIVEINFINITY : JS_PRM_NEGATIVEINFINITY;
		return;
	case JS_PRM_INT:	/* INT or MINUSZERO */
	case JS_PRM_MINUSZERO:
		tmp = TJSValue_EqualSignInt(&s0, &s1);
		if (TJSValue_IsZeroInt(&s0) || TJSValue_IsZeroInt(&s1)) {
			out_dst->uBase.fType = tmp ? JS_PRM_INT : JS_PRM_MINUSZERO;
			out_dst->uInt.fInt = 0;
			return;
		}
		i0 = js_negabs(s0.uInt.fInt);
		i1 = js_negabs(s1.uInt.fInt);
		if (TJSContext_CheckUseDouble(in_cnt)) {
			if (tmp) {
				if (i0 < JS_INT_MAX / i1) /* (i0 * i1 > JS_INT_MAX) */
					break;
			} else if (i0 < -1 && i1 < -1 && i0 < -(JS_INT_MIN / i1)) /* (i0 * i1 > -JS_INT_MIN) */
				break;
		}
		out_dst->uBase.fType = JS_PRM_INT;
		out_dst->uInt.fInt = tmp ? i0 * i1 : s0.uInt.fInt * s1.uInt.fInt;
		return;
	default:
		SLIM_ASSERT(slim_false);
	case JS_PRM_DOUBLE:;
	}

	dbl = TJSValue_ToDouble(&s0) * TJSValue_ToDouble(&s1);
	if (js_double_iszero(dbl)) {
		TJSValue_SetPMZero(out_dst, TJSValue_EqualSign(&s0, &s1));
		return;
	}
	TJSValue_FromDouble(out_dst, JS_PRM_DOUBLE, dbl);
}

static void
TJSValue_division(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue s0, s1;
	slim_int min_tp, tmp;
	slim_double dbl;

	TJSValue_ToNumber(in_s0, in_cnt, &s0);
	TJSValue_ToNumber(in_s1, in_cnt, &s1);
	if (TJSValue_IsZero(&s1)) {
		if (!TJSContext_CheckUseDouble(in_cnt)) {
			TJSValue_SetNaN(out_dst);
			return;
		}
		if (TJSValue_IsZero(&s0) || TJSValue_Type(&s0) == JS_PRM_NAN) {
			/* 0 or NaN / 0 */
			TJSValue_SetNaN(out_dst);
			return;
		}
		/* num or infinity / 0 */
		out_dst->uBase.fType = TJSValue_EqualSign(&s0, &s1)
			? JS_PRM_POSITIVEINFINITY : JS_PRM_NEGATIVEINFINITY;
		return;
	}
	min_tp = SLIM_MIN(TJSValue_Type(&s0), TJSValue_Type(&s1));
	switch(min_tp) {
	case JS_PRM_NAN:
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		tmp = TJSValue_EqualSign(&s0, &s1);
		if (TJSValue_IsFinite(&s0)) {
			/* num / infinity */
			out_dst->uBase.fType = tmp ? JS_PRM_INT : JS_PRM_MINUSZERO;
			out_dst->uInt.fInt = 0;
			return;
		} else if (TJSValue_IsFinite(&s1)) {
			/* infinity / num */
			out_dst->uBase.fType = tmp ? JS_PRM_POSITIVEINFINITY : JS_PRM_NEGATIVEINFINITY;
			return;
		}
		/* infinity / infinity */
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		SLIM_ASSERT(!TJSValue_IsZeroInt(&s1));
		if (TJSValue_IsZeroInt(&s0)) {
			/* 0 / int */
			out_dst->uBase.fType = TJSValue_EqualSignInt(&s0, &s1) ? JS_PRM_INT : JS_PRM_MINUSZERO;
			out_dst->uInt.fInt = 0;
			return;
		}
		if (TJSContext_CheckUseDouble(in_cnt)) {
			if (s0.uInt.fInt == JS_INT_MIN && s1.uInt.fInt == -1)
				break;
			tmp = s0.uInt.fInt / s1.uInt.fInt;
			if (s0.uInt.fInt != s1.uInt.fInt * tmp)
				break;
		} else {
			tmp = s0.uInt.fInt / s1.uInt.fInt;
		}
		TJSValue_SetInt(out_dst, tmp);
		return;
	}

	dbl = TJSValue_ToDouble(&s0) / TJSValue_ToDouble(&s1);
	if (js_double_iszero(dbl)) {
		TJSValue_SetPMZero(out_dst, TJSValue_EqualSign(&s0, &s1));
		return;
	}
	TJSValue_FromDouble(out_dst, JS_PRM_DOUBLE, dbl);
}

static void
TJSValue_remainder(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue s0, s1;
	slim_int min_tp, tmp;
	slim_word ui0, ui1;
	slim_double dbl0, dbl1;

	TJSValue_ToNumber(in_s0, in_cnt, &s0);
	TJSValue_ToNumber(in_s1, in_cnt, &s1);
	if (TJSValue_IsZero(&s1)) {
		TJSValue_SetNaN(out_dst);
		return;
	}
	min_tp = SLIM_MIN(TJSValue_Type(&s0), TJSValue_Type(&s1));
	switch(min_tp) {
	case JS_PRM_NAN:
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		if (TJSValue_IsFinite(&s0)) {
			*out_dst = s0;
		} else {
			TJSValue_SetNaN(out_dst);
		}
		return;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		if (TJSValue_IsZeroInt(&s0)) {
			*out_dst = s0;
		} else {
			/* Ugh!: (slim_word)-INT_MIN */
			ui0 = SLIM_ABS(TJSValue_Int(&s0));
			ui1 = SLIM_ABS(TJSValue_Int(&s1));
			tmp = SLIM_POSITIVE_MOD(ui0, ui1);
			TJSValue_SetInt(out_dst, TJSValue_Int(&s0) > 0 ? tmp : -tmp);
		}
		return;
	default:
		SLIM_ASSERT(slim_false);
	case JS_PRM_DOUBLE:;
	}
	dbl0 = TJSValue_ToDouble(&s0);
	dbl1 = TJSValue_ToDouble(&s1);
	SLIM_ASSERT(dbl1 != 0);
	dbl0 = js_fmod(dbl0, dbl1);
	TJSValue_FromDouble(out_dst, JS_PRM_DOUBLE, dbl0);
	return;
}

/*
	out_dst may be slim_nil
 */

slim_bool
TJSValue_strictEqual(TJSValue *in_s0, TJSValue *in_s1, TJSValue *out_dst)
{
	slim_int type0, type1, l0, l1;
	slim_bool b;

	type0 = TJSValue_NumberType(in_s0);
	type1 = TJSValue_NumberType(in_s1);
	SLIM_ASSERT(type0 >= 0 && type1 >= 0);

	if (type0 != type1) {
		b = slim_false;
		if (TJSValue_IsObj(in_s0)) {
			if (TJSValue_IsUndefined(in_s1)) {
				/* (object === undefined) */
				if (TJSObject_InvokeIsUndetectable(TJSValue_ObjClass(in_s0), TJSValue_Obj(in_s0)))
					b = slim_true;
			}
		} else if (TJSValue_IsObj(in_s1)) {
			if (TJSValue_IsUndefined(in_s0)) {
				/* (undefined === object) */
				if (TJSObject_InvokeIsUndetectable(TJSValue_ObjClass(in_s1), TJSValue_Obj(in_s1)))
					b = slim_true;
			}
		}
		if (out_dst) {
			TJSValue_SetBool(out_dst, b);
		}
		return b;
	}
	switch(type0) {
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
		b = slim_true;
		break;
	case JS_PRM_STRING:
	{
		TJSString s0, s1;

		s0 = TJSValue_JS(in_s0);
		s1 = TJSValue_JS(in_s1);
		l0 = TJSString_Length(s0);
		l1 = TJSString_Length(s1);
		if (l0 != l1) {
			b = slim_false;
		} else {
			b = slim_ss_streq_ss(
				TJSString_Lock(s0), l0,
				TJSString_Lock(s1), l1);
			TJSString_Unlock(s0);
			TJSString_Unlock(s1);
		}
		break;
	}
	case JS_PRM_BOOL:
		if (TJSValue_Bool(in_s0)) {
			b = TJSValue_Bool(in_s1);
		} else {
			b = !TJSValue_Bool(in_s1);
		}
		break;
	case JS_PRM_OBJECT:
		b = TJSObject_Equal(TJSValue_ObjClass(in_s0), TJSValue_Obj(in_s0), TJSValue_Obj(in_s1));
		break;
	default:
		b = slim_false;
		SLIM_ASSERT(slim_false);
		break;

	case JS_TYPE_NUMBER:;
		type0 = SLIM_MIN(TJSValue_Type(in_s0), TJSValue_Type(in_s1));
		switch(type0) {
		case JS_PRM_NAN: /* 0 */
			b = slim_false;
			break;
		case JS_PRM_POSITIVEINFINITY: /* 1 */
		case JS_PRM_NEGATIVEINFINITY: /* 2 */
			b = (TJSValue_Type(in_s0) == TJSValue_Type(in_s1));
			break;
		case JS_PRM_DOUBLE: /* 3 */
			b = (TJSValue_ToDouble(in_s0) == TJSValue_ToDouble(in_s1));
			break;
		case JS_PRM_INT: /* 4 */
		case JS_PRM_MINUSZERO: /* 5 */
			b = (in_s0->uInt.fInt == in_s1->uInt.fInt);
			break;
		default:
			SLIM_ASSERT(slim_false);
			b = slim_false;
		}
	}
	if (out_dst) TJSValue_SetBool(out_dst, b);
	return b;
}

static void
TJSValue_strictInequal(TJSValue *in_s0, TJSValue *in_s1, TJSValue *out_dst)
{
	slim_bool b;
	b = !TJSValue_strictEqual(in_s0, in_s1, slim_nil);
	TJSValue_SetBool(out_dst, b);
}

static void
TJSValue_equal(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_int type0, type1;
	TJSValue v;

	type0 = TJSValue_NumberType(in_s0);
	type1 = TJSValue_NumberType(in_s1);
	SLIM_ASSERT(type0 >= 0 && type1 >= 0);
	if (type0 == type1) {
		TJSValue_strictEqual(in_s0, in_s1, out_dst);
		return;
	}

	switch((type0 << 8) + type1) {
	case (JS_PRM_NULL << 8) + JS_PRM_UNDEFINED:
	case (JS_PRM_UNDEFINED << 8) + JS_PRM_NULL:
		TJSValue_SetTrue(out_dst);
		return;
	case (JS_TYPE_NUMBER << 8) + JS_PRM_STRING:
		TJSValue_ToNumber(in_s1, in_cnt, &v);
		TJSValue_strictEqual(in_s0, &v, out_dst);
		return;
	case (JS_PRM_STRING << 8) + JS_TYPE_NUMBER:
		TJSValue_ToNumber(in_s0, in_cnt, &v);
		TJSValue_strictEqual(&v, in_s1, out_dst);
		return;
	case (JS_TYPE_NUMBER << 8) + JS_PRM_OBJECT:
	case (JS_PRM_STRING << 8) + JS_PRM_OBJECT:
	case (JS_PRM_OBJECT << 8) + JS_TYPE_NUMBER:
	case (JS_PRM_OBJECT << 8) + JS_PRM_STRING:
		TJSValue_SetFalse(out_dst);
		SLIM_ASSERT(slim_false);
		return;
	case (JS_PRM_OBJECT << 8) + JS_PRM_UNDEFINED:
	case (JS_PRM_OBJECT << 8) + JS_PRM_NULL:
		/* (object == undefined) or (object == null) */
		if (TJSObject_InvokeIsUndetectable(TJSValue_ObjClass(in_s0), TJSValue_Obj(in_s0))) {
			TJSValue_SetTrue(out_dst);
		} else {
			TJSValue_SetFalse(out_dst);
		}
		return;
	case (JS_PRM_UNDEFINED << 8) + JS_PRM_OBJECT:
	case (JS_PRM_NULL << 8) + JS_PRM_OBJECT:
		/* (undefined == object) or (null == object) */
		if (TJSObject_InvokeIsUndetectable(TJSValue_ObjClass(in_s1), TJSValue_Obj(in_s1))) {
			TJSValue_SetTrue(out_dst);
		} else {
			TJSValue_SetFalse(out_dst);
		}
		return;
	}
	if (type0 == JS_PRM_BOOL) {
		TJSValue_ToNumber(in_s0, in_cnt, &v);
		TJSValue_equal(&v, in_s1, in_cnt, out_dst);
		return;
	} else if (type1 == JS_PRM_BOOL) {
		TJSValue_ToNumber(in_s1, in_cnt, &v);
		TJSValue_equal(in_s0, &v, in_cnt, out_dst);
		return;
	}
	TJSValue_SetFalse(out_dst);
}

static void
TJSValue_inequal(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_equal(in_s0, in_s1, in_cnt, out_dst);
	SLIM_ASSERT(TJSValue_IsBool(out_dst));
	TJSValue_NegBool(out_dst);
}

/* return true, false or undefined */
void
TJSValue_abstractLess(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_int min_tp, charset;
	TJSString ts0, ts1;
	slim_bool b;
	TJSValue s0, s1;

	if (TJSValue_IsString(in_s0) && TJSValue_IsString(in_s1)) {
		charset = TJSThread_CharSet(in_thrd);
		ts0 = TJSValue_JS(in_s0);
		ts1 = TJSValue_JS(in_s1);
		b = CharSet_Collate(TJSString_Lock(ts0), TJSString_Length(ts0),
			TJSString_Lock(ts1), TJSString_Length(ts1), charset) < 0;
		TJSString_Unlock(ts0);
		TJSString_Unlock(ts1);
		TJSValue_SetBool(out_dst, b);
		return;
	}
	TJSValue_ToNumber(in_s0, in_cnt, &s0);
	TJSValue_ToNumber(in_s1, in_cnt, &s1);
	min_tp = SLIM_MIN(TJSValue_Type(&s0), TJSValue_Type(&s1));
	switch(min_tp) {
	case JS_PRM_NAN:
		TJSValue_SetUndefined(out_dst);
		return;
	case JS_PRM_POSITIVEINFINITY:
		TJSValue_SetBool(out_dst, TJSValue_Type(&s0) != JS_PRM_POSITIVEINFINITY);
		return;
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetBool(out_dst, TJSValue_Type(&s1) != JS_PRM_NEGATIVEINFINITY);
		return;
	case JS_PRM_DOUBLE:
		TJSValue_SetBool(out_dst, TJSValue_ToDouble(&s0) < TJSValue_ToDouble(&s1));
		return;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		TJSValue_SetBool(out_dst, s0.uInt.fInt < s1.uInt.fInt);
		return;
	}
}

static void
TJSValue_less(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_abstractLess(in_thrd, in_s0, in_s1, in_cnt, out_dst);
	if (TJSValue_IsUndefined(out_dst)) {
		TJSValue_SetFalse(out_dst);
	}
}

static void
TJSValue_greater(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_abstractLess(in_thrd, in_s1, in_s0, in_cnt, out_dst);
	if (TJSValue_IsUndefined(out_dst)) {
		TJSValue_SetFalse(out_dst);
	}
}

static void
TJSValue_lessEqual(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_abstractLess(in_thrd, in_s1, in_s0, in_cnt, out_dst);
	if (TJSValue_IsUndefined(out_dst)) {
		TJSValue_SetFalse(out_dst);
	} else {
		SLIM_ASSERT(TJSValue_IsBool(out_dst));
		TJSValue_NegBool(out_dst);
	}
}

static void
TJSValue_greaterEqual(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_abstractLess(in_thrd, in_s0, in_s1, in_cnt, out_dst);
	if (TJSValue_IsUndefined(out_dst)) {
		TJSValue_SetFalse(out_dst);
	} else {
		SLIM_ASSERT(TJSValue_IsBool(out_dst));
		TJSValue_NegBool(out_dst);
	}
}

static void
TJSValue_leftShift(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_int i0;
	slim_word i1;

	i0 = TJSValue_ToInt32(in_s0, in_cnt);
	i1 = TJSValue_ToUint32(in_s1, in_cnt);
	TJSValue_SetInt(out_dst, i0 << (i1 & JS_SHIFTMASK));
}

static void
TJSValue_rightShift(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_int i0;
	slim_word i1;

	i0 = TJSValue_ToInt32(in_s0, in_cnt);
	i1 = TJSValue_ToUint32(in_s1, in_cnt);
	TJSValue_SetInt(out_dst, i0 >> (i1 & JS_SHIFTMASK));
}

static void
TJSValue_UnsignedRightShift(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_word i0, i1;

	i0 = TJSValue_ToUint32(in_s0, in_cnt);
	i1 = TJSValue_ToUint32(in_s1, in_cnt);
	i0 >>= i1 & JS_SHIFTMASK;
	if (TJSContext_CheckUseDouble(in_cnt)) {
		TJSValue_FromDouble(out_dst, JS_PRM_INT, (slim_double)i0);
	} else {
		TJSValue_SetInt(out_dst, (slim_int)i0);
	}
}

static void
TJSValue_bitwiseOR(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_SetInt(out_dst, TJSValue_ToInt32(in_s0, in_cnt) | TJSValue_ToInt32(in_s1, in_cnt));
}

static void
TJSValue_bitwiseAND(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_SetInt(out_dst, TJSValue_ToInt32(in_s0, in_cnt) & TJSValue_ToInt32(in_s1, in_cnt));
}

static void
TJSValue_bitwiseXOR(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_SetInt(out_dst, TJSValue_ToInt32(in_s0, in_cnt) ^ TJSValue_ToInt32(in_s1, in_cnt));
}

static void
TJSValue_unaryPlus(TJSValue *in_s0, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_ToNumber(in_s0, in_cnt, out_dst);
}

void
TJSValue_unaryMinus(TJSValue *in_s0, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue s0;

	TJSValue_ToNumber(in_s0, in_cnt, &s0);

	switch(TJSValue_Type(&s0)) {
	case JS_PRM_NAN:
		TJSValue_SetNaN(out_dst);
		return;
	case JS_PRM_POSITIVEINFINITY:
		TJSValue_SetNegativeInfinity(out_dst);
		return;
	case JS_PRM_NEGATIVEINFINITY:
		TJSValue_SetPositiveInfinity(out_dst);
		return;
	case JS_PRM_INT:
		if (s0.uInt.fInt == 0) {
			TJSValue_SetMinusZero(out_dst);
			return;
		}
		if (s0.uInt.fInt == JS_INT_MIN)
			break;
	case JS_PRM_MINUSZERO:
		TJSValue_SetInt(out_dst, -s0.uInt.fInt);
		return;
	default:
		SLIM_ASSERT(slim_false);
	case JS_PRM_DOUBLE:;
	}
	TJSValue_FromDouble(out_dst, JS_PRM_DOUBLE, -TJSValue_ToDouble(&s0));
}

static void
TJSValue_logicalNot(TJSValue *in_s0, TJSValue *out_dst)
{
	TJSValue_SetBool(out_dst, !TJSValue_ToBoolean(in_s0));
}

static void
TJSValue_bitwiseNot(TJSValue *in_s0, TJSContext in_cnt, TJSValue *out_dst)
{
	TJSValue_SetInt(out_dst, ~TJSValue_ToInt32(in_s0, in_cnt));
}

static void
TJSValue_void(TJSValue *in_s0, TJSValue *out_dst)
{
	TJSValue_SetUndefined(out_dst);
}

void
TJSValue_floor(TJSValue *in_s, TJSContext in_cnt, TJSValue *out_dst)
{
	slim_double dbl;

	TJSValue_ToNumber(in_s, in_cnt, out_dst);
	if (TJSValue_IsDouble(out_dst)) {
		dbl = out_dst->uDouble.fDouble;
		TJSValue_FromDouble(out_dst, JS_PRM_INT, js_floor(dbl));
	}
}

/*
	abs(in_s) >  1	->	return 1;
	abs(in_s) == 1	->	return 0;
	abs(in_s) <  1	->	return -1;
 */

slim_int
TJSValue_abs1(TJSValue *in_s)
{
	slim_int i;
	slim_double d;

	switch(TJSValue_Type(in_s)) {
	case JS_PRM_NAN:/* ? */
		return -1;
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
		return 1;
	case JS_PRM_DOUBLE:
		d = TJSValue_Double(in_s);
		if (d < JS_DBL(1) && d > JS_DBL(-1))
			return -1;
		else if (d == JS_DBL(1) || d == JS_DBL(-1))
			return 0;
		else
			return 1;
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		i = TJSValue_Int(in_s);
		if (i == 0)
			return -1;
		else if (i == 1 || i == -1)
			return 0;
		else
			return 1;
	}
	SLIM_ASSERT(slim_false);
	return -1;
}

/*
	TJSValue_ApplyBinaryOperator manages operators which throw only memory errors.
	If you want to use operators which throw other errors (RangeError, etc.),
  you should dispatch them in TJSThread_BinaryOperator. 
*/

slim_bool
TJSValue_ApplyBinaryOperator(TJSThread in_thrd, slim_int in_type, TJSValue *in_s0, TJSValue *in_s1,
						TJSValue *out_dst)
{
	TJSContext cnt;
	cnt = TJSThread_Context(in_thrd);
	switch(in_type) {
	case JS_OPRTR_ADDITION:
	case JS_OPRTR_ADDITIONASSIGN:
		return TJSValue_addition(in_thrd, in_s0, in_s1, out_dst);
	case JS_OPRTR_SUBTRACTION:
	case JS_OPRTR_SUBTRACTIONASSIGN:
		TJSValue_subtraction(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_MULTIPLICATION:
	case JS_OPRTR_MULTIPLICATIONASSIGN:
		TJSValue_multiplication(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_DIVISION:
	case JS_OPRTR_DIVISIONASSIGN:
		TJSValue_division(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_REMAINDER:
	case JS_OPRTR_REMAINDERASSIGN:
		TJSValue_remainder(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_INEQUAL:
		TJSValue_inequal(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_STRICTINEQUAL:
		TJSValue_strictInequal(in_s0, in_s1, out_dst);
		return slim_true;
	case JS_OPRTR_EQUAL:
		TJSValue_equal(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_STRICTEQUAL:
		TJSValue_strictEqual(in_s0, in_s1, out_dst);
		return slim_true;
	case JS_OPRTR_LESS:
		TJSValue_less(in_thrd, in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_LESSEQUAL:
		TJSValue_lessEqual(in_thrd, in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_GREATER:
		TJSValue_greater(in_thrd, in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_GREATEREQUAL:
		TJSValue_greaterEqual(in_thrd, in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_LEFTSHIFT:
	case JS_OPRTR_LEFTSHIFTASSIGN:
		TJSValue_leftShift(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_RIGHTSHIFT:
	case JS_OPRTR_RIGHTSHIFTASSIGN:
		TJSValue_rightShift(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
	case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
		TJSValue_UnsignedRightShift(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_BITWISEXOR:
	case JS_OPRTR_BITWISEXORASSIGN:
		TJSValue_bitwiseXOR(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_BITWISEOR:
	case JS_OPRTR_BITWISEORASSIGN:
		TJSValue_bitwiseOR(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_BITWISEAND:
	case JS_OPRTR_BITWISEANDASSIGN:
		TJSValue_bitwiseAND(in_s0, in_s1, cnt, out_dst);
		return slim_true;
	case JS_OPRTR_COMMA:
		TJSValue_Use(in_s1, out_dst);
		return slim_true;
	}
	SLIM_ASSERT(slim_false);
	TJSThread_SetFatalError(in_thrd);
	return slim_false;
}

slim_bool
TJSValue_ApplyUnaryOperator(slim_int in_type, TJSValue *in_s0, TJSContext in_cnt, TJSValue *out_dst)
{
	switch(in_type) {
	case JS_OPRTR_UNARYPLUS:
		TJSValue_unaryPlus(in_s0, in_cnt, out_dst);
		break;
	case JS_OPRTR_UNARYMINUS:
		TJSValue_unaryMinus(in_s0, in_cnt, out_dst);
		break;
	case JS_OPRTR_LOGICALNOT:
		TJSValue_logicalNot(in_s0, out_dst);
		break;
	case JS_OPRTR_BITWISENOT:
		TJSValue_bitwiseNot(in_s0, in_cnt, out_dst);
		break;
	case JS_RSRV_VOID:
		TJSValue_void(in_s0, out_dst);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

slim_int
js_format_jsvalue(slim_char *out_s, TJSValue *in_value)
{
	slim_int type, len;
	slim_char *s, *p;

	type = TJSValue_Type(in_value);
	switch(type) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_CCODE:
	case JS_PRM_FUNCTION:
		return slim_format_ss(out_s, JSPRM_GetItemName(type), JSPRM_GetItemNameLen(type));
	case JS_PRM_DELAYOBJECT:
		len = 0;
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_ss(p, SLIM_T("[delayobject "), 13);
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_int_radix_case(p, (slim_int)in_value->uDelayObject.fContextObject, 16, slim_false);
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_ss(p, SLIM_T("]"), 1);
		return len;
	case JS_PRM_GETTERSETTER:
		len = 0;
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_ss(p, SLIM_T("[getset "), 8);
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_int_radix_case(p, (slim_int)in_value->uGetterSetter.fGetter, 16, slim_false);
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_ss(p, SLIM_T(", "), 2);
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_int_radix_case(p, (slim_int)in_value->uGetterSetter.fSetter, 16, slim_false);
		p = (out_s) ? (out_s + len) : slim_nil;
		len += slim_format_ss(p, SLIM_T("]"), 1);
		return len;
	case JS_PRM_OBJECT:
		s = TJSObject_InvokeNameProc(TJSValue_ObjClass(in_value), TJSValue_Obj(in_value));
		if (!out_s) {
			len = slim_strlen(s);
			return 8 + len + 1;
		} else {
			p = out_s;
			p += slim_format_ss(p, SLIM_T("[object "), 8);
			p += slim_format_cs(p, s);
			p += slim_format_ss(p, SLIM_T("]"), 1);
			return p - out_s;
		}
	case JS_PRM_DOUBLE:
		if (!out_s) {
			return 64; /* In this case, less than 64 */
		} else {
			js_double_tostring(TJSValue_Double(in_value), 10, out_s);
			return slim_strlen(out_s);
		}
	case JS_PRM_INT:
		return slim_format_int(out_s, TJSValue_Int(in_value));
	case JS_PRM_BOOL:
		s = TJSValue_Bool(in_value) ? SLIM_TKNAM_JSTOKEN_true : SLIM_TKNAM_JSTOKEN_false;
		return slim_format_cs(out_s, s);
	case JS_PRM_STRING:
	{
		TJSString string;

		string = TJSValue_JS(in_value);
		len = slim_format_ss(out_s, TJSString_Locate(string), TJSString_Length(string));
		TJSString_Unlocate(string);
		return len;
	}
	case JS_PRM_LID:
	case JS_PRM_DID:
		return slim_format_fs(out_s, in_value->uID.fID);
	}
	SLIM_ASSERT(slim_false);
	return slim_format_ss(out_s, SLIM_T("[unknown type]"), 14);
}

slim_int
js_format_jstoken(slim_char *out_s, TJSToken *in_token)
{
	slim_int type;
	type = in_token->uBase.fType;
	if (type >= JS_PRMS && type < JS_OPRTRS) {
		return slim_format_ss(out_s, JSSpell_GetItemName(type), JSSpell_GetItemNameLen(type));
	} else if (type >= JS_OPRTRS && type < JS_OPRTRSS) {
		return 0;
	}
	switch(type) {
	case JS_PRM_ID: case JS_PRM_DID: case JS_PRM_LID:
		return slim_format_fs(out_s, in_token->uID.fID);
	}
	return js_format_jsvalue(out_s, TJSToken_Value(in_token));
}

slim_char *
JSToken_IDToCS(slim_int in_type)
{
	if (in_type >= 0 && in_type < JS_OPRTRSS)
		return JSSpell_GetItemName(in_type);
	return SLIM_T("");
}
