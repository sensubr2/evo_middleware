/*
	loom_jsutil.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <sii/encode.h>
#include <slim/libwww.h>

/* Util */
slim_int
js_format_jstoken(slim_char *out_s, TJSToken *in_token) /* for debug */
{
	SLIM_ASSERT(0);
	return -1;
}

slim_int
js_format_jsvalue(slim_char *out_s, TJSValue *in_value) /* for debug */
{
	SLIM_ASSERT(0);
	return -1;
}

slim_int
js_format_jsfvalue(TJSThread in_js, slim_char *out_s, jsFValue *in_value)
{
	TJSString str;
	TJSObject obj;
	slim_int len;
	jsFValue v, obj_str;
	jsFState_EError err;

	if (TDOMValue_IsDOMString(in_value)) {
		str = TDOMValue_MakeDOMString(in_js, in_value);
		if (str == slim_nil) {
			TJSThread_SetMemoryError(in_js);
			return -1; /* memory error */
		}
		len = TJSString_Length(str);
		if (out_s != slim_nil) {
			slim_memcpy((void*)out_s, (void*)TJSString_Locate(str), len);
			TJSString_Unlocate(str);
		}
		TJSString_Delete(str);
		return len;
	} else if (TDOMValue_IsNumber(in_value)) {
		v = *in_value;
		if (jsFValue_IsNumberInteger(v)) {
			return slim_format_int(out_s, jsFValue_GetNumberInteger(v));
		} else if (jsFValue_IsNumberDouble(v)) {
			if (out_s == slim_nil) {
				return SII_DBL_MAX_STRING_SIZE;
			} else {
				return jsutil_finite_toString(jsFValue_GetNumberDouble(v), (sii_int)10, (sii_char *)out_s);
			}
		} else if (jsFValue_IsNumberSpecial(v)) {
			if (jsFValue_IsNumberPositiveInfinity(v)) {
				return slim_format_cs(out_s, SLIM_T("Infinity"));
			} else if (jsFValue_IsNumberNegativeInfinity(v)) {
				return slim_format_cs(out_s, SLIM_T("-Infinity"));
			} else if (jsFValue_IsNumberNegativeZero(v)) {
				return slim_format_cs(out_s, SLIM_T("0"));
			} else if (jsFValue_IsNumberNaN(v)) {
				return slim_format_cs(out_s, SLIM_T("NaN"));
			} else {
				SLIM_ASSERT(0);
			}
		} else {
			SLIM_ASSERT(0);
		}
	} else if (TDOMValue_IsBool(in_value)) {
		return slim_format_cs(out_s, TDOMValue_GetBool(in_value) ? SLIM_T("true") : SLIM_T("false"));
	} else if (TDOMValue_IsObj(in_value)) {
		/* object.toString() */
		obj = TDOMValue_GetObj(in_value);
		if (!TDOMObj_IsDOMObj(in_js->fClass, obj)) {
			err = JSUtil_ConvertObjectToPrimitiveString(in_js, iTJSObject_CellObject(obj), &obj_str);
			if (err != jsFState_E_OK) {
				TJSThread_SetMemoryError(in_js);
				return -1; /* memory error */
			}
			return js_format_jsfvalue(in_js, out_s, &obj_str);
		} else {
			return DOMUtil_FormatDOMObject(in_js, obj, out_s);
		}
	} else if (TDOMValue_IsNull(in_value)) {
		return slim_format_cs(out_s, SLIM_T("null"));
	} else if (TDOMValue_IsUndefined(in_value)) {
		return slim_format_cs(out_s, SLIM_T("undefined"));
	}
	SLIM_ASSERT(0);
	return 0;
}

/* Loom expansion */


/*                             */
/* jsFCellFunctionProgressiveFX */
/*                             */
/* Ugh!: [loom] should be derive from jsFCellFunctionProgressiveF */

#define jsFCellFunctionProgressiveFX__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellFunctionProgressiveFX__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellFunctionProgressiveFX__Mark jsFCellFunctionProgressive__Mark

#define jsFCellFunctionProgressiveFX__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellFunctionProgressiveFX__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellFunctionProgressiveFX__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellFunctionProgressiveFX__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellFunctionProgressiveFX__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellFunctionProgressiveFX__Construct jsFCellFunctionProgressive__Construct

#define jsFCellFunctionProgressiveFX__Call jsFCellFunctionProgressive__Call

#define jsFCellFunctionProgressiveFX__ExecProgress jsFCellFunctionProgressive__ExecProgress

#define jsFCellFunctionProgressiveFX__InitialPrototype jsFCellFunctionProgressive__InitialPrototype

#define jsFCellFunctionProgressiveFX__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

#define jsFCellFunctionProgressiveFX__InitialPrototypeProperty jsFCellFunctionProgressive__InitialPrototypeProperty

SII_ROM jsFObjectClass jsFCellFunctionProgressiveFX_gClass = {
    &jsFCellFunctionProgressiveF_gClass,
    SII_VCNAM_JSID_Function,
};

#define jsFValue_BelongsToFunctionProgressiveFXClass(self) jsFValue_BelongsToClass(self, &jsFCellFunctionProgressiveFX_gClass)

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionProgressiveFX_gVTable = {
    { { jsFCellFunctionProgressiveFX__ValueVTable, jsFCellFunctionProgressiveFX__Tidy, jsFCellFunctionProgressiveFX__Mark, jsFCellFunctionProgressiveFX__CountChildCells, jsFCellFunctionProgressiveFX__GetNthField, sii_nil, },
        jsFCellFunctionProgressiveFX__GetOwnRef,
        jsFCellFunctionProgressiveFX__GetOwnRefK,
        jsFCellFunctionProgressiveFX__DefaultValue,
        jsFCellFunctionProgressiveFX__Construct,
        jsFCellFunctionProgressiveFX__Call,
        jsFCellFunctionProgressiveFX__ExecProgress,
        jsFCellFunctionProgressiveFX__InitialPrototype,
        jsFCellFunctionProgressiveFX__EnumerateExtraPropertyName,
        &jsFCellFunctionProgressiveFX_gClass, },
    jsFCellFunctionProgressiveFX__InitialPrototypeProperty,
};

sii_bool
jsFCellFunctionProgressiveFX_Initialize(jsFCellFunctionProgressiveFX *self, jsFState *in_js, sii_wchar *in_name, sii_int in_name_len, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop, sii_opaque in_userdata)
{
    if (!jsFCellFunctionProgressiveF_Initialize(&self->b, in_js, in_call_proc_array, in_construct_proc_array, SII_VCID_JSID_empty_string, in_len_prop, sii_nil))
        return sii_false;
    self->fUserData = in_userdata;
	self->b.fFinalizerOnException = sii_nil;
	self->fDeleteProc = slim_nil;
	self->fFuncName = in_name;
	self->fFuncNameLen = in_name_len;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionProgressiveFX(jsFState *self, sii_wchar *in_name, sii_int in_name_len, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop, sii_opaque in_userdata)
{
    jsFCellFunctionProgressiveFX *o;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_CELLFUNCTION);
    o = jsFState_NewCell(self, sii_sizeof(*o));
	if (!o) {
		SLIM_FROM_POP();
        return sii_nil;
	}
    jsFCell_SetVTable(&o->b.b.b.b.b, &jsFCellFunctionProgressiveFX_gVTable.b.b); /* Ugh!: [loom] */
	if (!jsFCellFunctionProgressiveFX_Initialize(o, self, in_name, in_name_len, in_call_proc_array, in_construct_proc_array, in_len_prop, in_userdata)) {
		SLIM_FROM_POP();
        return sii_nil;
	}
	SLIM_FROM_POP();
    return &o->b.b.b.b;
}


#define jsFCellFunctionProgressiveFXProto__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellFunctionProgressiveFXProto__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellFunctionProgressiveFXProto__Mark jsFCellFunctionProgressive__Mark

#define jsFCellFunctionProgressiveFXProto__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellFunctionProgressiveFXProto__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellFunctionProgressiveFXProto__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellFunctionProgressiveFXProto__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellFunctionProgressiveFXProto__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellFunctionProgressiveFXProto__Construct jsFCellFunctionProgressive__Construct

#define jsFCellFunctionProgressiveFXProto__Call jsFCellFunctionProgressive__Call

#define jsFCellFunctionProgressiveFXProto__ExecProgress jsFCellFunctionProgressive__ExecProgress

#define jsFCellFunctionProgressiveFXProto__InitialPrototype jsFCellFunctionProgressive__InitialPrototype

#define jsFCellFunctionProgressiveFXProto__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

#define jsFCellFunctionProgressiveFXProto__InitialPrototypeProperty jsFCellFunctionProgressive__InitialPrototypeProperty

SII_ROM jsFObjectClass jsFCellFunctionProgressiveFXProto_gClass = {
    &jsFCellFunctionProgressiveF_gClass,
		SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionProgressiveFXProto_gVTable = {
    { { jsFCellFunctionProgressiveFXProto__ValueVTable, jsFCellFunctionProgressiveFXProto__Tidy, jsFCellFunctionProgressiveFXProto__Mark, jsFCellFunctionProgressiveFXProto__CountChildCells, jsFCellFunctionProgressiveFXProto__GetNthField, sii_nil, },
        jsFCellFunctionProgressiveFXProto__GetOwnRef,
        jsFCellFunctionProgressiveFXProto__GetOwnRefK,
        jsFCellFunctionProgressiveFXProto__DefaultValue,
        jsFCellFunctionProgressiveFXProto__Construct,
        jsFCellFunctionProgressiveFXProto__Call,
        jsFCellFunctionProgressiveFXProto__ExecProgress,
        jsFCellFunctionProgressiveFXProto__InitialPrototype,
        jsFCellFunctionProgressiveFXProto__EnumerateExtraPropertyName,
        &jsFCellFunctionProgressiveFXProto_gClass, },
		jsFCellFunctionProgressiveFXProto__InitialPrototypeProperty,
};

#define jsFCellFunctionProgressiveFXProto_Initialize jsFCellFunctionProgressiveFX_Initialize

jsFCellObject *
jsFState_NewCellFunctionProgressiveFXProto(jsFState *self)
{
    jsFCellFunctionProgressiveFX *o;
	
	SLIM_FROM_PUSH(SLIM_LOOM_FROM_CELLFUNCTION);
    o = jsFState_NewCell(self, sii_sizeof(*o));
	if (!o) {
		SLIM_FROM_POP();
        return sii_nil;
	}
    jsFCell_SetVTable(&o->b.b.b.b.b, &jsFCellFunctionProgressiveFXProto_gVTable.b.b); /* Ugh!: [loom] */
	if (!jsFCellFunctionProgressiveFXProto_Initialize(o, self, jsFFamousIdent_Name(SII_VCID_JSID_empty_string), 0, slim_nil, slim_nil, 0, slim_nil)) {
		SLIM_FROM_POP();
        return sii_nil;
	}
	SLIM_FROM_POP();
    return &o->b.b.b.b;
}

static sii_bool
jsFCellFunctionProgressiveFXProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    jsFCellObject *error;
    jsFCellFunctionProgressiveFX *func_fx;
    sii_int total_chars;
	
    if (!jsFValue_IsObject(*in_this) || !jsFValue_BelongsToFunctionProgressiveFXClass(*in_this))
        goto type_error;
	
	func_fx = sii_down_cast(jsFCellFunctionProgressiveFX *, jsFValue_GetObject(*in_this));

    total_chars = SII_VCLEN_JSID_Function_toString_FuncStart + func_fx->fFuncNameLen + SII_VCLEN_JSID_Function_toString_BodyNative;
    s = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
    if (!s)
        return sii_false;
    SII_VERIFY(jsFCellString_AppendSS(s, in_js, SII_VCNAM_JSID_Function_toString_FuncStart, SII_VCLEN_JSID_Function_toString_FuncStart));
    if (func_fx->fFuncNameLen > 0) {
		SII_ASSERT(func_fx != sii_nil);
        SII_VERIFY(jsFCellString_AppendSS(s, in_js, func_fx->fFuncName, func_fx->fFuncNameLen));
	}
    SII_VERIFY(jsFCellString_AppendSS(s, in_js, SII_VCNAM_JSID_Function_toString_BodyNative, SII_VCLEN_JSID_Function_toString_BodyNative));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
type_error:
    error = jsFState_NewCellTypeErrorObject(in_js);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

sii_bool
jsFCellFunctionProgressiveFXProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellFunctionProgressiveFXProto_Method_toString, 0);
	return sii_true;
}

sii_bool
jsbFObject_AddNativeProgressiveMethodFX(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, jsFCellObject *in_proto, SII_ROM jsbFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_opaque in_userdata)
{
    jsFCellObject *func;
    jsFState *js_state;
	sii_wchar *name;
	sii_bool ans;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_PROGRESSIVEMETHOD);
	name = jsbFBindString_GetBuffer(in_name);
    js_state = sii_reint_cast(jsFState *, in_thread);
	func = jsFState_NewCellFunctionProgressiveFX(js_state, name, jsbFBindString_Length(in_name), in_call_proc_array, in_construct_proc_array,  0, in_userdata);
    if (!func) {
		SLIM_FROM_POP();
        return sii_false;
    }
	if (in_proto != sii_nil) {
		func->fPrototype = in_proto;
	}
	ans = jsFCellObject_AddPropertyObject(self, js_state, in_name, jsFProperty_FLAG_DONTENUM, func); /* TODO: DONTENUM?? */
	SLIM_FROM_POP();
	return ans;
}

sii_bool
jsbFObject_AddNativeProgressivePropertyFX(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag, sii_opaque in_userdata)
{
    jsFCellObject *func;
    jsFCellGetterSetter *cgs;
    jsFState *js_state;
	sii_bool ans;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_PROGRESSIVEPROPERTY);
    js_state = sii_reint_cast(jsFState *, in_thread);
    cgs = jsFState_NewCellGetterSetter(js_state);
	if (!cgs) {
		SLIM_FROM_POP();
        return sii_false;
	}
    func = jsFState_NewCellFunctionProgressiveFX(js_state, jsFFamousIdent_Name(SII_VCID_JSID_empty_string), 0, in_getter_proc_array, sii_nil, 0, in_userdata);
	if (!func) {
		SLIM_FROM_POP();
        return sii_false;
	}
    cgs->fGetter = sii_down_cast(jsFCellFunction *, func);
    func = jsFState_NewCellFunctionProgressiveFX(js_state, jsFFamousIdent_Name(SII_VCID_JSID_empty_string), 0, in_setter_proc_array, sii_nil, 1, in_userdata);
	if (!func) {
		SLIM_FROM_POP();
        return sii_false;
	}
    cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
	ans = jsFCellObject_AddProperty(self, js_state, in_name, (jsFProperty_FLAG_GETTERSETTER | in_flag), jsFValue_ValueOfGetterSetter(cgs));
	SLIM_FROM_POP();
	return ans;
}

sii_opaque
jsFCellFunctionProgressiveFX_UserData(jsbFObject *self)
{
	jsFCellFunctionProgressiveFX *func;

    func = sii_reint_cast(jsFCellFunctionProgressiveFX *, self);
	return func->fUserData;
}

static void
jsFCellFunctionProgressiveFX_DoFinalize(jsFState *in_js)
{
	jsFCellFunctionProgressiveFX *o;
	jsFCellFrameUserDataObject *obj;
	jsFValue v;
	sii_int i;

	v = jsFStack_GetAt(&in_js->fContextChain.fStack, jsFState_CurrentContext(in_js)->fStackBase + 1); /* [loom] shift 1 for FrameUserData/FrameUserData */
	SII_ASSERT(jsFValue_IsUndefined(v) || jsFValue_IsObject(v));
	if (jsFValue_IsObject(v)) {
		obj = sii_down_cast(jsFCellFrameUserDataObject *, jsFValue_GetObject(v));
		o = sii_reint_cast(jsFCellFunctionProgressiveFX*, jsFState_CurrentContext(in_js)->fFunction);
		if (o->fDeleteProc != sii_nil) {
			(*o->fDeleteProc)((TJSThread)jsbFThread_PeekUserData((jsbFThread*)in_js), (slim_opaque*)&obj->fFrameUserData);
		}
		o->fDeleteProc = slim_nil;
		for (i = 0; i < SII_ARRAYSIZE(obj->fFrameUserData); i++) {
			obj->fFrameUserData[i] = slim_nil;
		}
	}
}

static sii_bool
jsFCellFunctionProgressiveFX_Finalize(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFCellFunctionProgressiveFX_DoFinalize(in_js);
	return sii_true;
}

void
jsFCellFunctionProgressiveFX_SetFrameUserDataDeleteProc(jsbFObject *self, jsframe_userdata_delete_proc in_proc)
{
	jsFCellFunctionProgressiveFX *func;

    func = sii_reint_cast(jsFCellFunctionProgressiveFX *, self);
	func->b.fFinalizerOnException = jsFCellFunctionProgressiveFX_Finalize;
	func->fDeleteProc = in_proc;
}

void
jsFCellFunctionProgressiveFX_InvokeFinalize(jsbFThread *in_thread, jsbFObject *self)
{
	jsFCellFunctionProgressiveFX_DoFinalize(in_thread);
}

/* FrameUserDataObject */

#define jsFCellFrameUserDataObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellFrameUserDataObject__Tidy jsFCellObject__Tidy

#define jsFCellFrameUserDataObject__Mark jsFCellObject__Mark

#define jsFCellFrameUserDataObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellFrameUserDataObject__GetNthField jsFCellObject__GetNthField

#define jsFCellFrameUserDataObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellFrameUserDataObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellFrameUserDataObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellFrameUserDataObject__Construct jsFCellObject__Construct

#define jsFCellFrameUserDataObject__Call jsFCellObject__Call

#define jsFCellFrameUserDataObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellFrameUserDataObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    return sii_nil;
}

#define jsFCellFrameUserDataObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellFrameUserDataObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_empty_string,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellFrameUserDataObject_gVTable = {
    { jsFCellFrameUserDataObject__ValueVTable, jsFCellFrameUserDataObject__Tidy, jsFCellFrameUserDataObject__Mark, jsFCellFrameUserDataObject__CountChildCells, jsFCellFrameUserDataObject__GetNthField, sii_nil, },
    jsFCellFrameUserDataObject__GetOwnRef,
    jsFCellFrameUserDataObject__GetOwnRefK,
    jsFCellFrameUserDataObject__DefaultValue,
    jsFCellFrameUserDataObject__Construct,
    jsFCellFrameUserDataObject__Call,
    jsFCellFrameUserDataObject__ExecProgress,
    jsFCellFrameUserDataObject__InitialPrototype,
    jsFCellFrameUserDataObject__EnumerateExtraPropertyName,
    &jsFCellFrameUserDataObject_gClass,
};

static sii_bool
jsFCellFrameUserDataObject_Initialize(jsFCellFrameUserDataObject *self, jsFState *in_js)
{
	sii_int i;

    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
	for (i = 0; i < SII_ARRAYSIZE(self->fFrameUserData); i++) {
		self->fFrameUserData[i] = slim_nil;
	}
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFrameUserDataObject(jsFState *self)
{
    jsFCellFrameUserDataObject *o;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_CELLFRAMEUSERDATA);
    o = jsFState_NewCell(self, sii_sizeof(*o));
	if (!o) {
		SLIM_FROM_POP();
        return sii_nil;
	}
    jsFCell_SetVTable(&o->b.b, &jsFCellFrameUserDataObject_gVTable.b);
	if (!jsFCellFrameUserDataObject_Initialize(o, self)) {
		SLIM_FROM_POP();
        return sii_nil;
	}
	SLIM_FROM_POP();
    return &o->b;
}

void
jsFCellFrameUserDataObject_SetFrameUserData(jsbFObject *self, slim_int in_x, slim_opaque in_userdata)
{
	jsFCellFrameUserDataObject *obj;

    obj = sii_reint_cast(jsFCellFrameUserDataObject *, self);
	if (in_x < 0 || in_x >= SII_ARRAYSIZE(obj->fFrameUserData)) {
		SLIM_ASSERT(0); /* range error */
		return;
	}
	obj->fFrameUserData[in_x] = in_userdata;
}

slim_opaque
jsFCellFrameUserDataObject_FrameUserData(jsbFObject *self, slim_int in_x)
{
	jsFCellFrameUserDataObject *obj;

    obj = sii_reint_cast(jsFCellFrameUserDataObject *, self);
	if (in_x < 0 || in_x >= SII_ARRAYSIZE(obj->fFrameUserData)) {
		SLIM_ASSERT(0); /* range error */
		return slim_nil;
	}
	return obj->fFrameUserData[in_x];
}

/* DOM special case attribute progress */
jsbFBindString*
jsFCellFunctionProgressiveFX_AttrName(jsbFObject *self)
{
	return sii_reint_cast(jsbFBindString *, jsFCellFunctionProgressiveFX_UserData(self));
}

static sii_int
JSUtil_ConvertCharSet(slim_int in_charset)
{
	sii_int new_charset = FCodec_CHARSET_ASCII; /* ugh!; */
	switch(in_charset) {
		case SLIM_CHARSET_US_ASCII:
			new_charset = FCodec_CHARSET_ASCII;
			break;
		case SLIM_CHARSET_SHIFT_JIS:
			new_charset = FCodec_CHARSET_SJIS;
			break;
		case SLIM_CHARSET_EUC_JP:
			new_charset = FCodec_CHARSET_EUCJP;
			break;
		case SLIM_CHARSET_ISO_2022_JP:
			new_charset = FCodec_CHARSET_ISO2022JP;
			break;
		case SLIM_CHARSET_ISO_8859_1:
			new_charset = FCodec_CHARSET_ISO8859_1;
			break;
		case SLIM_CHARSET_ISO_8859_15:
			new_charset = FCodec_CHARSET_ISO8859_15;
			break;
		case SLIM_CHARSET_WINDOWS_1252:
			new_charset = FCodec_CHARSET_CP1252;
			break;
		case SLIM_CHARSET_EUC_KR:
			new_charset = FCodec_CHARSET_EUCKR;
			break;
		case SLIM_CHARSET_UHC:
			new_charset = FCodec_CHARSET_UHC;
			break;
		case SLIM_CHARSET_GB2312:
			new_charset = FCodec_CHARSET_EUCCN;
			break;
		case SLIM_CHARSET_GBK:
			new_charset = FCodec_CHARSET_GBK;
			break;
		case SLIM_CHARSET_GB18030:
			new_charset = FCodec_CHARSET_GB18030;
			break;
		case SLIM_CHARSET_BIG5:
			new_charset = FCodec_CHARSET_BIG5;
			break;
		case SLIM_CHARSET_BIG5_HKSCS:
			new_charset = FCodec_CHARSET_BIG5HKSCS;
			break;
		case SLIM_CHARSET_ISO_8859_4:
			new_charset = FCodec_CHARSET_ISO8859_4;
			break;
		case SLIM_CHARSET_WINDOWS_1257:
			new_charset = FCodec_CHARSET_CP1257;
			break;
		case SLIM_CHARSET_ISO_8859_2:
			new_charset = FCodec_CHARSET_ISO8859_2;
			break;
		case SLIM_CHARSET_WINDOWS_1250:
			new_charset = FCodec_CHARSET_CP1250;
			break;
		case SLIM_CHARSET_ISO_8859_5:	
			new_charset = FCodec_CHARSET_ISO8859_5;
			break;
		case SLIM_CHARSET_WINDOWS_1251:
			new_charset = FCodec_CHARSET_CP1251;
			break;
		case SLIM_CHARSET_KOI8_R:
			new_charset = FCodec_CHARSET_KOI8_R;
			break;
		case SLIM_CHARSET_ISO_8859_7:
			new_charset = FCodec_CHARSET_ISO8859_7;
			break;
		case SLIM_CHARSET_WINDOWS_1253:
			new_charset = FCodec_CHARSET_CP1253;
			break;
		case SLIM_CHARSET_ISO_8859_10:
			new_charset = FCodec_CHARSET_ISO8859_10;
			break;
		case SLIM_CHARSET_ISO_8859_3:
			new_charset = FCodec_CHARSET_ISO8859_3;
			break;
		case SLIM_CHARSET_WINDOWS_874:
			new_charset = FCodec_CHARSET_CP874;
			break;
		case SLIM_CHARSET_ISO_8859_9:
			new_charset = FCodec_CHARSET_ISO8859_9;
			break;
		case SLIM_CHARSET_WINDOWS_1254:
			new_charset = FCodec_CHARSET_CP1254;
			break;
		case SLIM_CHARSET_ISO_8859_6:
			new_charset = FCodec_CHARSET_ISO8859_6;
			break;
		case SLIM_CHARSET_WINDOWS_1256:
			new_charset = FCodec_CHARSET_CP1256;
			break;
		case SLIM_CHARSET_ISO_8859_8:
			new_charset = FCodec_CHARSET_ISO8859_8;
			break;
		case SLIM_CHARSET_ISO_8859_8_I:
			new_charset = FCodec_CHARSET_ISO8859_8_I;
			break;
		case SLIM_CHARSET_WINDOWS_1255:
			new_charset = FCodec_CHARSET_CP1255;
			break;
		case SLIM_CHARSET_VISCII:
			new_charset = FCodec_CHARSET_VISCII;
			break;
		case SLIM_CHARSET_WINDOWS_1258:
			new_charset = FCodec_CHARSET_CP1258;
			break;
		case SLIM_CHARSET_UTF_8:
			new_charset = FCodec_CHARSET_UTF8;
			break;
		case SLIM_CHARSET_UTF_16BE:
			new_charset = FCodec_CHARSET_UTF16BE;
			break;
		case SLIM_CHARSET_UTF_16LE:
			new_charset = FCodec_CHARSET_UTF16LE;
			break;
		case SLIM_CHARSET_UCS_2BE:
			new_charset = FCodec_CHARSET_UTF16BE;
			break;
		case SLIM_CHARSET_UCS_2LE:
			new_charset = FCodec_CHARSET_UTF16LE;
			break;
		case SLIM_CHARSET_UCS_4BE:
			new_charset = FCodec_CHARSET_UTF32BE;
			break;
		case SLIM_CHARSET_UCS_4LE:
			new_charset = FCodec_CHARSET_UTF32LE;
			break;
		default:
			SLIM_ASSERT(0);
			break;
	}

	return new_charset;
}

/* convert arch charset string to utf16 string */
/* out_utf16_len: the size of allocated memory */
/* if in_s contains only ascii, out_utf16_len = in_s_len = total bytes of in_s*/
/* if in_s contains MBCS, out_utf16_len = total chars of in_s < in_s_len */
/* This forces convertion even if in_s contains wrong byte data */
sii_wchar *
JSUtil_NewUTF16SSFromArchCharSetSS(slim_char *in_s, slim_int in_s_len, slim_int in_charset, sii_int *out_utf16_len)
{
	sii_wchar *utfss;
	sii_int utfss_len;
	sii_int bytes;
	sii_bool ok;
	FCodec codec;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_STRING_UTF16);
	SII_ASSERT(in_s_len >= 0);
	ok = FCodec_Initialize(&codec, JSUtil_ConvertCharSet(in_charset));	
	if (!ok) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	/* Set FCodec to DecodeUnmappingSubstMode */
	FCodec_SetDecodeUnmappingSubstMode(&codec, sii_true);
	/* Set FCodec to DecodeIllegalSeqSubstMode */
	FCodec_SetDecodeIllegalSeqSubstMode(&codec, sii_true);
	utfss_len = FCodec_Decode(&codec, in_s, in_s_len, sii_nil, -1, slim_nil, slim_nil);
	if (FCodec_ERROR(utfss_len)) {
		FCodec_Finalize(&codec);
		SLIM_FROM_POP();
		return slim_nil;
	}

	utfss = sii_memory_zeroalloc((utfss_len + 1) * sii_sizeof(sii_wchar));
	if (utfss == sii_nil) {
		FCodec_Finalize(&codec);
		SLIM_FROM_POP();
		return slim_nil;
	}
	bytes = FCodec_Decode(&codec, in_s, in_s_len, utfss, utfss_len, slim_nil, slim_nil);
	/* Caller needs to neglect FCodec_ERR_FEW_SRC */
	if (bytes != FCodec_ERR_FEW_SRC) {
		if (FCodec_ERROR(bytes)) {
			sii_memory_free(utfss);
			FCodec_Finalize(&codec);
			SLIM_FROM_POP();
			return slim_nil;
		}
	}

	FCodec_Finalize(&codec);
	if(out_utf16_len != slim_nil) {
		*out_utf16_len = utfss_len;
	}
	SLIM_FROM_POP();
	return utfss;
}

void
JSUtil_DeleteUTF16SS(sii_wchar *in_s)
{
	SII_ASSERT(in_s);
	sii_memory_free(in_s);
}

/* convert utf16 string to arch charset string */
/* out_arch_charset_len : the size of allocated memory */
/* if in_s contains only ascii, out_arch_charset_len = in_s_len = bytes of arch charset string returned*/
/* if in_s contains MBCS, out_arch_charset_len = bytes of arch charset string returned > in_s_len */
sii_char *
JSUtil_NewArchCharSetSSFromUTF16SS(sii_wchar *in_s, sii_int in_s_len, slim_int in_charset, sii_int *out_arch_charset_len)
{
	sii_char *arch_charset;
	sii_int arch_charset_len;
	sii_int bytes;
	sii_bool ok;
	FCodec codec;
	SII_PRIVATE SII_ROM sii_byte cUTF8ReplaceCharacterSequence[] = {0xEF, 0xBF, 0xBD};

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_STRING_ARCHCHARSET);
	SII_ASSERT(in_s_len >= 0);
	ok = FCodec_Initialize(&codec, JSUtil_ConvertCharSet(in_charset));	
	if (!ok) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	/* Set FCodec to EncodeUnmappingSubstMode */
	FCodec_SetEncodeUnmappingSubstMode(&codec, sii_true);
	/* Set FCodec to EncodeIllegalSeqSubstMode */
	FCodec_SetEncodeIllegalSeqSubstMode(&codec, sii_true);
	if (codec.fRealCharset == FCodec_CHARSET_UTF8) {
		FCodec_SetEncodeIllegalSeqSubstByteSeq(&codec, sii_const_cast(sii_byte *, cUTF8ReplaceCharacterSequence), sii_sizeof(cUTF8ReplaceCharacterSequence));
	}
	arch_charset_len = FCodec_Encode(&codec, in_s, in_s_len, sii_nil, -1, sii_nil, sii_nil);
	while (arch_charset_len == FCodec_ERR_FEW_SRC) {
		SII_ASSERT(in_s_len > 0);
		in_s_len--;
		arch_charset_len = FCodec_Encode(&codec, in_s, in_s_len, sii_nil, -1, sii_nil, sii_nil);
		SII_ASSERT(arch_charset_len >= 0 || arch_charset_len == FCodec_ERR_FEW_SRC);
	}
	arch_charset = sii_memory_zeroalloc(arch_charset_len + 1);
	if (arch_charset == sii_nil) {
		FCodec_Finalize(&codec);
		SLIM_FROM_POP();
		return slim_nil;
	}
	bytes = FCodec_Encode(&codec, in_s, in_s_len, arch_charset, arch_charset_len, sii_nil, sii_nil);
	if (FCodec_ERROR(bytes)) {
		sii_memory_free(arch_charset);
		FCodec_Finalize(&codec);
		SLIM_FROM_POP();
		return slim_nil;
	}

	FCodec_Finalize(&codec);
	if(out_arch_charset_len != slim_nil) {
		*out_arch_charset_len = arch_charset_len;
	}
	SLIM_FROM_POP();
	return arch_charset;
}

/* convert utf16 string to arch charset string */
/* out_arch_charset_len : the size of allocated memory */
/* if in_fcs contains only ascii, out_arch_charset_len = bytes of arch charset string returned*/
/* if in_fcs contains MBCS, out_arch_charset_len = bytes of arch charset string returned */
sii_char *
JSUtil_NewArchCharSetSSFromUTF16FS(jsbFBindString *in_fcs, slim_int in_charset, sii_int *out_arch_charset_len)
{
	sii_wchar *src;
	sii_int src_len;

	SII_ASSERT(in_fcs);
	src = jsFCellString_GetBuffer(in_fcs);
	src_len = jsFCellString_Length(in_fcs); 
	return JSUtil_NewArchCharSetSSFromUTF16SS(src, src_len, in_charset, out_arch_charset_len);
}

void
JSUtil_DeleteArchCharSetSS(sii_char *in_s)
{
	SII_ASSERT(in_s);
	sii_memory_free(in_s);
}

/*
 * Convert a ArchCharset C-string to jsbFBindString
 */
jsbFBindString *
JSUtil_NewBindStringFromArchCharSetSS(TJSThread in_thrd, slim_char *in_s, slim_int in_s_len)
{
	jsbFBindContext *bind_context;
	jsbFBindString *val_string;
	sii_wchar *wchar_s;
	slim_int charset, wchar_s_len;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_STRING_UTF16);
	charset = TJSThread_CharSet(in_thrd);
	wchar_s = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_s_len, charset, &wchar_s_len);
	if (!wchar_s) {
		SLIM_FROM_POP();
		return sii_nil;
	}

	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	val_string = jsbFBindContext_NewBindStringSS(bind_context, wchar_s, wchar_s_len);
	JSUtil_DeleteUTF16SS(wchar_s);
	SLIM_FROM_POP();
	return val_string;
}

/*
 * Convert a jsbFObject to primitive string without a interruption
 */
jsFState_EError
JSUtil_ConvertObjectToPrimitiveString(TJSThread in_thrd, jsFCellObject *in_obj, jsFValue *out_val)
{
    TJSContext js_context;
	jsbFHostContext *host_context;
	jsbFThread *more_thrd;
	jsFState_EError err;
	sii_bool end;
	TJSThread js_thread;

	SLIM_ASSERT(in_thrd);
	SLIM_ASSERT(in_obj);
	SLIM_ASSERT(out_val);

	js_context = in_thrd->fContext;
	host_context = sii_reint_cast(jsbFHostContext *, js_context->fHostContext);
	js_thread = JSThread_New(js_context);
	if (!js_thread)
		return jsFState_E_FATAL;
	js_thread->fWorker = slim_true;
	more_thrd = sii_reint_cast(jsbFThread *, js_thread->fThread);

	jsFState_PushObject(more_thrd, jsFState_GlobalStock(more_thrd)->fToString);
	jsFState_PushValue(more_thrd, jsFValue_ValueOfObject(in_obj));
	end = jsFState_DoCall(more_thrd, 0);

	if (end) {
		do {
			err = jsFState_VMExec(more_thrd);
		} while (err == jsFState_E_POLL_CONTINUE);
	} else {
		err = jsFState_E_FATAL;
	}

	if (err == jsFState_E_OK)
		*out_val = jsFState_StackGetAt(more_thrd, -1);

	TJSThread_Delete(js_thread);

	return err;
}
#endif /* end SLIM_CONFIG_LOOM */
