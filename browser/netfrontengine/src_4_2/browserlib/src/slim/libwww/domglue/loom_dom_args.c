/*
	loom_dom_args.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <jsb/jsbinding_glue_util.h>

slim_int
TDOMArgs_Length(TDOMArgs *self)
{
	return jsFState_CurrentContext((jsFState *)self)->fNArgs;
}

void
TDOMArgs_Display(TDOMArgs *self)
{
	SLIM_ASSERT(0); /* ugh!; todo */
}

TJSString
TDOMArgs_ToString(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i)
{
	jsFValue v;
	TJSString res;
	jsbFString *message;
	sii_char *msg_str;
	slim_int bytes;
	sii_int charset;

	TDOMArgs_GetItem(self, in_i, &v);
	SLIM_ASSERT(jsFValue_IsPrimitive(v));
	if (!jsFValue_IsString(v)) {
		v = jsFValue_PrimitiveToString(v, self); /* ugh!; error check ? */
	}
	message = jsFValue_GetString(v); /* [loom] ToString is already applied. */
	charset = TScriptEngine_SIICharSet(in_engine);
	msg_str = DOMUtil_NewArchCharSetSSFromUTF16SS(jsbFString_GetBuffer(message), jsbFString_Length(message), charset, &bytes);
	if (!msg_str) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_nil;
	}
	res = JSString_DelegateSS((slim_char*)msg_str, bytes);
	if (res != slim_nil)
		return res;
	/* failed */
	DOMUtil_DeleteArchCharSetSS(msg_str);
	TScriptEngine_SetMemoryError(in_engine);
	return slim_nil;
}

TJSString
TDOMArgs_ToStringDefaultSS(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i, slim_char *in_str, slim_int in_len)
{
	TJSString ts;

	if (in_i < TDOMArgs_Length(self))
		return TDOMArgs_ToString(in_engine, self, in_i);
	ts = JSString_NewSS(in_str, in_len);
	if (ts)
		return ts;

	/* failed */
	TScriptEngine_SetMemoryError(in_engine);
	return slim_nil;
}

slim_bool
TDOMArgs_ToBoolean(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i)
{
	TDOMValue v;
	TDOMArgs_GetItem(self, in_i, &v); /* todo: range check ? */
	if (jsFValue_IsUndefined(v)) {
		/* ECMA-262 3rd, 9.2 toBoolean */
		return slim_false;
	}
	return TDOMValue_ToBoolean(&v);
}

void
TDOMArgs_GetItem(TDOMArgs *self, slim_int in_index, TDOMValue *out_value)
{
	jsFState *state;
	slim_int index;

	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self);
#ifdef SLIM_CONFIG_DEBUG /* special case ? */
	if (in_index < 0) {
		TDOMValue_SetUndefined(out_value);
		return;
	}
#endif
	index = jsFState_CurrentContext(state)->fStackBase + in_index + 2; /* [loom] shift 2 for FrameUserData/FrameUserData */
	if (index >= state->fStack.fCurrentLength)
		TDOMValue_SetUndefined(out_value);
	else
		*out_value = jsFStack_GetAt(&state->fStack, index);
}
#ifdef SLIM_CONFIG_USE_WEBGL
void
TDOMArgs_GetItemAfterToString(TDOMArgs *self, slim_int in_index, slim_int in_obji,TDOMValue *out_value)
{
	jsFState *state;
	slim_int index;

	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self);
#ifdef SLIM_CONFIG_DEBUG /* special case ? */
	if (in_index < 0) {
		TDOMValue_SetUndefined(out_value);
		return;
	}
#endif
	index = jsFState_CurrentContext(state)->fStackBase + in_index + 2; /* [loom] shift 2 for FrameUserData/FrameUserData */
	if (index >= state->fStack.fCurrentLength)
		TDOMValue_SetUndefined(out_value);
	else
		*out_value = jsFStack_GetAt(&state->fStack, index+in_obji+1);
}
#endif
void
TDOMArgs_SetItem(TDOMArgs *self, slim_int in_index, TDOMValue *inout_value)
{
	jsFState *state;
	slim_int index;
	
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self);
#ifdef SLIM_CONFIG_DEBUG /* special case ? */
	if (in_index < 0) {
		TDOMValue_SetUndefined(inout_value);
		return;
	}
#endif
	index = jsFState_CurrentContext(state)->fStackBase + in_index + 2; /* [loom] shift 2 for FrameUserData/FrameUserData */
	if (index >= state->fStack.fCurrentLength)
		TDOMValue_SetUndefined(inout_value);
	else
		jsFStack_SetAt(&state->fStack, index, *inout_value);
}


/* moved from slim_dom_js.c(loom_dom_js.c) */
slim_bool
TDOMArgs_ToNumber(TScriptEngine in_engine, TDOMArgs *self, slim_int in_n, slim_int *out_n)
{
	TDOMValue v;
	TDOMArgs_GetItem(self, in_n, &v);
	SLIM_ASSERT(jsFValue_IsPrimitive(v));
	if (!jsFValue_IsNumber(v)) {
		v = jsFValue_PrimitiveToNumber(v, self); /* ugh!; error check ? */
	}
	*out_n = jsFValue_NumberToInt32(v); /* ugh!; error check ? */
	return slim_true;
}

slim_bool
TDOMArgs_ToDouble(TScriptEngine in_engine, TDOMArgs *self, slim_int in_n, slim_double *out_n, slim_bool *out_finite)
{
	TDOMValue v;
	TDOMArgs_GetItem(self, in_n, &v);
	SLIM_ASSERT(jsFValue_IsPrimitive(v));
	if (!jsFValue_IsNumber(v)) {
		v = jsFValue_PrimitiveToNumber(v, self); /* ugh!; error check ? */
	}
	*out_n = (slim_double)jsFValue_GetIDLDouble(v); /* ugh!: We depend on sii_double being same as slim_double. */
	*out_finite = TDOMValue_IsFinite(&v);
	return slim_true;
}

/* moved from slim_dom_js.c(loom_dom.c) */
slim_int
TDOMArgs_GetDOMObj(TDOMArgs *self, slim_int in_i, TDOMObj *out_obj)
{
	TDOMValue value;
	TDOMObj obj;
	TScriptEngineClass *engine_class;

	TDOMArgs_GetItem(self, in_i, &value);
	if (TDOMValue_IsNull(&value)) {
		*out_obj = TDOMObj_Nil;
		return SLIM_E_OK;
	} else if (!TDOMValue_IsObj(&value)) {
		return SLIM_E_GENERIC;
	}
	engine_class = TScriptEngine_Class((TScriptEngine)jsbFThread_PeekUserData(self));
	obj = TDOMValue_GetObj(&value);
	if (!TDOMObj_IsDOMObj(engine_class, obj))
		return SLIM_E_GENERIC;
	*out_obj = obj;
	return SLIM_E_OK;
}
#ifdef SLIM_CONFIG_USE_WEBGL
slim_int
TDOMArgs_GetDOMObjAfterToString(TDOMArgs *self, slim_int in_i,slim_int in_obji, TDOMObj *out_obj)
{
	TDOMValue value;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	
	TDOMArgs_GetItemAfterToString(self, in_i,in_obji, &value);
	if (TDOMValue_IsNull(&value)) {
		*out_obj = TDOMObj_Nil;
		return SLIM_E_OK;
	} else if (!jsFValue_IsObject(value)) {
		return SLIM_E_GENERIC;
	}
	engine_class = TScriptEngine_Class((TScriptEngine)jsbFThread_PeekUserData(self));
	obj = TDOMValue_GetObj(&value);
	if (!TDOMObj_IsDOMObj(engine_class, obj))
		return SLIM_E_GENERIC;
	*out_obj = obj;
	return SLIM_E_OK;
}
#endif
/*
 * caller of TDOMArgs_GetDOMString() should ensure TDOMArgs(in_i) value is already converted to primitive.
 */
slim_bool
TDOMArgs_GetDOMString(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i, TDOMString *out_uri)
{
	TDOMValue value;
	slim_bool is_null;
	TDOMString uri;

	TDOMArgs_GetItem(self, in_i, &value);
	is_null = TDOMValue_IsNull(&value);
	if (!is_null) {
		uri = TDOMArgs_ToString(in_engine, self, in_i);
		if (!uri)
			return slim_false;
		*out_uri = uri;
		return slim_true;
	} else {
		*out_uri = slim_nil;
		return slim_true;
	}
}
#endif /* end SLIM_CONFIG_LOOM */
#endif /* end SLIM_CONFIG_DOM */
