/*
	jsobjobj.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

struct TJSBindGetArg_ {
	TJSValue *fValue;
	slim_bool fBool;	/* return value */
};
typedef struct TJSBindGetArg_ TJSBindGetArg;

struct TJSBindPutArg_ {
	TJSValue *fValue;
	slim_int fAttr;
};
typedef struct TJSBindPutArg_ TJSBindPutArg;

struct TJSBindHasPropertyArg_ {
	slim_bool fBool;	/* return value */
};
typedef struct TJSBindHasPropertyArg_ TJSBindHasPropertyArg;

struct TJSBindDeleteArg_ {
	slim_bool fBool;	/* return value */
};
typedef struct TJSBindDeleteArg_ TJSBindDeleteArg;

struct TJSBindIsEnumArg_ {
	slim_bool fBool;	/* return value */
};
typedef struct TJSBindIsEnumArg_ TJSBindIsEnumArg;

#define JSHostClass_Instanceof(classe,obj) (slim_false)

TJSObject
JSObject_NewX(TJSClass *in_class, TJSContext in_context, slim_int in_state)
{
	TJSObject object;

	object = TJSObjectSet_AppendObject(in_class, in_context, in_state);
	return object;
}

TJSObject
JSObject_New(TJSThread in_thrd, slim_int in_state)
{
	TJSClass *classe;
	TJSContext cnt;
	TJSObject obj;
#ifdef SLIM_CONFIG_USE_WEBGL
	obj->fGLValue=slim_nil;
#endif
	classe = TJSThread_JSClass(in_thrd);
	cnt = TJSThread_Context(in_thrd);
	obj = TJSObjectSet_AppendObject(classe, cnt, in_state);
	if (!obj)
		TJSThread_SetMemoryError(in_thrd);
	return obj;
}

/* Object.prototype */

TJSObject
JSObjectPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject self;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	
	self = JSObject_New(in_thrd, in_state);
	if (self) {
		TJSObject_SetClass(classe, self, classe->fJSObjectObjectClass);
		TJSObject_SetPrototype(classe, self, slim_nil);
	}
	return self;
}

/* Object Object */

slim_char *
TJSObjectObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Object;
}

TJSObject
JSObjectObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject self, internal_prototype;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	internal_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (self) {
		TJSObject_SetPrototype(classe, self, internal_prototype);
		TJSObject_SetClass(classe, self, classe->fJSObjectObjectClass);
	}
	return self;
}

/* Method */

slim_char *
TJSObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len)
{
	if (out_len) {
		*out_len = SLIM_TKLEN_JSTOKEN_object;
	}
	return SLIM_TKNAM_JSTOKEN_object;
}

/*
	TJSObject_Get doesn't search a scope chain.
	TJSObject_Get is also called by TJSObject_HasProperty();

	return	slim_true	->	the property exists. 
	return	slim_false	->	the property doesn't exist. 
*/

/* callback function */

SLIM_PRIVATE void
iTJSBind_GetProc(iTJSBind *iself, slim_opaque inout_arg)
{
	TJSBindGetArg *arg = (TJSBindGetArg *)inout_arg;

	arg->fBool = !iTJSBind_IsDeleted(iself);
	if (arg->fBool)
		TJSValue_ShallowCopy(arg->fValue, &iself->fValue);
}

slim_bool
TJSObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	slim_pix pix;
	TJSBindGetArg arg;
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(!TJSObject_CheckUseHash(classe, in_obj));
	TJSValue_SetUndefined(out_v);

	arg.fValue = out_v;
	pix = TJSObject_ReadBind(classe, in_obj, in_prop, iTJSBind_GetProc, (slim_opaque)&arg);
	if (pix) {
		if (TJSValue_IsDelayObj(out_v)) {
			TJSObject_InvokeNewDelayObject(in_thrd, in_obj, in_prop, TJSValue_DelayObj(out_v), out_v);
		} else if (TJSValue_IsGetterSetter(out_v)) {
			if (!(in_flag & JS_OBJECTGET_FLAG_LOOKUPGETTER)) {
				TJSValue_SetUndefined(out_v);
			}
		}
		return arg.fBool;
	}
	return slim_false;
}

/*
	[[CanPut]] is called in InvokePut
	Note:
		An attribute is set only if the property is newly created. 

	slim_true	->	success
	slim_false	->	memory error
 */

SLIM_PRIVATE void
iTJSBind_PutProc(iTJSBind *iself, slim_opaque in_arg)
{
	TJSBindPutArg *arg = (TJSBindPutArg*)in_arg;

	if (iTJSBind_IsDeleted(iself)) {
		iself->fAttribute = arg->fAttr;
	} else {
		TJSValue_Delete(&iself->fValue);
	}
	TJSValue_ShallowCopy(&iself->fValue, arg->fValue);
}

slim_bool
TJSObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	iTJSBind bind;
	slim_pix pix;
	TJSBindPutArg arg;
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(!TJSObject_CheckUseHash(classe, in_obj));
	TJSValue_Use(in_v, &bind.fValue);

	if (TJSValue_IsObj(in_v))
		TJSObject_WriteBarrier(classe, in_obj, TJSValue_Obj(in_v));

	arg.fValue = &bind.fValue;
	arg.fAttr = in_attr;
	pix = TJSObject_WriteBind(classe, in_obj, in_prop, iTJSBind_PutProc, (slim_opaque)&arg);
	if (pix) {
		return slim_true;
	}
	/* in_prop doesn't exist */
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_prop != slim_nil);
#endif
	bind.fID = FixedString_NewFS(in_prop);
	SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!bind.fID) {
		TJSValue_Delete(&bind.fValue);
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}
#endif
	bind.fAttribute = in_attr;
	pix = TJSObject_AppendBind(classe, in_obj, &bind);
#ifndef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
	if (!pix) {
		JSGC_CollectYoung(classe);
		pix = TJSObject_AppendBind(classe, in_obj, &bind);
	}
#endif
	if (!pix) {
		TJSValue_Delete(&bind.fValue);
		TFixedString_Delete(bind.fID);
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}
	return slim_true;
}

/*
	slim_true	->	success
	slim_false	->	memory error
*/

slim_bool
TJSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSValue *in_v, slim_int in_attr)
{
	TFixedString fs;
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	fs = FixedString_NewSS(in_s, in_l);
	SLIM_FROM_POP();
	if (!fs) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}
	b = TJSObject_Put(in_thrd, self, fs, in_v, in_attr);
	TFixedString_Delete(fs);
	return b;
}

slim_bool
TJSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr)
{
	TJSValue v;
	TJSString s2;
	slim_bool b;

	s2 = JSString_NewSS(in_s2, in_l2);
	if (!s2) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}
	TJSValue_SetJS(&v, s2);
	b = TJSObject_PutSS(in_thrd, self, in_s, in_l, &v, in_attr);
	TJSString_Delete(s2);
	return b;
}

SLIM_PRIVATE void
iTJSBind_CanPutProc(iTJSBind *iself, slim_opaque out_arg)
{
	TJSCanPutInfo *info = (TJSCanPutInfo *)out_arg;

	info->fAttrFlag = (iself->fAttribute & JS_A_READONLY);
	if (!iTJSBind_IsDeleted(iself) && TJSValue_IsGetterSetter(&iself->fValue)) {
		info->fAttrFlag |= JS_A_GETTERSETTER;
		info->fSetterObject = TJSValue_SetterObject(&iself->fValue);
	}
}

slim_int
TJSObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
	slim_pix pix;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	SLIM_ASSERT(!TJSObject_CheckUseHash(classe, in_obj));
	pix = TJSObject_ReadBind(classe, in_obj, in_prop, iTJSBind_CanPutProc, (slim_opaque)out_canput);
	if (pix) {
		return SLIM_E_OK;
	} else {
		return SLIM_E_NOTFOUND;
	}
}

SLIM_PRIVATE void
iTJSBind_HasPropertyProc(iTJSBind *iself, slim_opaque inout_arg)
{
	TJSBindHasPropertyArg *arg = (TJSBindHasPropertyArg *)inout_arg;

	arg->fBool = !iTJSBind_IsDeleted(iself);
}

slim_bool
TJSObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	slim_pix pix;
	TJSBindHasPropertyArg arg;
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(!TJSObject_CheckUseHash(classe, in_obj));

	pix = TJSObject_ReadBind(classe, in_obj, in_prop, iTJSBind_HasPropertyProc, (slim_opaque)&arg);
	if (pix) {
		return arg.fBool;
	}
	return slim_false;
}

struct TJSBindApplyOperatorArg_ {
	js_apply_operator_proc fProc;
	slim_opaque fUserData;
	TJSValue *fOutValue;
	slim_int fErr;
};
typedef struct TJSBindApplyOperatorArg_ TJSBindApplyOperatorArg;

SLIM_PRIVATE void
iTJSBind_ApplyOperatorProc(iTJSBind *iself, slim_opaque in_arg)
{
	TJSBindApplyOperatorArg *arg = (TJSBindApplyOperatorArg*)in_arg;

	if (!iTJSBind_IsDeleted(iself)) {
		if (!TJSValue_IsDelayObj(&iself->fValue)) {
			arg->fErr = (*arg->fProc)(&iself->fValue, iself->fAttribute, arg->fUserData, arg->fOutValue);
			SLIM_ASSERT(arg->fErr == SLIM_E_OK || arg->fErr == SLIM_E_NOTSUPPORTED);
			return;
		}
		arg->fErr = SLIM_E_NOTSUPPORTED;
		return;
	} else {
		arg->fErr = SLIM_E_NOTFOUND;
		return;
	}
}

slim_int
TJSObject_ApplyOperator(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value)
{
	slim_pix pix;
	TJSBindApplyOperatorArg arg;
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(!TJSObject_CheckUseHash(classe, in_obj));

	arg.fProc = in_proc;
	arg.fUserData = in_userdata;
	arg.fOutValue = out_value;
	pix = TJSObject_WriteBind(classe, in_obj, in_prop, iTJSBind_ApplyOperatorProc, (slim_opaque)&arg);
	if (pix) {
		return arg.fErr;
	}
	return SLIM_E_NOTFOUND;
}

SLIM_PRIVATE void
iTJSBind_DeleteProc(iTJSBind *iself, slim_opaque out_arg)
{
	TJSBindDeleteArg *arg = (TJSBindDeleteArg*)(out_arg);
	arg->fBool = (iself->fAttribute & JS_A_DONTDELETE) == 0;
	if (arg->fBool)
		iTJSBind_Delete(iself);
}

slim_bool
TJSObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop)
{
	slim_pix pix;
	TJSBindDeleteArg arg;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	pix = TJSObject_WriteBind(classe, in_obj, in_prop, iTJSBind_DeleteProc, (slim_opaque)&arg);
	if (pix)
		return arg.fBool;
	else
		return slim_true;	/* There isn't the property. */
}

slim_int
TJSObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	TJSValue v;
	TJSObject func;
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	slim_bool b;

	if (in_hint == JS_HINT_NOHINT)
		in_hint = JS_HINT_NUMBER;

	SLIM_ASSERT(in_retry == 0 || in_retry == 1);

	if ((in_hint == JS_HINT_STRING && in_retry == 0) ||
		(in_hint != JS_HINT_STRING && in_retry != 0)) {
		TJSObject_InvokeGet(in_thrd, self, classe->fFS_toString, JS_OBJECTGET_FLAG_NONE, &v);
	} else {
		TJSObject_InvokeGet(in_thrd, self, classe->fFS_valueOf, JS_OBJECTGET_FLAG_NONE, &v);
	}
	if (TJSThread_CheckBreakProgress(in_thrd)) {
		return SLIM_E_GENERIC; /* wouldblock/iosleep/memerr/exception */
	}
	func = TJSValue_FObj(&v);
	TJSValue_DeleteNTS(&v);
	if (!func)
		return SLIM_E_NOTFOUND;

	TJSThread_EndVisitCode(in_thrd);
	b = TJSFunctionObject_InvokeCall(in_thrd, self, func, TJSThread_LockReg(in_thrd));
	TJSThread_BeginVisitCode(in_thrd);
	TJSThread_UnlockReg(in_thrd);
	if (!b) {
		return SLIM_E_GENERIC; /* wouldblock/iosleep/memerr/exception */
	}
	return SLIM_E_FOUND; /* success to call toString() or valueOf() */
}

slim_int
TJSObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	slim_int attr, attr_mask;
	slim_pix pix;
	TFixedString id;
	iTJSObject *iobj;
	iTJSBind *ibind;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(inout_enum->fCurrentObj != slim_nil);

	iobj = TJSObject_Locate(classe, inout_enum->fCurrentObj);

	if (!inout_enum->fCurrentPix) {
		/* first visit */
		pix = TJSBindList_First(&iobj->fBindList);
	} else {
		/* otherwise */
		pix = TJSBindList_Next(&iobj->fBindList, inout_enum->fCurrentPix);
	}
	TJSObject_Unlocate(classe, inout_enum->fCurrentObj);

	if (TJSThread_CheckSupportESMP(in_thrd))
		attr_mask = JS_A_DELETED;
	else
		attr_mask = JS_A_DONTENUM | JS_A_DELETED;

	while(pix != slim_pix_nil) {
		ibind = TJSBindList_LocateItem(&iobj->fBindList, pix);
		id = ibind->fID;
		attr = ibind->fAttribute;
		TJSBindList_UnlocateItem(&iobj->fBindList, pix);

		/* skip properties which have DONTENUM attributes or deleted. */
		if ((attr & attr_mask) == 0) {
			SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
			SLIM_ASSERT(id != slim_nil);
#endif
			id = FixedString_NewFS(id);
			SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (id == slim_nil) {
				return SLIM_E_NOMEM;
			}
#endif
			inout_enum->fCurrentPix = pix;
			*out_next_id = id;
			return SLIM_E_OK;
		}
		pix = TJSBindList_Next(&iobj->fBindList, pix);
	}

	return SLIM_E_NOTFOUND;
}

void
TJSObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
}

slim_int
TJSObjectObject_DefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object)
{
	TJSValue value;
	TJSClass *classe;
	slim_int err;
	TJSCanPutInfo canput;
	slim_bool ok;
	slim_word index;

	SLIM_ASSERT(in_getter_object || in_setter_object);

	index = js_fs_to_index(in_prop, TJSThread_Context(in_thread));
	if (index != JS_ARRAY_INDEX_NIL) {
		SLIM_TRACE();
		return SLIM_E_NOTSUPPORTED;
	}
	classe = TJSThread_JSClass(in_thread);
	err = TJSObjectObject_CanPut(in_thread, self, in_prop, &canput);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTFOUND);
	if ((err == SLIM_E_OK) && (canput.fAttrFlag & JS_A_READONLY)) {
		return SLIM_E_OK;
	}
	if (in_getter_object) {
		TJSObject_WriteBarrier(classe, self, in_getter_object);
	}
	if (in_setter_object) {
		TJSObject_WriteBarrier(classe, self, in_setter_object);
	}
	TJSObjectObject_Get(in_thread, self, in_prop, JS_OBJECTGET_FLAG_LOOKUPGETTER, &value);
	if (TJSThread_CheckBreakProgress(in_thread)) {
		return SLIM_E_IOSLEEP;
	}
	if (!TJSValue_IsGetterSetter(&value)) {
		TJSValue_DeleteNTS(&value);
		TJSValue_SetGetterSetter(&value, in_getter_object, in_setter_object);
	} else {
		if (in_getter_object) {
			value.uGetterSetter.fGetter = in_getter_object;
		}
		if (in_setter_object) {
			value.uGetterSetter.fSetter = in_setter_object;
		}
	}
	ok = TJSObjectObject_Put(in_thread, self, in_prop, &value, JS_A_NORMAL);
	if (!ok) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

/* global.Object */

void
TJSGlobalObject_Object(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSValue v;
	TJSObject obj, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	/* Object( value ) or new Object ( value ) */
	if (TJSRegArray_Length(in_reg) >= 1) {
		TJSRegArray_GetItem(in_reg, 0, &v);
		if (TJSValue_IsObj(&v)) {
			obj = TJSValue_Obj(&v);
			if (TJSThread_IsInvokedByCall(in_thrd) && JSHostClass_Instanceof(classe, obj)) {
				/* Ugh!: host object? */
				TJSObject_GCLock(classe, obj);
			} else {
				TJSObject_GCLock(classe, obj);
			}
			SLIM_ASSERT(obj != slim_nil);
		} else if (!TJSValue_IsUndefined(&v) && !TJSValue_IsNull(&v)) {
			context_object = TJSCCodeObject_ContextObject(classe, in_function);
			obj = JSObject_NewVal(in_thrd, context_object, JS_OBJ_GCLOCK, &v);	/* lock counter + 1 or new */
		} else {
			context_object = TJSCCodeObject_ContextObject(classe, in_function);
			obj = JSObjectObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
		}
	} else {
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		obj = JSObjectObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
	}
	if (!obj)
		return;
	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
}

/* Object.prototype.toString */

void
TJSObjectPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSString ts;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	ts = TJSObject_MakeString(classe, in_this);
	if (ts)
		TJSThread_ReturnSetTS(in_thrd, ts);
	else
		TJSThread_SetMemoryError(in_thrd);
}

/* Object.prototype.toLocaleString */

void
TJSObjectPrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
								  TJSRegArray *in_reg)
{
	TJSObjectPrototype_toString(in_thrd, in_this, in_function, in_reg);
}

/* Object.prototype.valueOf */

void
TJSObjectPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSThread_ReturnSetObj(in_thrd, in_this);
}

void
TJSObjectPrototype_hasOwnProperty(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	slim_bool b;
	TFixedString id;
	TJSString ts;

	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	id = FixedString_NewJS(ts);
	SLIM_FROM_POP();
	if (id) {
		b = TJSObject_InvokeHasOwnProperty(in_thrd, in_this, id);
		TFixedString_Delete(id);
	} else {
		b = slim_false;
	}
	TJSThread_ReturnSetBool(in_thrd, b);
}

void
TJSObjectPrototype_isPrototypeOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSValue val;
	slim_bool b;
	TJSObject v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	TJSRegArray_GetItem(in_reg, 0, &val);
	b = TJSValue_IsObj(&val);
	if (b) {
		v = TJSValue_Obj(&val);
		do {
			v = TJSObject_Prototype(classe, v);
			b = (v != slim_nil);
		} while(b && !TJSObject_Equal(classe, in_this, v));
	}
	TJSThread_ReturnSetBool(in_thrd, b);
}

SLIM_PRIVATE void
iTJSBind_IsEnumProc(iTJSBind *iself, slim_opaque out_arg)
{
	TJSBindIsEnumArg *arg = (TJSBindIsEnumArg*)out_arg;
	arg->fBool = !iTJSBind_IsDeleted(iself) && !iTJSBind_IsDontEnum(iself);
}

void
TJSObjectPrototype_propertyIsEnumerable(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TFixedString id;
	TJSString ts;
	TJSBindIsEnumArg arg;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	id = FixedString_NewJS(ts);
	SLIM_FROM_POP();
	arg.fBool = slim_false;
	if (id) {
		TJSObject_ReadBind(classe, in_this, id, iTJSBind_IsEnumProc, (slim_opaque)&arg);
		TFixedString_Delete(id);
	}
	TJSThread_ReturnSetBool(in_thrd, arg.fBool);
}

void
TJSObjectPrototype___defineGetter__(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSString property_name;
	TJSValue value;
	TJSObject getter_object;
	TFixedString name;
	slim_int err;

	property_name = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (property_name == slim_nil)
		return;
	TJSRegArray_GetItem(in_reg, 1, &value);
	getter_object = TJSValue_FObj(&value);
	if (getter_object == slim_nil) {
		TJSThread_SetSyntaxError(in_thrd);
		return;
	}
	name = FixedString_NewJS(property_name);
	if (name == slim_nil) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
	err = TJSObject_InvokeDefineGetterSetter(in_thrd, in_this, name, getter_object, slim_nil);
	TFixedString_Delete(name);
	if (err != SLIM_E_OK && err != SLIM_E_NOTSUPPORTED)
		return;
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSObjectPrototype___defineSetter__(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSString property_name;
	TJSValue value;
	TJSObject setter_object;
	TFixedString name;
	slim_int err;

	property_name = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (property_name == slim_nil)
		return;
	TJSRegArray_GetItem(in_reg, 1, &value);
	setter_object = TJSValue_FObj(&value);
	if (setter_object == slim_nil) {
		TJSThread_SetSyntaxError(in_thrd);
		return;
	}
	name = FixedString_NewJS(property_name);
	if (name == slim_nil) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}
	err = TJSObject_InvokeDefineGetterSetter(in_thrd, in_this, name, slim_nil, setter_object);
	TFixedString_Delete(name);
	if (err != SLIM_E_OK && err != SLIM_E_NOTSUPPORTED)
		return;
	TJSThread_ReturnSetUndefined(in_thrd);
}

slim_bool
TJSObjectPrototype_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(TJSObject_Prototype(classe, self) == slim_nil);

	return TJSObject_PutDelayCCodeObj(in_thrd, self, in_context_object, classe->fJSObjectPrototype_BindMethod,
		classe->fJSObjectPrototype_Size_BindMethod);
}

/*
	generic functions
*/

slim_char *
TJSObject_InvokeNameProc(TJSClass *in_class, TJSObject self)
{
	js_method_name code;

	code = TJSObject_Class(in_class, self)->fNameProc;
	SLIM_ASSERT(code != slim_nil);
	return (*code)(in_class, self);
}

/*
	slim_true	->	succeed to get the value of the property. 
	slim_false	->	fail to do it.
*/

slim_bool
TJSObject_InvokeGet(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	js_method_get code;
	TJSObject next;
	iTJSObject *iself;
	TJSClass *classe;
	slim_bool b;

	classe = TJSThread_JSClass(in_thrd);
	if (out_v) TJSValue_SetUndefined(out_v);

	while(self != slim_nil) {
		iself = TJSObject_Locate(classe, self);
		code = iTJSObject_Class(iself)->fGet;
		next = iTJSObject_Prototype(iself);
		TJSObject_Unlocate(classe, self);
		SLIM_ASSERT(code != slim_nil);

		b = (*code)(in_thrd, self, in_prop, in_flag, out_v);
		SLIM_ASSERT(SLIM_IF_THEN(TJSValue_IsObj(out_v), TJSValue_Obj(out_v) != slim_nil));
		if (b)
			return slim_true;
		self = next;
	}
	if (out_v) TJSValue_SetUndefined(out_v);
	return slim_false;
}

slim_bool
TJSObject_InvokeGet_V(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, TJSValue *out_v,
					  TJSListVisitN *inout_visit)
{
	js_method_get code;
	TJSObject next;
	iTJSObject *iself;
	TJSClass *classe;
	slim_bool b;

	classe = TJSThread_JSClass(in_thrd);
	if (out_v) TJSValue_SetUndefined(out_v);

	while(self != slim_nil) {
		iself = TJSObject_VisitNAt(&classe->fObjList, self, inout_visit);
		code = iTJSObject_Class(iself)->fGet;
		next = iTJSObject_Prototype(iself);
		SLIM_ASSERT(code != slim_nil);

		b = (*code)(in_thrd, self, in_prop, in_flag, out_v);
		SLIM_ASSERT(SLIM_IF_THEN(TJSValue_IsObj(out_v), TJSValue_Obj(out_v) != slim_nil));
		if (b)
			return slim_true;
		self = next;
	}
	if (out_v) TJSValue_SetUndefined(out_v);
	return slim_false;
}

slim_bool
TJSObject_InvokeGetSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len,
					  TJSValue *out_v)
{
	TFixedString s;
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	s = FixedString_NewSS(in_s, in_len);
	SLIM_FROM_POP();
	if (!s) {
		/* If FixedString_NewSS() failed, the property in_s doesn't exist. 
			Therefore, return undefined. 
		*/
		if (out_v) { TJSValue_SetUndefined(out_v); }
		return slim_false;
	}
	b = TJSObject_InvokeGet(in_thrd, self, s, JS_OBJECTGET_FLAG_NONE, out_v);
	TFixedString_Delete(s);
	return b;
}

slim_bool
TJSObject_InvokeGetIndex(TJSThread in_thrd, TJSObject self, slim_word in_i, TJSValue *out_v)
{
	slim_char buf[10];
	slim_int len;

	SLIM_ASSERT(in_i != JS_ARRAY_INDEX_NIL);
	len = slim_format_uint(buf, in_i);
	return TJSObject_InvokeGetSS(in_thrd, self, buf, len, out_v);
}

slim_bool
TJSObject_InvokeGetX(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	js_method_get code;
	iTJSObject *iself;
	TJSClass *classe;
	slim_bool b;

	classe = TJSThread_JSClass(in_thrd);
	iself = TJSObject_Locate(classe, self);
	code = iTJSObject_Class(iself)->fGet;
	TJSObject_Unlocate(classe, self);
	SLIM_ASSERT(code != slim_nil);

	b = (*code)(in_thrd, self, in_prop, in_flag, out_v);
	SLIM_ASSERT(SLIM_IF_THEN(TJSValue_IsObj(out_v), TJSValue_Obj(out_v) != slim_nil));
	return b;
}

slim_int
TJSObject_InvokeCanPut(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
	slim_int err;
	iTJSObject *iobj;
	js_method_can_put code;
	TJSObject obj, next;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	obj = self;
	while(obj) {

		iobj = TJSObject_Locate(classe, obj);
		code = iTJSObject_Class(iobj)->fCanPut;
		next = iTJSObject_Prototype(iobj);
		TJSObject_Unlocate(classe, obj);
		SLIM_ASSERT(code != slim_nil);

		err = (*code)(in_thrd, obj, in_prop, out_canput);
		if (err != SLIM_E_NOTFOUND) {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP ||
				err == SLIM_E_EXCEPTION || err == SLIM_E_NOMEM);
			if (obj != self) {
				out_canput->fAttrFlag &= ~JS_A_HOST;
			}
			return err;
		}
		obj = next;
	}
	out_canput->fAttrFlag = JS_A_NORMAL; /* read/write */
	return SLIM_E_OK;
}

/*
	slim_false ->	memory error, etc. 
 */

slim_bool
TJSObject_InvokePut(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSValue *in_v)
{
	js_method_put code;
	TJSClass *classe;
	slim_int err;
	TJSCanPutInfo canput;
	classe = TJSThread_JSClass(in_thrd);

	err = TJSObject_InvokeCanPut(in_thrd, self, in_prop, &canput);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP ||
			err == SLIM_E_EXCEPTION || err == SLIM_E_NOMEM);
		return slim_false;
	}
	if ((canput.fAttrFlag & JS_A_CANPUT_READWRITE_MASK) == JS_A_READONLY)
		return slim_true;

	code = TJSObject_Class(classe, self)->fPut;
	SLIM_ASSERT(code != slim_nil);

	return (*code)(in_thrd, self, in_prop, in_v, canput.fAttrFlag & JS_A_HOST);
}

slim_bool
TJSObject_InvokePutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSValue *in_v)
{
	TFixedString id;
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	id = FixedString_NewSS(in_s, in_l);
	SLIM_FROM_POP();
	if (id) {
		b = TJSObject_InvokePut(in_thrd, self, id, in_v);
		TFixedString_Delete(id);
		return b;
	}
	TJSThread_SetMemoryError(in_thrd);
	return slim_false;
}

slim_bool
TJSObject_InvokePutIndex(TJSThread in_thrd, TJSObject self, slim_word in_i, TJSValue *in_v)
{
	slim_char buf[10];
	slim_int len;

	SLIM_ASSERT(in_i != JS_ARRAY_INDEX_NIL);
	len = slim_format_uint(buf, in_i);
	return TJSObject_InvokePutSS(in_thrd, self, buf, len, in_v);
}

slim_bool
TJSObject_InvokePutIndex_SS(TJSThread in_thrd, TJSObject self, slim_word in_i, slim_char *in_s, slim_int in_l)
{
	TJSString ts;
	TJSValue v;
	slim_bool b;

	ts = JSString_NewSS(in_s, in_l);
	if (!ts) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}
	TJSValue_SetJS(&v, ts);
	b = TJSObject_InvokePutIndex(in_thrd, self, in_i, &v);
	TJSString_Delete(ts);
	return b;
}

slim_bool
TJSObject_InvokePutX(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	js_method_put put_proc;

	put_proc = TJSObject_Class(classe, self)->fPut;
	SLIM_ASSERT(put_proc != slim_nil);
	return (*put_proc)(in_thrd, self, in_prop, in_v, in_attr);
}

slim_bool
TJSObject_InvokePutXSS(TJSThread in_thrd, TJSObject self, slim_char *in_prop_s, slim_int in_prop_len, TJSValue *in_v, slim_int in_attr)
{
	TFixedString prop;
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	prop = FixedString_NewSS(in_prop_s, in_prop_len);
	SLIM_FROM_POP();
	if (prop) {
		b = TJSObject_InvokePutX(in_thrd, self, prop, in_v, in_attr);
		TFixedString_Delete(prop);
		return b;
	}
	TJSThread_SetMemoryError(in_thrd);
	return slim_false;
}

slim_bool
TJSObject_InvokeHasOwnProperty(TJSThread in_thrd, TJSObject self, TFixedString in_prop)
{
	iTJSObject *iself;
	js_method_has_property code;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	iself = TJSObject_Locate(classe, self);
	code = iTJSObject_Class(iself)->fHasProperty;
	TJSObject_Unlocate(classe, self);

	SLIM_ASSERT(code != slim_nil);
	return (*code)(in_thrd, self, in_prop, JS_HASPROP_NONE);
}

slim_bool
TJSObject_InvokeHasProperty(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_attr)
{
	TJSObject next;
	iTJSObject *iself;
	js_method_has_property code;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	while(self) {
		iself = TJSObject_Locate(classe, self);
		code = iTJSObject_Class(iself)->fHasProperty;
		next = iTJSObject_Prototype(iself);
		TJSObject_Unlocate(classe, self);
		SLIM_ASSERT(code != slim_nil);

		if ((*code)(in_thrd, self, in_prop, in_attr))
			return slim_true;
		self = next;
	}
	return slim_false;
}

slim_bool
TJSObject_InvokeHasProperty_V(TJSThread in_thrd, TJSObject self, TFixedString in_prop,
							  TJSListVisitN *inout_visit)
{
	TJSObject next;
	iTJSObject *iself;
	js_method_has_property code;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	while(self) {
		iself = TJSObject_VisitNAt(&classe->fObjList, self, inout_visit);
		code = iTJSObject_Class(iself)->fHasProperty;
		next = iTJSObject_Prototype(iself);
		SLIM_ASSERT(code != slim_nil);

		if ((*code)(in_thrd, self, in_prop, JS_HASPROP_NONE))
			return slim_true;
		self = next;
	}
	return slim_false;
}

slim_int
TJSObject_InvokeApplyOperator(TJSThread in_thrd, TJSObject self, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iself;
	js_method_apply_operator proc;
	slim_int err;

	iself = TJSObject_Locate(classe, self);
	proc = iTJSObject_Class(iself)->fApplyOperator;
	TJSObject_Unlocate(classe, self);
	if (proc) {
		err = (*proc)(in_thrd, self, in_prop, in_proc, in_userdata, out_value);
		if (err != SLIM_E_NOTFOUND)
			return err;
	}
	return SLIM_E_NOTSUPPORTED;
}

TJSDirectAccessor
TJSObject_InvokePeekDirectAccessor(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	js_method_peek_direct_accessor proc;

	iself = TJSObject_Locate(in_class, self);
	proc = iTJSObject_Class(iself)->fPeekDirectAccessor;
	TJSObject_Unlocate(in_class, self);
	if (proc)
		return (*proc)(in_class, self);
	else
		return slim_nil;
}

slim_bool
TJSObject_InvokeDelete(TJSThread in_thrd, TJSObject self, TFixedString in_prop)
{
	js_method_delete code;
	iTJSObject *iself;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	iself = TJSObject_Locate(classe, self);
	code = iTJSObject_Class(iself)->fDelete;
	TJSObject_Unlocate(classe, self);
	SLIM_ASSERT(code != slim_nil);

	return (*code)(in_thrd, self, in_prop);
}

slim_bool
TJSObject_InvokeDeleteIndex(TJSThread in_thrd, TJSObject self, slim_word in_i)
{
	slim_char buf[10];
	slim_int len;
	slim_bool b;
	TFixedString id;

	SLIM_ASSERT(in_i != JS_ARRAY_INDEX_NIL);
	len = slim_format_uint(buf, in_i);
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	id = FixedString_NewSS(buf, len);
	SLIM_FROM_POP();
	if (!id)
		return slim_true;
	b = TJSObject_InvokeDelete(in_thrd, self, id);
	TFixedString_Delete(id);
	return b;
}

slim_int
TJSObject_InvokeDefaultValue(TJSThread in_thrd, TJSObject self,
							 slim_int in_hint, slim_int in_retry)
{
	js_method_default_value code;
	iTJSObject *iself;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	iself = TJSObject_Locate(classe, self);
	code = iTJSObject_Class(iself)->fDefaultValue;
	TJSObject_Unlocate(classe, self);
	SLIM_ASSERT(code != slim_nil);

	return (*code)(in_thrd, self, in_hint, in_retry);
}

slim_int
TJSObject_InvokeFirstEnumObject(TJSThread in_thrd, TJSObject self, TJSObject *out_first_object)
{
	js_method_first_enum_object first_enum_object_proc;
	TJSClass *classe;
	iTJSObject *iself;
	slim_int err;

	classe = TJSThread_JSClass(in_thrd);
	iself = TJSObject_Locate(classe, self);
	first_enum_object_proc = iTJSObject_Class(iself)->fFirstEnumObject;
	TJSObject_Unlocate(classe, self);

	if (first_enum_object_proc == slim_nil) {
		TJSObject_GCLock(classe, self);
		*out_first_object = self;
		return SLIM_E_OK;
	} else {
		err = (*first_enum_object_proc)(in_thrd, self, out_first_object);
		return err;
	}
}

slim_int
TJSObject_InvokeEnumerate(TJSThread in_thrd, TJSObject self, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	slim_int err;
	TFixedString next_id;
	TJSObject current_obj, next_obj, shadow_obj, shadow_next_obj;
	iTJSObject *iobj;
	js_method_has_property has_proc;
	js_method_enum enum_proc;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	current_obj = inout_enum->fCurrentObj;

	while(current_obj != slim_nil) {

		iobj = TJSObject_Locate(classe, current_obj);
		enum_proc = iTJSObject_Class(iobj)->fEnumerate;
		next_obj = iTJSObject_Prototype(iobj);
		TJSObject_Unlocate(classe, current_obj);

		/* get a next property in the current_obj */
		for (;;) {
			err = (*enum_proc)(in_thrd, current_obj, inout_enum, &next_id);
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
				has_proc = iTJSObject_Class(iobj)->fHasProperty;
				shadow_next_obj = iTJSObject_Prototype(iobj);
				TJSObject_Unlocate(classe, shadow_obj);
				if ((*has_proc)(in_thrd, shadow_obj, next_id, JS_HASPROP_NONE))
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

void
TJSObject_InvokeFinalize(TJSClass *in_class, TJSObject self)
{
	js_method_finalize code;

	/* Free a user data's resource. */
	code = TJSObject_Class(in_class, self)->fFinalize;
	(*code)(in_class, self);

	TJSObjectSet_RemoveObject(in_class, self);
}

slim_bool
TJSObject_InvokeIsUndetectable(TJSClass *in_class, TJSObject self)
{
	js_method_is_undetectable code;
	iTJSObject *iobj;

	iobj = TJSObject_Locate(in_class, self);
	code = iobj->fClass->fIsUndetectable;
	TJSObject_Unlocate(in_class, self);
	if (!code)
		return slim_false;
	else
		return (*code)(in_class, self);
}

slim_int
TJSObject_InvokeDefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object)
{
	js_method_define_getter_setter proc;
	iTJSObject *iobj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thread);
	iobj = TJSObject_Locate(classe, self);
	proc = iobj->fClass->fDefineGetterSetter;
	TJSObject_Unlocate(classe, self);
	if (!proc) {
		SLIM_TRACE();
		return SLIM_E_NOTSUPPORTED;
	} else {
		return (*proc)(in_thread, self, in_prop, in_getter_object, in_setter_object);
	}
}

/*
	If you want to delete host objects, you may not call 'TJSObject_InvokeFinalize'. 
	Instead of doing it, you should call 'TJSObject_ResetClass'
  (and 'TJSObject_GCUnlock' if need). 
 */

void
TJSObject_ResetClass(TJSClass *in_class, TJSObject self, slim_bool in_finalize)
{
	js_method_finalize code;

	if (in_finalize) {
		/* Free a user data's resource. */
		code = TJSObject_Class(in_class, self)->fFinalize;
		(*code)(in_class, self);
	}
	TJSObject_SetPrototype(in_class, self, slim_nil);
	TJSObject_SetClass(in_class, self, in_class->fJSDormantObjectClass);
}

/* dormant object */

slim_char *
TJSDormantObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Object;
}

slim_char *
TJSDormantObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len)
{
	if (out_len) {
		*out_len = SLIM_TKLEN_JSTOKEN_object;
	}
	return SLIM_TKNAM_JSTOKEN_object;
}

slim_bool
TJSDormantObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	return slim_false;
}

slim_bool
TJSDormantObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	return slim_true;
}

slim_int
TJSDormantObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
	return SLIM_E_NOTFOUND;
}

slim_bool
TJSDormantObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	return slim_false;
}

slim_bool
TJSDormantObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop)
{
	return slim_true;
}

slim_int
TJSDormantObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	return SLIM_E_NOTFOUND;
}

slim_int
TJSDormantObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	return SLIM_E_NOTFOUND;
}

void
TJSDormantObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
}

/*
	If in_s is an object, its lock counter is incremented and it is returned.  
	If in_s is undefined or null, return slim_nil. 
	Otherwise, return a new wrapper object. 
 */

TJSObject
JSObject_NewVal(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSValue *in_s)
{
	TJSObject obj;
	TJSClass *classe;

	switch(TJSValue_Type(in_s)) {
	case JS_PRM_OBJECT:
		classe = TJSThread_JSClass(in_thrd);
		obj = TJSValue_Obj(in_s);
		TJSObject_GCLock(classe, obj);
		return obj;
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
		return JSNumberObject_NewVal(in_thrd, in_context_object, in_state, in_s);
	case JS_PRM_STRING:
		return JSStringObject_NewJS(in_thrd, in_context_object, in_state, TJSValue_JS(in_s));
	case JS_PRM_BOOL:
		return JSBooleanObject_New(in_thrd, in_context_object, in_state, TJSValue_Bool(in_s));
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
		TJSThread_SetTypeError_ToObject(in_thrd, in_s);
		return slim_nil;
	}
	TJSThread_SetFatalError(in_thrd);
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

/*
	utility functions
 */

TJSObject
TJSObject_RegisterCConsObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSObject in_prototype, TJSCCodeTable *in_tbl)
{
	TJSObject obj;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	obj = JSCCodeObject_New(in_thrd, in_context_object, JS_OBJ_PERMANENT, in_prototype, slim_nil, &in_tbl->fCCodeInfo, slim_nil);
	if (!obj)
		return slim_nil;
	TJSValue_SetObj(&v, classe, obj);
	if (!TJSObject_PutSS(in_thrd, self, in_tbl->fName, in_tbl->fLen, &v, in_tbl->fAttr)) {
		TJSObject_GCUnlock(classe, obj);
		return slim_nil;
	}
	TJSObject_GCUnlock(classe, obj);
	if (TJSThread_CheckSupportESMP(in_thrd)) {
		if (!TJSObject_PutSS_SS(in_thrd, obj, SLIM_T("version"), 7, SLIM_T("1.1.1.1"), 7, JS_A_READONLY))
			return slim_nil;
	}
	return obj;
}

/* delay object */

slim_bool
TJSObject_InvokeNewDelayObject(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v)
{
	if ((*(in_delay_obj->fDelayNewProc))(in_thrd, in_obj, in_prop, in_delay_obj, out_v)) {
#ifdef SLIM_CONFIG_DEBUG
#ifdef SLIM_CONFIG_DOM
		TJSClass *classe = TJSThread_JSClass(in_thrd);
#endif
		slim_char *cs;
		SLIM_ASSERT(TJSValue_IsObj(out_v));
		cs = TFixedString_Lock(in_prop);
#ifdef SLIM_CONFIG_DOM
		SLIM_JS_DP(classe, ("%x[%s] = new delay obj %x", (slim_int)in_obj, cs, (slim_int)TJSValue_Obj(out_v)));
#endif
		TFixedString_Unlock(in_prop);
#endif
		return slim_true;
	} else {
		TJSValue_SetUndefined(out_v);
		return slim_false;
	}
}

/* DelayObject */

slim_bool
JSDelayObject_New(TJSThread in_thrd, TJSObject in_base_obj, TFixedString in_id,
				  TJSDelayObjectBase *in_delay_obj, TJSValue *out_v)
{
	TJSObject obj;
	TJSDelayObject *delay_obj = (TJSDelayObject *)in_delay_obj;
	TJSObject context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	SLIM_ASSERT(TJSValue_IsDelayObj(out_v));
	context_object = out_v->uDelayObject.fContextObject;

	TJSValue_SetUndefined(out_v);
	/* obj = new object */
	obj = (*(delay_obj->fObjNew))(in_thrd, context_object, JS_OBJ_PERMANENT);
	if (!obj)
		return slim_false;
	/* base[id] = obj */
	TJSValue_SetObj(out_v, classe, obj);
	if (!TJSObject_Put(in_thrd, in_base_obj, in_id, out_v, JS_A_NORMAL)) {
		TJSValue_SetUndefined(out_v);
		TJSObject_GCUnlock(classe, obj);
		return slim_false;
	}
	TJSObject_GCUnlock(classe, obj);
	return slim_true;
}

/* DelayPrototypeObject */

slim_bool
JSDelayPrototype_New(TJSThread in_thrd, TJSObject in_function_obj, TFixedString in_id,
					 TJSDelayObjectBase *in_delay_obj, TJSValue *out_v)
{
	slim_bool b;
	TJSObject proto, context_object;
	TJSValue v;
	TJSDelayPrototype *delay_obj = (TJSDelayPrototype *)in_delay_obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	SLIM_ASSERT(TJSValue_IsDelayObj(out_v));
	context_object = out_v->uDelayObject.fContextObject;

	TJSValue_SetUndefined(out_v);
	/* proto = new prototype */
	proto = (*(delay_obj->fProtoNew))(in_thrd, context_object, JS_OBJ_PERMANENT);
	if (!proto)
		return slim_false;
	/* func[id] = proto */
	TJSValue_SetObj(&v, classe, proto);
	b = TJSObject_Put(in_thrd, in_function_obj, in_id, &v, JS_A_NORMAL);
	TJSObject_GCUnlock(classe, proto);
	if (!b)
		return slim_false;
	/* proto.constructor = func */
	TJSValue_SetObj(&v, classe, in_function_obj);
	if (!TJSObject_Put(in_thrd, proto, classe->fFS_constructor, &v, JS_A_DONTENUM))
		return slim_false;

	TJSValue_SetObj(out_v, classe, proto);
	return slim_true;
}

/* DelayCCodeObject */

slim_bool
TJSObject_PutDelayCCodeObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSDelayCCodeObject *in_obj,
						   slim_int in_size)
{
	TJSValue v;
	TJSContext cnt;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	cnt = TJSContextObject_Context(classe, in_context_object);

	for(; in_size > 0; in_obj++, in_size--) {
		if (!TJSContext_CheckUseDouble(cnt) && (in_obj->fAttr & JS_A_USE_DOUBLE))
			continue;
		if (!TJSContext_CheckSupportDateAnnex(cnt) && (in_obj->fAttr & JS_A_DATE_ANNEX))
			continue;
		TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)in_obj);
		if (!TJSObject_PutSS(in_thrd, self, in_obj->fName, in_obj->fLen, &v, in_obj->fAttr))
			return slim_false;
	}
	return slim_true;
}

slim_bool
JSDelayCCodeObject_New(TJSThread in_thrd, TJSObject in_proto_obj, TFixedString in_id,
					   TJSDelayObjectBase *in_delay_obj, TJSValue *out_v)
{
	TJSDelayCCodeObject *delay_obj = (TJSDelayCCodeObject*)in_delay_obj;
	TJSObject obj, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	SLIM_ASSERT(TJSValue_IsDelayObj(out_v));
	context_object = out_v->uDelayObject.fContextObject;

	TJSValue_SetUndefined(out_v);
	obj = JSCCodeObject_New(in_thrd, context_object, JS_OBJ_PERMANENT, slim_nil, slim_nil, &delay_obj->fCCodeInfo, slim_nil);
	if (!obj)
		return slim_false;
	TJSValue_SetObj(out_v, classe, obj);
	if (!TJSObject_Put(in_thrd, in_proto_obj, in_id, out_v, JS_A_NORMAL)) {
		TJSObject_GCUnlock(classe, obj);
		TJSValue_SetUndefined(out_v);
		return slim_false;
	}
	TJSObject_GCUnlock(classe, obj);
	return slim_true;
}

slim_bool
TJSObject_PutDelayCConsObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSDelayCConsObject *in_obj)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)in_obj);
	if (!TJSObject_PutSS(in_thrd, self, in_obj->fName, in_obj->fLen, &v, in_obj->fAttr))
		return slim_false;
	return slim_true;
}

slim_bool
JSDelayCConsObject_New(TJSThread in_thrd, TJSObject in_gobj, TFixedString in_id,
					   TJSDelayObjectBase *in_delay_obj, TJSValue *out_v)
{
	TJSDelayCConsObject *delay_obj = (TJSDelayCConsObject*)in_delay_obj;
	TJSObject obj, proto, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	SLIM_ASSERT(TJSValue_IsDelayObj(out_v));
	context_object = out_v->uDelayObject.fContextObject;

	TJSValue_SetUndefined(out_v);
	proto = (*delay_obj->fProtoNew)(in_thrd, context_object, JS_OBJ_PERMANENT);
	if (!proto)
		return slim_false;
	obj = JSCCodeObject_New(in_thrd, context_object, JS_OBJ_PERMANENT, proto, slim_nil, &delay_obj->fCCodeInfo, slim_nil);
	TJSObject_GCUnlock(classe, proto);
	if (!obj)
		return slim_false;
	/* global["id"] = Constructor */
	TJSValue_SetObj(out_v, classe, obj);
	if (!TJSObject_Put(in_thrd, in_gobj, in_id, out_v, JS_A_NORMAL)) {
		TJSObject_GCUnlock(classe, obj);
		TJSValue_SetUndefined(out_v);
		return slim_false;
	}
	TJSObject_GCUnlock(classe, obj);
	if (TJSThread_CheckSupportESMP(in_thrd)) {
		if (!TJSObject_PutSS_SS(in_thrd, obj, SLIM_T("version"), 7, SLIM_T("1.1.1.1"), 7, JS_A_READONLY)) {
			TJSValue_SetUndefined(out_v);
			return slim_false;
		}
	}
	if (delay_obj->fConsInit && !(*delay_obj->fConsInit)(in_thrd, obj, context_object)) {
		TJSValue_SetUndefined(out_v);
		return slim_false;
	}
	return slim_true;
}

#if 0
/* Display */

void
TJSObject_Display(TJSObject self)
{
	slim_char *cs;
	iTJSBind *ibind;
	TListVisit visit;
	iTJSObject *iobj;

	iobj = TJSObject_Locate(self);
	if (TJSBindList_BeginVisit(&iobj->fBindList, slim_pix_nil, &visit)) {
		ibind = TJSBindList_VisitFirst(&iobj->fBindList, &visit);
		while(ibind) {
			cs = TFixedString_Locate(ibind->fID);
			SLIM_JS_DP(("%s = ", cs));
			TFixedString_Unlocate(ibind->fID);
			ibind = TJSBindList_VisitNext(&iobj->fBindList, &visit);
		}
		TJSBindList_EndVisit(&iobj->fBindList, &visit);
	}
}
#endif
#endif /* end !SLIM_CONFIG_LOOM */
