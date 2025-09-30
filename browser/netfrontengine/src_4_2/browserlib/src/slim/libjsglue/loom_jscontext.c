/*
	loom_jscontext.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <slim/libwww.h>

/* TJSBindContext */
TJSBindContext
JSBindContext_New(TJSClass *in_class)
{
	return (TJSBindContext)jsbFBindContext_New((jsbFScriptEngine*)JS_ScriptEngine(in_class), sii_nil);
}

void
TJSBindContext_Delete(TJSBindContext self)
{
	jsbFBindContext_DelRef((jsbFBindContext*)self);
}

/* TJSContext */
static slim_opaque
jsbFHostContext_New(jsbFBindContext *in_bind_cxt)
{
	jsbFHostContext *self;

	self = sii_memory_alloc(sizeof(jsbFHostContext));
	if (self == sii_nil)
		return slim_nil;
	if (jsbFHostContext_Initialize(self, in_bind_cxt, slim_nil))
		return (slim_opaque)self;
	sii_memory_free(self);
	return slim_nil;
}

static void
TJSContext_SetNext(TJSClass *in_class, TJSContext self, TJSContext in_next)
{
	if (self) {
		self->fNext = in_next;
	} else {
		in_class->fContextFirst = in_next;
	}
}

static void
jsbFHostContext_Delete(jsbFHostContext *self)
{
	jsbFHostContext_Finalize(self);
	sii_memory_free(self);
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
}

/* API */
TJSContext
JSContext_New(TJSClass *in_class, slim_int in_charset)
{
	iTJSContext *iself;
	slim_int i;

	SLIM_ASSERT(in_charset != SLIM_CHARSET_UNKNOWN);

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSCONTEXT);
	if (!in_class->fBindContext) {
		in_class->fBindContext = JSBindContext_New(in_class);
		if (!in_class->fBindContext) {
			SLIM_FROM_POP();
			return slim_nil;
		}
	}

	iself = sii_memory_alloc(sizeof(iTJSContext));
	if (iself == sii_nil) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	iself->fClass = in_class;
	iself->fUserData = slim_nil;
	iself->fCharSet = in_charset;
	iself->fSIICharSet = JSUtil_ConvertCharSetToSII(in_charset);
	iself->fNext = slim_nil;

	iself->fHostContext = jsbFHostContext_New((jsbFBindContext*)in_class->fBindContext);
	if (iself->fHostContext == sii_nil)
		goto context_error;
	iself->fContextObject = JSContextObject_New(in_class, iself);
	if (iself->fContextObject == sii_nil)
		goto object_error;

	for (i = 0; i < JS_CONTEXT_PROTO_TYPES; i++) {
		iself->fJSPrototype[i] = slim_nil;
	}

	in_class->fUsedContext++;
	iself->fNext = in_class->fContextFirst;
	in_class->fContextFirst = iself;
	SLIM_FROM_POP();
	return (TJSContext)iself;

object_error:
	jsbFHostContext_Delete((jsbFHostContext*)iself->fHostContext);

context_error:
	sii_memory_free(iself);
	SLIM_FROM_POP();
	return slim_nil;
}

#ifdef SLIM_CONFIG_DEBUG
slim_int
TJSContext_CharSet(TJSContext self)
{
	return self->fCharSet;
}

sii_int
TJSContext_SIICharSet(TJSContext self)
{
	return self->fSIICharSet;
}

TJSObject
TJSContext_ContextObject(TJSContext self)
{
	return self->fContextObject;
}
#endif /* end SLIM_CONFIG_DEBUG */

void
TJSContext_Delete(TJSContext self)
{
	TJSClass *classe;
	TJSObject context_object;

	classe = TJSContext_JSClass(self);
	context_object = self->fContextObject;
#ifdef SLIM_CONFIG_LOOM
	/*
	 * In Loom,
	 * TJSObject deletion timing would be too late for TJSContext_DeleteX()
	 */
	SLIM_ASSERT(context_object);
	TJSObject_GCUnlock(classe, context_object);
	TJSContext_DeleteX(self);
	classe->fFlag |= JSCLASS_FLAG_CONTEXT_DELETED;
#else
	if (context_object == slim_nil) {
		TJSContext_DeleteX(self);
	} else {
		TJSObject_GCUnlock(classe, context_object);
		classe->fFlag |= JSCLASS_FLAG_CONTEXT_DELETED;
	}
#endif
	classe->fUsedContext--;
	jsbFHostContext_Delete((jsbFHostContext*)self->fHostContext);
	sii_memory_free(self);
	if (classe->fUsedContext <= 0) {
		JS_ResetEvalCache(classe);
	}
}

#define TJSContext_SetContextObject(self, object) ((self)->fContextObject = (object))

#ifdef SLIM_CONFIG_DEBUG
TJSObject
TJSContext_GObj(TJSContext self)
{
	return (TJSObject)((jsbFHostContext*)self->fHostContext)->fDefaultState->fGlobalObject;
}

TJSClass*
TJSContext_JSClass(TJSContext self)
{
	return self->fClass;
}

TJSObject
TJSContext_Prototype(TJSContext self, slim_int in_ix)
{
	SLIM_ASSERT(0);
	return slim_nil;
}

void
TJSContext_SetCharSet(TJSContext self, slim_int in_charset)
{
	self->fCharSet = in_charset;
	self->fSIICharSet = JSUtil_ConvertCharSetToSII(in_charset);
}

void
TJSContext_SetUserData(TJSContext self, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
	/*
	jsbFHostContext_SetUserData((jsbFHostContext*)self->fHostContext, sii_reint_cast(sii_opaque, in_userdata));
	*/
}

slim_opaque
TJSContext_UserData(TJSContext self)
{
	return self->fUserData;
	/*
	return (slim_opaque)jsbFHostContext_PeekUserData((jsbFHostContext*)self->fHostContext);
	*/
}
#endif /* end SLIM_CONFIG_DEBUG */

/* TJSContextObject */

TJSContext
TJSContextObject_Context(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TJSContext context;

	iself = TJSObject_Locate(in_class, self);
	SLIM_ASSERT(iself->fClass == &in_class->fJSContextObjectClass);
	context = (TJSContext)iself->fValue.uUserData.fUserData;
	TJSObject_Unlocate(in_class, self);
	return context;
}

TJSObject
JSContextObject_New(TJSClass *in_class, TJSContext in_context)
{
	TJSObject obj;
	TJSValue value;

	obj = JSObject_NewX(in_class, sii_reint_cast(jsbFHostContext *, in_context->fHostContext));
	if (!obj)
		return obj;
	TJSObject_SetClass(in_class, obj, &in_class->fJSContextObjectClass);
	value.uBase.fType = JS_PRM_USERDATA;
	value.uUserData.fUserData = (slim_opaque)in_context;
	TJSObject_SetValue(in_class, obj, &value);
	TJSContext_SetContextObject(in_context, obj);
	return obj;
}

slim_char *
TJSContextObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Object");
}

TJSObject
TJSContextObject_ObjectPrototype(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	jsbFHostContext *host_context;
	TJSObject object_prototype;

	context = TJSContextObject_Context(in_class, self);
	host_context = sii_reint_cast(jsbFHostContext *, context->fHostContext);
	object_prototype = sii_reint_cast(TJSObject, jsFState_HostStock(host_context->fDefaultState)->fObjectProto);
	SLIM_ASSERT(object_prototype != slim_nil);
	return object_prototype;
}

TJSObject
TJSContextObject_FunctionPrototype(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	jsbFHostContext *host_context;
	TJSObject function_prototype;

	context = TJSContextObject_Context(in_class, self);
	host_context = sii_reint_cast(jsbFHostContext *, context->fHostContext);
	function_prototype = sii_reint_cast(TJSObject, jsFState_HostStock(host_context->fDefaultState)->fFunctionProto);
	SLIM_ASSERT(function_prototype != slim_nil);
	return function_prototype;
}

TJSObject
TJSContextObject_FunctionProgressiveFXPrototype(TJSClass *in_class, TJSObject self)
{
	TJSContext context;
	TJSObject function_prototype;

	context = TJSContextObject_Context(in_class, self);
	function_prototype = sii_reint_cast(TJSObject, context->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]);
	SLIM_ASSERT(function_prototype != slim_nil);
	return function_prototype;
}
#endif /* end SLIM_CONFIG_LOOM */
