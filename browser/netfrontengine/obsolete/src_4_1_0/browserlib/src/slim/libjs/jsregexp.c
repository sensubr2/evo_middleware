/*
	jsregexp.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* RegExp Class */

slim_char *
TJSRegExpObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_RegExp;
}

void
TJSRegExpObject_Finalize(TJSClass *in_class, TJSObject self)
{
	TJSValue v;

	TJSObject_Value(in_class, self, &v);
	SLIM_ASSERT(TJSValue_Type(&v) == JS_PRM_REGEXP);
	TRegExp_Delete(&in_class->fRegExpClass, (TRegExp)TJSValue_UserData(&v));
}

static TJSObject
TJSRegExpObject_Duplicate(TJSThread in_thrd, TJSObject in_context_object, TJSObject in_reg_obj)
{
	slim_int flag;
	TJSString source;
	TRegExp reg_exp;
	TJSValue v;
	TJSObject reg_obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	TJSObject_InvokeGetSS(in_thrd, in_reg_obj, SLIM_TKNAM_JSTOKEN_source, SLIM_TKLEN_JSTOKEN_source, &v);
	if (!TJSValue_IsString(&v))
		goto dup_err;
	source = TJSValue_JS(&v);
	flag = TRegExp_Flag(&classe->fRegExpClass, TJSRegExpObject_RegExp(classe, in_reg_obj));

	reg_exp = JSRegExp_NewTS(in_thrd, source, slim_nil);
	if (!reg_exp)
		return js_obj_nil;
	TRegExp_SetFlag(&classe->fRegExpClass, reg_exp, flag);

	reg_obj = JSRegExpObject_New(in_thrd, in_context_object, JS_OBJ_GCLOCK, reg_exp, source);
	if (reg_obj == js_obj_nil)
		TRegExp_Delete(&classe->fRegExpClass, reg_exp);
	return reg_obj;

dup_err:
	TJSValue_DeleteNTS(&v);
	TJSThread_SetMemoryError(in_thrd);
	return js_obj_nil;
}

slim_bool
JSRegExpObject_UpdateStaticVariables(TJSThread in_thrd, TJSObject in_context_object, TRegExpResult *in_result)
{
	TJSClass *classe;
	TJSObject global_object, regexp;
	slim_char name[2];
	TJSString string;
	TJSValue value;
	slim_int i, n;
	slim_bool b;
	TJSContext context;
	slim_int prev_match_num;

	if (!(in_result->fFlag & SLIM_REGEXP_RESULT_FLAG_VALID)) {
		return slim_true;
	}

	classe = TJSThread_JSClass(in_thrd);
	n = SLIM_MIN(in_result->fBufSize, 10);
	context = TJSContextObject_Context(classe, in_context_object);
	prev_match_num = TJSContext_RegexpVariableNum(context);
	TJSContext_SetRegexpVariableNum(context, n);
	if (n == 0 && prev_match_num == 0) {
		return slim_true;
	}

	global_object = TJSContextObject_GlobalObject(classe, in_context_object);
	TJSObject_InvokeGetSS(in_thrd, global_object, SLIM_TKNAM_JSTOKEN_RegExp, SLIM_TKLEN_JSTOKEN_RegExp, &value);
	if (!TJSValue_IsObj(&value)) {
		TJSValue_DeleteNTS(&value);
		return slim_true;
	}
	regexp = TJSValue_Obj(&value);
	TJSValue_DeleteNTS(&value);

	/* RegExp.$1 - $9 */
	name[0] = SLIM_C('$');
	for(i = 1; i < n; i++) {
		slim_format_int(&name[1], i);
		if (!TJSObject_PutSS_SS(in_thrd, regexp, &name[0], 2, in_result->fBuf[i].s, in_result->fBuf[i].len, JS_A_READONLY))
			return slim_false;
	}
	if (i < prev_match_num) {
#ifdef SLIM_CONFIG_REUSE_EMPTYSTRING
		string = JSString_NewJS(classe->fEmptyJSString);
#else
		string = JSString_NewSS(slim_nil, 0);
#endif
		if (!string) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_false;
		}
		TJSValue_SetJS(&value, string);
		b = slim_true;
		for(; i < prev_match_num; i++) {
			slim_format_int(&name[1], i);
			b = TJSObject_PutSS(in_thrd, regexp, &name[0], 2, &value, JS_A_READONLY);
			if (!b)
				break;
		}
		TJSString_Delete(string);
		if (!b)
			return slim_false;
	}
	return slim_true;
}

/* RegExp.prototype.xxx */

void
TJSRegExpPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int flag;
	TRegExp regexp;
	TJSString ts;
	TJSStringFormatCookie cookie;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSRegExpConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError(in_thrd);
		return;
	}
	TJSObject_InvokeGetSS(in_thrd, in_this, SLIM_TKNAM_JSTOKEN_source, SLIM_TKLEN_JSTOKEN_source, &v);
	ts = JSString_NewSS(SLIM_T("/"), 1);
	if (!ts)
		goto mem_err1;
	TJSString_StartFormat(ts, &cookie);
	/* pattern */
	if (!TJSString_FormatTJSValue(ts, &cookie, &v))
		goto mem_err2;
	if (!TJSString_FormatChar(ts, &cookie, SLIM_C('/')))
		goto mem_err2;

	/* flag */
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_Type(&v) == JS_PRM_REGEXP);
	regexp = (TRegExp)TJSValue_UserData(&v);
	flag = TRegExp_Flag(&classe->fRegExpClass, regexp);
	if ((flag & SLIM_REGEXP_FLAG_GLOBAL) && !TJSString_FormatChar(ts, &cookie, SLIM_C('g')))
		goto mem_err2;
	if ((flag & SLIM_REGEXP_FLAG_ICASE) && !TJSString_FormatChar(ts, &cookie, SLIM_C('i')))
		goto mem_err2;
	if ((flag & SLIM_REGEXP_FLAG_MULTILINE) && !TJSString_FormatChar(ts, &cookie, SLIM_C('m')))
		goto mem_err2;
	TJSString_EndFormat(ts, &cookie);
	TJSThread_ReturnSetTS(in_thrd, ts);
	return;

mem_err2:
	TJSString_EndFormat(ts, &cookie);
	TJSString_Delete(ts);
mem_err1:
	TJSThread_SetMemoryError(in_thrd);
}

void
TJSRegExpPrototype_compile(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg)
{
	TJSClass *classe;
	TJSString pattern, flags;
	iTJSObject *iobj;
	TRegExp reg_exp, old_reg_exp;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSRegExpConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError(in_thrd);
		return;
	}
	pattern = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 0, slim_nil, 0);
	if (!pattern)
		return;
	flags = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 1, slim_nil, 0);
	if (!flags)
		return;

	reg_exp = JSRegExp_NewTS(in_thrd, pattern, flags);
	if (!reg_exp)
		return;
	iobj = TJSObject_Locate(classe, in_this);
	old_reg_exp = (TRegExp)TJSValue_UserData(&iobj->fValue);
	TJSValue_SetUserData(&iobj->fValue, (slim_opaque)reg_exp);
	TJSObject_Unlocate(classe, in_this);
	TRegExp_Delete(&classe->fRegExpClass, old_reg_exp);

	if (!TJSRegExpObject_UpdateProperties(in_thrd, in_this, reg_exp, pattern)) {
		return;
	}
	TJSThread_ReturnSetObj(in_thrd, in_this);
}

void
TJSRegExpPrototype_exec(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSString text;
	TRegExp reg_exp;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSRegExpConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError(in_thrd);
		return;
	}
	text = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!text)
		return;
	reg_exp = TJSRegExpObject_RegExp(classe, in_this);
	TJSRegExpObject_xxx(in_thrd, in_this, reg_exp, in_function, text, JS_REGEXP_PROTOTYPE_exec);
}

void
TJSRegExpPrototype_test(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	slim_int old_i, head_i, i, chars, last_chars, charset, l, glb_flag;
	slim_char *s;
	TJSString text;
	TRegExpResult regexp_result;
	slim_bool b;
	TRegExp reg_exp;
	TJSClass *classe;
	TJSObject context_object;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSRegExpConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError(in_thrd);
		return;
	}
	text = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!text)
		return;
	reg_exp = TJSRegExpObject_RegExp(classe, in_this);
	charset = TJSThread_CharSet(in_thrd);
	if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, reg_exp)) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
	glb_flag = TRegExp_Flag(&classe->fRegExpClass, reg_exp) & SLIM_REGEXP_FLAG_GLOBAL;
	s = TJSString_Lock(text);
	l = TJSString_Length(text);

	chars = (glb_flag) ? TJSRegExpObject_GetLastIndex(in_thrd, in_this) : 0;
	old_i = i = RegExp_CharsToIndex(s, l, chars, charset);
	head_i = TRegExp_MatchExec(&classe->fRegExpClass, reg_exp, s, l, &i, charset, &regexp_result);
	if (head_i == SLIM_E_NOMEM)
		goto mem_err3;
	if (glb_flag) {
		last_chars = (head_i >= 0) ? chars + CharSet_StringChars(s + old_i, i - old_i, charset) : 0;
		if (!TJSRegExpObject_PutLastIndex(in_thrd, in_this, last_chars))
			goto mem_err3;
	}
	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	b = JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result);
	TRegExpResult_Finalize(&regexp_result);
	TJSString_Unlock(text);
	if (!b)
		return;
	TJSThread_ReturnSetBool(in_thrd, head_i >= 0);
	return;

mem_err3:
	TRegExpResult_Finalize(&regexp_result);
	TJSString_Unlock(text);
	TJSThread_SetMemoryError(in_thrd);
}

TJSObject
JSRegExpPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject proto, object_prototype;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	proto = JSObject_New(in_thrd, in_state);
	if (proto == js_obj_nil)
		return js_obj_nil;
	TJSObject_SetClass(classe, proto, classe->fJSObjectObjectClass);	
	TJSObject_SetPrototype(classe, proto, object_prototype);

	if (!TJSObject_PutDelayCCodeObj(in_thrd, proto, in_context_object, classe->fJSRegExpPrototype_BindMethod,
		classe->fJSRegExpPrototype_Size_BindMethod)) {
		TJSObject_GCUnlock(classe, proto);
		return js_obj_nil;
	}
	return proto;
}

/* global.RegExp(pattern, flags) */

void
JSRegExpObject_RegExp(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSString ts0, ts1;
	TJSObject obj, reg_obj, context_object;
	TRegExp reg_exp;
	TJSValue *vp;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	vp = TJSRegArray_LocateItem(in_reg, 0);
	if (TJSValue_IsObj(vp) && JSRegExpConstructor_Instanceof(classe, obj = TJSValue_Obj(vp))) {
		TJSRegArray_UnlocateItem(in_reg, 0);

		vp = TJSRegArray_LocateItem(in_reg, 1);
		if (!TJSValue_IsUndefined(vp)) {
			TJSRegArray_UnlocateItem(in_reg, 1);
			TJSThread_SetTypeError(in_thrd);
			return;
		}
		TJSRegArray_UnlocateItem(in_reg, 1);
		
		if (TJSThread_IsInvokedByCall(in_thrd)) {
			TJSThread_ReturnSetObj(in_thrd, obj);
		} else {
			context_object = TJSCCodeObject_ContextObject(classe, in_function);
			reg_obj = TJSRegExpObject_Duplicate(in_thrd, context_object, obj);
			if (reg_obj) {
				TJSThread_ReturnSetObj(in_thrd, reg_obj);
				TJSObject_GCUnlock(classe, reg_obj);
			}
		}
		return;
	}
	TJSRegArray_UnlocateItem(in_reg, 0);

	ts0 = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 0, slim_nil, 0);
	if (!ts0)
		return;
	ts1 = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 1, slim_nil, 0);
	if (!ts1)
		return;

	reg_exp = JSRegExp_NewTS(in_thrd, ts0, ts1);
	if (!reg_exp)
		return;

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	reg_obj = JSRegExpObject_New(in_thrd, context_object, JS_OBJ_GCLOCK, reg_exp, ts0);
	if (reg_obj) {
		TJSThread_ReturnSetObj(in_thrd, reg_obj);
		TJSObject_GCUnlock(classe, reg_obj);
	} else {
		TRegExp_Delete(&classe->fRegExpClass, reg_exp);
	}
}

/* API */

slim_bool
JSRegExpConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_RegExp);
}

TRegExp
JSRegExp_NewTS(TJSThread in_thrd, TJSString in_pattern, TJSString in_flag)
{
	slim_char *f_s, *p_s;
	slim_int f_l, p_l, flag, err, charset;
	TRegExp regexp;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (in_flag) {
		/* parsing flag */
		f_s = TJSString_Lock(in_flag);
		f_l = TJSString_Length(in_flag);
		flag = RegExp_ParseFlag(f_s, f_l, &f_s, &f_l);
		TJSString_Unlock(in_flag);

		if (f_l > 0) {
			TJSThread_SetSyntaxError(in_thrd);
			return slim_nil;
		}
	} else {
		flag = SLIM_REGEXP_FLAG_NORMAL;
	}

	/* parsing pattern */
	charset = TJSThread_CharSet(in_thrd);
	p_s = TJSString_Lock(in_pattern);
	p_l = TJSString_Length(in_pattern);
	regexp = RegExp_NewSS(&classe->fRegExpClass, p_s, p_l, charset, -1, slim_nil, slim_nil, &err);
	TJSString_Unlock(in_pattern);

	if (regexp == slim_nil) {
		if (err == SLIM_REGEXP_ERR_PARSE) {
			TJSThread_SetSyntaxError(in_thrd);
		} else {
			SLIM_ASSERT(err == SLIM_REGEXP_ERR_MEMORY);
			TJSThread_SetMemoryError(in_thrd);
		}
	} else {
		TRegExp_SetFlag(&classe->fRegExpClass, regexp, flag);
	}
	return regexp;
}

slim_bool
JSRegExpConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj) == in_class->fJSRegExpObjectClass);
}

TJSObject
JSRegExpConstructor_GetPrototype(TJSThread self, TJSObject in_context_object)
{
	return TJSContextObject_GetPrototype(self, in_context_object, SLIM_TKNAM_JSTOKEN_RegExp, SLIM_TKLEN_JSTOKEN_RegExp,
		JS_CONTEXT_REGEXP_PROTOTYPE);
}

TJSObject
JSRegExpObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TRegExp in_regexp,
					  TJSString in_pattern)
{
	TJSObject obj, regexp_prototype;
	iTJSObject *iobj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	regexp_prototype = JSRegExpConstructor_GetPrototype(in_thrd, in_context_object);
	obj = JSObject_New(in_thrd, in_state);
	if (obj == js_obj_nil)
		return js_obj_nil;

	iobj = TJSObject_Locate(classe, obj);
	iobj->fValue.uBase.fType = JS_PRM_REGEXP;
	TJSValue_SetUserData(&iobj->fValue, (slim_opaque)in_regexp);
	TJSObject_Unlocate(classe, obj);
	TJSObject_SetClass(classe, obj, classe->fJSRegExpObjectClass);
	TJSObject_SetPrototype(classe, obj, regexp_prototype);

	if (!TJSRegExpObject_UpdateProperties(in_thrd, obj, in_regexp, in_pattern)) {
		TJSObject_GCUnlock(classe, obj);
		return js_obj_nil;
	}
	return obj;
}

slim_bool
TJSRegExpObject_UpdateProperties(TJSThread in_thrd, TJSObject in_this, TRegExp in_regexp, TJSString in_pattern)
{
	slim_int flag;
	TJSValue v;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	flag = TRegExp_Flag(&classe->fRegExpClass, in_regexp);

	TJSValue_SetJS(&v, in_pattern);
	if (!TJSObject_PutSS(in_thrd, in_this, SLIM_TKNAM_JSTOKEN_source, SLIM_TKLEN_JSTOKEN_source,
		&v, JS_A_DD | JS_A_RO | JS_A_DE))
		return slim_false;

	TJSValue_SetBool(&v, flag & SLIM_REGEXP_FLAG_GLOBAL);
	if (!TJSObject_PutSS(in_thrd, in_this, SLIM_TKNAM_JSTOKEN_global, SLIM_TKLEN_JSTOKEN_global,
		&v, JS_A_DD | JS_A_RO | JS_A_DE))
		return slim_false;

	TJSValue_SetBool(&v, flag & SLIM_REGEXP_FLAG_ICASE);
	if (!TJSObject_PutSS(in_thrd, in_this, SLIM_TKNAM_JSTOKEN_ignoreCase, SLIM_TKLEN_JSTOKEN_ignoreCase,
		&v, JS_A_DD | JS_A_RO | JS_A_DE))
		return slim_false;

	TJSValue_SetBool(&v, flag & SLIM_REGEXP_FLAG_MULTILINE);
	if (!TJSObject_PutSS(in_thrd, in_this, SLIM_TKNAM_JSTOKEN_multiline, SLIM_TKLEN_JSTOKEN_multiline,
		&v, JS_A_DD | JS_A_RO | JS_A_DE))
		return slim_false;

	TJSValue_SetInt(&v, 0);
	if (!TJSObject_PutSS(in_thrd, in_this, SLIM_TKNAM_JSTOKEN_lastIndex, SLIM_TKLEN_JSTOKEN_lastIndex,
		&v, JS_A_DD | JS_A_DE))
		return slim_false;
	return slim_true;
}

TRegExp
TJSRegExpObject_RegExp(TJSClass *in_class, TJSObject self)
{
	TJSValue v;
	TJSObject_Value(in_class, self, &v);
	SLIM_ASSERT(TJSValue_Type(&v) == JS_PRM_REGEXP);
	return (TRegExp)TJSValue_UserData(&v);
}

slim_int
TJSRegExpObject_PutLastIndex(TJSThread in_thrd, TJSObject self, slim_int in_i)
{
	TJSValue v;

	TJSValue_SetInt(&v, in_i);
	return TJSObject_InvokePutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_lastIndex, SLIM_TKLEN_JSTOKEN_lastIndex, &v);
}

slim_int
TJSRegExpObject_GetLastIndex(TJSThread in_thrd, TJSObject self)
{
	slim_int ix;
	TJSValue v;

	TJSObject_InvokeGetSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_lastIndex, SLIM_TKLEN_JSTOKEN_lastIndex, &v);
	ix = (TJSValue_IsInt(&v)) ? TJSValue_Int(&v) : 0;
	TJSValue_DeleteNTS(&v);
	return ix;
}

/* utility functions for matching */
/*
	RegExp.prototype.exec()
  
	execute matching and return an array-object. 
	arr[0], ..., arr[n]
	arr.index
	arr.input
	arr.length
*/

void
TJSRegExpObject_xxx(TJSThread in_thrd, TJSObject in_this, TRegExp in_reg_exp, TJSObject in_function,
	TJSString in_text, slim_int in_xxx)
{
	slim_char *s;
	slim_int i, old_i, head_i, chars, last_chars, l, charset, glb_flag;
	TRegExpResult regexp_result;
	TJSObject arr, context_object;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	glb_flag = TRegExp_Flag(&classe->fRegExpClass, in_reg_exp) & SLIM_REGEXP_FLAG_GLOBAL;

	SLIM_ASSERT(in_xxx == JS_REGEXP_PROTOTYPE_exec);

	if (!TRegExpResult_Initialize(&regexp_result, &classe->fRegExpClass, in_reg_exp)) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}

	s = TJSString_Lock(in_text);
	l = TJSString_Length(in_text);
	charset = TJSThread_CharSet(in_thrd);

	chars = (in_this != js_obj_nil && glb_flag) ? TJSRegExpObject_GetLastIndex(in_thrd, in_this) : 0;
	old_i = i = RegExp_CharsToIndex(s, l, chars, charset);
	head_i = TRegExp_MatchExec(&classe->fRegExpClass, in_reg_exp, s, l, &i, charset, &regexp_result);
	if (head_i == SLIM_E_NOMEM)
		goto mem_err3;
	/* add the chars of the skip substring */
	chars = (head_i >= 0) ? chars + CharSet_StringChars(s + old_i, head_i - old_i, charset) : -1;
	/* set lastIndex property */
	if (in_this != js_obj_nil && glb_flag) {
		/* add the chars of the matched substring */
		last_chars = (head_i >= 0) ? chars + CharSet_StringChars(regexp_result.fBuf[0].s, regexp_result.fBuf[0].len, charset) : 0;
		if (!TJSRegExpObject_PutLastIndex(in_thrd, in_this, last_chars))
			goto mem_err3;
	}

	/* RegExp.prototype.exec() */
	if (head_i >= 0) {
		/* match */
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		arr = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
		if (!arr)
			goto mem_err4;
		for(i = 0; i < regexp_result.fBufSize; i++) {
			if (!TJSObject_InvokePutIndex_SS(in_thrd, arr, i, regexp_result.fBuf[i].s, regexp_result.fBuf[i].len))
				goto mem_err5;
		}
		/* The position of the matched substring. */
		TJSValue_SetInt(&v, chars);
		if (!TJSObject_InvokePutSS(in_thrd, arr, SLIM_TKNAM_JSTOKEN_index, SLIM_TKLEN_JSTOKEN_index, &v))
			goto mem_err5;
		TJSValue_SetJS(&v, in_text);
		if (!TJSObject_InvokePutSS(in_thrd, arr, SLIM_TKNAM_JSTOKEN_input, SLIM_TKLEN_JSTOKEN_input, &v))
			goto mem_err5;

		if (!JSRegExpObject_UpdateStaticVariables(in_thrd, context_object, &regexp_result))
			goto mem_err5;

		TJSString_Unlock(in_text);
		TJSThread_ReturnSetObj(in_thrd, arr);
		TJSObject_GCUnlock(classe, arr);
	} else {
		/* not match */
		TJSString_Unlock(in_text);
		TJSValue_SetNull(&v);
		TJSThread_ReturnSet(in_thrd, &v);
	}
	TRegExpResult_Finalize(&regexp_result);
	return;

mem_err5:
	TJSObject_GCUnlock(classe, arr);
mem_err4:
mem_err3:
	TJSString_Unlock(in_text);
	TRegExpResult_Finalize(&regexp_result);

	TJSThread_SetMemoryError(in_thrd);
}
#endif /* end !SLIM_CONFIG_LOOM */
