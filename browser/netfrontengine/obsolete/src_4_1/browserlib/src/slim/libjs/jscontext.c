/*
	jscontext.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

void
JSContext_Initialize(TJSClass *in_classe)
{
	in_classe->fContextFirst = slim_nil;
	in_classe->fUsedContext = 0;
}

void
JSContext_Finalize(TJSClass *in_classe)
{
}

#define TJSContext_Lock(self) ((iTJSContext *)slim_handle_lock((slim_handle)(self)))
#define TJSContext_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TJSContext_Locate(self) ((iTJSContext *)slim_handle_locate((slim_handle)(self)))
#define TJSContext_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

static void
TJSContext_SetNext(TJSClass *in_class, TJSContext self, TJSContext in_next)
{
	if (self) {
		TJSContext_Locate(self)->fNext = in_next;
		TJSContext_Unlocate(self);
	} else {
		in_class->fContextFirst = in_next;
	}
}

static void
TJSContext_Unchain(TJSContext self)
{
	TJSClass *classe;
	TJSContext prev, top;

	classe = TJSContext_JSClass(self);
	prev = slim_nil;
	top = TJSContext_First(classe);
	SLIM_ASSERT(top != slim_nil);
	while(top != self && top != slim_nil) {
		prev = top;
		top = TJSContext_Next(classe, top);
	}
	SLIM_ASSERT(top != slim_nil);
	TJSContext_SetNext(classe, prev, TJSContext_Next(classe, self));
}

static void
TJSContext_DeleteX(TJSContext self)
{
	TJSContext_Unchain(self);
	slim_handle_free((slim_handle)self);
}

/* API */

TJSContext
JSContext_New(TJSClass *in_class, slim_int in_charset)
{
	TJSContext self;
	iTJSContext *iself;
	slim_int i;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	self = (TJSContext)slim_handle_alloc(sizeof(iTJSContext));
	SLIM_FROM_POP();
	if (!self)
		return slim_nil;
	iself = TJSContext_Locate(self);
	iself->fGlobal = js_obj_nil;
	for(i = 0; i < JS_CONTEXT_PROTOTYPES; i++) {
		iself->fPrototype[i] = js_obj_nil;
	}
	iself->fContextObject = js_obj_nil;
	iself->fParseScriptObject = slim_nil;
	iself->fClass = in_class;
	iself->fCharSet = in_charset;
	iself->fBehaviorFlag = SLIM_FLAG_NONE;
	if (in_class->fFlag & JSCLASS_FLAG_SUPPORT_ESMP)
		iself->fBehaviorFlag |= JS_FLAG_SUPPORT_ESMP;
	if (in_class->fFlag & JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON)
		iself->fBehaviorFlag |= JS_FLAG_DISABLE_AUTO_SEMICOLON;
	if (in_class->fFlag & JSCLASS_FLAG_ESMP_STRICT_READONLY)
		iself->fBehaviorFlag |= JS_FLAG_ESMP_STRICT_READONLY;
	if (in_class->fFlag & JSCLASS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL)
		iself->fBehaviorFlag |= JS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL;
	iself->fMakeDateStringProc = slim_nil;
	iself->fRegexpVariableNum = 10;
	iself->fNext = in_class->fContextFirst;
	in_class->fContextFirst = self;
	iself->fUserData = (slim_opaque)slim_nil;
	TJSContext_Unlocate(self);
	in_class->fUsedContext++;
	return self;
}

void
TJSContext_Delete(TJSContext self)
{
	TJSClass *classe;
	iTJSContext *iself;
	TJSObject context_object;

	classe = TJSContext_JSClass(self);
#ifdef SLIM_CONFIG_DEBUG
	{
		TJSThread thrd, next;
		thrd = TJSThread_First(classe);
		while(thrd) {
			next = TJSThread_Next(classe, thrd);
			SLIM_ASSERT(TJSThread_Context(thrd) != self);
			thrd = next;
		}
	}
#endif
	iself = TJSContext_Locate(self);
	context_object = iself->fContextObject;
	TJSContext_Unlocate(self);
	if (context_object == slim_nil) {
		TJSContext_DeleteX(self);
	} else {
		TJSObject_GCUnlock(classe, context_object);
		classe->fFlag |= JSCLASS_FLAG_CONTEXT_DELETED;
	}
	classe->fUsedContext--;
}

void
TJSContext_SetContextObject(TJSContext self, TJSObject in_context_object)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fContextObject = in_context_object;
	TJSContext_Unlocate(self);
}

TJSObject
TJSContext_ContextObject(TJSContext self)
{
	iTJSContext *iself;
	TJSObject context_object;

	iself = TJSContext_Locate(self);
	context_object = iself->fContextObject;
	TJSContext_Unlocate(self);
	return context_object;
}

void
TJSContext_SetGObj(TJSContext self, TJSObject in_obj)
{
	TJSContext_Locate(self)->fGlobal = in_obj;
	TJSContext_Unlocate(self);
}

void
TJSContext_SetPrototype(TJSContext self, slim_int in_ix, TJSObject in_proto)
{
	if (in_ix >= 0 && in_ix < JS_CONTEXT_PROTOTYPES) {
		TJSContext_Locate(self)->fPrototype[in_ix] = in_proto;
		TJSContext_Unlocate(self);
	}
}

TJSObject
TJSContext_Prototype(TJSContext self, slim_int in_ix)
{
	TJSObject proto;

	if (in_ix >= 0 && in_ix < JS_CONTEXT_PROTOTYPES) {
		proto = TJSContext_Locate(self)->fPrototype[in_ix];
		TJSContext_Unlocate(self);
		return proto;
	} else {
		SLIM_ASSERT(in_ix == -1);
		return js_obj_nil;
	}
}

void
TJSContext_SetCharSet(TJSContext self, slim_int in_charset)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fCharSet = in_charset;
	TJSContext_Unlocate(self);
}

void
TJSContext_SetParseScriptObject(TJSContext self, TJSObject in_object)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fParseScriptObject = in_object;
	TJSContext_Unlocate(self);
}

TJSObject
TJSContext_ParseScriptObject(TJSContext self)
{
	iTJSContext *iself;
	TJSObject object;

	iself = TJSContext_Locate(self);
	object = iself->fParseScriptObject;
	TJSContext_Unlocate(self);
	return object;
}

void
TJSContext_SetUserData(TJSContext self, slim_opaque in_user_data)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fUserData = in_user_data;
	TJSContext_Unlocate(self);
}

void
TJSContext_SetBehaviorFlag(TJSContext self, slim_int in_flag)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fBehaviorFlag |= in_flag;
	TJSContext_Unlocate(self);
}

void
TJSContext_SetMakeDateStringProc(TJSContext self, jsdate_make_date_string_proc in_proc)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fMakeDateStringProc = in_proc;
	TJSContext_Unlocate(self);
}

jsdate_make_date_string_proc
TJSContext_MakeDateStringProc(TJSContext self)
{
	iTJSContext *iself;
	jsdate_make_date_string_proc proc;

	iself = TJSContext_Locate(self);
	proc = iself->fMakeDateStringProc;
	TJSContext_Unlocate(self);
	return proc;
}

void
TJSContext_SetRegexpVariableNum(TJSContext self, slim_int variable_num)
{
	iTJSContext *iself;
	iself = TJSContext_Locate(self);
	iself->fRegexpVariableNum = variable_num;
	TJSContext_Unlocate(self);
}

slim_int
TJSContext_RegexpVariableNum(TJSContext self)
{
	iTJSContext *iself;
	slim_int variable_num;

	iself = TJSContext_Locate(self);
	variable_num = iself->fRegexpVariableNum;
	TJSContext_Unlocate(self);
	return variable_num;
}

/* TJSContextObject */

TJSContext
TJSContextObject_Context(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TJSContext context;

	iself = TJSObject_Locate(in_class, self);
	SLIM_ASSERT(iself->fClass == in_class->fJSContextObjectClass);
	context = (TJSContext)iself->fValue.uUserData.fUserData;
	TJSObject_Unlocate(in_class, self);
	return context;
}

TJSObject
JSContextObject_New(TJSClass *in_class, TJSContext in_context)
{
	TJSObject obj;
	TJSValue value;

	obj = JSObject_NewX(in_class, in_context, JS_OBJ_PERMANENT);
	if (!obj)
		return obj;
	TJSObject_SetClass(in_class, obj, in_class->fJSContextObjectClass);
	value.uBase.fType = JS_PRM_USERDATA;
	value.uUserData.fUserData = (slim_opaque)in_context;
	TJSObject_SetValue(in_class, obj, &value);
	TJSContext_SetContextObject(in_context, obj);
	return obj;
}

slim_char *
TJSContextObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Object;
}

slim_char *
TJSContextObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len)
{
	if (out_len) {
		*out_len = SLIM_TKLEN_JSTOKEN_object;
	}
	return SLIM_TKNAM_JSTOKEN_object;
}

slim_bool
TJSContextObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	return slim_false;
}

slim_bool
TJSContextObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	return slim_true;
}

slim_int
TJSContextObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
	return SLIM_E_NOTFOUND;
}

slim_bool
TJSContextObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	return slim_false;
}

slim_bool
TJSContextObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop)
{
	return slim_true;
}

slim_int
TJSContextObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	return SLIM_E_NOTFOUND;
}

slim_int
TJSContextObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	return SLIM_E_NOTFOUND;
}

void
TJSContextObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
	TJSValue value;
	TJSContext context;

	TJSObject_Value(in_class, in_obj, &value);
	context = (TJSContext)value.uUserData.fUserData;
	TJSContext_DeleteX(context);
}

void
TJSContextObject_GCMark(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	iTJSContext *icontext;
	slim_int i;

	context = TJSContextObject_Context(in_class, self);
	icontext = TJSContext_Locate(context);
	if (icontext->fGlobal) {
		TJSObject_SetGCGray(in_class, icontext->fGlobal);
	}
	for(i = 0; i < JS_CONTEXT_PROTOTYPES; i++) {
		if (icontext->fPrototype[i]) {
			TJSObject_SetGCGray(in_class, icontext->fPrototype[i]);
		}
	}
	if (icontext->fParseScriptObject) {
		TJSObject_SetGCGray(in_class, icontext->fParseScriptObject);
	}
	TJSContext_Unlocate(context);
}

TJSObject
TJSContextObject_GlobalObject(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	TJSObject global_object;

	context = TJSContextObject_Context(in_class, self);
	global_object = TJSContext_GObj(context);
	return global_object;
}

TJSObject
TJSContextObject_ObjectPrototype(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	TJSObject object_prototype;

	context = TJSContextObject_Context(in_class, self);
	object_prototype = TJSContext_Prototype(context, JS_CONTEXT_OBJECT_PROTOTYPE);
	SLIM_ASSERT(object_prototype != slim_nil);
	return object_prototype;
}

TJSObject
TJSContextObject_FunctionPrototype(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	TJSObject function_prototype;

	context = TJSContextObject_Context(in_class, self);
	function_prototype = TJSContext_Prototype(context, JS_CONTEXT_FUNCTION_PROTOTYPE);
	SLIM_ASSERT(function_prototype != slim_nil);
	return function_prototype;
}

/* global.xxx.prototype */

TJSObject
TJSContextObject_GetPrototype(TJSThread self, TJSObject in_context_object, slim_char *in_s, slim_int in_l, slim_int in_ix)
{
	TJSValue v, v2;
	TJSContext cnt;
	TJSObject gobj, proto;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);
	cnt = TJSContextObject_Context(classe, in_context_object);

	proto = TJSContext_Prototype(cnt, in_ix);
	if (proto)
		return proto;

	gobj = TJSContext_GObj(cnt);

	TJSObject_InvokeGetSS(self, gobj, in_s, in_l, &v);
	if (TJSValue_IsObj(&v)) {
		TJSObject_InvokeGet(self, TJSValue_Obj(&v), classe->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &v2);
		if (TJSValue_IsObj(&v2)) {
			proto = TJSValue_Obj(&v2);
			TJSContext_SetPrototype(cnt, in_ix, proto);
			return proto;
		}
		TJSValue_DeleteNTS(&v2);
	}
	TJSValue_DeleteNTS(&v);
	return js_obj_nil;
}
#endif /* end !SLIM_CONFIG_LOOM */
