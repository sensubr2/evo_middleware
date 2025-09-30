/*
	loom_dom_js.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/www/loom_vocab_domglueid.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

/* DOM JavaScript Binding */
TScriptEngine
ScriptEngine_NewFunc(TScriptEngineContext self, TDOMObj in_function, TDOMArgsContainer *in_argv, slim_int in_ofs)
{
	TJSThread thread;
	slim_int i, len;
	TDOMValue *vp;
	TLinearArrayVisit visit;
	jsFState *js_state;
	
	JSTHREAD_PUSH_USAGE(TJSContext_JSClass(self), SLIM_T("Timer"));
	thread = JSThread_New(self);
	JSTHREAD_POP_USAGE(TJSContext_JSClass(self));
	if (!thread)
		return slim_nil;
	if (!TJSThread_Begin(thread))
		goto memory_error;

	js_state = sii_reint_cast(jsFState *, thread->fThread);
	jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, in_function));
	jsFState_PushNull(js_state);	 /* this */
	len = TDOMArgsContainer_Length(in_argv) - in_ofs;
	if (len > 0) {
		TDOMArgsContainer_BeginVisit(in_argv, in_ofs, &visit);
		for(i = 0; i < len; i++) {
			vp = TDOMArgsContainer_VisitAt(in_argv, in_ofs + i, &visit);
			jsFState_PushValue(js_state, *vp);
		}
		TDOMArgsContainer_EndVisit(in_argv, &visit);
	} else {
		SLIM_ASSERT(len == 0);
	}
	if (!jsFState_DoCall(js_state, len)) {
		goto memory_error;
	}

	return thread;
memory_error:
	TJSThread_ThrowError(thread);
	TJSThread_Delete(thread);
	return slim_nil;
}
void
TScriptEngine_ThrowSecurityException(TScriptEngine self)
{
	TDOMObj obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);
	obj = JSUserErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if (obj) {
		TJSObject_PutSS_SS(self, obj, SLIM_T("name"), 4, SLIM_T("Error"), 5, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
						   22, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(self, obj);
		TJSObject_GCUnlock(classe, obj);
	}
}
TScriptEngine
ScriptEngine_NewScript(TScriptEngineContext self, TDOMString in_script)
{
	TJSThread thread = slim_nil;
	slim_char *script_str;
	slim_int script_len;

	script_str = TDOMString_Lock(in_script);
	script_len = TDOMString_Length(in_script);
	JSTHREAD_PUSH_USAGE(TJSContext_JSClass(self), SLIM_T("Timer"));
	thread = JSThread_NewSS(self, script_str, script_len, 1,
							JS_CODETYPE_FUNCTIONDECLARATION, SLIM_FLAG_NONE);
		JSTHREAD_POP_USAGE(TJSContext_JSClass(self));
	TDOMString_Unlock(in_script);
	
	return thread;
}

void
TScriptEngine_Delete(TScriptEngine self)
{
	TJSClass *classe;

	classe = TJSThread_JSClass(self);
	TJSThread_End(self);
	TJSThread_Delete(self);
#ifdef SLIM_CONFIG_LOOM
	classe->fFlag |= JSCLASS_FLAG_REQUEST_GC;
#else
	if (!(classe->fFlag & JSCLASS_FLAG_REQUEST_GC) && classe->fGCDelayPeriod >= 0) {
		classe->fFlag |= JSCLASS_FLAG_REQUEST_GC;
		classe->fRequestGCTime = slimGetTickCount() + classe->fGCDelayPeriod;
	}
#endif
}

TDOMObj
TScriptEngine_NewNobindingObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype)
{
	TDOMObj obj;
	iTDOMObj *iobj;
	TJSClass *classe = TJSThread_JSClass(self);
	 jsFCellObject_vtbl *vtbl;

	obj = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);
	if (obj) {
		iobj = TDOMObj_Locate(classe, obj);
		iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMNobindingClass);
		iTDOMObj_SetPrototype(iobj, in_prototype);
		iTDOMObj_SetInterface(iobj, in_iftype);
		iTDOMObj_SetBind(iobj, in_bind);
		iTDOMObj_SetWindowPix(iobj, in_bind->fSelfWindowPix);
		TDOMObj_Unlocate(classe, obj);
		vtbl = DOMBind_GetIFClassTable(in_bind->fClass, in_iftype);
		jsFCell_SetVTable(&iTJSObject_CellObject(obj)->b, &vtbl->b);
	}
	return obj;
}

#if 0 /* SLIM_CONFIG_LOOM */
TDOMObj
TScriptEngine_NewRedirectObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype)
{
	TDOMObj obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);
    obj = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);
	if (obj) {
		iTDOMObj *iobj;
		iobj = TDOMObj_Locate(classe, obj);
		iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMRedirectClass);
		iTDOMObj_SetInterface(iobj, in_iftype);
		iTDOMObj_SetBind(iobj, in_bind);
		TDOMObj_Unlocate(classe, obj);
    }
	return obj;
}
#endif

TDOMObj
TScriptEngine_NewBoxObject(TScriptEngine in_engine, TDOMBind *in_bind, slim_int in_x, slim_int in_y, slim_int in_screen_x, slim_int in_screen_y, slim_int in_width, slim_int in_height)
{
	TDOMObj box_obj, context_object;
	TDOMValue value;

	context_object = TDOMBind_ContextObject(in_bind);
	box_obj = JSObjectObject_New(in_engine, context_object, SLIM_JSGC_GEN_TEMPORARY);
	if (!box_obj)
		return box_obj;

	if (!TDOMValue_SetInt(in_engine, &value, in_x))
		goto error;
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("x"), 1, &value, JS_A_READONLY))
		goto error;
	if (!TDOMValue_SetInt(in_engine, &value, in_y))
		goto error;
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("y"), 1, &value, JS_A_READONLY))
		goto error;
	if (!TDOMValue_SetInt(in_engine, &value, in_screen_x))
		goto error;
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("screenX"), 7, &value, JS_A_READONLY))
		goto error;
	if (!TDOMValue_SetInt(in_engine, &value, in_screen_y))
		goto error;
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("screenY"), 7, &value, JS_A_READONLY))
		goto error;
	if (!TDOMValue_SetInt(in_engine, &value, in_width))
		goto error;
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("width"), 5, &value, JS_A_READONLY))
		goto error;
	if (!TDOMValue_SetInt(in_engine, &value, in_height))
		goto error;
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("height"), 6, &value, JS_A_READONLY))
		goto error;
	return box_obj;
error:
	TJSObject_GCUnlock(TScriptEngine_Class(in_engine), box_obj);
	return slim_nil;
}

void
TScriptEngine_ThrowException(TScriptEngine self, slim_int in_code)
{
	TDOMObj obj;
	slim_char *name_s, *msg_s;
	slim_int name_len, msg_len;
	TDOMValue value;
	TDOMBind *bind;
	TDOMObj proto;
	TJSClass *js_class;

	switch (in_code) {
	case SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR:
		name_s = SLIM_T("INDEX_SIZE_ERR"); name_len = 14;
		msg_s = SLIM_T("Argument of the method is out of range."); msg_len = 39;
		break;
	case SLIM_DOM_EXCEPTION_DOMSTRING_SIZE_ERR:
		name_s = SLIM_T("DOMSTRING_SIZE_ERR"); name_len = 18;
		msg_s = SLIM_T("the specified range of text does not fit into a DOMString"); msg_len = 57;
		break;
	case SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR:
		name_s = SLIM_T("HIERARCHY_REQUEST_ERR"); name_len = 21;
		msg_s = SLIM_T("A node was inserted at an invalid position."); msg_len = 43;
		break;
	case SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR:
		name_s = SLIM_T("WRONG_DOCUMENT_ERR"); name_len = 18;
		msg_s = SLIM_T("A node was used in a different document object than the one that created it."); msg_len = 76;
		break;
	case SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR:
		name_s = SLIM_T("INVALID_CHARACTER_ERR"); name_len = 21;
		msg_s = SLIM_T("an invalid character is specified, such as in a name."); msg_len = 53;
		break;
	case SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR:
		name_s = SLIM_T("NO_DATA_ALLOWED_ERR"); name_len = 19;
		msg_s = SLIM_T("data is specified for a node which does not support data"); msg_len = 56;
		break;
	case SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR:
		name_s = SLIM_T("NO_MODIFICATION_ALLOWED_ERR"); name_len = 27;
		msg_s = SLIM_T("Modification is not allowed for this object."); msg_len = 44;
		break;
	case SLIM_DOM_EXCEPTION_NOT_FOUND_ERR:
		name_s = SLIM_T("NOT_FOUND_ERR"); name_len = 13;
		msg_s = SLIM_T("Node does not exist."); msg_len = 20;
		break;
	case SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR:
		name_s = SLIM_T("NOT_SUPPORTED_ERR"); name_len = 17;
		msg_s = SLIM_T("The operator is not supported."); msg_len = 30;
		break;
	case SLIM_DOM_EXCEPTION_INUSE_ATTRIBUTE_ERR:
		name_s = SLIM_T("INUSE_ATTRIBUTE_ERR"); name_len = 19;
		msg_s = SLIM_T("The attribute is already used for another element."); msg_len = 50;
		break;
	case SLIM_DOM_EXCEPTION_INVALID_STATE_ERR:
		name_s = SLIM_T("INVALID_STATE_ERR"); name_len = 17;
		msg_s = SLIM_T("Object is not, or is no longer, usable."); msg_len = 39;
		break;
	case SLIM_DOM_EXCEPTION_SYNTAX_ERR:
		name_s = SLIM_T("SYNTAX_ERR"); name_len = 10;
		msg_s = SLIM_T("Invalid or illegal string was specified."); msg_len = 40;
		break;
	case SLIM_DOM_EXCEPTION_INVALID_MODIFICATION_ERR:
		name_s = SLIM_T("INVALID_MODIFICATION_ERR"); name_len = 24;
		msg_s = SLIM_T("This object cannot be modified."); msg_len = 31;
		break;
	case SLIM_DOM_EXCEPTION_NAMESPACE_ERR:
		name_s = SLIM_T("NAMESPACE_ERR"); name_len = 13;
		msg_s = SLIM_T("Incorrect namespace was specified."); msg_len = 34;
		break;
	case SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR:
		name_s = SLIM_T("INVALID_ACCESS_ERR"); name_len = 18;
		msg_s = SLIM_T("Parameter or operation is not supported."); msg_len = 40;
		break;
	case SLIM_DOM_EXCEPTION_VALIDATION_ERR:
		name_s = SLIM_T("VALIDATION_ERR"); name_len = 14;
		msg_s = SLIM_T("The called method would make the Node invalid."); msg_len = 46;
		break;
	case SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR:
		name_s = SLIM_T("TYPE_MISMATCH_ERR"); name_len = 17;
		msg_s = SLIM_T("The type of an object is incompatible with the expected type."); msg_len = 61;
		break;
	case SLIM_DOM_EXCEPTION_TYPE_SECURITY_ERR:
		name_s = SLIM_T("SECURITY_ERR"); name_len = 12;
		msg_s = SLIM_T("The operation is not allowed due to restriction."); msg_len = 48;
		break;
	default:
		name_s = msg_s = slim_nil;
		name_len = msg_len = 0;
		break;
	}

	obj = JSUserErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if (obj) {
		js_class = TScriptEngine_Class(self);
		bind = TScriptEngine_GetBind(self);
		proto = DOMBind_CreateProtoObj(bind->fClass, self, bind->fSelfWindowPix, SLIM_DOM1_IF_DOMException);
		if (!TDOMObj_IsNil(proto)) {
			TJSObject_SetPrototype(js_class, obj, proto);
		}
		TDOMValue_SetInt(self, &value, in_code);
		TJSObject_PutSS(self, obj, SLIM_T("code"), 4, &value, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("name"), 4, name_s, name_len, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("message"), 7, msg_s, msg_len, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(self, obj);
		TJSThread_SetExceptionFlag(self);
		/* In Loom, TJSObject_GCUnlock() is called when the error object is set to Silkworm stack */
	}
}

void
TScriptEngine_ThrowSOPSecurityException(TScriptEngine self)
{
	TDOMObj obj;
	obj = JSUserErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if (obj) {
		TJSObject_PutSS_SS(self, obj, SLIM_T("name"), 4, SLIM_T("Error"), 5, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
						   22, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(self, obj);
		TJSThread_SetExceptionFlag(self);
		/* In Loom, TJSObject_GCUnlock() is called when the error object is set to Silkworm stack */
	}
}

void
TScriptEngine_ThrowRangeException(TScriptEngine self, TDOMBind *in_bind, slim_int in_code)
{
	TJSClass *js_class;
	TDOMBind *bind;
	TDOMObj obj, proto;
	TDOMValue value;

	SLIM_ASSERT(in_code == SLIM_DOM_RANGE_BAD_BOUNDARYPOINTS_ERR ||
				in_code == SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);

	js_class = TScriptEngine_Class(self);
	bind = TScriptEngine_GetBind(self);

	obj = JSUserErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if (obj) {
		proto = DOMBind_CreateProtoObj(bind->fClass, self, bind->fSelfWindowPix, SLIM_DOM1_IF_RangeException);
		if (!TDOMObj_IsNil(proto)) {
			TJSObject_SetPrototype(js_class, obj, proto);
		}
		TDOMValue_SetInt(self, &value, in_code);
		TJSObject_PutSS(self, obj, SLIM_T("code"), 4, &value, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(self, obj);
		TJSThread_SetExceptionFlag(self);
		/* In Loom, TJSObject_GCUnlock() is called when the error object is set to Silkworm stack */
	}
}

slim_bool
TScriptEngine_SetNewDOMStringSS(TScriptEngine self, TDOMValue *out_val, slim_char *in_s, slim_int in_len)
{
	TDOMString str;
	str = DOMString_NewSS(in_s, in_len);
	if (str) {
		if (!TDOMValue_SetNewDOMString(self, out_val, str)) {
			SLIM_ASSERT(0); /* ugh!; */
			return slim_false;
		}
		return slim_true;
	} else {
		TScriptEngine_SetMemoryError(self);
		TDOMValue_SetUndefined(out_val);
		return slim_false;
	}
}

slim_bool
TScriptEngine_DupArgv(TScriptEngine self, TDOMArgsContainer *out_dst, TDOMArgs *in_src, slim_int in_ofs)
{
	slim_int i, argc, length;
	TDOMValue v;

	length = TDOMArgs_Length(in_src);
	if (length <= 0) {
		return slim_true;
	}
	argc = length - in_ofs;
	for(i = 0; i < argc; i++) {
		TDOMArgs_GetItem(in_src, in_ofs + i, &v);
		if (TDOMArgsContainer_Append(self, out_dst, &v) == -1) {
			TScriptEngine_SetMemoryError(self);
			return slim_false;
		}
	}
	return slim_true;
}

/* Below functions assume that TJSValue and TDOMValue are same structures. */

void
TDOMArgsContainer_Finalize(TScriptEngineClass *in_engine_class, TDOMArgsContainer *self)
{
	slim_int i, len;
	TDOMValue *vp;
	TLinearArrayVisit visit;

	len = TDOMArgsContainer_BeginVisit(self, 0, &visit);
	for(i = 0; i < len; i++) {
		vp = TDOMArgsContainer_VisitAt(self, i, &visit);
		if (TDOMValue_NeedGCLock(vp))
			TJSCell_GCUnlock(in_engine_class, TDOMValue_GetCell(vp));
		TDOMValue_Delete(vp);
	}
	TDOMArgsContainer_EndVisit(self, &visit);
	TLinearArray_Finalize(&self->fBase);
}

slim_int
TDOMArgsContainer_Append(TScriptEngine in_engine, TDOMArgsContainer *self, TDOMValue *in_value)
{
	slim_int i;
	TDOMValue value;

	TDOMValue_Use(in_value, &value);
	TDOMValue_LocalMark(&value);
	if (TDOMValue_NeedGCLock(&value)) {
		if (!TJSCell_GCLock(TScriptEngine_Class(in_engine), TDOMValue_GetCell(&value))) {
			TDOMValue_Delete(&value);
			return -1;
		}
	}
	i = TLinearArray_Append3(&self->fBase, &value);
	if (i >= 0) {
	} else {
		if (TDOMValue_IsObj(&value))
			TJSObject_GCUnlock(TScriptEngine_Class(in_engine), TDOMValue_GetObj(&value));
		TDOMValue_Delete(&value);
	}
	return i;
}

/* TDOMObj_DOMObj */
static void
jsbFThread_PushSecurityException(jsbFThread *in_js)
{
	TDOMObj obj;
	TJSClass *classe;
	TScriptEngine engine;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData((jsbFThread*)in_js);
	classe = TJSThread_JSClass(engine);
	obj = JSUserErrorObject_New(engine, TJSThread_ContextObject(engine), JS_OBJ_GCLOCK);
	if (obj) {
		TJSObject_PutSS_SS(engine, obj, SLIM_T("name"), 4, SLIM_T("Error"), 5, JS_A_NORMAL);
		TJSObject_PutSS_SS(engine, obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
						   22, JS_A_NORMAL);
		jsFState_SwitchToStackModeForException(in_js);
		jsFState_PushObject(in_js, (jsFCellObject*)obj);
		TJSObject_GCUnlock(classe, obj);
	}
}

jsFValue
jsFOwnPropertyRef__GetSecurityException(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	jsbFThread_PushSecurityException(in_js);
	return jsFValue_ValueOfError();
}

sii_bool
jsFOwnPropertyRef__PutSecurityException(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
	jsbFThread_PushSecurityException(in_js);
	return sii_false;
}

sii_bool
jsFOwnPropertyRef__DeleteSecurityException(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	jsbFThread_PushSecurityException(in_js);
	return sii_false;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TDOMObj_DOMObj_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__GetUndefined,
    jsFOwnPropertyRef__ObjectAdd,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TDOMObj_DOMObj_gPropRefVTable_SOPViolation = {
	jsFOwnPropertyRef__GetSecurityException,
	jsFOwnPropertyRef__PutSecurityException,
	jsFOwnPropertyRef__DeleteSecurityException,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_AttrGetProc[] = {
	jsbFBindObject_DOMAttrCommon_GetPrepareFrameData,
	jsbFBindObject_DOMAttrCommon_Get
};
SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_AttrPutValueProc[] = {
	jsbFBindObject_DOMAttrCommon_PutPrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMAttrCommon_Put
};
SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_AttrPutNumberProc[] = {
	jsbFBindObject_DOMAttrCommon_PutPrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMAttrCommon_Put
};
SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_AttrPutStringProc[] = {
	jsbFBindObject_DOMAttrCommon_PutPrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMAttrCommon_Put
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_SpecialAttrGetProc[] = {
	jsbFBindObject_DOMSpecialAttr_Get,
	jsbFBindObject_DOMSpecialAttr_GetterReturn
};
SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_SpecialAttrPutProc[] = {
	jsbFBindObject_DOMSpecialAttr_Put,
	jsbFBindObject_DOMSpecialAttr_PutIfNodeDeleted,
	jsbFBindObject_DOMSpecialAttr_SetterReturn
};

static sii_int
DOMUtil_AttrInfoToPropertyFlag(TScriptEngine self, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_iftype, TDOMAttrInfo *in_info, TDOMAttrProc in_proc)
{
	sii_int flag;

	flag = jsFProperty_FLAG_DONTDELETE;
	if (in_info->fType & SLIM_DOM_ATTR_RO) {
		/* only readable */
		flag |= jsFProperty_FLAG_READONLY;
	}
	if (!(flag & jsFProperty_FLAG_READONLY) && in_info->fType & SLIM_DOM_ATTR_MIX) {
		/* mix attribute, call attr proc for checking */
		if (!(*in_proc)(self, in_bind, in_obj, in_iftype, in_info,
					   slim_nil /* check */, slim_false /* put */))
			flag |= jsFProperty_FLAG_READONLY;
	}
	return flag;
}

slim_bool
jsbFObject_SearchGetSetSpecialCase(jsbFObject *self)
{
	slim_bool search = slim_false;
	TDOMObj obj;

	if (jsFCellObject_IsDOMObjX(self)) {
		search = slim_true;
	} else if (jsFCellObject_BelongsToDomPrototypeClass(self)) {
		obj = sii_down_cast(TDOMObj, self);
		search = (iTDOMObj_GetInterface(obj) == SLIM_DOM0_IF_Window);
	}
	return search;
}

static sii_bool
jsbFBindObject_DefineGetterSetterCommon_PreCheck(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TDOMObj this_obj, func_obj;
	slim_bool is_domobj, is_same_document;
	sii_bool ret;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);

	/* do some checks (SameOriginPolicy check, etc), and return sii_false if forbid */
	TScriptEngine_QuickObjectCheck(engine, this_obj, &is_domobj, &is_same_document);
	if (!is_domobj) {
		ret = sii_false;
		goto check_result;
	}
	if (!is_same_document) {
		if (!TScriptEngine_CheckSameOriginPolicy(engine, this_obj, slim_nil, SLIM_DOM_SOP_TYPE_PUT)) {
			TScriptEngine_ThrowSOPSecurityException(engine);
			ret = sii_false;
			goto check_result;
		}
	}
	ret = sii_true;

check_result:
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("PreCheck defineGetter/defineSetter: ret=%s", ret?"true":"false"));
#endif
	return ret;
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_defineGetterProc[] = {
	jsbFBindObject_DefineGetterSetterCommon_PreCheck,
    jsFCellObjectProto_Method_defineGetter_00,
    jsFCellObjectProto_Method_defineGetter_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_defineSetterProc[] = {
	jsbFBindObject_DefineGetterSetterCommon_PreCheck,
    jsFCellObjectProto_Method_defineSetter_00,
    jsFCellObjectProto_Method_defineSetter_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_lookupGetterProc[] = {
	jsbFBindObject_DefineGetterSetterCommon_PreCheck,
    jsFCellObjectProto_Method_lookupGetter_00,
    jsFCellObjectProto_Method_lookupGetter_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMObj_lookupSetterProc[] = {
	jsbFBindObject_DefineGetterSetterCommon_PreCheck,
    jsFCellObjectProto_Method_lookupSetter_00,
    jsFCellObjectProto_Method_lookupSetter_01,
};

static slim_bool
TDOMObj_DOMObj_PropDomAttr(jsFOwnPropertyRef *in_ownpropref)
{
	jsFPropertyRef propref;

	slim_memcpy(&propref.fOwnPropertyRef[0], in_ownpropref, sizeof(jsFOwnPropertyRef));
    propref.v.get = in_ownpropref->v->get;
    propref.v.put = in_ownpropref->v->put;
    propref.v.delete_ = in_ownpropref->v->delete_;
    propref.fPropertyIndexForGet = 0;

	return DOMUtil_PropDomAttr(&propref);
}

static slim_bool
TDOMObj_ProtoObj_PropDomMethod(jsFState *self, jsFOwnPropertyRef *in_ownpropref)
{
	jsFPropertyRef propref;

	slim_memcpy(&propref.fOwnPropertyRef[0], in_ownpropref, sizeof(jsFOwnPropertyRef));
    propref.v.get = in_ownpropref->v->get;
    propref.v.put = in_ownpropref->v->put;
    propref.v.delete_ = in_ownpropref->v->delete_;
    propref.fPropertyIndexForGet = 0;

	return DOMUtil_PropDomMethod(self, &propref);
}

slim_bool
TDOMObj_DOMObj_CheckPropSameOriginPolicy(jsFCellObject *self, jsFState *in_js, jsFPropertyRef_EError *out_ref_err, jsFOwnPropertyRef *out_ownpropref)
{
    TDOMObj o;
    TScriptEngine engine;
	slim_bool permit;

    o = (TDOMObj)self;
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	permit = TScriptEngine_CheckSameOriginPolicy(engine, o, slim_nil, SLIM_DOM_SOP_TYPE_GET);
	if (!permit) {
		out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
		out_ownpropref->v = &TDOMObj_DOMObj_gPropRefVTable_SOPViolation;
		*out_ref_err = jsFPropertyRef_E_FOUND;
	}
	return permit;
}

static slim_bool
TDOMObj_ProtoObj_CheckMethodSameOriginPolicy(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef_EError *out_ref_err, jsFOwnPropertyRef *out_ownpropref)
{
    TDOMObj o;
    sii_int iftype;
    TScriptEngine engine;
    TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
    TDOMMethodInfo *method_info;
    TDOMMethodProcInfo *method_proc_info;
	jsbFString *propname;
	slim_bool permit;

    o = (TDOMObj)self;
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
    engine_class = TScriptEngine_Class(engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
    iftype = iTDOMObj_GetInterface(o);

	if (!jsFValue_IsString(in_propname)) {
		in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
		if (jsFValue_Failed(in_propname)) {
			*out_ref_err = jsFPropertyRef_E_FATAL;
			return slim_false;
		}
	}
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
			*out_ref_err = jsFPropertyRef_E_FATAL;
			return slim_false;
        }
    }

	method_info = DOMBind_FindMethodInfo(bind_class, iftype, propname, &method_proc_info);
	SLIM_ASSERT(method_info);
	permit = TScriptEngine_CheckSameOriginPolicy(engine, o, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD);
	if (!permit) {
		out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
		out_ownpropref->v = &TDOMObj_DOMObj_gPropRefVTable_SOPViolation;
		*out_ref_err = jsFPropertyRef_E_FOUND;
	}
	return permit;
}

static slim_bool
TDOMObj_DOMObj_GetOwnDomSpecialPropRefK2(TDOMObj self, jsFState *in_js, TScriptEngine in_engine, jsbFString *in_propname,
	jsFPropertyRef_EError *out_ref_err, jsFOwnPropertyRef *out_ownpropref)
{
	slim_bool processed;

	processed = slim_false;
    if (DOMUtil_CheckExistenceGetSpecialCase(in_engine, self, in_propname)) {
		if (!jsbFObject_AddNativeProgressivePropertyFX(iTJSObject_CellObject(self), sii_reint_cast(jsbFThread *, in_js), in_propname, TDOMObj_DOMObj_SpecialAttrGetProc, TDOMObj_DOMObj_SpecialAttrPutProc, jsFProperty_FLAG_DONTENUM, (sii_opaque)in_propname)) {
			*out_ref_err = jsFPropertyRef_E_FATAL;
		} else {
			*out_ref_err = jsFCellObject_GetOwnRefK(iTJSObject_CellObject(self), in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
		}
		processed = slim_true;
	}

	return processed;
}

static jsFPropertyRef_EError
TDOMObj_DOMObj__GetOwnDomPropRefK2(jsFCellObject *self, jsFState *in_js, jsFValue in_prop, jsbFString *in_propname /* FixedString */, jsFOwnPropertyRef *out_ownpropref)
{
    TDOMObj o;
    sii_int iftype;
    TDOMBind *bind;
    TScriptEngine engine;
    TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMAttrInfo *attr_info;
	TDOMAttrProc attr_proc;
	SII_ROM jsFNativeFunctionProc *native_attr_put_proc;
	jsFOwnPropertyRef_vtbl *attr_vtbl;
    slim_bool done_special;
	sii_int flag;
	jsFPropertyRef_EError ret;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	slim_int char_set, out_len;
	slim_char *s;
#endif

    o = (TDOMObj)self;
    bind = iTDOMObj_GetBind(o);
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
    engine_class = TScriptEngine_Class(engine);
	if (bind == slim_nil || iTDOMObj_GetBindPix(o) == slim_pix_nil) {
		/*
		 * ugh!; this case means the bind was deleted even if its associated object remains. ex. accessing other pane's DOM object.
		 * (null clear is indicated in rev.34177, https://hqwkdev03.access.co.jp:8001/svn/pdpjcom/nf3core-loom/trunk/source ).
		 * Currently, to keep backward compatibility with NF35, disable any access to such obsolete objects.
		 * updating (or re-constructing ?) 'self' to the time's actual status will satisfy script execution (for the compatibility with the other browsers).
		 */
		goto not_found;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
    iftype = iTDOMObj_GetInterface(o);
    done_special = slim_false;

#ifdef SLIM_CONFIG_USE_HBBTV
	/* [AU|2011-05-17] Comparison is faster than executing function, hence new order of if's. */
	if ((iftype == SLIM_DOM1_IF_HTMLDocument) ||
		(iftype == SLIM_DOM1_IF_HTMLFormElement)) {
		if (jsbFObject_SearchGetSetSpecialCase(self)) {
			/* SPECIAL CASE */
			/* in this case, user defined property is given priority over DOM attribute */
			if (TDOMObj_DOMObj_GetOwnDomSpecialPropRefK2(o, in_js, engine, in_propname, &ret, out_ownpropref))
				goto get_result;
			done_special = slim_true;
		}
	}
#else /* SLIM_CONFIG_USE_HBBTV */
    if (jsbFObject_SearchGetSetSpecialCase(self)) {
	    if ((iftype == SLIM_DOM1_IF_HTMLDocument) ||
		    (iftype == SLIM_DOM1_IF_HTMLFormElement)) {
		    /* SPECIAL CASE */
		    /* in this case, user defined property is given priority over DOM attribute */
			if (TDOMObj_DOMObj_GetOwnDomSpecialPropRefK2(o, in_js, engine, in_propname, &ret, out_ownpropref))
				goto get_result;
		    done_special = slim_true;
	    }
    }
#endif /* SLIM_CONFIG_USE_HBBTV */

	/* find DOM attr binding */
    attr_info = DOMBind_FindAttrInfo(bind_class, iftype, in_propname, SLIM_DOM_ATTR_ALL, &attr_proc, &attr_vtbl);
	if (attr_info != slim_nil) {
		flag = DOMUtil_AttrInfoToPropertyFlag(engine, bind, o, iftype, attr_info, attr_proc);
		if (attr_vtbl) {
			out_ownpropref->uKey.String = in_propname; /* Ugh!: */
            out_ownpropref->fPropertyFlag = flag;
            out_ownpropref->v = attr_vtbl;
            ret = jsFPropertyRef_E_FOUND;
			goto get_result;
		}
		if (attr_info->fType & SLIM_DOM_ATTR_TONUMBER) {
			native_attr_put_proc = TDOMObj_DOMObj_AttrPutNumberProc;
		} else if (attr_info->fType & SLIM_DOM_ATTR_TOSTRING) {
			native_attr_put_proc = TDOMObj_DOMObj_AttrPutStringProc;
		} else {
			native_attr_put_proc = TDOMObj_DOMObj_AttrPutValueProc;
		}
		if (!jsbFObject_AddNativeProgressivePropertyFX(self, sii_reint_cast(jsbFThread *, in_js), in_propname, TDOMObj_DOMObj_AttrGetProc, native_attr_put_proc, flag, (sii_opaque)attr_info)) {
			ret = jsFPropertyRef_E_FATAL;
			goto get_result;
		}
		ret = jsFCellObject_GetOwnRefK(self, in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
		goto get_result;
	}

    if (jsbFObject_SearchGetSetSpecialCase(self)) {
        /* SPECIAL CASE */
        if (!done_special) {
			if (TDOMObj_DOMObj_GetOwnDomSpecialPropRefK2(o, in_js, engine, in_propname, &ret, out_ownpropref))
				goto get_result;
        }
		/*
		 * TODO: [loom] We should reimplement DirectConnect routine on this location.
		 */
    }

not_found:
    out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
    out_ownpropref->v = &TDOMObj_DOMObj_gPropRefVTable_NotFound;
    ret = jsFPropertyRef_E_NOTFOUND;
	TDOMObj_DOMObj_CheckPropSameOriginPolicy(self, in_js, &ret, out_ownpropref);

get_result:
#ifdef SLIM_CONFIG_LOOM_DEBUG
	char_set = DOMUtil_GetArchCharSet(engine_class);
	s = DOMUtil_NewArchCharSetSSFromUTF16FS(in_propname, DOMUtil_ConvertCharSetToSII(char_set), &out_len);
	if(s != slim_nil) {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("GetOwnRef attr: %s, ret=%s", s, ret==jsFPropertyRef_E_FATAL? "fatal":ret==jsFPropertyRef_E_NOTFOUND?"not found":"found"));
#endif
		DOMUtil_DeleteArchCharSetSS(s);
	} else {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("GetOwnRef attr: ret=%s", ret==jsFPropertyRef_E_FATAL? "fatal":ret==jsFPropertyRef_E_NOTFOUND?"not found":"found"));
#endif
	}
#endif

	return ret;
}

static jsFPropertyRef_EError
TDOMObj_DOMObj__GetOwnDomPropRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	return TDOMObj_DOMObj__GetOwnDomPropRefK2(self, in_js, in_propname, jsFValue_GetString(in_propname), out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_DOMObj__GetOwnDomPropRef2(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFString *propname;

    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
	return TDOMObj_DOMObj__GetOwnDomPropRefK2(self, in_js, in_propname, propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_DOMObj__GetOwnDomPropRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
	return TDOMObj_DOMObj__GetOwnDomPropRef2(self, in_js, in_propname, out_ownpropref);
}

jsFPropertyRef_EError
TDOMObj_DOMObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

    error = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		if ((error == jsFPropertyRef_E_FOUND) && (!TDOMObj_DOMObj_PropDomAttr(out_ownpropref))) {
			TDOMObj_DOMObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
		}
        return error;
    }

    return TDOMObj_DOMObj__GetOwnDomPropRef(self, in_js, in_propname, out_ownpropref);
}

jsFPropertyRef_EError
TDOMObj_DOMObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

    error = jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		if ((error == jsFPropertyRef_E_FOUND) && (!TDOMObj_DOMObj_PropDomAttr(out_ownpropref))) {
			TDOMObj_DOMObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
		}
        return error;
    }

    return TDOMObj_DOMObj__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref);
}

jsFCellObject *
TDOMObj_DOMObj__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

slim_bool
TDOMObj_DOMObj_CheckEnumSameOriginPolicy(jsFCellObject *self, jsFState *in_js)
{
    TDOMObj o;
    TScriptEngine engine;

    o = (TDOMObj)self;
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	return TScriptEngine_CheckSameOriginPolicy(engine, o, slim_nil, SLIM_DOM_SOP_TYPE_GET);
}

sii_bool
TDOMObj_DOMObj__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	TDOMObj o;
	slim_int iftype, module, ifnum, i, mask;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	TDOMAttrInfo* a_info;
	TDOMModuleEntry *entry;
	sii_uc_split_ss ss;
	jsbFString *id;

	if (in_keys_prototype) {
		return slim_true;
	}
    o = sii_down_cast(TDOMObj, self);
	if (!iTDOMObj_CheckGetBind(o)) {
		return slim_true;
	}
	if (!TDOMObj_DOMObj_CheckEnumSameOriginPolicy(self, in_js))
		return sii_true;
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	bind = iTDOMObj_GetBind(o);
    engine_class = TDOMBind_ScriptEngineClass(bind);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, o);
	module = DOMIF_GetModuleNum(iftype);
	ifnum = DOMIF_GetInterfaceNum(iftype);
	SLIM_ASSERT(bind_class->fModules.fModules > module);
	entry = &bind_class->fModules.fEntry[module];
	i = 0;
	if (TScriptEngine_CheckSupportESMP(engine))
		mask = SLIM_FLAG_NONE; /* enumerate all properties */
	else
		mask = SLIM_DOM_ATTR_DONTENUM;
	for (;;) {
		a_info = (*entry->fAttrFind)(entry, slim_nil, i, slim_nil, slim_nil, &ss);
		if (a_info == slim_nil) {
			/* no more properties */
			break;
		}
		if ((*entry->fCheckIF)(a_info->fFlags, ifnum)) {
			id = jsFState_NewCellFixedStringSS(in_js, ss.s, ss.chars);
			if (!id)
				return sii_false;
			if (!jsFStringSet_AppendWithCheck(inout_property_nameset, in_js, id, !(a_info->fType & mask)))
				return sii_false;
		}
		i++;
	}
	jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
	return JSObject__EnumeratePropertyName(self, in_js, inout_property_nameset, slim_false);
}

SII_ROM jsFObjectClass TDOMObj_DOMObj_gClass = {
    &JSObject_gClass,
    SII_VCNAM_JSID_object,
};

static sii_bool
TDOMObj_DOMObjInitialize(TDOMObj self, jsFState *in_js, TDOMBind *in_bind, slim_int in_iftype,
                         TDOMObj in_prototype)
{
    if (!jsFCellObject_Initialize(iTJSObject_CellObject(self), in_js))
        return sii_false;
    iTDOMObj_SetPrototype(self, in_prototype);
	iTDOMObj_SetClass(self, &in_bind->fClass->fDOMObjClass);
	iTDOMObj_SetInterface(self, in_iftype);
	iTDOMObj_SetBind(self, in_bind);
#ifdef SLIM_CONFIG_USE_HBBTV
	/* 14-Jul-2011 by M. Folgmann */
	/* bugfix for error #0277196 */
	/* initialize HBBTV specific properties */
	TDOMValue_HbbtvSetAllNull(self);
#endif /* SLIM_CONFIG_USE_HBBTV */
    return sii_true;
}

TDOMObj
TScriptEngine_NewDOMObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype)
{
    TDOMObj o;
	TScriptEngineClass *engine_class;
    jsFCellObject_vtbl *vtbl;

    o = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);
    if (!o) {
        return sii_nil;
    }
	vtbl = DOMBind_GetIFClassTable(in_bind->fClass, in_iftype);
    jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &vtbl->b);
    if (!TDOMObj_DOMObjInitialize(o, sii_reint_cast(jsbFThread *, self->fThread), in_bind, in_iftype, in_prototype)) {
		engine_class = TScriptEngine_Class(self);
		TDOMObj_GCUnlock(engine_class, o);
        return sii_nil;
    }
    return o;
}

static sii_bool
TUndetectableDOMObj__BooleanValueOf(jsFValue self)
{
    return sii_false;
}

#define TUndetectableDOMObj__ValueVTable { jsFValue_TYPE_OBJECT, TUndetectableDOMObj__BooleanValueOf, jsFValueObject__PrimitiveToNumber, jsFValueObject__PrimitiveToString, jsFValueObject__ToObject, }

SII_PRIVATE SII_ROM jsFCellObject_vtbl TUndetectableDOMOBJ_DOMObj_gVTable = {
    { TUndetectableDOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
    TDOMObj_DOMObj__GetOwnRef,
    TDOMObj_DOMObj__GetOwnRefK,
    TDOMObj_DOMObj__DefaultValue,
    TDOMObj_DOMObj__Construct,
    TDOMObj_DOMObj__Call,
    TDOMObj_DOMObj__ExecProgress,
    TDOMObj_DOMObj__InitialPrototype,
    TDOMObj_DOMObj__EnumeratePropertyName,
    TDOMObj_DOMObj__HasInstance,
    TDOMObj_DOMObj__GetEqValue,
    &TDOMObj_DOMObj_gClass,
};

void
TDOMObj_SetUndetectable(TDOMObj self)
{
    jsFCell_SetVTable(&iTJSObject_CellObject(self)->b, &TUndetectableDOMOBJ_DOMObj_gVTable.b);
}


/*
 * Caution: The object made by this function isn't collected by GC.
 */
TDOMObj
TScriptEngine_NewHeapDOMObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype)
{
    TDOMObj o;
    jsFCellObject_vtbl *vtbl;

    o = sii_memory_alloc(sizeof(iTDOMObj));
    if (!o) {
        return sii_nil;
    }
	vtbl = DOMBind_GetIFClassTable(in_bind->fClass, in_iftype);
    jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &vtbl->b);
    if (!TDOMObj_DOMObjInitialize(o, sii_reint_cast(jsbFThread *, self->fThread), in_bind, in_iftype, in_prototype)) {
        return sii_nil;
    }
    return o;
}

void
TDOMObj_DeleteHeapDOMObj(TDOMObj self)
{
    if (self)
        sii_memory_free(self);
}

#define TDOMObj_ProtoObj__ValueVTable JSObject__ValueVTable

#define TDOMObj_ProtoObj__Tidy JSObject__Tidy

#define TDOMObj_ProtoObj__CountChildCells JSObject__CountChildCells

#define TDOMObj_ProtoObj__GetNthField JSObject__GetNthField

#define TDOMObj_ProtoObj__DefaultValue JSObject__DefaultValue

#define TDOMObj_ProtoObj__Construct JSObject__Construct

#define TDOMObj_ProtoObj__Call JSObject__Call

#define TDOMObj_ProtoObj__ExecProgress JSObject__ExecProgress

#define TDOMObj_ProtoObj_gPropRefVTable_NotFound TDOMObj_DOMObj_gPropRefVTable_NotFound

#define TDOMObj_ProtoObj_PropDomAttr TDOMObj_DOMObj_PropDomAttr

#define TDOMObj_ProtoObj_GetOwnDomSpecialPropRefK2 TDOMObj_DOMObj_GetOwnDomSpecialPropRefK2

#define TDOMObj_ProtoObj_CheckPropSameOriginPolicy TDOMObj_DOMObj_CheckPropSameOriginPolicy

static jsFCellObject *
TDOMObj_ProtoObj__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

static jsFPropertyRef_EError
TDOMObj_ProtoObj__GetOwnDomPropRefK2(jsFCellObject *self, jsFState *in_js, jsFValue in_prop, jsbFString *in_propname /* FixedString */, jsFOwnPropertyRef *out_ownpropref)
{
    TDOMObj o;
    sii_int iftype;
    TDOMBind *bind;
    TScriptEngine engine;
    TScriptEngineClass *engine_class;
	jsFCellObject *prototype;
	TDOMBindClass *bind_class;
    TDOMMethodInfo *method_info;
    TDOMMethodProcInfo *method_proc_info;
	jsFPropertyRef_EError ret;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	slim_int char_set, out_len;
	slim_char *s;
#endif

	method_info = slim_nil;
    o = (TDOMObj)self;
    bind = iTDOMObj_GetBind(o);
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
    engine_class = TScriptEngine_Class(engine);
	if (bind == slim_nil || iTDOMObj_GetBindPix(o) == slim_pix_nil) {
		/*
		 * ugh!; this case means the bind was deleted even if its associated object remains. ex. accessing other pane's DOM object.
		 * (null clear is indicated in rev.34177, https://hqwkdev03.access.co.jp:8001/svn/pdpjcom/nf3core-loom/trunk/source ).
		 * Currently, to keep backward compatibility with NF35, disable any access to such obsolete objects.
		 * updating (or re-constructing ?) 'self' to the time's actual status will satisfy script execution (for the compatibility with the other browsers).
		 */
		goto not_found;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
    iftype = iTDOMObj_GetInterface(o);

	/* find DOM method binding */
    method_info = DOMBind_FindMethodInfo(bind_class, iftype, in_propname, &method_proc_info);

    if (method_info != slim_nil)  {
		SLIM_ASSERT(method_proc_info != slim_nil);
        if (method_proc_info->fCallProcArray != sii_nil || method_proc_info->fConstructProcArray != sii_nil) { /* Ugh!: [loom] This check should be removed when all table items are filled. */
			prototype = sii_reint_cast(jsFCellObject *, TDOMBind_Context(bind)->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]);
			if (!jsbFObject_AddNativeProgressiveMethodFX(self, sii_reint_cast(jsbFThread *, in_js), in_propname, prototype, method_proc_info->fCallProcArray, method_proc_info->fConstructProcArray, (sii_opaque)method_info)) {
				ret = jsFPropertyRef_E_FATAL;
				goto get_result;
			}
            ret = jsFCellObject_GetOwnRefK(self, in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
			goto get_result;
        } else {
			goto not_found;
        }
    }

not_found:
    out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
    out_ownpropref->v = &TDOMObj_ProtoObj_gPropRefVTable_NotFound;
    ret = jsFPropertyRef_E_NOTFOUND;
	TDOMObj_ProtoObj_CheckPropSameOriginPolicy(self, in_js, &ret, out_ownpropref);

get_result:
#ifdef SLIM_CONFIG_LOOM_DEBUG
	char_set = DOMUtil_GetArchCharSet(engine_class);
	s = DOMUtil_NewArchCharSetSSFromUTF16FS(in_propname, DOMUtil_ConvertCharSetToSII(char_set), &out_len);
	if(s != slim_nil) {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("GetOwnRef method: %s, ret=%s", s, ret==jsFPropertyRef_E_FATAL? "fatal":ret==jsFPropertyRef_E_NOTFOUND?"not found":"found"));
#endif
		DOMUtil_DeleteArchCharSetSS(s);
	} else {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("GetOwnRef method: ret=%s", ret==jsFPropertyRef_E_FATAL? "fatal":ret==jsFPropertyRef_E_NOTFOUND?"not found":"found"));
#endif
	}
#endif

	return ret;
}

#define TDOMObj_ProtoObj__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref) \
	TDOMObj_ProtoObj__GetOwnDomPropRefK2((self), (in_js), (in_propname), jsFValue_GetString(in_propname), (out_ownpropref))

static jsFPropertyRef_EError
TDOMObj_ProtoObj__GetOwnDomPropRef2(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFString *propname;

    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
	return TDOMObj_ProtoObj__GetOwnDomPropRefK2(self, in_js, in_propname, propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ProtoObj__GetOwnDomPropRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
	return TDOMObj_ProtoObj__GetOwnDomPropRef2(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ProtoObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

    error = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		if ((error == jsFPropertyRef_E_FOUND) && (!TDOMObj_ProtoObj_PropDomAttr(out_ownpropref))) {
			if (TDOMObj_ProtoObj_PropDomMethod(in_js, out_ownpropref)) {
				TDOMObj_ProtoObj_CheckMethodSameOriginPolicy(self, in_js, in_propname, &error, out_ownpropref);
			} else {
				TDOMObj_ProtoObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
			}
		}
        return error;
    }

    return TDOMObj_ProtoObj__GetOwnDomPropRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ProtoObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

    error = jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		if ((error == jsFPropertyRef_E_FOUND) && (!TDOMObj_ProtoObj_PropDomAttr(out_ownpropref))) {
			if (TDOMObj_ProtoObj_PropDomMethod(in_js, out_ownpropref)) {
				TDOMObj_ProtoObj_CheckMethodSameOriginPolicy(self, in_js, in_propname, &error, out_ownpropref);
			} else {
				TDOMObj_ProtoObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
			}
		}
        return error;
    }

    return TDOMObj_ProtoObj__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref);
}

#define TDOMObj_ProtoObj_CheckEnumSameOriginPolicy TDOMObj_DOMObj_CheckEnumSameOriginPolicy

static sii_bool
TDOMObj_ProtoObj__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	TDOMObj o;
	slim_int iftype, module, ifnum, i;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	TDOMMethodInfo* m_info;
	TDOMModuleEntry *entry;
	sii_uc_split_ss ss;
	jsbFString *id;

	if (in_keys_prototype) {
		return slim_true;
	}
    o = sii_down_cast(TDOMObj, self);
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	if (iTDOMObj_CheckGetBind(o)) {
		bind = iTDOMObj_GetBind(o);
	} else {
		SLIM_ASSERT(o->fValue.uBase.fType == JS_PRM_USERDATA);
		bind = sii_reint_cast(TDOMBind *, o->fValue.uUserData.fUserData2);
	}
	if (!TDOMObj_ProtoObj_CheckEnumSameOriginPolicy(self, in_js))
		return sii_true;
    engine_class = TDOMBind_ScriptEngineClass(bind);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, o);
	module = DOMIF_GetModuleNum(iftype);
	ifnum = DOMIF_GetInterfaceNum(iftype);
	SLIM_ASSERT(bind_class->fModules.fModules > module);
	entry = &bind_class->fModules.fEntry[module];
	i = 0;
	for (;;) {
		m_info = (*entry->fMethodFind)(entry, slim_nil, i, slim_nil, &ss);
		if (m_info == slim_nil) {
			/* no more properties */
			break;
		}
		if (m_info) {
			if ((*entry->fCheckIF)(m_info->fFlags, ifnum)) {
				id = jsFState_NewCellFixedStringSS(in_js, ss.s, ss.chars);
				if (!id)
					return sii_false;
				if (!jsFStringSet_Append(inout_property_nameset, in_js, id))
					return sii_false;
			}
		}
		i++;
	}
	if (TScriptEngine_CheckSupportESMP(engine)) {
		id = jsFState_NewCellFixedStringSS(in_js, LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_version), LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_version));
		if (!id)
			return sii_false;
		if (!jsFStringSet_Append(inout_property_nameset, in_js, id))
			return sii_false;
	}
	jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
	return JSObject__EnumeratePropertyName(self, in_js, inout_property_nameset, slim_false);
}

#define TDOMObj_ProtoObj__HasInstance TDOMObj_DOMObj__HasInstance

#define TDOMObj_ProtoObj__GetEqValue TDOMObj_DOMObj__GetEqValue

SII_ROM jsFObjectClass TDOMObj_ProtoObj_gClass = {
    &JSObject_gClass,
    SII_VCNAM_JSID_prototype,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_ProtoObj_gVTable = {
    { TDOMObj_ProtoObj__ValueVTable, TDOMObj_ProtoObj__Tidy, TDOMObj_ProtoObj__CountChildCells, TDOMObj_ProtoObj__GetNthField, sii_nil, },
    TDOMObj_ProtoObj__GetOwnRef,
    TDOMObj_ProtoObj__GetOwnRefK,
    TDOMObj_ProtoObj__DefaultValue,
    TDOMObj_ProtoObj__Construct,
    TDOMObj_ProtoObj__Call,
    TDOMObj_ProtoObj__ExecProgress,
    TDOMObj_ProtoObj__InitialPrototype,
    TDOMObj_ProtoObj__EnumeratePropertyName,
    TDOMObj_ProtoObj__HasInstance,
    TDOMObj_ProtoObj__GetEqValue,
    &TDOMObj_ProtoObj_gClass,
};

static slim_bool
TDOMObj_ProtoObj_AddConstructor(TDOMObj self, jsFState *in_js, jsbFBindContext *in_bind_context, TDOMBind *in_bind, slim_pix in_window_pix, sii_int in_iftype)
{
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
    jsFValue v;
	TDOMObj constructor_obj;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
    engine_class = TDOMBind_ScriptEngineClass(in_bind);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (!DOMBind_CheckIFConstructor(bind_class, in_iftype)) /* This interface doesn't have interface object */
		return slim_true;
	constructor_obj = DOMBind_CreateClassObj(bind_class, engine, in_window_pix, in_iftype);
	if (TDOMObj_IsNil(constructor_obj))
		return slim_false;
	v = jsFValue_ValueOfObject(iTDOMObj_CellObject(constructor_obj));
	return (slim_bool)jsFCellObject_AddProperty(iTDOMObj_CellObject(self), in_js, jsbFBindContext_NewStringSS(in_bind_context, SII_VCNAM_JSID_constructor, SII_VCLEN_JSID_constructor), jsFProperty_FLAG_DONTENUM, v);
}

static slim_bool
TDOMObj_ProtoObj_AddConstAttributes(TDOMObj self, jsFState *in_js, jsbFBindContext *in_bind_context, sii_int in_iftype)
{
	TDOMConstInfo *info;
	jsbFString *propname;
	slim_int i;

	for (i = 0; i < SLIM_TOKEN_DOMC_TOKENS; i++) {
		info = DOMConstInfo_GetItem(i);
		if (info->fType == sii_reint_cast(slim_int, in_iftype)) {
			propname = jsbFBindContext_NewStringSS(in_bind_context, DOMConstInfo_GetItemName(i), DOMConstInfo_GetItemNameLen(i));
			if (!propname)
				return slim_false;
			if (!jsFCellObject_AddProperty(iTJSObject_CellObject(self), in_js, propname, (jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE), jsFValue_ValueOfNumberInteger(sii_reint_cast(sii_int, info->fValue))))
				return sii_false;
		}
	}

	return slim_true;
}

static sii_bool
TDOMObj_ProtoObj_Initialize(TDOMObj self, jsFState *in_js, jsbFBindContext *in_bind_context, TDOMBind *in_bind, slim_pix in_window_pix, sii_int in_iftype)
{
	jsbFString *propname;

    if (!jsFCellObject_Initialize(iTJSObject_CellObject(self), in_js))
        return sii_false;

	propname = jsbFBindContext_NewStringSS(in_bind_context, SII_VCNAM_JSID___defineGetter__, SII_VCLEN_JSID___defineGetter__);
	if (! propname)
		return sii_false;
	if (!jsbFObject_AddNativeProgressiveMethod(iTJSObject_CellObject(self), in_js, propname, TDOMObj_DOMObj_defineGetterProc, sii_nil))
		return sii_false;
	propname = jsbFBindContext_NewStringSS(in_bind_context, SII_VCNAM_JSID___defineSetter__, SII_VCLEN_JSID___defineSetter__);
	if (! propname)
		return sii_false;
	if (!jsbFObject_AddNativeProgressiveMethod(iTJSObject_CellObject(self), in_js, propname, TDOMObj_DOMObj_defineSetterProc, sii_nil))
		return sii_false;
	propname = jsbFBindContext_NewStringSS(in_bind_context, SII_VCNAM_JSID___lookupGetter__, SII_VCLEN_JSID___lookupGetter__);
	if (! propname)
		return sii_false;
	if (!jsbFObject_AddNativeProgressiveMethod(iTJSObject_CellObject(self), in_js, propname, TDOMObj_DOMObj_lookupGetterProc, sii_nil))
		return sii_false;
	propname = jsbFBindContext_NewStringSS(in_bind_context, SII_VCNAM_JSID___lookupSetter__, SII_VCLEN_JSID___lookupSetter__);
	if (! propname)
		return sii_false;
	if (!jsbFObject_AddNativeProgressiveMethod(iTJSObject_CellObject(self), in_js, propname, TDOMObj_DOMObj_lookupSetterProc, sii_nil))
		return sii_false;
	if (!TDOMObj_ProtoObj_AddConstructor(self, in_js, in_bind_context, in_bind, in_window_pix, in_iftype))
		return sii_false;

	if (!TDOMObj_ProtoObj_AddConstAttributes(self, in_js, in_bind_context, in_iftype))
		return sii_false;

	iTDOMObj_SetClass(self, &in_bind->fClass->fDOMProtoClass);
	iTDOMObj_SetInterface(self, in_iftype);
	iTDOMObj_SetBind(self, in_bind);
    return sii_true;
}

TDOMObj
TScriptEngine_NewProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype)
{
    TDOMObj o;
	TScriptEngineClass *engine_class;
	jsbFBindContext *bind_context;

    o = JSObject_New(self, SLIM_JSGC_GEN_PERMANENT);
    if (!o) {
        return sii_nil;
    }
    jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &TDOMObj_ProtoObj_gVTable.b);
	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(self)->fBindContext);
    if (!TDOMObj_ProtoObj_Initialize(o, sii_reint_cast(jsbFThread *, self->fThread), bind_context, in_bind, in_window_pix, in_iftype)) {
		engine_class = TScriptEngine_Class(self);
		TDOMObj_GCUnlock(engine_class, o);
        return sii_nil;
    }
    return o;
}

#define TDOMObj_WindowProtoObj__ValueVTable TDOMObj_ProtoObj__ValueVTable

#define TDOMObj_WindowProtoObj__Tidy TDOMObj_ProtoObj__Tidy

#define TDOMObj_WindowProtoObj__CountChildCells TDOMObj_ProtoObj__CountChildCells

#define TDOMObj_WindowProtoObj__GetNthField TDOMObj_ProtoObj__GetNthField

#define TDOMObj_WindowProtoObj__DefaultValue TDOMObj_ProtoObj__DefaultValue

#define TDOMObj_WindowProtoObj__Construct TDOMObj_ProtoObj__Construct

#define TDOMObj_WindowProtoObj__Call TDOMObj_ProtoObj__Call

#define TDOMObj_WindowProtoObj__ExecProgress TDOMObj_ProtoObj__ExecProgress

#define TDOMObj_WindowProtoObj_gPropRefVTable_NotFound TDOMObj_ProtoObj_gPropRefVTable_NotFound

#define TDOMObj_WindowProtoObj_AttrGetProc TDOMObj_DOMObj_AttrGetProc

#define TDOMObj_WindowProtoObj_AttrPutValueProc TDOMObj_DOMObj_AttrPutValueProc

#define TDOMObj_WindowProtoObj_AttrPutNumberProc TDOMObj_DOMObj_AttrPutNumberProc

#define TDOMObj_WindowProtoObj_AttrPutStringProc TDOMObj_DOMObj_AttrPutStringProc

#define TDOMObj_WindowProtoObj_PropDomAttr TDOMObj_ProtoObj_PropDomAttr

#define TDOMObj_WindowProtoObj_GetOwnDomSpecialPropRefK2 TDOMObj_DOMObj_GetOwnDomSpecialPropRefK2

#define TDOMObj_WindowProtoObj_CheckPropSameOriginPolicy TDOMObj_ProtoObj_CheckPropSameOriginPolicy

#define TDOMObj_WindowProtoObj__InitialPrototype TDOMObj_ProtoObj__InitialPrototype

#define TDOMObj_WindowProtoObj_PropDomMethod TDOMObj_ProtoObj_PropDomMethod

#define TDOMObj_WindowProtoObj_CheckMethodSameOriginPolicy TDOMObj_ProtoObj_CheckMethodSameOriginPolicy

static jsFPropertyRef_EError
TDOMObj_WindowProtoObj__GetOwnDomPropRefK2(jsFCellObject *self, jsFState *in_js, jsFValue in_prop, jsbFString *in_propname /* FixedString */, jsFOwnPropertyRef *out_ownpropref)
{
    TDOMObj o;
    sii_int iftype;
    TDOMBind *bind;
    TScriptEngine engine;
    TScriptEngineClass *engine_class;
	jsFCellObject *prototype;
	TDOMBindClass *bind_class;
	TDOMAttrInfo *attr_info;
	TDOMAttrProc attr_proc;
	SII_ROM jsFNativeFunctionProc *native_attr_put_proc;
	jsFOwnPropertyRef_vtbl *attr_vtbl;
    TDOMMethodInfo *method_info;
    TDOMMethodProcInfo *method_proc_info;
    slim_bool done_special;
	sii_int flag;
	jsFPropertyRef_EError ret;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	slim_int char_set, out_len;
	slim_char *s;
#endif

	method_info = slim_nil;
    o = (TDOMObj)self;
    bind = iTDOMObj_GetBind(o);
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
    engine_class = TScriptEngine_Class(engine);
	if (bind == slim_nil || iTDOMObj_GetBindPix(o) == slim_pix_nil) {
		/*
		 * ugh!; this case means the bind was deleted even if its associated object remains. ex. accessing other pane's DOM object.
		 * (null clear is indicated in rev.34177, https://hqwkdev03.access.co.jp:8001/svn/pdpjcom/nf3core-loom/trunk/source ).
		 * Currently, to keep backward compatibility with NF35, disable any access to such obsolete objects.
		 * updating (or re-constructing ?) 'self' to the time's actual status will satisfy script execution (for the compatibility with the other browsers).
		 */
		goto not_found;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
    iftype = iTDOMObj_GetInterface(o);
    done_special = slim_false;

    if (jsbFObject_SearchGetSetSpecialCase(self)) {
	    if ((iftype == SLIM_DOM1_IF_HTMLDocument) ||
		    (iftype == SLIM_DOM1_IF_HTMLFormElement)) {
		    /* SPECIAL CASE */
		    /* in this case, user defined property is given priority over DOM attribute */
			if (TDOMObj_WindowProtoObj_GetOwnDomSpecialPropRefK2(o, in_js, engine, in_propname, &ret, out_ownpropref))
				goto get_result;
		    done_special = slim_true;
	    }
    }

	/* find DOM attr binding */
    attr_info = DOMBind_FindAttrInfo(bind_class, iftype, in_propname, SLIM_DOM_ATTR_ALL, &attr_proc, &attr_vtbl);
	if (attr_info != slim_nil) {
		flag = DOMUtil_AttrInfoToPropertyFlag(engine, bind, o, iftype, attr_info, attr_proc);
		if (attr_vtbl) {
			out_ownpropref->uKey.String = in_propname; /* Ugh!: */
            out_ownpropref->fPropertyFlag = flag;
            out_ownpropref->v = attr_vtbl;
            ret = jsFPropertyRef_E_FOUND;
			goto get_result;
		}
		if (attr_info->fType & SLIM_DOM_ATTR_TONUMBER) {
			native_attr_put_proc = TDOMObj_WindowProtoObj_AttrPutNumberProc;
		} else if (attr_info->fType & SLIM_DOM_ATTR_TOSTRING) {
			native_attr_put_proc = TDOMObj_WindowProtoObj_AttrPutStringProc;
		} else {
			native_attr_put_proc = TDOMObj_WindowProtoObj_AttrPutValueProc;
		}
		if (!jsbFObject_AddNativeProgressivePropertyFX(self, sii_reint_cast(jsbFThread *, in_js), in_propname, TDOMObj_WindowProtoObj_AttrGetProc, native_attr_put_proc, flag, (sii_opaque)attr_info)) {
			ret = jsFPropertyRef_E_FATAL;
			goto get_result;
		}
		ret = jsFCellObject_GetOwnRefK(self, in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
		goto get_result;
	}

    method_info = DOMBind_FindMethodInfo(bind_class, iftype, in_propname, &method_proc_info);

    if (method_info != slim_nil)  {
		SLIM_ASSERT(method_proc_info != slim_nil);
        if (method_proc_info->fCallProcArray != sii_nil || method_proc_info->fConstructProcArray != sii_nil) { /* Ugh!: [loom] This check should be removed when all table items are filled. */			
			prototype = sii_reint_cast(jsFCellObject *, TDOMBind_Context(bind)->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]);
			if (!jsbFObject_AddNativeProgressiveMethodFX(self, sii_reint_cast(jsbFThread *, in_js), in_propname, prototype, method_proc_info->fCallProcArray, method_proc_info->fConstructProcArray, (sii_opaque)method_info)) {
				ret = jsFPropertyRef_E_FATAL;
				goto get_result;
			}
            ret = jsFCellObject_GetOwnRefK(self, in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
			goto get_result;
        } else {
			goto not_found;
        }
    }

    if (jsbFObject_SearchGetSetSpecialCase(self)) {
        /* SPECIAL CASE */
        if (!done_special) {
			if (TDOMObj_WindowProtoObj_GetOwnDomSpecialPropRefK2(o, in_js, engine, in_propname, &ret, out_ownpropref))
				goto get_result;
        }
		/*
		 * TODO: [loom] We should reimplement DirectConnect routine on this location.
		 */
    }

not_found:
    out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
    out_ownpropref->v = &TDOMObj_WindowProtoObj_gPropRefVTable_NotFound;
    ret = jsFPropertyRef_E_NOTFOUND;
	TDOMObj_WindowProtoObj_CheckPropSameOriginPolicy(self, in_js, &ret, out_ownpropref);

get_result:
#ifdef SLIM_CONFIG_LOOM_DEBUG
	char_set = DOMUtil_GetArchCharSet(engine_class);
	s = DOMUtil_NewArchCharSetSSFromUTF16FS(in_propname, DOMUtil_ConvertCharSetToSII(char_set), &out_len);
	if(s != slim_nil) {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("GetOwnRef %s: %s, ret=%s", method_info!=slim_nil?"method":"attr", s, ret==jsFPropertyRef_E_FATAL? "fatal":ret==jsFPropertyRef_E_NOTFOUND?"not found":"found"));
#endif
		DOMUtil_DeleteArchCharSetSS(s);
	} else {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("GetOwnRef %s: ret=%s",  method_info!=slim_nil?"method":"attr", ret==jsFPropertyRef_E_FATAL? "fatal":ret==jsFPropertyRef_E_NOTFOUND?"not found":"found"));
#endif
	}
#endif

	return ret;
}

#define TDOMObj_WindowProtoObj__GetOwnDomPropRefK(self, in_js, n_propname, out_ownpropref) \
	TDOMObj_WindowProtoObj__GetOwnDomPropRefK2((self), (in_js), (in_propname), jsFValue_GetString(in_propname), (out_ownpropref))

static jsFPropertyRef_EError
TDOMObj_WindowProtoObj__GetOwnDomPropRef2(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFString *propname;

    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
	return TDOMObj_WindowProtoObj__GetOwnDomPropRefK2(self, in_js, in_propname, propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_WindowProtoObj__GetOwnDomPropRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
	return TDOMObj_WindowProtoObj__GetOwnDomPropRef2(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_WindowProtoObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

    error = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		if ((error == jsFPropertyRef_E_FOUND) && (!TDOMObj_WindowProtoObj_PropDomAttr(out_ownpropref))) {
			if (TDOMObj_WindowProtoObj_PropDomMethod(in_js, out_ownpropref)) {
				TDOMObj_WindowProtoObj_CheckMethodSameOriginPolicy(self, in_js, in_propname, &error, out_ownpropref);
			} else {
				TDOMObj_WindowProtoObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
			}
		}
        return error;
    }

    return TDOMObj_WindowProtoObj__GetOwnDomPropRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_WindowProtoObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

    error = jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		if ((error == jsFPropertyRef_E_FOUND) && (!TDOMObj_WindowProtoObj_PropDomAttr(out_ownpropref))) {
			if (TDOMObj_WindowProtoObj_PropDomMethod(in_js, out_ownpropref)) {
				TDOMObj_WindowProtoObj_CheckMethodSameOriginPolicy(self, in_js, in_propname, &error, out_ownpropref);
			} else {
				TDOMObj_WindowProtoObj_CheckPropSameOriginPolicy(self, in_js, &error, out_ownpropref);
			}
		}
        return error;
    }

    return TDOMObj_WindowProtoObj__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref);
}

#define TDOMObj_WindowProtoObj_CheckEnumSameOriginPolicy TDOMObj_ProtoObj_CheckEnumSameOriginPolicy

static sii_bool
TDOMObj_WindowProtoObj__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	TDOMObj o;
	slim_int iftype, module, ifnum, i, mask;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	TDOMAttrInfo* a_info;
	TDOMMethodInfo* m_info;
	TDOMModuleEntry *entry;
	sii_uc_split_ss ss;
	jsbFString *id;

    o = sii_down_cast(TDOMObj, self);
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	if (iTDOMObj_CheckGetBind(o)) {
		bind = iTDOMObj_GetBind(o);
	} else {
		SLIM_ASSERT(o->fValue.uBase.fType == JS_PRM_USERDATA);
		bind = sii_reint_cast(TDOMBind *, o->fValue.uUserData.fUserData2);
	}
	if (!TDOMObj_WindowProtoObj_CheckEnumSameOriginPolicy(self, in_js))
		return sii_true;
    engine_class = TDOMBind_ScriptEngineClass(bind);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, o);
	module = DOMIF_GetModuleNum(iftype);
	ifnum = DOMIF_GetInterfaceNum(iftype);
	SLIM_ASSERT(bind_class->fModules.fModules > module);
	entry = &bind_class->fModules.fEntry[module];

	/* enumerate DOM attributes */
	i = 0;
	if (TScriptEngine_CheckSupportESMP(engine))
		mask = SLIM_FLAG_NONE; /* enumerate all properties */
	else
		mask = SLIM_DOM_ATTR_DONTENUM;
	for (;;) {
		a_info = (*entry->fAttrFind)(entry, slim_nil, i, slim_nil, slim_nil, &ss);
		if (a_info == slim_nil) {
			/* no more properties */
			break;
		}
		if ((*entry->fCheckIF)(a_info->fFlags, ifnum)) {
			id = jsFState_NewCellFixedStringSS(in_js, ss.s, ss.chars);
			if (!id)
				return sii_false;
			if (!jsFStringSet_AppendWithCheck(inout_property_nameset, in_js, id, !(a_info->fType & mask)))
				return sii_false;
		}
		i++;
	}

	/* enumerate DOM methods */
	i = 0;
	for (;;) {
		m_info = (*entry->fMethodFind)(entry, slim_nil, i, slim_nil, &ss);
		if (m_info == slim_nil) {
			/* no more properties */
			break;
		}
		if (m_info) {
			if ((*entry->fCheckIF)(m_info->fFlags, ifnum)) {
				id = jsFState_NewCellFixedStringSS(in_js, ss.s, ss.chars);
				if (!id)
					return sii_false;
				if (!jsFStringSet_Append(inout_property_nameset, in_js, id))
					return sii_false;
			}
		}
		i++;
	}
	if (TScriptEngine_CheckSupportESMP(engine)) {
		id = jsFState_NewCellFixedStringSS(in_js, LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_version), LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_version));
		if (!id)
			return sii_false;
		if (!jsFStringSet_Append(inout_property_nameset, in_js, id))
			return sii_false;
	}
	jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
	return JSObject__EnumeratePropertyName(self, in_js, inout_property_nameset, slim_false);
}

#define TDOMObj_WindowProtoObj__HasInstance TDOMObj_ProtoObj__HasInstance

#define TDOMObj_WindowProtoObj__GetEqValue TDOMObj_ProtoObj__GetEqValue

SII_ROM jsFObjectClass TDOMObj_WindowProtoObj_gClass = {
    &TDOMObj_ProtoObj_gClass,
    SII_VCNAM_JSID_prototype,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_WindowProtoObj_gVTable = {
    { TDOMObj_WindowProtoObj__ValueVTable, TDOMObj_WindowProtoObj__Tidy, TDOMObj_WindowProtoObj__CountChildCells, TDOMObj_WindowProtoObj__GetNthField, sii_nil, },
    TDOMObj_WindowProtoObj__GetOwnRef,
    TDOMObj_WindowProtoObj__GetOwnRefK,
    TDOMObj_WindowProtoObj__DefaultValue,
    TDOMObj_WindowProtoObj__Construct,
    TDOMObj_WindowProtoObj__Call,
    TDOMObj_WindowProtoObj__ExecProgress,
    TDOMObj_WindowProtoObj__InitialPrototype,
    TDOMObj_WindowProtoObj__EnumeratePropertyName,
    TDOMObj_WindowProtoObj__HasInstance,
    TDOMObj_WindowProtoObj__GetEqValue,
    &TDOMObj_WindowProtoObj_gClass,
};

#define TDOMObj_WindowProtoObj_Initialize TDOMObj_ProtoObj_Initialize

TDOMObj
TScriptEngine_NewWindowProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype)
{
    TDOMObj o;
	TScriptEngineClass *engine_class;
	jsbFBindContext *bind_context;

    o = JSObject_New(self, SLIM_JSGC_GEN_PERMANENT);
    if (!o) {
        return sii_nil;
    }
    jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &TDOMObj_WindowProtoObj_gVTable.b);
	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(self)->fBindContext);
    if (!TDOMObj_WindowProtoObj_Initialize(o, sii_reint_cast(jsbFThread *, self->fThread), bind_context, in_bind, in_window_pix, in_iftype)) {
		engine_class = TScriptEngine_Class(self);
		TDOMObj_GCUnlock(engine_class, o);
        return sii_nil;
    }
    return o;
}

#define TDOMObj_ClassObj__ValueVTable JSObject__ValueVTable

#define TDOMObj_ClassObj__Tidy JSObject__Tidy

#define TDOMObj_ClassObj__CountChildCells JSObject__CountChildCells

#define TDOMObj_ClassObj__GetNthField JSObject__GetNthField

#define TDOMObj_ClassObj__DefaultValue JSObject__DefaultValue

#define TDOMObj_ClassObj__Construct JSObject__Construct

#define TDOMObj_ClassObj__Call JSObject__Call

#define TDOMObj_ClassObj__ExecProgress JSObject__ExecProgress

#define TDOMObj_ClassObj__EnumeratePropertyName JSObject__EnumeratePropertyName

#define TDOMObj_ClassObj__HasInstance jsFCellFunction__HasInstance /* NOTE: Not a mistake: we use jsFCellFunction__HasInstance intentionally. */

#define TDOMObj_ClassObj__GetEqValue JSObject__GetEqValue

static jsFCellObject *
TDOMObj_ClassObj__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

static jsFValue
jsFOwnPropertyRef__ClassDomAttrGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
    TDOMObj o;
    jsbFString *key_string;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
    TDOMValue v;
    slim_int iftype;
	slim_pix window_pix;
	TDOMObj prototype_obj;

    o = sii_reint_cast(TDOMObj, in_query_target);
	key_string = self->uKey.String;
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
    bind = iTDOMObj_GetBind(o);
    engine_class = TDOMBind_ScriptEngineClass(bind);

    if (jsbFString_EqualSS(key_string, SII_VCNAM_JSID_prototype, SII_VCLEN_JSID_prototype)) {
		iftype = TDOMObj_GetInterface(engine_class, o);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, o);
		prototype_obj = DOMBind_CreateProtoObj(bind_class, engine, window_pix, iftype);
		if (TDOMObj_IsNil(prototype_obj))
			return jsFValue_ValueOfError();
        TDOMValue_SetObj(&v, engine_class, prototype_obj);
        return v;
	}

	return self->uHolder.Value;
}


SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TDOMObj_ClassObj_gPropRefVTable_Attr = {
    jsFOwnPropertyRef__ClassDomAttrGet,
    jsFOwnPropertyRef__ObjectAdd,
    jsFOwnPropertyRef__DeleteNone,
};

#define TDOMObj_ClassObj_gPropRefVTable_NotFound TDOMObj_DOMObj_gPropRefVTable_NotFound

#define TDOMObj_ClassObj_CheckSameOriginPolicy TDOMObj_DOMObj_CheckPropSameOriginPolicy

static jsFPropertyRef_EError
TDOMObj_ClassObj__GetOwnDomPropRefK2(jsFCellObject *self, jsFState *in_js, jsFValue in_prop, jsbFString *in_propname /* FixedString */, jsFOwnPropertyRef *out_ownpropref)
{
    slim_int value, ret;

    if (jsbFString_EqualSS(in_propname, SII_VCNAM_JSID_prototype, SII_VCLEN_JSID_prototype)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE;
        out_ownpropref->v = &TDOMObj_ClassObj_gPropRefVTable_Attr;
        return jsFPropertyRef_E_FOUND;
    }

	ret = DOMBind_ClassGetConst((TScriptEngine)jsbFThread_PeekUserData(in_js), self, in_propname, &value);
    if (ret == SLIM_E_OK) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE;
        out_ownpropref->v = &TDOMObj_ClassObj_gPropRefVTable_Attr;
		out_ownpropref->uHolder.Value = jsFValue_ValueOfNumberInteger(value);
        return jsFPropertyRef_E_FOUND;
    } else if (ret == SLIM_E_NOMEM) {
		return jsFPropertyRef_E_FATAL;
	}

	SLIM_ASSERT(ret == SLIM_E_NOTFOUND);
    out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
    out_ownpropref->v = &TDOMObj_ClassObj_gPropRefVTable_NotFound;
    return jsFPropertyRef_E_NOTFOUND;
}

static jsFPropertyRef_EError
TDOMObj_ClassObj__GetOwnDomPropRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	return TDOMObj_ClassObj__GetOwnDomPropRefK2(self, in_js, in_propname, jsFValue_GetString(in_propname), out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ClassObj__GetOwnDomPropRef2(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFString *propname;

    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
	return TDOMObj_ClassObj__GetOwnDomPropRefK2(self, in_js, in_propname, propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ClassObj__GetOwnDomPropRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
	return TDOMObj_ClassObj__GetOwnDomPropRef2(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ClassObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

	if (!TDOMObj_ClassObj_CheckSameOriginPolicy(self, in_js, &error, out_ownpropref))
		return error;

    error = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
        return error;
    }

    return TDOMObj_ClassObj__GetOwnDomPropRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ClassObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

	if (!TDOMObj_ClassObj_CheckSameOriginPolicy(self, in_js, &error, out_ownpropref))
		return error;

    error = jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
        return error;
    }

    return TDOMObj_ClassObj__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref);
}

SII_ROM jsFObjectClass TDOMObj_ClassObj_gClass = {
    &JSObject_gClass,
    LOOM_VCNAM_DOMGLUEID_class,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_ClassObj_gVTable = {
    { TDOMObj_ClassObj__ValueVTable, TDOMObj_ClassObj__Tidy, TDOMObj_ClassObj__CountChildCells, TDOMObj_ClassObj__GetNthField, sii_nil, },
    TDOMObj_ClassObj__GetOwnRef,
    TDOMObj_ClassObj__GetOwnRefK,
    TDOMObj_ClassObj__DefaultValue,
    TDOMObj_ClassObj__Construct,
    TDOMObj_ClassObj__Call,
    TDOMObj_ClassObj__ExecProgress,
    TDOMObj_ClassObj__InitialPrototype,
    TDOMObj_ClassObj__EnumeratePropertyName,
    TDOMObj_ClassObj__HasInstance,
    TDOMObj_ClassObj__GetEqValue,
    &TDOMObj_ClassObj_gClass,
};

static sii_bool
TDOMObj_ClassObj_Initialize(TDOMObj self, jsFState *in_js, TDOMBind *in_bind, slim_int in_iftype)
{
    if (!jsFCellObject_Initialize(iTJSObject_CellObject(self), in_js))
        return sii_false;
	iTDOMObj_SetClass(self, &in_bind->fClass->fDOMClassClass);
	iTDOMObj_SetInterface(self, in_iftype);
	iTDOMObj_SetBind(self, in_bind);
    return sii_true;
}

TDOMObj
TScriptEngine_NewClassObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype)
{
    TDOMObj o;
	TScriptEngineClass *engine_class;

    o = JSObject_New(self, SLIM_JSGC_GEN_PERMANENT);
    if (!o) {
        return sii_nil;
    }
	engine_class = TScriptEngine_Class(self);
    jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &TDOMObj_ClassObj_gVTable.b);
    if (!TDOMObj_ClassObj_Initialize(o, sii_reint_cast(jsbFThread *, self->fThread), in_bind, in_iftype)) {
		TDOMObj_GCUnlock(engine_class, o);
        return sii_nil;
    }
    return o;
}

#define TDOMObj_ExceptionProtoObj__ValueVTable JSObject__ValueVTable

#define TDOMObj_ExceptionProtoObj__Tidy JSObject__Tidy

#define TDOMObj_ExceptionProtoObj__CountChildCells JSObject__CountChildCells

#define TDOMObj_ExceptionProtoObj__GetNthField JSObject__GetNthField

#define TDOMObj_ExceptionProtoObj_gPropRefVTable_NotFound TDOMObj_DOMObj_gPropRefVTable_NotFound

#define TDOMObj_ExceptionProtoObj_CheckSameOriginPolicy TDOMObj_DOMObj_CheckPropSameOriginPolicy

#define TDOMObj_ExceptionProtoObj__GetOwnRef jsFCellObject__GetOwnRef

#define TDOMObj_ExceptionProtoObj__GetOwnRefK jsFCellObject__GetOwnRefK

#define TDOMObj_ExceptionProtoObj__DefaultValue JSObject__DefaultValue

#define TDOMObj_ExceptionProtoObj__Construct JSObject__Construct

#define TDOMObj_ExceptionProtoObj__Call JSObject__Call

#define TDOMObj_ExceptionProtoObj__ExecProgress JSObject__ExecProgress

#define TDOMObj_ExceptionProtoObj__EnumeratePropertyName JSObject__EnumeratePropertyName

#define TDOMObj_ExceptionProtoObj__HasInstance JSObject__HasInstance

#define TDOMObj_ExceptionProtoObj__GetEqValue JSObject__GetEqValue

#define TDOMObj_ExceptionProtoObj_AddConstructor TDOMObj_ProtoObj_AddConstructor

#define TDOMObj_ExceptionProtoObj_AddConstAttributes TDOMObj_ProtoObj_AddConstAttributes

static jsFCellObject *
TDOMObj_ExceptionProtoObj__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
	SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
	return jsFState_HostStock(in_js)->fErrorProto;
}

SII_ROM jsFObjectClass TDOMObj_ExceptionProtoObj_gClass = {
	&JSObject_gClass,
    SII_VCNAM_JSID_prototype,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_ExceptionProtoObj_gVTable = {
	{ TDOMObj_ExceptionProtoObj__ValueVTable, TDOMObj_ExceptionProtoObj__Tidy, TDOMObj_ExceptionProtoObj__CountChildCells, TDOMObj_ExceptionProtoObj__GetNthField, sii_nil, },
	TDOMObj_ExceptionProtoObj__GetOwnRef,
	TDOMObj_ExceptionProtoObj__GetOwnRefK,
	TDOMObj_ExceptionProtoObj__DefaultValue,
	TDOMObj_ExceptionProtoObj__Construct,
	TDOMObj_ExceptionProtoObj__Call,
	TDOMObj_ExceptionProtoObj__ExecProgress,
	TDOMObj_ExceptionProtoObj__InitialPrototype,
	TDOMObj_ExceptionProtoObj__EnumeratePropertyName,
	TDOMObj_ExceptionProtoObj__HasInstance,
	TDOMObj_ExceptionProtoObj__GetEqValue,
	&TDOMObj_ExceptionProtoObj_gClass,
};

static sii_bool
TDOMObj_ExceptionProtoObj_Initialize(TDOMObj self, TScriptEngine in_engine, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype)
{
	jsFState *js_state;
	jsbFBindContext *bind_context;

	js_state = sii_reint_cast(jsbFThread *, in_engine->fThread);
	bind_context = sii_reint_cast(jsbFBindContext *, TScriptEngine_Class(in_engine)->fBindContext);

	if (!jsFCellObject_Initialize(iTJSObject_CellObject(self), js_state))
		return sii_false;
	if (!TDOMObj_ExceptionProtoObj_AddConstructor(self, js_state, bind_context, in_bind, in_window_pix, in_iftype))
		return sii_false;
	if (!TDOMObj_ExceptionProtoObj_AddConstAttributes(self, js_state, bind_context, in_iftype))
		return sii_false;
	iTDOMObj_SetClass(self, &in_bind->fClass->fDOMProtoClass);
	iTDOMObj_SetInterface(self, in_iftype);
	iTDOMObj_SetBind(self, in_bind);

	return sii_true;
}

TDOMObj
TScriptEngine_NewExceptionProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype)
{
	TDOMObj o;
	TScriptEngineClass *engine_class;

	o = JSObject_New(self, SLIM_JSGC_GEN_PERMANENT);
	if (!o) {
		return sii_nil;
	}
	engine_class = TScriptEngine_Class(self);
	jsFCell_SetVTable(&iTJSObject_CellObject(o)->b, &TDOMObj_ExceptionProtoObj_gVTable.b);
	if (!TDOMObj_ExceptionProtoObj_Initialize(o, self, in_bind, in_window_pix, in_iftype)) {
		TDOMObj_GCUnlock(engine_class, o);
		return sii_nil;
	}
	return o;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


