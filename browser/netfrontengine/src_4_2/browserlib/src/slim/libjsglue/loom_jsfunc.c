/*
	loom_jsfunc.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

#define TJSCCodeObject__ValueVTable jsFCellFunctionProgressive__ValueVTable
#define TJSCCodeObject__CountChildCells jsFCellFunctionProgressive__CountChildCells
#define TJSCCodeObject__GetNthField jsFCellFunctionProgressive__GetNthField
#define TJSCCodeObject__GetOwnRef jsFCellFunctionProgressive__GetOwnRef
#define TJSCCodeObject__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK
#define TJSCCodeObject__DefaultValue jsFCellFunctionProgressive__DefaultValue
#define TJSCCodeObject__Construct jsFCellFunctionProgressive__Construct
#define TJSCCodeObject__Call jsFCellFunctionProgressive__Call
#define TJSCCodeObject__ExecProgress jsFCellFunctionProgressive__ExecProgress
#define TJSCCodeObject__InitialPrototype jsFCellFunctionProgressive__InitialPrototype
#define TJSCCodeObject__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName
#define TJSCCodeObject__HasInstance jsFCellFunctionProgressive__HasInstance
#define TJSCCodeObject__GetEqValue jsFCellFunctionProgressive__GetEqValue
#define TJSCCodeObject__InitialPrototypeProperty jsFCellFunctionProgressiveFX__InitialPrototypeProperty

static void
TJSCCodeObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
	TJSClass *js_class = slim_nil;
	TJSObject o = sii_down_cast(TJSObject, self);

	if (o->fClass && o->fClass->fJSClass)
		js_class = o->fClass->fJSClass;
	if (js_class) {
		if (TJSObject_IsChained(o)) {
			TJSGCRootList_Remove(&js_class->fGCRootList, o);
			js_class->fItems--;
		}
	}
	jsFCellFunctionProgressive__Tidy(self, in_gs);
}

SII_ROM jsFObjectClass TJSCCodeObject_gClass = {
    &jsFCellFunctionProgressiveFX_gClass,
    SII_VCNAM_JSID_Function,
};

SII_ROM jsFCellFunction_vtbl TJSCCodeObject_gVTable = {
    { { TJSCCodeObject__ValueVTable, TJSCCodeObject__Tidy, TJSCCodeObject__CountChildCells, TJSCCodeObject__GetNthField, sii_nil },
        TJSCCodeObject__GetOwnRef,
        TJSCCodeObject__GetOwnRefK,
        TJSCCodeObject__DefaultValue,
        TJSCCodeObject__Construct,
        TJSCCodeObject__Call,
        TJSCCodeObject__ExecProgress,
        TJSCCodeObject__InitialPrototype,
        TJSCCodeObject__EnumeratePropertyName,
        TJSCCodeObject__HasInstance,
        TJSCCodeObject__GetEqValue,
        &TJSCCodeObject_gClass, },
    TJSCCodeObject__InitialPrototypeProperty,
};


/* TJSCCodeObject */
static sii_bool
TJSCCodeObject_Initialize(TJSObject self, jsFState *in_js, TJSObject in_prototype, TJSObject in_context_object, slim_opaque in_scope, TJSCCodeInfo *in_ccode_info, slim_opaque in_data)
{
	sii_bool ok;

	if (in_ccode_info->fFuncName) {
		ok = jsFCellFunctionProgressiveFX_Initialize(&self->u.CellFunctionProgressiveFX , in_js, in_ccode_info->fFuncName, sii_uc_strlen(in_ccode_info->fFuncName), in_ccode_info->fCallProcArray, in_ccode_info->fConstructProcArray, in_ccode_info->fArgc, sii_nil);
	} else {
		ok = jsFCellFunctionProgressiveFX_Initialize(&self->u.CellFunctionProgressiveFX , in_js, slim_nil, 0, in_ccode_info->fCallProcArray, in_ccode_info->fConstructProcArray, in_ccode_info->fArgc, sii_nil);
	}
	if(!ok)
		return sii_false;

	self->u.CellFunctionProgressiveFX.b.b.b.b.fPrototype = iTJSObject_CellObject(in_prototype);
	self->fValue.uCCode.fCCodeInfo = in_ccode_info;
	self->fValue.uCCode.fPreCheckData = in_data;
	self->fValue.uCCode.fContextObject = in_context_object;
    return sii_true;
}

TJSObject
JSCCodeObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSObject in_proto, slim_opaque in_scope, TJSCCodeInfo *in_ccode_info, slim_opaque in_data) /* in_gen: JS_OBJ_PERMANENT */
{
	TJSObject o, initial_prototype;
    jsbFThread *jsb_thrd = sii_reint_cast(jsbFThread *, in_thrd->fThread);
	jsFValue v;
	slim_int b;
	TJSClass *cls;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_CCODEOBJECT);
	cls = TJSThread_JSClass(in_thrd);
	o = JSObject_New(in_thrd, in_state);
	if (o) {
		jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &TJSCCodeObject_gVTable.b.b);
		initial_prototype = TJSContextObject_FunctionProgressiveFXPrototype(cls, in_context_object);
		if (!TJSCCodeObject_Initialize(o, jsb_thrd, initial_prototype, in_context_object, in_scope, in_ccode_info, in_data)) {
			TJSObject_GCUnlock(cls, o);
			SLIM_FROM_POP();
			return sii_nil;
		}
	} else {
		return sii_nil;
	}

	if (in_proto) {
		/* self.prototype = in_proto */
		v = jsFValue_ValueOfCell(in_proto);
		b = TJSObject_PutSSW(in_thrd, o, SII_VCNAM_JSID_prototype, SII_VCLEN_JSID_prototype, &v, JS_A_READONLY | JS_A_DONTENUM | JS_A_DONTDELETE);
		if (!b) {
			TJSObject_GCUnlock(cls, o);
			SLIM_FROM_POP();
			return sii_nil;
		}
	} else {
		/* TODO: [loom] delayed prototype? */
	}
	SLIM_FROM_POP();
	return o;
}

slim_opaque
TJSCCodeObject_PreCheckData(TJSClass *in_class, TJSObject in_function)
{
	TJSValue value;
	TJSObject_Value(in_class, in_function, &value);
	return value.uCCode.fPreCheckData;
}

void
TJSCCodeObject_SetPreCheckData(TJSClass *in_class, TJSObject in_function, slim_opaque in_data)
{
	iTJSObject* iself;
	iself = TJSObject_Locate(in_class, in_function);
	iself->fValue.uCCode.fPreCheckData = in_data;
	TJSObject_Unlocate(in_class, in_function);
}

/* TJSFunctionObject */

extern SII_ROM jsFCellFunction_vtbl jsFCellFunctionLambda_gVTable;

sii_bool jsFCellFunctionLambda_Initialize(jsFCellFunctionLambda *self, jsFState *in_js, jsFCellLambda *in_lambda);

/* TODO: move to jsbFThread */
static sii_bool
jsbFThread_AppendExtraScopeChain(jsbFThread *self, jsFCellFunctionLambda *in_func, jsbFScopeChain *in_scope_chain)
{
    jsFCellObject *o;
    jsFState *js_state;
    jsFScopeChainIter iter;

    js_state = jsbFThread_PeekState(self);
    if (!jsFCellFunctionLambda_EnsureExtraFunctionScopeChainCapacity(in_func, js_state, jsFScopeChain_Length(in_scope_chain)))
        return sii_false;

    jsFScopeChain_IterHead(in_scope_chain, &iter);
    while (jsFScopeChain_IterValid(in_scope_chain, &iter)) {
        o = jsFScopeChain_IterPeek(in_scope_chain, &iter);
        SII_VERIFY(jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(in_func, o));
        jsFScopeChain_IterNext(in_scope_chain, &iter);
    }

    return sii_true;
}

TJSObject
JSFunctionObject_NewSS(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_opaque in_scope, slim_char *in_args_s, slim_int in_args_len, slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_codetype, slim_int in_func_flag)
{
	jsbFThread *thread, *func_thread;
	jsbFFunctionObject *func;
	jsbFProgram_EPoll ret;
	sii_wchar *code;
	slim_int code_len;
	sii_int charset;
	jsFCellString *body_string, *event_string;
    jsFState *s;
    jsFValue v_func;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_FUNCTIONOBJECT);
	/* NOTE:
	   this function is called from CreateEventListenerObj only.
	   in_args_s, in_args_len, in_codetype, in_func_flag have no effect.
	   in_line is not supported in silkworm
	*/

	thread = sii_reint_cast(jsbFThread *, in_thrd->fThread);

	charset = TJSThread_SIICharSet(in_thrd);
	code = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_l, charset, &code_len);
	if (!code) {
		SLIM_FROM_POP();
		return slim_nil;
	}
    body_string = jsFState_NewCellStringSS(jsbFThread_PeekState(thread), code, code_len);
	JSUtil_DeleteUTF16SS(code);
    if (!body_string) 
		goto ret_error_1;

	func_thread = jsbFThread_New((jsbFHostContext *)((iTJSThread *)jsbFThread_PeekUserData(thread))->fContext->fHostContext);
	if (!func_thread)
		goto ret_error_1;
	s = jsbFThread_PeekState(func_thread);
	event_string = jsFState_NewCellStringSSA(s, in_args_s, in_args_len);
    if (!event_string) 
		goto ret_error_2;

	/* Call function constructor */
	jsFState_PushObject(s, jsFState_HostStock(s)->fFunctionFunc);
    jsFState_PushNull(s);    /* this */
    jsFState_PushString(s, event_string);
    jsFState_PushString(s, body_string); 
    jsFState_DoCall(s, 2);

    do {
        ret = jsFState_VMExec(s);
    } while (ret == jsFState_E_POLL_CONTINUE);
    if (ret != jsFState_E_OK) {
		goto ret_error_2;
	}
	SII_ASSERT(!jsFState_IsStackEmpty(s));
    v_func = jsFState_StackGetAt(s, -1);
	SII_ASSERT(jsFValue_IsObject(v_func));
	func = jsFValue_GetObject(v_func);
	SII_ASSERT(jsFCellObject_BelongsToFunctionLambdaClass(func));
	jsbFThread_Delete(func_thread);

	if (!jsbFThread_AppendExtraScopeChain(thread, sii_down_cast(jsFCellFunctionLambda *, func), sii_reint_cast(jsbFScopeChain *, in_scope)))
		goto ret_error_1;
	func->fPrototype = iTJSObject_CellObject(TJSContextObject_FunctionPrototype(TJSThread_JSClass(in_thrd), in_context_object));

	if (!TJSObject_GCLock(TJSThread_JSClass(in_thrd), sii_reint_cast(TJSObject, func))) {
		TJSThread_SetMemoryError(in_thrd);
		goto ret_error_1;
	}

	SLIM_FROM_POP();
    return sii_reint_cast(TJSObject, func);

ret_error_2:
	jsbFThread_Delete(func_thread);
ret_error_1:
	SLIM_FROM_POP();
	return slim_nil;
}

TJSObject
TJSCCodeObject_ContextObject(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TJSObject context_object;
	
	iself = TJSObject_Locate(in_class, self);
	context_object = iself->fValue.uCCode.fContextObject;
	TJSObject_Unlocate(in_class, self);
	return context_object;
}
#endif /* end SLIM_CONFIG_LOOM */
