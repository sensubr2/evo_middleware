/*
	nf_widget_jsglue.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#ifdef SLIM_CONFIG_LOOM

SII_ROM jsbFNativeFunctionProc nivFJSCustomCCode__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_CCodeProcCommon_Call
};

slim_bool
TJSGlueValue_SetJS(TJSThread in_thread, TJSGlueValue *self, TJSString in_str)
{
	return TDOMValue_SetNewDOMString(in_thread, self, in_str);
}

slim_bool
TJSGlueValue_SetNTS(TJSThread in_thread, TJSGlueValue *self, TJSString in_str)
{
	return TDOMValue_SetNewDOMString(in_thread, self, in_str);
}

slim_bool
TJSGlueValue_SetInt(TJSThread in_thread, TJSGlueValue *self, slim_int in_int)
{
	return jsFValue_IDLIntToValue((sii_int)in_int, (jsbFThread*)in_thread->fThread, (jsFValue*)self);
}

slim_bool
TJSGlueValue_SetDouble(TJSThread in_thread, TJSGlueValue *self, slim_double in_double)
{
	return jsFValue_IDLDoubleToValue(in_double, (jsbFThread*)in_thread->fThread, (jsFValue*)self);
}

slim_bool
TJSGlueValue_SetNewDateObj(TJSThread in_thread, TJSGlueValue *self, slim_time *in_time)
{
	jsFCellObject *obj;
	jsFCellDateObject *date;

	obj = jsFState_NewCellDateObject(sii_reint_cast(jsbFThread *, in_thread->fThread)); /* invalid Date object at this time */
	if (!obj) {
		return slim_false;
	}
	date = sii_down_cast(jsFCellDateObject *, obj);

	date->fDateTime.fDay = in_time->day;
	date->fDateTime.fMsec = in_time->msec;
	date->fValid = sii_true;

	*((jsFValue*)self) = jsFValue_ValueOfObject(obj);

	return slim_true;
}

slim_bool
TJSGlueValue_GetDate(TJSThread in_thread, TJSGlueValue *self, slim_time *out_time)
{
	jsFCellDateObject *date;

	if (!jsFValue_BelongsToDateClass(*self)) {
		return slim_false;
	}
	date = jsFValue_GetDateObject(*self);
	out_time->day = date->fDateTime.fDay;
	out_time->msec = date->fDateTime.fMsec;

	return slim_true;
}

slim_bool
TJSGlueValue_IsDate(TJSThread in_thread, TJSGlueValue *self)
{
	return jsFValue_BelongsToDateClass(*self);
}

void
TJSGlueValue_ToNumber(TJSThread in_thread, TJSGlueValue *self, TJSGlueValue *out_value)
{
	if (!jsFValue_IsString(*self)) {
		/* string case is not implemented in TDOMValue_ToNumber */
		TDOMValue_ToNumber(self, TJSThread_Context(in_thread), out_value);
	} else {
		SLIM_ASSERT(jsFValue_IsPrimitive(*self));
		*out_value = jsFValue_PrimitiveToNumber(*self, sii_reint_cast(jsbFThread *, in_thread->fThread)); /* ugh!; error check ? */
	}
}

slim_bool
TJSThread_DoCall(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
				 TJSCustomValue *in_argv, slim_int in_argc)
{
	jsbFThread *thread;
	slim_int i, result;
	TJSGlueValue value;

	thread = sii_reint_cast(jsbFThread *, in_thread->fThread);
	jsFState_PushObject(thread, &in_function->u.CellObject); /* func */
	jsFState_PushValue(thread, jsFValue_ValueOfObject(&in_this->u.CellObject)); /* this */
	for (i = 0; i < in_argc; i++) {
		SLIM_ASSERT(in_argv != slim_nil);
		result = TJSCustomValue_ToJSGlueValue(&in_argv[i], in_thread, &value);
		if (result != SLIM_E_OK) {
			return slim_false;
		}
		jsFState_PushValue(thread, value);
		TJSGlueValue_Delete(&value);
	}
	return jsFState_DoCall(thread, in_argc);
}

TJSObject
JSGlueArrayObject_New(TJSThread in_thread)
{
	TJSClass *js_class;
	jsFState *state;
	jsFCellObject *obj;
	TJSObject self;
	slim_bool ok;

	js_class = TJSThread_JSClass(in_thread);
	state = sii_reint_cast(jsbFThread *, in_thread->fThread);
	obj = jsFState_NewCellArrayObject(state, 0);
	if (!obj) {
		return slim_nil;
	}

	self = sii_down_cast(TJSObject, obj);

	SLIM_ASSERT(!TJSCell_BelongsToTJSClassGC(&obj->b));
	if (TJSCell_BelongsToTJSClassGC(&obj->b)) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

	ok = TJSObject_GCLock(js_class, self); /*  */
	if (!ok) {
		return slim_nil;
	}

	return self;
}

slim_bool
JSGlueArrayConstructor_Instanceof(TJSThread in_thread, TJSObject in_obj)
{
	return jsFCellObject_BelongsToArrayClass(sii_reint_cast(jsFCellObject *, in_obj));
}

/* see jsFCellArrayObject_PutLengthSpecific@sii_js_object_array.c */
slim_bool
TJSGlueArrayObject_PutLength(TJSThread in_thread, TJSObject self, slim_word in_len)
{
	jsFState *state;
	jsFValue propname, v;

	state = sii_reint_cast(jsbFThread *, in_thread->fThread);

	v = jsFValue_NumberUInt32ToValue(in_len, state);
    if (jsFValue_Failed(v)) {
        return sii_false;
	}
	propname = jsFValue_ValueOfCell(jsFState_StockIdent(state, SII_VCID_JSID_length));

	return jsFCellObject_Put(sii_reint_cast(jsFCellObject *, self), state, propname, v);
}

/* see jsFCellArrayObject_GetLengthSpecific()@sii_js_object_array.c */
slim_word
TJSGlueArrayObject_GetLength(TJSThread in_thread, TJSObject self)
{
	jsFState *state;

	state = sii_reint_cast(jsbFThread *, in_thread->fThread);

    SII_ASSERT(jsFCellObject_BelongsToArrayClass(sii_reint_cast(jsFCellObject *, self)));

    return sii_down_cast(jsFCellArrayObject *, sii_reint_cast(jsFCellObject *, self))->fLength;
}

slim_bool
TJSGlueArrayObject_PutIndex(TJSThread in_thread, TJSObject self, slim_word in_i, TJSGlueValue *in_v)
{
	jsFState *state;

	state = sii_reint_cast(jsbFThread *, in_thread->fThread);
	return jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, self), state, in_i, *in_v);
}

slim_bool
TJSGlueArrayObject_GetIndex(TJSThread in_thread, TJSObject self, slim_word in_i, TJSGlueValue *out_v)
{
	jsFState *state;

	state = sii_reint_cast(jsbFThread *, in_thread->fThread);
	*out_v = jsFCellArrayObject_GetByIndex(sii_reint_cast(jsFCellObject *, self), state, in_i);
	return !jsFValue_Failed(*out_v);
}

slim_int
TJSGlueArrayObject_RemoveIndex(TJSThread in_thread, TJSObject self, slim_word in_i)
{
	jsFState *state;
	slim_word len, i;
	TJSGlueValue v, propname;
	slim_bool ok;

	state = sii_reint_cast(jsbFThread *, in_thread->fThread);

	len = TJSGlueArrayObject_GetLength(in_thread, self);

	for (i = in_i; i < len - 1; i++) {
		ok = TJSGlueArrayObject_GetIndex(in_thread, self, i + 1, &v);
		ok = ok && TJSGlueArrayObject_PutIndex(in_thread, self, i, &v);
		if (!ok) {
			return SLIM_E_GENERIC;
		}
	}

	SLIM_ASSERT(i == len - 1);
	propname = jsFValue_NumberUInt32ToValue(i, state);
	if (jsFValue_Failed(propname)) {
		return SLIM_E_GENERIC;
	}
	ok = jsFCellObject_Delete(sii_reint_cast(jsFCellObject *, self), state, propname, &ok);
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	ok = TJSGlueArrayObject_PutLength(in_thread, self, len - 1);
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

slim_int
TJSObject_InvokeFirstEnumObject(TJSThread in_thrd, TJSObject self, TJSObject *out_first_object)
{
	TJSObject_GCLock(TJSThread_JSClass(in_thrd), self);
	*out_first_object = self;

	return SLIM_E_OK;
}

static TJSObject
iTJSObject_Prototype(iTJSObject *self)
{
	jsFCellObject *cell;

	cell = iTJSObject_CellObject(self);
	return sii_down_cast(TJSObject, cell->fPrototype);
}

slim_int
TJSObject_InvokeEnumerate(TJSThread in_thrd, TJSObject self, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	slim_int err;
	TFixedString next_id;
	TJSObject current_obj, next_obj, shadow_obj, shadow_next_obj;
	iTJSObject *iobj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	current_obj = inout_enum->fCurrentObj;

	while(current_obj != slim_nil) {

		iobj = TJSObject_Locate(classe, current_obj);
		next_obj = iTJSObject_Prototype(iobj);
		TJSObject_Unlocate(classe, current_obj);

		/* get a next property in the current_obj */
		for (;;) {
			err = TJSObject_Enumerate(in_thrd, current_obj, inout_enum, &next_id);
			if (err != SLIM_E_OK) {
				if (err == SLIM_E_NOTFOUND) {
					break;
				}
				return err;
			}
			/* shadowed property check */
			shadow_obj = self;
			while(shadow_obj != current_obj) {
				iobj = TJSObject_Locate(classe, shadow_obj);
				shadow_next_obj = iTJSObject_Prototype(iobj);
				TJSObject_Unlocate(classe, shadow_obj);
				if (TJSObject_HasProperty(in_thrd, shadow_obj, next_id, JS_HASPROP_NONE)) {
					break;
				}
				break;
				shadow_obj = shadow_next_obj;
			}
			if (shadow_obj == current_obj) {
				*out_next_id = next_id;
				return SLIM_E_OK;
			}
			TFixedString_Delete(next_id);
		}
		/* no more property in the current_obj */
		/* get a next object in the prototype chain */
		current_obj = next_obj;
		inout_enum->fCurrentObj = current_obj;
		inout_enum->fCurrentPix = slim_pix_nil;
		inout_enum->fEnumData = 0;
	}
	return SLIM_E_NOTFOUND; /* no more property in objects in the prototype chain */
}

sii_bool
JSCustom_ToStringProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return JSCustom_ToStringProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
JSCustom_ToStringProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return JSCustom_ToStringProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
JSCustom_ToStringProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return JSCustom_ToStringProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
JSCustom_ToStringProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
	jsFValue v;
	
	if (in_nargs < in_index + 1) {
		v = jsFValue_ValueOfUndefined();
	} else {
		v = jsFState_GetArgument(in_js, in_index);
	}
	if (jsFValue_IsPrimitive(v)) {
		if (!jsFValue_IsString(v) && !jsFValue_IsNull(v) && !jsFValue_IsUndefined(v)) {
			v = jsFValue_PrimitiveToString(v, in_js);
			if (jsFValue_Failed(v))
				return sii_false;
		}
		jsFState_PushValue(in_js, v);
		return sii_true;
	}
	jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
	jsFState_PushValue(in_js, v);
	return jsFState_DoCall(in_js, 0);
}

#define JSCustom_jsFPropertyRef_PutF(self, js, value, flag) (*(self)->v.put)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self), (value), (flag))

static sii_bool
JSCustom_jsFCellObject_PutF(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value, sii_int in_flag)
{
	jsFPropertyRef_EError err;
	jsFPropertyRef propref;
	sii_bool ret;

	SII_ASSERT(jsFValue_IsValidJSValue(in_value));
	err = jsFCellObject_GetRef(self, in_js, in_propname, &propref);
	if (err == jsFPropertyRef_E_FATAL)
		return sii_false;
	SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFCellObject_PutF can't call getter/setter");

	ret = JSCustom_jsFPropertyRef_PutF(&propref, in_js, in_value, in_flag);

	return ret;
}

slim_bool
JSCustom_JSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSGlueValue *in_v, slim_int in_attr)
{
	jsbFBindContext *bind_context;
	jsbFBindString *prop_string;
	sii_wchar *name;
	slim_int charset, name_len, flag;
	
	flag = in_attr;   /* NOTE: jsFProperty_FLAG_ has same bits as JS_A_ */
	
	charset = TJSThread_CharSet(in_thrd);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_l, charset, &name_len);
	if (!name) {
		return sii_false;
	}
	
	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, name, name_len);
	if (!prop_string) {
		JSUtil_DeleteUTF16SS(name);
		return slim_false;
	}
	
	if (!JSCustom_jsFCellObject_PutF(sii_reint_cast(jsFCellObject *, self), sii_reint_cast(jsbFThread *, in_thrd->fThread), jsFValue_ValueOfString(prop_string), *(sii_reint_cast(jsFValue *, in_v)), flag)) {
		JSUtil_DeleteUTF16SS(name);
		return slim_false;
	}
	
	JSUtil_DeleteUTF16SS(name);
	return slim_true;
}

slim_bool
JSCustom_JSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr)
{
	jsbFBindContext *bind_context;
	jsbFBindString *val_string;
	sii_wchar *name;
	slim_int charset, name_len;
	jsFValue dom_val;
	
	charset = TJSThread_CharSet(in_thrd);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(in_s2, in_l2, charset, &name_len);
	if (!name) {
		return sii_false;
	}
	
	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	val_string = jsbFBindContext_NewBindStringSS(bind_context, name, name_len);
	if (!val_string) {
		JSUtil_DeleteUTF16SS(name);
		return slim_false;
	}
	
	dom_val = jsFValue_ValueOfString(val_string);
	if (!JSCustom_JSObject_PutSS(in_thrd, self, in_s, in_l, sii_reint_cast(jsFValue *, &dom_val), in_attr)) {
		JSUtil_DeleteUTF16SS(name);
		return slim_false;
	}
	
	JSUtil_DeleteUTF16SS(name);
	return slim_true;
}

#else /* start !SLIM_CONFIG_LOOM */

slim_bool
TJSGlueValue_SetJS(TJSThread in_thread, TJSGlueValue *self, TJSString in_str)
{
	TJSValue_SetJS(self,in_str);
	return slim_true;
}

slim_bool
TJSGlueValue_SetNTS(TJSThread in_thread, TJSGlueValue *self, TJSString in_str)
{
	TJSValue_SetNTS(self,in_str);
	return slim_true;
}

slim_bool
TJSGlueValue_SetInt(TJSThread in_thread, TJSGlueValue *self, slim_int in_int)
{
	TJSValue_SetInt(self, in_int);

	return slim_true;
}

slim_bool
TJSGlueValue_SetDouble(TJSThread in_thread, TJSGlueValue *self, slim_double in_double)
{
	TJSValue_SetDouble(self, in_double);

	return slim_true;
}

slim_bool
TJSGlueValue_SetNewDateObj(TJSThread in_thread, TJSGlueValue *out_value, slim_time *in_time)
{
	TJSValue v;
	TJSObject obj;

	v.uIntpair.fType = JS_PRM_TIME;
	v.uIntpair.fInt1 = in_time->day;
	v.uIntpair.fInt2 = in_time->msec;

	obj = JSDatePrototype_New(in_thread, TJSThread_ContextObject(in_thread), JS_OBJ_PERMANENT);
	if (obj == js_obj_nil) {
		return slim_false;
	}

	TJSObject_SetValue(TJSThread_JSClass(in_thread), obj, &v);
	TJSGlueValue_SetObj(out_value, TJSThread_JSClass(in_thread), obj);
	TJSObject_GCUnlock(TJSThread_JSClass(in_thread), obj);

	return slim_true;
}

slim_bool
TJSGlueValue_GetDate(TJSThread in_thread, TJSGlueValue *self, slim_time *out_time)
{
	TJSValue v;

	if (!TJSValue_IsObj(self)) {
		return slim_false;
	}
	TJSObject_Value(TJSThread_JSClass(in_thread), TJSGlueValue_Obj(self), &v);
	if (TJSValue_Type(&v) != JS_PRM_TIME) {
		TJSValue_DeleteNTS(&v);
		return slim_false;
	}
	out_time->day = v.uIntpair.fInt1;
	out_time->msec = v.uIntpair.fInt2;
	TJSGlueValue_DeleteNTS(&v);

	return slim_true;
}

slim_bool
TJSGlueValue_IsDate(TJSThread in_thread, TJSGlueValue *self)
{
	TJSObject js_obj;
	TJSClass *js_class;

	js_obj = (TJSObject)TJSGlueValue_Obj(self);
	SLIM_ASSERT(js_obj != js_obj_nil);
	js_class = TJSThread_JSClass(in_thread);
	SLIM_ASSERT(js_class != slim_nil);

	return JSDateConstructor_Instanceof(js_class, js_obj);
}

void
TJSGlueValue_ToNumber(TJSThread in_thread, TJSGlueValue *self, TJSGlueValue *out_value)
{
	TJSValue_ToNumber(self, TJSThread_Context(in_thread), out_value);
}

static slim_int
TJSThread_SetFunctionArgument(TJSThread self, TJSCustomValue *in_argv, slim_int in_argc)
{
	TJSGlueValue value;
	TJSGlueRegArray *reg_array;
	slim_int i;
	slim_int result = SLIM_E_OK;
	slim_int len;

	if (in_argv == slim_nil || in_argc == 0) {
		return SLIM_E_OK;
	}

	reg_array = TJSThread_LockReg(self);

	for (i = 0; i < in_argc; i++) {
		result = TJSCustomValue_ToJSGlueValue(&in_argv[i], self, &value);
		if (result != SLIM_E_OK) {
			goto exit;
		}
		len = TJSGlueRegArray_Put(self, reg_array, &value);
		TJSGlueValue_Delete(&value);

		if (len < 0) {
			result = SLIM_E_NOMEM;
			goto exit;
		}
	}

	TJSGlueRegArray_SetArgc(reg_array, in_argc);

exit:
	TJSThread_UnlockReg(self);
	return result;
}

slim_bool
TJSThread_DoCall(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
				 TJSCustomValue *in_argv, slim_int in_argc)
{
	slim_int ret;

	ret = TJSThread_SetFunctionArgument(in_thread, in_argv, in_argc);
	if (ret != SLIM_E_OK) {
		return slim_false;
	}

	return TJSThread_InvokeCall(in_thread, in_this, in_function);
}

TJSObject
JSGlueArrayObject_New(TJSThread in_thread)
{
	return JSArrayObject_New(in_thread, TJSThread_ContextObject(in_thread), SLIM_JSGC_GEN_TEMPORARY);
}

slim_bool
JSGlueArrayConstructor_Instanceof(TJSThread in_thread, TJSObject in_obj)
{
	TJSClass *js_class;

	js_class = TJSThread_JSClass(in_thread);
	SLIM_ASSERT(js_class != slim_nil);

	return JSArrayConstructor_Instanceof(js_class, in_obj);
}

slim_bool
TJSGlueArrayObject_PutLength(TJSThread in_thread, TJSObject self, slim_word in_len)
{
	return TJSObject_InvokePutLength(in_thread, self, in_len);
}

slim_word
TJSGlueArrayObject_GetLength(TJSThread in_thread, TJSObject self)
{
	return TJSArrayObject_GetLength(in_thread, self);
}

slim_bool
TJSGlueArrayObject_PutIndex(TJSThread in_thread, TJSObject self, slim_word in_i, TJSGlueValue *in_v)
{
	return TJSObject_InvokePutIndex(in_thread, self, in_i, in_v);
}

slim_bool
TJSGlueArrayObject_GetIndex(TJSThread in_thread, TJSObject self, slim_word in_i, TJSGlueValue *out_v)
{
	return TJSObject_InvokeGetIndex(in_thread, self, in_i, out_v);
}

/**
 * @param[in]   in_array_obj   TJSObject. array object.
 * @param[in]   in_thread      Executing thread
 * @param[in]   in_st          Start index
 * @param[in]   in_delc        Delete count
 * @param[in]   in_value       TJSGlueValue array
 * @param[in]   in_addc        Add count. the number of in_value
 */
static slim_int
TArrayObject_Splice(TJSObject in_array_obj, TJSThread in_thread, slim_word in_st, slim_int in_delc,
							TJSCustomValue *in_value, slim_int in_addc)
{
	TJSGlueValue *js_value;
	slim_int i, n, result;

	if (!JSGlueArrayConstructor_Instanceof(in_thread, in_array_obj)) {
		return SLIM_E_GENERIC;
	}

	js_value = slim_memory_alloc(sizeof(TJSGlueValue) * in_addc);
	if (js_value == slim_nil) {
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < in_addc; i++) {
		result = TJSCustomValue_ToJSGlueValue(&in_value[i], in_thread, &js_value[i]);
		if (result != SLIM_E_OK) {
			goto exit;
		}
	}

	result = TJSArrayPrototype_widget_splice(in_thread, in_array_obj, in_st, in_delc, js_value, in_addc);

exit:
	for (n = 0; n < i; n++) {
		TJSGlueValue_Delete(&js_value[n]);
	}

	slim_memory_free(js_value);

	return result;
}

slim_int
TJSGlueArrayObject_RemoveIndex(TJSThread in_thread, TJSObject self, slim_word in_i)
{
	return TArrayObject_Splice(self, in_thread, in_i, 1, slim_nil, 0);
}

slim_bool
JSCustom_JSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSGlueValue *in_v, slim_int in_attr)
{
	return TJSObject_PutSS(in_thrd, self, in_s, in_l, in_v, in_attr);
}

slim_bool
JSCustom_JSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr)
{
	return TJSObject_PutSS_SS(in_thrd, self, in_s, in_l, in_s2, in_l2, in_attr);
}
#endif /* end !SLIM_CONFIG_LOOM */

#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET */
