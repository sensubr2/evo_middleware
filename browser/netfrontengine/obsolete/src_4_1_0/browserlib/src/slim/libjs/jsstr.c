/*
	jsstr.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* String */

enum {
	JS_STRING_PROTOTYPE_SLICE,
	JS_STRING_PROTOTYPE_SUBSTRING,
	JS_STRING_PROTOTYPE_SUBSTR,
	JS_STRING_PROTOTYPE_CHARAT,
	JS_STRING_PROTOTYPE_CHARCODEAT,
	JS_STRING_PROTOTYPE_TOLOWERCASE,
	JS_STRING_PROTOTYPE_TOLOCALELOWERCASE,
	JS_STRING_PROTOTYPE_TOUPPERCASE,
	JS_STRING_PROTOTYPE_TOLOCALEUPPERCASE,
	JS_STRING_PROTOTYPES
};

	/* frame user state */
enum {
	JS_FRAME_USERSTATE_STRING_OBJTOSTRING = JS_FRAME_USERSTATE_USERUSE,
	JS_FRAME_USERSTATE_STRING_REPLACE
};

#define JS_SWAP(a,b) {a ^= b; b ^= a; a ^= b;}

/* utility function */

static TJSString
TJSRegArray_ObjToString(TJSThread in_thrd, TJSObject in_obj, TJSRegArray *in_reg,
						slim_int in_i)
{
	TJSValue *vp;
	TJSClass *classe;
	slim_int state;
	classe = TJSThread_JSClass(in_thrd);

	state = TJSThread_FrameUserState(in_thrd);
	if (state == JS_FRAME_USERSTATE_INIT) {
		if (TJSRegArray_Length(in_reg) < in_i + 1) {
			if (!TJSRegArray_SetLength(in_reg, in_i + 1)) {
				TJSThread_SetMemoryError(in_thrd);
				return slim_nil;
			}
		}
		vp = TJSRegArray_LocateItemX(in_reg, in_i);
		TJSValue_Delete(vp);
		TJSValue_SetObj(vp, classe, in_obj);
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		TJSThread_SetFrameUserState(in_thrd, JS_FRAME_USERSTATE_STRING_OBJTOSTRING);
	}

	return TJSRegArray_ToString(in_thrd, in_reg, in_i);
}

/* string class */

slim_char *
TJSStringObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_String;
}

static slim_bool
js_util_is_valid_index(slim_char *in_str, slim_int in_len, slim_int *out_index)
{
	slim_char *s, buf[10];
	slim_int len, len2;
	slim_word i;

	s = in_str;
	len = in_len;
	if (len <= 10) {	/* the longest is "4294967295" */
		i = slim_ss_atoi(s, len, slim_nil, &len2);
		if (len2 == 0) {
			len2 = slim_format_int(buf, i);
			if (slim_ss_streq_ss(s, len, buf, len2)) {
				*out_index = i;
				return slim_true;
			}
		}
	}
	return slim_false;
}

slim_bool
TJSStringObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	slim_int chars, index, charset;
	slim_bool found;
	slim_char *str;
	TJSString result, js;
	TJSValue v;
	TJSClass *classe;

	str = TFixedString_Locate(in_prop);
	if (*str == SLIM_C('-')) {
		found = slim_ss_streq_ss(str, TFixedString_Length(in_prop), SLIM_T("-1"), 2);
		TFixedString_Unlocate(in_prop);
		if (found) {
			classe = TJSThread_JSClass(in_thrd);
			TJSObject_Value(classe, in_obj, &v);
			js = TJSValue_JS(&v);
			charset = TJSThread_CharSet(in_thrd);
			chars = TJSString_I18NChars(js, charset);
			TJSValue_SetInt(out_v, chars);
			return slim_true;
		}
	} else if(slim_isdigit(*str)) {
		found = js_util_is_valid_index(str, TFixedString_Length(in_prop), &index);
		TFixedString_Unlocate(in_prop);
		if (found) {
			classe = TJSThread_JSClass(in_thrd);
			TJSObject_Value(classe, in_obj, &v);
			js = TJSValue_JS(&v);
			charset = TJSThread_CharSet(in_thrd);
			chars = TJSString_I18NChars(js, charset);
			if (index >= 0 && index < chars) {
				result = JSString_NewI18NSubString(js, index, index + 1, charset);
				if (!result) {
					TJSThread_SetMemoryError(in_thrd);
					return slim_true;
				}
				TJSValue_SetNTS(out_v, result);
				return slim_true;
			}
		}
	} else {
		TFixedString_Unlocate(in_prop);
	}
	return TJSObjectObject_Get(in_thrd, in_obj, in_prop, in_flag, out_v);
}

slim_bool
TJSStringObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;

	iobj = TJSObject_Locate(classe, in_obj);
	iobj->fObjectFlag &= ~SLIM_JSOBJECT_FLAG_WRAPPER;
	TJSObject_Unlocate(classe, in_obj);
	if (TFixedString_EqualFS(in_prop, classe->fFS_toString) ||
		TFixedString_EqualFS(in_prop, classe->fFS_valueOf))
		classe->fFlag |= JSCLASS_FLAG_JSSTRING_DIRTY_DEFAULTVALUE;
	return TJSObjectObject_Put(in_thrd, in_obj, in_prop, in_v, in_attr);
}

slim_bool
TJSStringObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;

	iobj = TJSObject_Locate(classe, in_obj);
	iobj->fObjectFlag &= ~SLIM_JSOBJECT_FLAG_WRAPPER;
	TJSObject_Unlocate(classe, in_obj);
	if (TFixedString_EqualFS(in_prop, classe->fFS_toString) ||
		TFixedString_EqualFS(in_prop, classe->fFS_valueOf))
		classe->fFlag |= JSCLASS_FLAG_JSSTRING_DIRTY_DEFAULTVALUE;
	return TJSObjectObject_Delete(in_thrd, in_obj, in_prop);
}

slim_int
TJSStringObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSRegArray *reg;
	TJSValue *value;
	iTJSObject *iobj;

	if (classe->fFlag & JSCLASS_FLAG_JSSTRING_DIRTY_DEFAULTVALUE) {
		return TJSObjectObject_DefaultValue(in_thrd, self, in_hint, in_retry);
	}
	reg = TJSThread_LockReg(in_thrd);
	iobj = TJSObject_Locate(classe, self);
	SLIM_ASSERT(TJSValue_IsString(&iobj->fValue));
	value = TJSRegArray_LocateItemX(reg, reg->fRet);
	TJSValue_Delete(value);
	TJSValue_Use(&iobj->fValue, value);
	TJSRegArray_UnlocateItemX(reg, reg->fRet);
	TJSObject_Unlocate(classe, self);
	TJSThread_UnlockReg(in_thrd);
	return SLIM_E_OK;
}

void
TJSStringObject_Finalize(TJSClass *in_class, TJSObject self)
{
	TJSValue v;

	TJSObject_Value(in_class, self, &v);
	TJSString_Delete(TJSValue_JS(&v));
}

/*
	return characters of the former part. 
*/

static slim_int
JSStringPrototype_ReverseSearch(slim_char *in_s, slim_int in_l, slim_int in_chars,
								slim_char *in_p, slim_int in_charset)
{
	slim_int plen, chars, sum_chars, last;
	slim_split_ss ss[2];

	plen = slim_strlen(in_p);
	if (plen == 0) {
		sum_chars = CharSet_StringChars(in_s, in_l, in_charset);
		return SLIM_MIN(in_chars, sum_chars);
	}

	ss[0].s = in_s;	ss[0].len = in_l;

	sum_chars = 0; last = -1;
	while (sum_chars <= in_chars && ss[0].len >= plen && slim_splbefore_str2(ss, in_p, plen)) {
		if (ss[1].len != CharSet_ChopString2(ss[1].s, ss[1].len, &chars, in_charset)) {
			SLIM_SS_INC(ss[0].s, ss[0].len);
			sum_chars += chars + 1;
			continue;
		} else {
			sum_chars += chars;
			if (sum_chars > in_chars)
				break;
			last = sum_chars;
			sum_chars++;
			CharSet_CharsToBytes(ss, 1, in_charset);
		}
	}
	return last;
}

/* String() */

void
TJSGlobalObject_String(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSObject obj, context_object;
	TJSString ts;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	ts = TJSRegArray_ToStringDefaultSS(in_thrd, in_reg, 0, slim_nil, 0);
	if (!ts)
		return;

	if (TJSThread_IsInvokedByCall(in_thrd)) {
		TJSValue_SetJS(&v, ts);
		TJSValue_Use(&v, &v);
		TJSThread_ReturnSet(in_thrd, &v);
	} else {
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		obj = JSStringObject_NewJS(in_thrd, context_object, JS_OBJ_GCLOCK, ts);
		if (obj) {
			TJSValue_SetObj(&v, classe, obj);
			TJSThread_ReturnSet(in_thrd, &v);
			TJSObject_GCUnlock(classe, obj);
		}
	}
}

/* String.fromCharCode() */

void
TJSStringConstructor_fromCharCode(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_short buf[32];
	slim_split_ss ss;
	TJSContext context;
	TJSString str;
	TJSValue v;
	slim_char *p;
	slim_int i, argc, charset, wchar, len;

	argc = TJSRegArray_Length(in_reg);
	for(i = 0; i < argc; i++) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, i, slim_nil)) {
			return;
		}
	}
	p = (argc < SLIM_ARRAYSIZE(buf)) ? (slim_char*)buf : slim_memory_alloc(argc * 2);
	if (!p) {
		goto memory_error;
	}
	context = TJSThread_Context(in_thrd);
	for(i = 0; i < argc; i++) {
		TJSRegArray_GetItemX(in_reg, i, &v);
		wchar = TJSValue_ToUint16(&v, context);
		SLIM_POKE_16_BE_AL(p + i * 2, wchar);
	}

	charset = TJSThread_CharSet(in_thrd);
	SLIM_SPLIT_SS_SET(ss, p, argc * 2);
	len = CharSet_Convert(slim_nil, &ss, charset, SLIM_CHARSET_UCS_2BE);
	str = JSString_NewSS(slim_nil, len);
	if (!str) {
		goto memory_error;
	}
	len = CharSet_Convert(TJSString_Lock(str), &ss, charset, SLIM_CHARSET_UCS_2BE);
	TJSString_SetLengthX(str, len);	/* adjust length to actural bytes */
	TJSString_Unlock(str);
	if (p != (slim_char*)buf) {
		slim_memory_free(p);
	}
	TJSThread_ReturnSetTS(in_thrd, str);
	return;

memory_error:
	if (p && p != (slim_char*)buf)
		slim_memory_free(p);
	TJSThread_SetMemoryError(in_thrd);
}

slim_bool
TJSStringConstructor_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCCodeObj(in_thrd, self, in_context_object, classe->fJSStringConstructor_BindFunction,
		classe->fJSStringConstructor_Size_BindFunction);
}

/* String.prototype.xxx */

void
TJSStringPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSStringConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsString(&v));
	TJSValue_Use(&v, &v);
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSStringPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_toString(in_thrd, in_this, in_function, in_reg);
}

static void
TJSStringPrototype_charxxxAt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg, slim_int in_xxx)
{
	slim_int pos, cc, off, len, charset;
	TJSString ts, ts2;
	slim_split_ss ss;
	TJSValue v;
	slim_char buf[8], *s;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	ts = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 1);
	if (!ts)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 2);

	TJSValue_ClipInt32(&v, &pos);

	charset = TJSThread_CharSet(in_thrd);
	TJSString_I18NCharToOfflen(ts, pos, charset, &off, &ss.len);

	switch(in_xxx) {
	case JS_STRING_PROTOTYPE_CHARAT:
		ss.s = TJSString_Lock(ts) + off;
		if (ss.len < 0) {
			ss.len = SLIM_ABS(ss.len);
		}
		ts2 = JSString_NewSS(ss.s, ss.len);
		TJSString_Unlock(ts);
		if (ts2) {
			TJSThread_ReturnSetTS(in_thrd, ts2);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
		return;

	case JS_STRING_PROTOTYPE_CHARCODEAT:
		ss.s = TJSString_Lock(ts) + off;
		len = CharSet_Convert(buf, &ss, SLIM_CHARSET_UCS_2BE, charset);
		TJSString_Unlock(ts);
		if (len == 0) {
			TJSThread_ReturnSetNaN(in_thrd);
		} else {
			cc = 0;
			s = buf;
			while(len > 0) {
				cc = (cc << 8) + s[0];
				SLIM_SS_INC(s, len);
			}
			TJSThread_ReturnSetInt(in_thrd, cc);
		}
		return;
	default:;
		SLIM_ASSERT(slim_false);
	}
}

void
TJSStringPrototype_charAt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_charxxxAt(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_CHARAT);
}

void
TJSStringPrototype_charCodeAt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_charxxxAt(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_CHARCODEAT);
}

/* generic */

void
TJSStringPrototype_concat(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v;
	slim_int i, argc;
	TJSString ts;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	i = TJSThread_FrameUserState(in_thrd);
	if (i == JS_FRAME_USERSTATE_INIT) {
		TJSValue_SetObj(&v, classe, in_this);
		if (TJSRegArray_Append(in_reg, &v) < 0) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		TJSThread_SetFrameUserState(in_thrd, JS_FRAME_USERSTATE_STRING_OBJTOSTRING);
	}
	argc = TJSRegArray_Length(in_reg);
	for(i = 0; i < argc; i++) {
		if (!TJSRegArray_ToString(in_thrd, in_reg, i))
			return;
	}

	ts = TJSRegArray_MakeConcatString(in_reg, -1, argc - 2, slim_nil, 0);
	if (ts) {
		TJSThread_ReturnSetTS(in_thrd, ts);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

void
TJSStringPrototype_indexOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int pos, index, charset;
	TJSString pattern, text;
	TJSValue v;

	pattern = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!pattern)
		return;
	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v))
		return;
	text = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
	if (!text)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);

	charset = TJSThread_CharSet(in_thrd);
	TJSValue_ClipInt32(&v, &pos);
	index = TJSString_IndexOf(text, pattern, pos, charset);
	TJSThread_ReturnSetInt(in_thrd, index);
}

void
TJSStringPrototype_lastIndexOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_char *s, *s_s;
	slim_int l, pos, index, charset;
	TJSString ts, s_ts;
	TJSValue v;

	s_ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!s_ts)
		return;
	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v))
		return;
	ts = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
	if (!ts)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);

	s = TJSString_Lock(ts);
	l = TJSString_Length(ts);
	s_s = TJSString_Lock(s_ts);
	charset = TJSThread_CharSet(in_thrd);

	if (TJSValue_IsNaN(&v))
		pos = JS_INT_MAX;
	else
		TJSValue_ClipInt32(&v, &pos);
	if (pos < 0) pos = 0;
	index = JSStringPrototype_ReverseSearch(s, l, pos, s_s, charset);

	TJSString_Unlock(ts);
	TJSString_Unlock(s_ts);
	TJSThread_ReturnSetInt(in_thrd, index);
}

void
TJSStringPrototype_localeCompare(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_char *s0, *s1;
	slim_int l0, l1, diff;
	TJSString ts0, ts1;

	ts1 = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts1)
		return;
	ts0 = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 1);
	if (!ts0)
		return;

	s0 = TJSString_Lock(ts0);
	l0 = TJSString_Length(ts0);
	s1 = TJSString_Lock(ts1);
	l1 = TJSString_Length(ts1);
	diff = CharSet_Collate(s0, l0, s1, l1, TJSThread_CharSet(in_thrd));
	TJSString_Unlock(ts0);
	TJSString_Unlock(ts1);
	TJSThread_ReturnSetInt(in_thrd, diff);
}

static void
TJSStringPrototype_slicexxx(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg, slim_int in_xxx)
{
	slim_int num, charset, st, ed;
	TJSString ts, ts2;
	TJSValue v0, v1;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v0))
		return;
	TJSValue_SetInt(&v1, JS_INT_MAX);
	if (!TJSRegArray_ToNumberUndefined(in_thrd, in_reg, 1, &v1))
		return;
	ts = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
	if (!ts)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);

	TJSValue_ClipInt32(&v0, &st);
	TJSValue_ClipInt32(&v1, &ed);

	charset = TJSThread_CharSet(in_thrd);

	switch(in_xxx) {
	case JS_STRING_PROTOTYPE_SUBSTR:
		if (st < 0)
			st += TJSString_I18NChars(ts, charset);
		if (ed < 0)
			ed = 0; /* ed indicates length */
		ed = (st < JS_INT_MAX - ed) ? ed + st : JS_INT_MAX;
			/* length => lastIndex */
		break;
	case JS_STRING_PROTOTYPE_SLICE:
		if (st < 0 || ed < 0) {
			num = TJSString_I18NChars(ts, charset);
			if (st < 0) st += num;
			if (ed < 0) ed += num;
		}
		break;
	case JS_STRING_PROTOTYPE_SUBSTRING:
		if (st > ed) JS_SWAP(st, ed);
		break;
	}

	ts2 = JSString_NewI18NSubString(ts, st, ed, charset);
	if (ts2) {
		TJSThread_ReturnSetTS(in_thrd, ts2);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

void
TJSStringPrototype_slice(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_slicexxx(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_SLICE);
}

void
TJSStringPrototype_substring(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_slicexxx(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_SUBSTRING);
}

void
TJSStringPrototype_substr(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_slicexxx(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_SUBSTR);
}

/* utility functions for RegExp */

/*
output:
*out_reg_obj
	a wrapper object of the return value. 

return:
	regular expression

Note:
	  If (*out_reg_obj) equals js_obj_nil, you must delete the return TRegExp handle
	after you use it. 
*/

static TRegExp
JSStringObject_ToTRegExp(TJSThread in_thrd, TJSObject in_this, TJSRegArray *in_reg,
							TJSString *out_text, TJSObject *out_reg_obj)
{
	TJSString ts0, ts1;
	TRegExp reg_exp;
	TJSValue *vp;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	vp = TJSRegArray_LocateItem(in_reg, 0);
	*out_reg_obj = TJSValue_Obj(vp);
	if (!TJSValue_IsObj(vp) || !JSRegExpConstructor_Instanceof(classe, *out_reg_obj))
		*out_reg_obj = js_obj_nil;
	TJSRegArray_UnlocateItem(in_reg, 0);

	if (*out_reg_obj == js_obj_nil) {
		ts0 = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 0, slim_nil, 0);
		if (!ts0)
			return slim_nil;
		ts1 = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 1, slim_nil, 0);
		if (!ts1)
			return slim_nil;
		*out_text = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
		if (!*out_text)
			return slim_nil;
		reg_exp = JSRegExp_NewTS(in_thrd, ts0, ts1);
	} else {
		/* reg[0] is a RegExp object. */
		*out_text = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
		if (!*out_text)
			return slim_nil;
		reg_exp = TJSRegExpObject_RegExp(classe, *out_reg_obj);
	}
	return reg_exp;
}

void
TJSStringPrototype_split(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int p_l, charset, e, p, q, i;
	slim_word ix, lim;
	slim_char *p_s;
	slim_split_ss tt[2];
	TJSString ptrn, text;
	TRegExp reg_exp;
	TRegExpResult regexp_result;
	TJSObject ary, obj, context_object;
	TJSValue *vp, v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	ptrn = slim_nil; reg_exp = slim_nil;

	/* type conversion of registers */

	vp = TJSRegArray_LocateItem(in_reg, 0);
	obj = TJSValue_Obj(vp);
	if (TJSValue_IsUndefined(vp)) {	/* reg[0] is undefined */
		TJSRegArray_UnlocateItem(in_reg, 0);
	} else if (TJSValue_IsObj(vp) && JSRegExpConstructor_Instanceof(classe, obj)) {
		TJSRegArray_UnlocateItem(in_reg, 0);	/* reg[0] is RegExp */
		reg_exp = TJSRegExpObject_RegExp(classe, obj);
	} else {	/* reg[0] is string */
		TJSRegArray_UnlocateItem(in_reg, 0);
		ptrn = TJSRegArray_ToString(in_thrd, in_reg, 0);
		if (!ptrn)
			return;
	}
	TJSValue_SetInt(&v, JS_INT_MAX); /* This value is JS_UINT_MAX in ecma3a. */
	if (!TJSRegArray_ToNumberUndefined(in_thrd, in_reg, 1, &v))
		return;
	text = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
	if (!text)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);
	lim = TJSValue_ToUint32(&v, TJSThread_Context(in_thrd));

	/* new resulting array object */

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	ary = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
	if (ary == js_obj_nil)
		return;

	charset = TJSThread_CharSet(in_thrd);

	if (!ptrn && !reg_exp) {/* if reg[0] is undefined */
		TJSValue_SetJS(&v, text);
		if (TJSObject_InvokePutIndex(in_thrd, ary, 0, &v)) {
			TJSThread_ReturnSetObj(in_thrd, ary);
		}
		TJSObject_GCUnlock(classe, ary);
		return;
	} else if (reg_exp) { /* if reg[0] is RegExp */
		if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, reg_exp)) {
			TJSThread_SetMemoryError(in_thrd);
			TJSObject_GCUnlock(classe, ary);
			return;
		}
		ix = 0;
		tt[0].s = TJSString_Lock(text);
		tt[0].len = TJSString_Length(text);
		p = 0;
		if (TRegExp_Preview(&classe->fRegExpClass, reg_exp, tt[0].s, tt[0].len, charset)) {
			if (tt[0].len == 0) {
				e = TRegExp_MatchAt(&classe->fRegExpClass, reg_exp, tt[0].s, tt[0].len, 0, charset, &regexp_result);
				if (e == SLIM_E_NOMEM)
					goto mem_err;
				if (e >= 0)
					goto end_reg;
			}
			for(q = 0; q < tt[0].len;) {
				e = TRegExp_MatchAt(&classe->fRegExpClass, reg_exp, tt[0].s, tt[0].len, q, charset, &regexp_result);
				if (e == SLIM_E_NOMEM)
					goto mem_err;
				if (e < 0 || p == e) {
					q = RegExp_Inc(tt[0].s, tt[0].len, q, charset);
					continue;
				}
				if (ix >= lim) goto end_reg;
				if (!TJSObject_InvokePutIndex_SS(in_thrd, ary, ix++, tt[0].s + p, q - p))
					goto mem_err;
				for(i = 1; i < regexp_result.fBufSize; i++) {
					if (ix >= lim) goto end_reg;
					if (!TJSObject_InvokePutIndex_SS(in_thrd, ary, ix++, regexp_result.fBuf[i].s, regexp_result.fBuf[i].len))
						goto mem_err;
				}
				p = q = e;
			}
		}
		if (ix >= lim) goto end_reg;
		if (!TJSObject_InvokePutIndex_SS(in_thrd, ary, ix++, tt[0].s + p, tt[0].len - p))
			goto mem_err;
end_reg:
		if (!JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result))
			goto mem_err;
		TJSString_Unlock(text);
		TJSThread_ReturnSetObj(in_thrd, ary);
		TRegExpResult_Finalize(&regexp_result);
		TJSObject_GCUnlock(classe, ary);
		return;
mem_err:
		TJSString_Unlock(text);
		TRegExpResult_Finalize(&regexp_result);
		TJSObject_GCUnlock(classe, ary);
		return;
	}

	SLIM_ASSERT(ptrn);

	/* Otherwise, reg[0] must be string */
	/* string */

	p_s = TJSString_Lock(ptrn);
	p_l = TJSString_Length(ptrn);
	tt[0].s = TJSString_Lock(text);
	tt[0].len = TJSString_Length(text);

	ix = 0;
	while(CharSet_SplBoth_Str(tt, p_s, charset) != -1) {
		if (tt[1].len == 0 && p_l == 0) {
			if (CharSet_Spl_Chars(tt, 1, charset) == 0)
				break;
		}
		if (ix >= lim) goto end_split;
		if (!TJSObject_InvokePutIndex_SS(in_thrd, ary, ix++, tt[1].s, tt[1].len))
			goto memory_error4;
	}
	if (p_l != 0) {
		if (ix >= lim) goto end_split;
		if (!TJSObject_InvokePutIndex_SS(in_thrd, ary, ix++, tt[1].s, tt[1].len))
			goto memory_error4;
	}

end_split:
	TJSString_Unlock(ptrn);
	TJSString_Unlock(text);
	TJSThread_ReturnSetObj(in_thrd, ary);
	TJSObject_GCUnlock(classe, ary);
	return;

memory_error4:
	TJSString_Unlock(ptrn);
	TJSString_Unlock(text);
	TJSObject_GCUnlock(classe, ary);
}

/*
	replace replace-text			descriptions in ecma3a. 
	$$			=>	$
	$'			=>	in_bfr_aft[0].	The portion of string that follows the matched substring. 
	$`			=>	in_bfr_aft[1].	The portion of string that precedes the matched substring. 
	$&			=>	in_cap[0].		The matched substring.
	$[1-9]		=>	in_cap[1-9]. 
	$nn			=>	not yet. 
*/

static TJSString
JSString_ReplaceReplace(slim_char *in_rep, slim_int in_rep_len, slim_split_ss *in_bfr_aft,
						slim_split_ss *in_cap, slim_int in_cap_num, slim_int in_charset)
{
	slim_int ix, digit;
	slim_split_ss tt[2];
	TJSString ts;
	TJSStringFormatCookie cookie;

	SLIM_ASSERT(in_cap_num > 0);

	ts = JSString_NewSS(slim_nil, 0);
	if (!ts)
		return slim_nil;
	TJSString_StartFormat(ts, &cookie);

	tt[0].s = in_rep; tt[0].len = in_rep_len;

	while(CharSet_SplBoth_Char(tt, SLIM_C('$'), in_charset) != -1) {
		if (!TJSString_FormatSS(ts, &cookie, tt[1].s, tt[1].len))
			goto memory_error;
		if (tt[0].len > 0) {
			switch(tt[0].s[0]) {
			case SLIM_C('`'):	/* a part of string before a matched string. */
				if (!TJSString_FormatSS(ts, &cookie, in_bfr_aft[1].s, in_bfr_aft[1].len))
					goto memory_error;
				break;
			case SLIM_C('\''):	/* a part of string after a matched string. */
				if (!TJSString_FormatSS(ts, &cookie, in_bfr_aft[0].s, in_bfr_aft[0].len))
					goto memory_error;
				break;
			case SLIM_C('&'):
				if (!TJSString_FormatSS(ts, &cookie, in_cap[0].s, in_cap[0].len))
					goto memory_error;
				break;
			case SLIM_C('$'):
				SLIM_SS_INC(tt[0].s, tt[0].len);
				goto none_escape;

			default:
				if (slim_isdigit(tt[0].s[0])) {
					digit = 1;
					ix = slim_ctoi(tt[0].s[0]);
					if (tt[0].len > 1 && slim_isdigit(tt[0].s[1])) {
						ix = ix * 10 + slim_ctoi(tt[0].s[1]);
						digit = 2;
					}
					SLIM_ASSERT(0 <= ix && ix <= 99);
					if (ix > 0) {
						if (ix < in_cap_num &&
							!TJSString_FormatSS(ts, &cookie, in_cap[ix].s, in_cap[ix].len))
							goto memory_error;
						SLIM_SS_FORWARD(tt[0].s, tt[0].len, digit);
						continue;
					}
				}
				goto none_escape;
			} /* end switch */
			SLIM_SS_INC(tt[0].s, tt[0].len);
			continue;
		}
none_escape:
		if (!TJSString_FormatChar(ts, &cookie, SLIM_C('$')))
			goto memory_error;
	} /* end while */
	if (!TJSString_FormatSS(ts, &cookie, tt[1].s, tt[1].len))
		goto memory_error;

	TJSString_EndFormat(ts, &cookie);
	return ts;

memory_error:
	TJSString_EndFormat(ts, &cookie);
	TJSString_Delete(ts);
	return slim_nil;
}

static TJSString
JSString_replaceRE(TRegExpClass *in_re_class, slim_char *in_t_s, slim_int in_t_l, TRegExp in_reg_exp, TJSString in_rep,
					   slim_int in_charset, TRegExpResult *inout_result)
{
	slim_char *t_s, *r_s;
	slim_int t_l, r_l, old_i, i, head_i;
	slim_bool g_flag, b;
	slim_split_ss aft_bfr[2];
	TJSString ts, rep2;
	TJSStringFormatCookie cookie;

	ts = JSString_NewSS(slim_nil, 0);
	if (!ts)
		goto mem_err2;

	TJSString_StartFormat(ts, &cookie);

	g_flag = TRegExp_Flag(in_re_class, in_reg_exp) & SLIM_REGEXP_FLAG_GLOBAL;
	t_s = in_t_s; t_l = in_t_l;
	r_s = TJSString_Lock(in_rep);
	r_l = TJSString_Length(in_rep);

	for(i = old_i = 0; i <= t_l;) {
		head_i = TRegExp_MatchExec(in_re_class, in_reg_exp, t_s, t_l, &i, in_charset, inout_result);
		if (head_i == SLIM_E_NOMEM)
			goto mem_err;
		if (head_i < 0)
			break;
		if (!TJSString_FormatSS(ts, &cookie, t_s + old_i, head_i - old_i))
			goto mem_err;
		SLIM_SPLIT_SS_SET(aft_bfr[0], t_s + i, t_l - i);
		SLIM_SPLIT_SS_SET(aft_bfr[1], t_s, head_i);
		rep2 = JSString_ReplaceReplace(r_s, r_l, aft_bfr, inout_result->fBuf, inout_result->fBufSize, in_charset);
		if (!rep2)
			goto mem_err;
		b = TJSString_FormatJS(ts, &cookie, rep2);
		TJSString_Delete(rep2);
		if (!b)
			goto mem_err;
		old_i = i;
		if (!g_flag)
			break;
		if (inout_result->fBuf[0].len == 0)
			i = RegExp_Inc(t_s, t_l, i, in_charset);
	}
	if (!TJSString_FormatSS(ts, &cookie, t_s + old_i, t_l - old_i))
		goto mem_err;
	TJSString_Unlock(in_rep);
	TJSString_EndFormat(ts, &cookie);
	return ts;
mem_err:
	TJSString_Unlock(in_rep);
	TJSString_EndFormat(ts, &cookie);
	TJSString_Delete(ts);
mem_err2:
	return slim_nil;
}

static void
TJSStringPrototype_replaceTSFunc(TJSThread in_thrd, TJSObject in_function, TJSRegArray *in_reg, TJSString in_text,
								 TJSString in_ptrn, TJSObject in_callback_function_obj)
{
	slim_split_ss text[2];
	slim_char *p_s;
	slim_int visit, p_l, chars, left_len, last_index, charset;
	TJSString ts, ret_ts;
	TJSStringFormatCookie cookie;
	TJSValue v, *vp;
	TJSObject global_object, context_object;
	TJSClass *classe;

	visit = TJSThread_FrameUserState(in_thrd);
	if (visit < JS_FRAME_USERSTATE_STRING_REPLACE) {
		/* first time */
		charset = TJSThread_CharSet(in_thrd);
		text[0].s = TJSString_Lock(in_text);
		text[0].len = TJSString_Length(in_text);
		p_s = TJSString_Lock(in_ptrn);
		p_l = TJSString_Length(in_ptrn);
		/* search */
		chars = CharSet_SplBoth_Str(text, p_s, charset);
		TJSString_Unlock(in_ptrn);
		TJSString_Unlock(in_text);
		if (chars == -1) {
			/* no match */
			TJSValue_SetJS(&v, in_text);
			TJSValue_Use(&v, &v);
			TJSThread_ReturnSet(in_thrd, &v);
			return;
		}

		SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);
		TJSRegArray_SetLength(in_reg, 3);

		TJSValue_SetInt(&v, text[1].len); /* a length of a substring before matched substring */
		if (TJSRegArray_Append(in_reg, &v) == -1)
			goto mem_err;
		TJSValue_SetInt(&v, text[1].len + p_l); /* lastIndex */
		if (TJSRegArray_Append(in_reg, &v) == -1)
			goto mem_err;
		/* return buffer */
		TJSValue_SetUndefined(&v);
		if (TJSRegArray_Append(in_reg, &v) == -1)
			goto mem_err;
		/* arg[0], pattern */
		if (TJSRegArray_PutJS(in_reg, in_ptrn) == -1)
			goto mem_err;
		/* arg[1], chars */
		TJSValue_SetInt(&v, chars);
		if (TJSRegArray_Append(in_reg, &v) == -1)
			goto mem_err;
		/* arg[2], text */
		if (TJSRegArray_PutJS(in_reg, in_text) == -1)
			goto mem_err;

		TJSThread_SetFrameUserState(in_thrd, JS_FRAME_USERSTATE_STRING_REPLACE);

		in_reg->fArgc = 3;/* the top 3 items are args */
		in_reg->fRet = 5;
		in_reg->fRefSize = 1;

		/* Ignore the return value of This InvokeCall(). */
		TJSThread_EndVisitCode(in_thrd);
		classe = TJSThread_JSClass(in_thrd);
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		global_object = TJSContextObject_GlobalObject(classe, context_object);
		TJSFunctionObject_InvokeCall(in_thrd, global_object, in_callback_function_obj, in_reg);
		TJSThread_BeginVisitCode(in_thrd);
		return;
mem_err:
		TJSThread_SetMemoryError(in_thrd);
		return;
	} else {
		/* second time, ... */
		SLIM_ASSERT(TJSRegArray_Length(in_reg) == 6);
		ret_ts = TJSRegArray_ToString(in_thrd, in_reg, 5);
		if (!ret_ts)
			return;
		vp = TJSRegArray_LocateItemX(in_reg, 3);
		SLIM_ASSERT(TJSValue_IsInt(vp));
		left_len = TJSValue_Int(vp);
		TJSRegArray_UnlocateItemX(in_reg, 3);
		vp = TJSRegArray_LocateItemX(in_reg, 4);
		SLIM_ASSERT(TJSValue_IsInt(vp));
		last_index = TJSValue_Int(vp);
		TJSRegArray_UnlocateItemX(in_reg, 4);

		text[0].s = TJSString_Lock(in_text);
		text[0].len = TJSString_Length(in_text);

		ts = JSString_NewSS(text[0].s, left_len);
		if (!ts)
			goto mem_err2;
		TJSString_StartFormat(ts, &cookie);
		if (!TJSString_FormatJS(ts, &cookie, ret_ts))
			goto mem_err3;
		if (!TJSString_FormatSS(ts, &cookie, text[0].s + last_index, text[0].len - last_index))
			goto mem_err3;
		TJSString_EndFormat(ts, &cookie);

		TJSString_Unlock(in_text);

		TJSThread_ReturnSetTS(in_thrd, ts);
		return;
mem_err3:
		TJSString_EndFormat(ts, &cookie);
		TJSString_Delete(ts);
mem_err2:
		TJSString_Unlock(in_text);
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
}

typedef struct iTJSStringReplaceContext_ **TJSStringReplaceContext;
struct iTJSStringReplaceContext_ {
	TRegExpClass *fRegExpClass;
	TRegExp fRegExp;
	slim_int fLastIndex;
	slim_int fLastChars;
	slim_wchar fWChar;
};
typedef struct iTJSStringReplaceContext_ iTJSStringReplaceContext;

#define TJSStringReplaceContext_Locate(self) ((iTJSStringReplaceContext *)slim_handle_locate((slim_handle)(self)))
#define TJSStringReplaceContext_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

static TJSStringReplaceContext
JSStringReplaceContext_New(TRegExpClass *in_reg_exp_class, TRegExp in_reg_exp)
{
	TJSStringReplaceContext self;
	iTJSStringReplaceContext *iself;

	self = (TJSStringReplaceContext)slim_handle_zeroalloc(sizeof(iTJSStringReplaceContext));
	if (self == slim_nil) {
		return slim_nil;
	}
	TRegExp_AddRef(in_reg_exp_class, in_reg_exp);
	iself = TJSStringReplaceContext_Locate(self);
	iself->fRegExpClass = in_reg_exp_class;
	iself->fRegExp = in_reg_exp;
	TJSStringReplaceContext_Unlocate(self);
	return self;
}

static void
TJSStringReplaceContext_Delete(TJSStringReplaceContext self)
{
	iTJSStringReplaceContext *iself;

	iself = TJSStringReplaceContext_Locate(self);
	TRegExp_Delete(iself->fRegExpClass, iself->fRegExp);
	TJSStringReplaceContext_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

static void
TJSStringReplaceContext_Save(TJSStringReplaceContext self, slim_int in_last_index, slim_int in_last_chars, slim_wchar in_wchar)
{
	iTJSStringReplaceContext *iself;

	iself = TJSStringReplaceContext_Locate(self);
	iself->fLastIndex = in_last_index;
	iself->fLastChars = in_last_chars;
	iself->fWChar = in_wchar;
	TJSStringReplaceContext_Unlocate(self);
}

static void
TJSStringReplaceContext_Restore(TJSStringReplaceContext self, TRegExp *out_reg_exp, slim_int *out_last_index, slim_int *out_last_chars, slim_wchar *out_wchar)
{
	iTJSStringReplaceContext *iself;

	iself = TJSStringReplaceContext_Locate(self);
	*out_reg_exp = iself->fRegExp;
	*out_last_index = iself->fLastIndex;
	*out_last_chars = iself->fLastChars;
	*out_wchar = iself->fWChar;
	TJSStringReplaceContext_Unlocate(self);
}

static void
JSStringReplaceContext_NotifyDelete(TJSThread in_thrd, slim_opaque *in_userdata)
{
	TJSStringReplaceContext replace_context = (TJSStringReplaceContext)in_userdata[1];

	SLIM_ASSERT(replace_context != slim_nil);
	TJSStringReplaceContext_Delete(replace_context);
}

static void
TJSStringPrototype_replaceREFunc(TJSThread in_thrd, TJSObject in_function, TJSRegArray *in_reg, TJSString in_text,
								 TJSObject in_reg_obj, TJSObject in_callback_function_obj)
{
	slim_char *t_s;
	slim_int t_l, index, head_i, last_index, last_chars, visit, charset, i, len;
	slim_wchar w_char;
	slim_bool b;
	TJSString buf, ret_ts;
	TJSStringFormatCookie cookie;
	TJSStringReplaceContext replace_context;
	TRegExpResult regexp_result;
	TRegExp reg_exp;
	TJSValue v;
	TJSObject global_object, context_object;
	TJSClass *classe;
	slim_i18n_mbsinfo mbsinfo;
	classe = TJSThread_JSClass(in_thrd);

	charset = TJSThread_CharSet(in_thrd);

	visit = TJSThread_FrameUserState(in_thrd);
	if (visit < JS_FRAME_USERSTATE_STRING_REPLACE) {
		/* first time */
		SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);
		TJSRegArray_SetLength(in_reg, 3);

		if (TJSRegArray_PutSS(in_reg, slim_nil, 0) == -1)
			goto mem_err;
		buf = TJSRegArray_ToString(in_thrd, in_reg, 3);
		SLIM_ASSERT(buf);
		/* append return buffer */
		TJSValue_SetUndefined(&v);
		if (TJSRegArray_Append(in_reg, &v) == -1)
			goto mem_err;

		reg_exp = TJSRegExpObject_RegExp(classe, in_reg_obj);
		replace_context = JSStringReplaceContext_New(&classe->fRegExpClass, reg_exp);
		if (replace_context == slim_nil) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		TJSThread_SetFrameUserData(in_thrd, 1, (slim_opaque)replace_context);
		TJSThread_SetFrameUserDataDeleteProc(in_thrd, JSStringReplaceContext_NotifyDelete);
		index = 0;
		last_chars = 0;
	} else {
		SLIM_ASSERT(TJSRegArray_Length(in_reg) == 5);

		/* constructing string */
		buf = TJSRegArray_ToString(in_thrd, in_reg, 3);
		SLIM_ASSERT(buf); /* reg[3] must be a string. */
		/* return value */
		ret_ts = TJSRegArray_ToString(in_thrd, in_reg, 4);
		if (!ret_ts)
			return;
		replace_context = (TJSStringReplaceContext)TJSThread_FrameUserData(in_thrd, 1);
		TJSStringReplaceContext_Restore(replace_context, &reg_exp, &index, &last_chars, &w_char);

		TJSString_StartFormat(buf, &cookie);
		b = TJSString_FormatJS(buf, &cookie, ret_ts) &&
			(w_char <= 0 || TJSString_FormatWChar(buf, &cookie, w_char, charset));
		TJSString_EndFormat(buf, &cookie);
		if (!b)
			goto mem_err;
		if (!(TRegExp_Flag(&classe->fRegExpClass, reg_exp) & SLIM_REGEXP_FLAG_GLOBAL)) {
			t_s = TJSString_Lock(in_text);
			t_l = TJSString_Length(in_text);
			goto add_remain;
		}
	}

	if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, reg_exp))
		goto mem_err;

	t_s = TJSString_Lock(in_text);
	t_l = TJSString_Length(in_text);

	last_index = index;
	head_i = TRegExp_MatchExec(&classe->fRegExpClass, reg_exp, t_s, t_l, &last_index, charset, &regexp_result);
	if (head_i == SLIM_E_NOMEM)
		goto mem_err3;
	if (head_i >= 0) {
		/* matching succeeds */
		/* append skipped substring to buf */
		TJSString_StartFormat(buf, &cookie);
		b = TJSString_FormatSS(buf, &cookie, t_s + index, head_i - index);
		TJSString_EndFormat(buf, &cookie);
		if (!b)
			goto mem_err3;
		/* push captures onto a stack as arguments */
		for(i = 0; i < regexp_result.fBufSize; i++) {
			if (TJSRegArray_PutSS(in_reg, regexp_result.fBuf[i].s, regexp_result.fBuf[i].len) == -1)
				goto mem_err3;
		}
		/* the head position of the matched substring */
		last_chars += CharSet_StringChars(t_s + index, head_i - index, charset);
		TJSValue_SetInt(&v, last_chars);
		if (TJSRegArray_Append(in_reg, &v) == -1)
			goto mem_err3;
		/* whole text */
		if (TJSRegArray_PutJS(in_reg, in_text) == -1)
			goto mem_err3;
		/* the tail position of the matched substring */
		last_chars += CharSet_StringChars(regexp_result.fBuf[0].s, regexp_result.fBuf[0].len, charset);
		/* update a lastIndex property */
		if (TRegExp_Flag(&classe->fRegExpClass, reg_exp) & SLIM_REGEXP_FLAG_GLOBAL) {
			if (!TJSRegExpObject_PutLastIndex(in_thrd, in_reg_obj, last_chars))
				goto mem_err3;
		}
		if (regexp_result.fBuf[0].len == 0) {
			if (last_index < t_l) {
				SLIM_SS_FORWARD(t_s, t_l, last_index);
				slim_i18n_getmbsinfo(&mbsinfo, charset);
				len = slim_i18n_readwchar(&w_char, t_s, t_l, &mbsinfo);
				if (len == 0) {
					w_char = -1;
					last_index += t_l;
				} else {
					last_index += len;
				}
				last_chars++;
			} else {
				w_char = 0;
				last_index++;
			}
		} else {
			w_char = 0;
		}

		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		b = JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result);
		TJSString_Unlock(in_text);
		TRegExpResult_Finalize(&regexp_result);
		if (!b)
			return;

		TJSThread_SetFrameUserState(in_thrd, JS_FRAME_USERSTATE_STRING_REPLACE);
		TJSStringReplaceContext_Save(replace_context, last_index, last_chars, w_char);

		in_reg->fDVCookie = 3 * 2;

		in_reg->fArgc = TRegExp_NumOfParen(&classe->fRegExpClass, reg_exp) + 3;
		in_reg->fRet = 4;
		in_reg->fRefSize = 1;

		/* Ignore the return value of this InvokeCall(). */
		TJSThread_EndVisitCode(in_thrd);
		global_object = TJSContextObject_GlobalObject(classe, context_object);
		TJSFunctionObject_InvokeCall(in_thrd, global_object, in_callback_function_obj, in_reg);
		TJSThread_BeginVisitCode(in_thrd);
		return;
	}
	TRegExpResult_Finalize(&regexp_result);

	/* update a lastIndex property */
	if (TRegExp_Flag(&classe->fRegExpClass, reg_exp) & SLIM_REGEXP_FLAG_GLOBAL) {
		if (!TJSRegExpObject_PutLastIndex(in_thrd, in_reg_obj, 0))
			goto mem_err2;
	}
	/* no match or global is false */
add_remain:
	if (index < t_l) {
		TJSString_StartFormat(buf, &cookie);
		b = TJSString_FormatSS(buf, &cookie, t_s + index, t_l - index);
		TJSString_EndFormat(buf, &cookie);
		if (!b)
			goto mem_err2;
	}
	TJSString_Unlock(in_text);
	TJSRegArray_TidyLast(in_reg);
	TJSRegArray_RemoveLast(in_reg);
	TJSThread_ReturnSetTS(in_thrd, buf);
	return;

mem_err3:
	TRegExpResult_Finalize(&regexp_result);
mem_err2:
	TJSString_Unlock(in_text);
mem_err:
	TJSThread_SetMemoryError(in_thrd);
}

static TJSString
JSString_replaceTS(TJSString in_text, TJSString in_pattern, TJSString in_replace,
				   slim_int in_charset)
{
	slim_split_ss tt[2], pp;
	slim_char *rep_s;
	slim_int rep_l;
	TJSString rep2, rst;
	TJSStringFormatCookie cookie;

	tt[0].s = TJSString_Lock(in_text);
	tt[0].len = TJSString_Length(in_text);
	pp.s = TJSString_Lock(in_pattern);
	pp.len = TJSString_Length(in_pattern);

	if (CharSet_SplBoth_Str(tt, pp.s, in_charset) != -1) {
		rep_s = TJSString_Lock(in_replace);
		rep_l = TJSString_Length(in_replace);
		rep2 = JSString_ReplaceReplace(rep_s, rep_l, tt, &pp, 1, in_charset);
		TJSString_Unlock(in_replace);
		TJSString_Unlock(in_pattern);
		if (!rep2) goto memory_error4;
		/* new result-string */
		rst = JSString_NewSS(tt[1].s, tt[1].len);
		if (!rst) goto memory_error5;
		TJSString_StartFormat(rst, &cookie);
		if (!TJSString_FormatJS(rst, &cookie, rep2))
			goto memory_error6;
		if (!TJSString_FormatSS(rst, &cookie, tt[0].s, tt[0].len))
			goto memory_error6;
		TJSString_EndFormat(rst, &cookie);
		TJSString_Delete(rep2);
		TJSString_Unlock(in_text);
		return rst;

memory_error6:
		TJSString_EndFormat(rst, &cookie);
		TJSString_Delete(rst);
memory_error5:
		TJSString_Delete(rep2);
memory_error4:
		TJSString_Unlock(in_text);
		return slim_nil;

	} else {
		TJSString_Unlock(in_pattern);
		TJSString_Unlock(in_text);
		return JSString_NewJS(in_text);
	}
}

void
TJSStringPrototype_replace(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int charset;
	TJSString ptrn, rep, text, rst;
	TRegExp reg_exp;
	TJSObject reg_obj, func_obj, context_object;
	TJSValue *vp;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	vp = TJSRegArray_LocateItem(in_reg, 0);
	reg_obj = TJSValue_Obj(vp);
	if (TJSValue_IsObj(vp) && JSRegExpConstructor_Instanceof(classe, reg_obj)) {
		/* reg[0] is a RegExp object. */
		TJSRegArray_UnlocateItem(in_reg, 0);
		reg_exp = TJSRegExpObject_RegExp(classe, reg_obj);
		ptrn = slim_nil;
	} else { /* Otherwise, toString(reg[0]) */
		TJSRegArray_UnlocateItem(in_reg, 0);
		ptrn = TJSRegArray_ToString(in_thrd, in_reg, 0);
		if (!ptrn)
			return;
		reg_obj = js_obj_nil; reg_exp = slim_nil;
	}

	/* func-obj or string */
	vp = TJSRegArray_LocateItem(in_reg, 1);
	func_obj = TJSValue_FObj(vp);
	TJSRegArray_UnlocateItem(in_reg, 1);
	if (func_obj != js_obj_nil) {
		rep = slim_nil;
	} else {
		rep = TJSRegArray_ToString(in_thrd, in_reg, 1);
		if (!rep)
			return;
		func_obj = js_obj_nil;
	}

	text = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 2);
	if (!text)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);
	SLIM_ASSERT(reg_exp || ptrn);
	SLIM_ASSERT(func_obj || rep);

	charset = TJSThread_CharSet(in_thrd);

	if (func_obj != js_obj_nil) {
		/* function */
		if (ptrn) {
			TJSStringPrototype_replaceTSFunc(in_thrd, in_function, in_reg, text, ptrn, func_obj);
		} else {
			TJSStringPrototype_replaceREFunc(in_thrd, in_function, in_reg, text, reg_obj, func_obj);
		}
		return;
	} else {
		/* string */
		if (ptrn) {
			rst = JSString_replaceTS(text, ptrn, rep, charset);
		} else {
			slim_char *text_s;
			slim_int text_len;
			slim_bool b;
			TRegExpResult regexp_result;

			if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, reg_exp)) {
				TJSThread_SetMemoryError(in_thrd);
				return;
			}
			text_s = TJSString_Lock(text);
			text_len = TJSString_Length(text);
			rst = JSString_replaceRE(&classe->fRegExpClass, text_s, text_len, reg_exp, rep, charset, &regexp_result);
			if (!rst) {
				TRegExpResult_Finalize(&regexp_result);
				TJSString_Unlock(text);
				TJSThread_SetMemoryError(in_thrd);
				return;
			}
			context_object = TJSCCodeObject_ContextObject(classe, in_function);
			b = JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result);
			TRegExpResult_Finalize(&regexp_result);
			TJSString_Unlock(text);
			if (!b) {
				TJSString_Delete(rst);
				TJSThread_SetMemoryError(in_thrd);
				return;
			}
			if (TRegExp_Flag(&classe->fRegExpClass, reg_exp) & SLIM_REGEXP_FLAG_GLOBAL) {
				if (!TJSRegExpObject_PutLastIndex(in_thrd, reg_obj, 0)) {
					TJSString_Delete(rst);
					TJSThread_SetMemoryError(in_thrd);
					return;
				}
			}
		}
		if (rst) {
			TJSThread_ReturnSetTS(in_thrd, rst);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
	}
}

void
TJSStringPrototype_match(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_bool glbl_flag;
	slim_char *s;
	slim_int i, l, ix, charset, head_i;
	TRegExpResult regexp_result;
	TJSString text;
	TRegExp reg_exp;
	TJSObject arr, reg_obj, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	reg_exp = JSStringObject_ToTRegExp(in_thrd, in_this, in_reg, &text, &reg_obj);
	if (!reg_exp)
		return;

	glbl_flag = TRegExp_Flag(&classe->fRegExpClass, reg_exp) & SLIM_REGEXP_FLAG_GLOBAL;
	charset = TJSThread_CharSet(in_thrd);

	if (glbl_flag) {
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		arr = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
		if (arr == js_obj_nil)
			goto mem_err1;
		s = TJSString_Lock(text);
		l = TJSString_Length(text);
		if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, reg_exp)) {
			TJSThread_SetMemoryError(in_thrd);
			goto mem_err2;
		}
		for(i = 0, ix = 0; i <= l;) {
			head_i = TRegExp_MatchExec(&classe->fRegExpClass, reg_exp, s, l, &i, charset, &regexp_result);
			if (head_i == SLIM_E_NOMEM)
				goto mem_err3;
			if (head_i < 0)
				break;
			if (!TJSObject_InvokePutIndex_SS(in_thrd, arr, ix++, regexp_result.fBuf[0].s, regexp_result.fBuf[0].len))
				goto mem_err3;
			if (regexp_result.fBuf[0].len == 0)
				i = RegExp_Inc(s, l, i, charset);
		}
		if (!JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result))
			goto mem_err3;
		TRegExpResult_Finalize(&regexp_result);
		TJSString_Unlock(text);
		if (ix > 0) {
			TJSThread_ReturnSetObj(in_thrd, arr);
		} else {
			TJSThread_ReturnSetNull(in_thrd);
		}
		TJSObject_GCUnlock(classe, arr);
		if (reg_obj != js_obj_nil) {
			/* update a lastIndex property */
			TJSRegExpObject_PutLastIndex(in_thrd, reg_obj, 0);
		}
	} else {
		TJSRegExpObject_xxx(in_thrd, js_obj_nil, reg_exp, in_function, text, JS_REGEXP_PROTOTYPE_exec);
	}
	if (reg_obj == js_obj_nil)
		TRegExp_Delete(&classe->fRegExpClass, reg_exp);
	return;

mem_err3:
	TRegExpResult_Finalize(&regexp_result);
mem_err2:
	TJSObject_GCUnlock(classe, arr);
	TJSString_Unlock(text);
mem_err1:
	if (reg_obj == js_obj_nil)
		TRegExp_Delete(&classe->fRegExpClass, reg_exp);
}

void
TJSStringPrototype_search(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_char *s;
	slim_int l, head_i, i, charset, chars;
	TJSString text;
	TRegExp reg_exp;
	TRegExpResult regexp_result;
	slim_bool b;
	TJSObject reg_obj, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	reg_exp = JSStringObject_ToTRegExp(in_thrd, in_this, in_reg, &text, &reg_obj);
	if (!reg_exp)
		return;

	if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, reg_exp)) {
		if (reg_obj == js_obj_nil)
			TRegExp_Delete(&classe->fRegExpClass, reg_exp);
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
/*
	Descriptions from Ecma3a. 
	NOTE:
		This method ignores the lastIndex and global properties of regexp.
		The lastIndex property of regexp is left unchanged.
*/
	i = 0;
	s = TJSString_Lock(text);
	l = TJSString_Length(text);
	charset = TJSThread_CharSet(in_thrd);

	head_i = TRegExp_MatchExec(&classe->fRegExpClass, reg_exp, s, l, &i, charset, &regexp_result);
	if (head_i == SLIM_E_NOMEM) {
		TRegExpResult_Finalize(&regexp_result);
		TJSString_Unlock(text);
		if (reg_obj == js_obj_nil)
			TRegExp_Delete(&classe->fRegExpClass, reg_exp);
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
	chars = (head_i >= 0) ? CharSet_StringChars(s, head_i, charset) : -1;

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	b = JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result);
	TRegExpResult_Finalize(&regexp_result);
	TJSString_Unlock(text);

	if (reg_obj == js_obj_nil)
		TRegExp_Delete(&classe->fRegExpClass, reg_exp);
	if (!b)
		return;
	TJSThread_ReturnSetInt(in_thrd, chars);
}

static void
TJSStringPrototype_toxxxCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg, slim_int in_xxx)
{
	slim_char *s;
	slim_int len;
	TJSString ts;
	slim_bool to_upper;

	ts = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 0);
	if (!ts)
		return;
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 1);
	/* Don't use JSString_NewJS() because ts will be over-written. */
	ts = TJSString_Duplicate(ts);
	if (!ts) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}

	s = TJSString_Lock(ts);
	len = TJSString_Length(ts);
	switch(in_xxx) {
	case JS_STRING_PROTOTYPE_TOLOWERCASE:
	case JS_STRING_PROTOTYPE_TOLOCALELOWERCASE:
		to_upper = slim_false;
		break;
	case JS_STRING_PROTOTYPE_TOUPPERCASE:
	case JS_STRING_PROTOTYPE_TOLOCALEUPPERCASE:
		to_upper = slim_true;
		break;
	default:
		to_upper = slim_false;
		SLIM_ASSERT(slim_false);
	}	

	CharSet_ChangeCase(s, len, s, TJSThread_CharSet(in_thrd), to_upper);

	TJSString_Unlock(ts);
	TJSThread_ReturnSetTS(in_thrd, ts);
}

void
TJSStringPrototype_toLowerCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_toxxxCase(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_TOLOWERCASE);
}

void
TJSStringPrototype_toLocaleLowerCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_toxxxCase(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_TOLOCALELOWERCASE);
}

void
TJSStringPrototype_toUpperCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_toxxxCase(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_TOUPPERCASE);
}

void
TJSStringPrototype_toLocaleUpperCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_toxxxCase(in_thrd, in_this, in_function, in_reg, JS_STRING_PROTOTYPE_TOLOCALEUPPERCASE);
}

static void
TJSStringPrototype_MakeTaggedString1(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg,
	slim_char *in_text1_s, slim_int in_text1_len, slim_char *in_text2_s, slim_int in_text2_len)
{
	/* text1 + this.toString() + text2 */
	TJSString this_string, result;
	TJSStringFormatCookie cookie;

	this_string = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 1);
	if (!this_string)
		return;

	result = JSString_NewSS(in_text1_s, in_text1_len);
	if (!result) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
	TJSString_StartFormat(result, &cookie);
	if (!TJSString_FormatJS(result, &cookie, this_string))
		goto memory_error;
	if (!TJSString_FormatSS(result, &cookie, in_text2_s, in_text2_len))
		goto memory_error;
	TJSString_EndFormat(result, &cookie);
	TJSThread_ReturnSetTS(in_thrd, result);
	return;

memory_error:
	TJSString_EndFormat(result, &cookie);
	TJSString_Delete(result);
	TJSThread_SetMemoryError(in_thrd);
	return;
}

static void
TJSStringPrototype_MakeTaggedString2(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg,
	slim_char *in_text1_s, slim_int in_text1_len, slim_char *in_text2_s, slim_int in_text2_len, slim_char *in_text3_s, slim_int in_text3_len)
{
	/* text1 + arguments[0] + text2 + this.toString() + text3 */
	TJSString arg0_string, this_string, result;
	TJSStringFormatCookie cookie;

	arg0_string = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!arg0_string)
		return;
	this_string = TJSRegArray_ObjToString(in_thrd, in_this, in_reg, 1);
	if (!this_string)
		return;

	result = JSString_NewSS(in_text1_s, in_text1_len);
	if (!result) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
	TJSString_StartFormat(result, &cookie);
	if (!TJSString_FormatJS(result, &cookie, arg0_string))
		goto memory_error;
	if (!TJSString_FormatSS(result, &cookie, in_text2_s, in_text2_len))
		goto memory_error;
	if (!TJSString_FormatJS(result, &cookie, this_string))
		goto memory_error;
	if (!TJSString_FormatSS(result, &cookie, in_text3_s, in_text3_len))
		goto memory_error;
	TJSString_EndFormat(result, &cookie);
	TJSThread_ReturnSetTS(in_thrd, result);
	return;

memory_error:
	TJSString_EndFormat(result, &cookie);
	TJSString_Delete(result);
	TJSThread_SetMemoryError(in_thrd);
	return;
}

void
TJSStringPrototype_anchor(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString2(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<a name=\""), 9, SLIM_T("\">"), 2, SLIM_T("</a>"), 4);
}

void
TJSStringPrototype_link(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString2(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<a href=\""), 9, SLIM_T("\">"), 2, SLIM_T("</a>"), 4);
}

void
TJSStringPrototype_fontcolor(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString2(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<font color=\""), 13, SLIM_T("\">"), 2, SLIM_T("</font>"), 7);
}

void
TJSStringPrototype_fontsize(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString2(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<font size=\""), 12, SLIM_T("\">"), 2, SLIM_T("</font>"), 7);
}

void
TJSStringPrototype_big(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<big>"), 5, SLIM_T("</big>"), 6);
}

void
TJSStringPrototype_blink(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<blink>"), 7, SLIM_T("</blink>"), 8);
}

void
TJSStringPrototype_bold(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<b>"), 3, SLIM_T("</b>"), 4);
}

void
TJSStringPrototype_fixed(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<tt>"), 4, SLIM_T("</tt>"), 5);
}

void
TJSStringPrototype_italics(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<i>"), 3, SLIM_T("</i>"), 4);
}

void
TJSStringPrototype_small(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<small>"), 7, SLIM_T("</small>"), 8);
}

void
TJSStringPrototype_strike(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<strike>"), 8, SLIM_T("</strike>"), 9);
}

void
TJSStringPrototype_sub(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<sub>"), 5, SLIM_T("</sub>"), 6);
}

void
TJSStringPrototype_sup(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSStringPrototype_MakeTaggedString1(in_thrd, in_this, in_function, in_reg,
		SLIM_T("<sup>"), 5, SLIM_T("</sup>"), 6);
}

TJSObject
JSStringPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject self, object_prototype;
	TJSString js;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	js = JSString_NewSS(slim_nil, 0);
	if (!js) {
		TJSThread_SetMemoryError(in_thrd);
		return js_obj_nil;
	}

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (!self) {
		TJSString_Delete(js);
		return js_obj_nil;
	}

	TJSObject_SetClass(classe, self, classe->fJSStringObjectClass);	
	TJSObject_SetPrototype(classe, self, object_prototype);
	TJSValue_SetJS(&v, js);
	TJSObject_SetValue(classe, self, &v);

	/* string.length */
	TJSValue_SetInt(&v, 0);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_length, &v, JS_A_DE | JS_A_DD | JS_A_RO)) {
		TJSObject_GCUnlock(classe, self);
		return js_obj_nil;
	}

	if (!TJSObject_PutDelayCCodeObj(in_thrd, self, in_context_object, classe->fJSStringPrototype_BindMethod,
		classe->fJSStringPrototype_Size_BindMethod)) {
		TJSObject_GCUnlock(classe, self);
		return js_obj_nil;
	}
	return self;
}

/* */

slim_bool
JSStringConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_String);
}

/* API */

slim_bool
JSStringConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj) == in_class->fJSStringObjectClass);
}

TJSObject
JSStringConstructor_GetPrototype(TJSThread self, TJSObject in_context_object)
{
	return TJSContextObject_GetPrototype(self, in_context_object, SLIM_TKNAM_JSTOKEN_String, SLIM_TKLEN_JSTOKEN_String,
		JS_CONTEXT_STRING_PROTOTYPE);
}

TJSObject
JSStringObject_NewJS(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSString in_js)
{
	slim_int chars;
	TJSObject self, string_prototype;
	TJSValue v;
	TJSString js;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	js = JSString_NewJS(in_js);
	if (!js) {
		TJSThread_SetMemoryError(in_thrd);
		return js_obj_nil;
	}

	if (!TJSString_MakeI18NInfo(js, TJSThread_CharSet(in_thrd))) {
		TJSString_Delete(js);
		TJSThread_SetMemoryError(in_thrd);
		return js_obj_nil;
	}

	string_prototype = JSStringConstructor_GetPrototype(in_thrd, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (!self) {
		TJSString_Delete(js);
		return js_obj_nil;
	}
	TJSObject_SetClass(classe, self, classe->fJSStringObjectClass);
	TJSObject_SetPrototype(classe, self, string_prototype);
	TJSValue_SetJS(&v, js);
	TJSObject_SetValue(classe, self, &v);

	/* string.length */
	chars = TJSString_I18NChars(js, TJSThread_CharSet(in_thrd));
	TJSValue_SetInt(&v, chars);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_length, &v, JS_A_DE | JS_A_DD | JS_A_RO)) {
		TJSObject_GCUnlock(classe, self);
		return js_obj_nil;
	}
	return self;
}
#endif /* end !SLIM_CONFIG_LOOM */
