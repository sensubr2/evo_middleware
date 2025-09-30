/*
	loom_dom_value.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <jsb/jsbinding_glue_util.h>
#include <slim/js/jsp.h>

#ifdef SLIM_CONFIG_DEBUG
void
TDOMValue_SetNull(TDOMValue *self)
{
	*((jsFValue*)self) = jsFValue_ValueOfNull();
}

slim_bool
TDOMValue_IsNull(TDOMValue *self)
{
	return jsFValue_IsNull(*((jsFValue*)self));
}

void
TDOMValue_SetBool(TDOMValue *self, slim_bool in_bool)
{
	*((jsFValue*)self) = jsFValue_IDLBoolToValue((sii_bool)in_bool);
}

slim_bool
TDOMValue_GetBool(TDOMValue *self)
{
    return jsFValue_GetIDLBool(*((jsFValue*)self));
}

slim_bool
TDOMValue_IsBool(TDOMValue *self)
{
	return jsFValue_IsBoolean(*((jsFValue*)self));
}
#endif /* end SLIM_CONFIG_DEBUG */

slim_bool
TDOMValue_IsTrue(TDOMValue *self)
{
	return (jsFValue_IsBoolean(*((jsFValue*)self)) && jsFValue_IsBooleanTrue(*((jsFValue*)self)));
}

slim_bool
TDOMValue_IsFalse(TDOMValue *self)
{
	return (jsFValue_IsBoolean(*((jsFValue*)self)) && jsFValue_IsBooleanFalse(*((jsFValue*)self)));
}

slim_bool
TDOMValue_SetInt(TScriptEngine in_engine, TDOMValue *self, slim_int in_int) /* ugh!; change (void to slim_bool) */
{
	if (jsFValue_IDLIntToValue((sii_int)in_int, (jsbFThread*)in_engine->fThread, (jsFValue*)self))
		return slim_true;
	TScriptEngine_SetMemoryError(in_engine);
	return slim_false;
}

slim_int
TDOMValue_GetInt(TDOMValue *self)
{
    return jsFValue_GetIDLInt(*((jsFValue*)self));
}

slim_bool
TDOMValue_IsInt(TDOMValue *self)
{
	slim_double d, dd;

	if (jsFValue_IsNumberInteger(*((jsFValue*)self)))
		return slim_true;
	/* "type is float" and "in the range (SLIM_INT_MIN and SLIM_INT_MAX)" */
	if (!TDOMValue_IsDouble(self))
		return slim_false;
	d = TDOMValue_GetDouble(self);
	return (jsFMath_modf(d, &dd) == 0.0 && SII_INT_MIN <= dd && dd <= SII_INT_MAX);
}

slim_bool
TDOMValue_SetDouble(TScriptEngine in_engine, TDOMValue *self, slim_double in_double)
{
	if (jsFValue_IDLDoubleToValue(in_double, (jsbFThread*)in_engine->fThread, (jsFValue*)self))
		return slim_true;
	TScriptEngine_SetMemoryError(in_engine);
	return slim_false;
}

slim_double
TDOMValue_GetDouble(TDOMValue *self)
{
	return jsFValue_GetIDLDouble(*((jsFValue*)self));
}

slim_bool
TDOMValue_IsDouble(TDOMValue *self)
{
	return jsFValue_IsNumberDouble(*((jsFValue*)self));
}

slim_bool
TDOMValue_SetWord(TScriptEngine in_engine, TDOMValue *self, slim_word in_word)
{
	if (jsFValue_IDLWordToValue(in_word, (jsbFThread*)in_engine->fThread, (jsFValue*)self))
		return slim_true;
	TScriptEngine_SetMemoryError(in_engine);
	return slim_false;
}

slim_bool
TDOMValue_IsFinite(TDOMValue *self)
{
	return !jsFValue_IsNumberNaN(*((jsFValue*)self)) && !jsFValue_IsNumberPositiveInfinity(*((jsFValue*)self)) && !jsFValue_IsNumberNegativeInfinity(*((jsFValue*)self));
}

#ifdef SLIM_CONFIG_DEBUG
void
TDOMValue_SetNaN(TDOMValue *self)
{
	*((jsFValue*)self) = jsFValue_ValueOfNumberNaN();
}

void
TDOMValue_SetPositiveInfinity(TDOMValue *self)
{
	*((jsFValue*)self) = jsFValue_ValueOfNumberPositiveInfinity();
}

slim_bool
TDOMValue_IsNumber(TDOMValue *self)
{
	return jsFValue_IsNumber(*((jsFValue*)self));
}

void
TDOMValue_SetObj(TDOMValue *self, TJSClass *in_class, TJSObject in_obj)
{
	*((jsFValue*)self) = jsFValue_ValueOfObject((sii_reint_cast(jsFCellObject *, in_obj)));
}

TJSObject
TDOMValue_GetObj(TDOMValue *self)
{
	SII_ASSERT(jsFValue_IsObject(*((jsFValue*)self)));
	return (TJSObject)jsFValue_GetObject(*((jsFValue*)self));
}

slim_bool
TDOMValue_IsObj(TDOMValue *self)
{
	return jsFValue_IsObject(*((jsFValue*)self));
}

slim_bool
TDOMValue_IsDOMString(TDOMValue *self)
{
	return jsFValue_IsString(*((jsFValue*)self));
}
#endif /* end SLIM_CONFIG_DEBUG */

slim_bool
TDOMValue_SetDOMString(TScriptEngine in_engine, TDOMValue *self, TDOMString in_str) /* ugh!; change (void to slim_bool) */
{
	jsFCellString *str;
	jsFValue v;
	sii_char* archchar_str;
	sii_int archchar_str_len;

	archchar_str = TDOMString_Lock(in_str);
	archchar_str_len = TDOMString_Length(in_str);
	str = JSUtil_NewStringFromArchCharSetSS(in_engine, archchar_str, archchar_str_len);
	TDOMString_Unlock(in_str);
	if (str == sii_nil)
		goto memory_error;
	v = jsFValue_ValueOfString(str);
	*((jsFValue*)self) = v;
	return slim_true;

	/* failed */
	/* jsFCellString_Tidy(str); */ /* ugh!; how to delete ? */
memory_error:
	TScriptEngine_SetMemoryError(in_engine);
	TDOMValue_SetUndefined(self);
	return slim_false;
}

/* caller should delegate the object lifetime of in_str */
slim_bool
TDOMValue_SetNewDOMString(TScriptEngine in_engine, TDOMValue *self, TDOMString in_str) /* ugh!; change (void to slim_bool) */
{
	slim_bool ans;
	ans = TDOMValue_SetDOMString(in_engine, self, in_str);
	TDOMString_Delete(in_str);
	return ans;
}

slim_bool
TDOMValue_SetUTF16TS(TScriptEngine in_engine, TDOMValue *self, TSharedStringUTF16 in_str)
{
	jsFCellString *str;
	sii_wchar *wchar;
	sii_int	len;

	len = TSharedStringUTF16_Length(in_str);
	wchar = TSharedStringUTF16_Lock(in_str);
	str = jsFState_NewCellStringSS(sii_reint_cast(jsbFThread *, in_engine->fThread), wchar, len);
	TSharedStringUTF16_Unlock(in_str);
	*((jsFValue*)self) = jsFValue_ValueOfString(str);
	return slim_true;
}

sii_wchar *
TDOMValue_GetStringBuffer(TScriptEngine in_engine, TDOMValue *self, sii_int *out_len)
{
	jsbFString *str;

	if (!TDOMValue_IsDOMString(self)) {
		return sii_nil;
	}
	str = jsFValue_GetString(*(sii_reint_cast(jsFValue *, self)));
	if (out_len) {
		*out_len = jsFCellString_Length(str);
	}
	return jsFCellString_GetBuffer(str);
}

void
TDOMValue_SetUndefined(TDOMValue *self)
{
	*((jsFValue*)self) = jsFValue_ValueOfUndefined();
}

slim_bool
TDOMValue_IsUndefined(TDOMValue *self)
{
	return jsFValue_IsUndefined(*((jsFValue*)self));
}

TJSString
TDOMValue_MakeDOMString(TScriptEngine in_engine, TDOMValue *self)
{
	jsFCellString *str;
	TJSString js;
	sii_char *p;
	slim_int bytes;
	jsFValue_EType type;
	TJSStringFormatCookie cookie;
	slim_bool b;
	jsFState_EError err;
	TDOMValue val;
	
	type = jsFValue_Type(*(sii_reint_cast(jsFValue *, self)));
	switch (type) {
	case jsFValue_TYPE_NUMBER_INTEGER:
		js = JSString_NewSS(slim_nil, 0);
		if (!js)
			goto failed;
		TJSString_StartFormat(js, &cookie);
		b = TJSString_FormatInt(js, &cookie, jsFValue_GetNumberInteger(*(sii_reint_cast(jsFValue *, self))));
		TJSString_EndFormat(js, &cookie);
		if (b)
			return js;
		TJSString_Delete(js);
		break;
		
	case jsFValue_TYPE_STRING:
		str = jsFValue_GetString(*(sii_reint_cast(jsFValue *, self)));
		SLIM_ASSERT(str != sii_nil);
		p = DOMUtil_NewArchCharSetSSFromUTF16FS(str, TScriptEngine_SIICharSet(in_engine), &bytes);
		if (p == sii_nil)
			goto failed;
		js = JSString_DelegateSS(p, bytes);
		if (js != slim_nil)
			return js;
		
		DOMUtil_DeleteArchCharSetSS(p);
		break;

	case jsFValue_TYPE_OBJECT:
		err = JSUtil_ConvertToPrimitiveString(TScriptEngine_GetContext(in_engine), sii_reint_cast(jsFValue *, self), &val);
		if (err == jsFState_E_OK) {
			if (jsFValue_IsString(val)) {
				return TDOMValue_MakeDOMString(in_engine, &val);
			} else {
				js = JSString_NewCS(SLIM_T(""));
				if (js != slim_nil)
					return js;
			}
		} else {
			goto failed;
		}
		break;

	case jsFValue_TYPE_NULL:
		js = JSString_NewCS(SLIM_T("null"));
		if (js != slim_nil)
			return js;
		break;

	default:
		js = JSString_NewSS(slim_nil, 0);
		if (!js)
			goto failed;
		TJSString_StartFormat(js, &cookie);
		b = TJSString_FormatjsFValue(in_engine, js, &cookie, self);
		TJSString_EndFormat(js, &cookie);
		if (b)
			return js;
		TJSString_Delete(js);
		break;
	}

failed:
	TScriptEngine_SetMemoryError(in_engine);
	return slim_nil;
}

static TJSString
TDOMValue_MakeString(TScriptEngine in_engine, TDOMValue *self)
{
	TJSStringFormatCookie cookie;
	TJSString s;
	slim_bool b;

	s = JSString_NewSS(slim_nil, 0);
	if (!s)
		return slim_nil;
	TJSString_StartFormat(s, &cookie);
	b = TJSString_FormatjsFValue(in_engine, s, &cookie, (jsFValue*)self);
	TJSString_EndFormat(s, &cookie);
	if (b)
		return s;

	TJSString_Delete(s);
	return slim_nil;
}

TJSString
TDOMValue_ToDOMString(TScriptEngine in_engine, TDOMValue *self)
{
	if (TDOMValue_IsDOMString(self)) {
		return TDOMValue_MakeDOMString(in_engine, self);
	} else {
		return TDOMValue_MakeString(in_engine, self);
	}
}

slim_bool
TDOMValue_ToBoolean(TDOMValue *self)
{
	jsFValue v;

	v = *((jsFValue*)self);
	if (jsFValue_IsBoolean(v))
		return jsFValue_IsBooleanTrue(v);
	return jsFValue_BooleanValueOf(v);
}

slim_bool
TDOMValue_ToInt32(TDOMValue *self, TScriptEngine in_engine, slim_int *out_val)
{
	jsFValue v;

	if (TDOMValue_IsNumber(self)) {
		v = *self;
	} else if (!TDOMValue_ToNumber(self, in_engine, &v)) {
		return slim_false;
	}
	*out_val = jsFValue_NumberToInt32(v);

	return slim_true;
}

slim_double
TDOMValue_ToDouble(TDOMValue *self)
{
	SLIM_ASSERT(TDOMValue_IsFinite(self));
	return TDOMValue_GetDouble(self);
}

slim_bool
TDOMValue_ToNumber(TDOMValue *self, TScriptEngine in_engine, TDOMValue *out_value)
{
	/* refer TJSValue_ToNumber() (in jsval.c) */
	jsFValue v = *((jsFValue*)self);

	if (jsFValue_IsNumberDouble(v) || jsFValue_IsNumberNaN(v) || jsFValue_IsNumberPositiveInfinity(v) ||
		jsFValue_IsNumberNegativeInfinity(v) || jsFValue_IsNumberNegativeZero(v) || jsFValue_IsNumberInteger(v)) {
		*out_value = *self;
		return slim_true;
	} else if (jsFValue_IsUndefined(v) || jsFValue_IsObject(v)) {
		*((jsFValue*)out_value) = jsFValue_ValueOfNumberNaN();
		return slim_true;
	} else if (jsFValue_IsNull(v)) {
		*((jsFValue*)out_value) = jsFValue_ValueOfNumberInteger(0);
		return slim_true;
	} else if (jsFValue_IsBoolean(v)) {
		*((jsFValue*)out_value) = jsFValue_ValueOfNumberInteger(TDOMValue_GetBool(self) ? 1 : 0);
		return slim_true;
	} else if (jsFValue_IsString(v)) {
		/* to number */
		jsFCellString *fcs;
		sii_bool neg;
		sii_double d, dd;
		sii_int len, n;
		sii_wchar *s;
		
		/* 9.3.1 ToNumber Applied to the String Type */
		
		fcs = jsFValue_GetString(*self);
		s = jsFCellString_GetBuffer(fcs);
		len = jsFCellString_Length(fcs);
		
		/* peephole optimization : one character */
		if (len == 1) {
			n = *s - '0';
			if (0 <= n && n <= 9) {
				*((jsFValue*)out_value) = jsFValue_ValueOfNumberInteger(n);
				return slim_true;
			}
		}
		
		if (jsutil_parseNumber(s, len, &neg, &d) == 0) {
			if (neg) {
				d = -d;
			}
			if (jsFMath_modf(d, &dd) == 0.0 && SII_JS_INT_MIN <= dd && dd <= SII_JS_INT_MAX) {
				n = sii_numeric_cast(sii_int, dd);
				if (neg && n == 0) {
					*((jsFValue*)out_value) = jsFValue_ValueOfNumberNegativeZero();
				} else {
					*((jsFValue*)out_value) = jsFValue_ValueOfNumberInteger(n);
				}
			}
			//KraZbiMod
			else
			{	
				TDOMValue_SetDouble(in_engine, out_value, d);
			}
		}		
		return slim_true;
	}
	SLIM_ASSERT(0);
#ifdef SLIM_CONFIG_DEBUG
	*((jsFValue*)out_value) = jsFValue_ValueOfNumberNaN();
#endif
	return slim_false;
}

slim_bool
TDOMValue_IsFObj(TDOMValue *self)
{
	jsFValue v = *((jsFValue*)self);

	if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v)))
		return slim_true;
	return slim_false;
}

TJSObject
TDOMValue_FObj(TDOMValue *self)
{
	jsFValue v = *((jsFValue*)self);

	if (TDOMValue_IsFObj(self))
		return (TJSObject)jsFValue_GetObject(v);
	return slim_nil;
}

slim_bool
TDOMValue_DeleteNewDOMString(TDOMValue *self)
{
	return slim_false; /* no caller checks its return value... */
}

slim_bool
TDOMValue_SetReservedForFutureUse(TScriptEngine in_engine, TDOMValue *self) /* ugh!; change (void to slim_bool) */
{
	jsFCellString *str;
	jsFValue v;

	str = jsFState_NewCellStringCSA(sii_reint_cast(jsFState*, in_engine->fThread), SII_T(""));
	if (str == sii_nil)
		goto memory_error;
	v = jsFValue_ValueOfString(str);
	*((jsFValue*)self) = v;
	return slim_true;

	/* failed */
	/* jsFCellString_Tidy(str); */ /* ugh!; how to delete ? */
memory_error:
	SLIM_ASSERT(0); /* ugh; */
	TScriptEngine_SetMemoryError(in_engine);
	TDOMValue_SetUndefined(self);
	return slim_false;
}

/* Loom expansion */
void
TDOMValue_Delete(TDOMValue *self)
{
	/* do nothing.. string will be tidied in Silkworm */
}

slim_bool
TDOMValue_Use(TDOMValue *self, TDOMValue *out_item)
{
	*out_item = *self;
	return slim_true;
}

slim_bool
TDOMValue_SetTime(TScriptEngine in_engine, TDOMValue *self, slim_bool in_valid, slim_time *in_time)
{
	if (in_valid /* && TJSContext_CheckUseDouble(TJSThread_GetContext(in_engine)) */) {
		if (!TDOMValue_SetDouble(in_engine, self, (slim_double)(in_time->msec + in_time->day * (slim_double)SLIM_TIME_MSECS_PER_DAY)))
			return slim_false;
	} else {
		*((jsFValue*)self) = jsFValue_ValueOfNumberNaN();
	}
	return slim_true;
}

slim_bool
TDOMValue_NeedGCLock(TDOMValue *self)
{
	return jsFValue_IsCell(*(jsFValue*)self);
}

slim_bool
TDOMValue_GCLock(TScriptEngineClass *in_class, TDOMValue *self)
{
	if (TDOMValue_NeedGCLock(self)) {
		jsFValue_ContextGCMark(*(jsFValue*)self);
		return TJSCell_GCLock(in_class, TDOMValue_GetCell(self));
	}
	return slim_true;
}

void
TDOMValue_GCUnlock(TScriptEngineClass *in_class, TDOMValue *self)
{
	if (TDOMValue_NeedGCLock(self)) {
		TJSCell_GCUnlock(in_class, TDOMValue_GetCell(self));
	}
}

jsFCell*
TDOMValue_GetCell(TDOMValue *self)
{
	jsFValue *jsf_value = (jsFValue*)self;
	SLIM_ASSERT(jsFValue_IsCell(*jsf_value));
	return jsFValue_GetCell(*jsf_value);
}

void
TDOMValue_LocalMark(TDOMValue *self)
{
	jsFValue_ContextGCMark(*(jsFValue*)self);
}
#endif /* end SLIM_CONFIG_LOOM */
#endif /* end SLIM_CONFIG_DOM */
