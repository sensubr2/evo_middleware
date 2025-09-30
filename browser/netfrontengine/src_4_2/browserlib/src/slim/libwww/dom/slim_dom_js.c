/*
	slim_dom_js.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifndef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

/* DOM JavaScript Binding */
slim_bool
TDOMArgs_ToNumber(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_n, slim_int *out_n)
{
	TJSValue value;
	if (!TJSRegArray_ToNumber(in_engine, in_argv, in_n, &value))
		return slim_false;
	*out_n = TJSValue_ToInt32(&value, TScriptEngine_GetContext(in_engine));
	return slim_true;
}

slim_bool
TDOMArgs_ToDouble(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_n, slim_double *out_n, slim_bool *out_finite)
{
	TJSValue value;
	slim_bool finite;

	if (!TJSRegArray_ToNumber(in_engine, in_argv, in_n, &value)) {
		return slim_false;
	}
	finite = TJSValue_IsFinite(&value);
	*out_n = finite ? TJSValue_ToDouble(&value) : JS_DBL(0);
	if (out_finite) {
		*out_finite = finite;
	}
	return slim_true;
}

TScriptEngine
ScriptEngine_NewFunc(TScriptEngineContext self, TDOMObj in_function, TDOMArgsContainer *in_argv, slim_int in_ofs)
{
	TJSThread thread;
	TJSRegArray *reg;
	slim_int i, len;
	TJSValue *vp;
	TLinearArrayVisit visit;
	
	JSTHREAD_PUSH_USAGE(TJSContext_JSClass(self), SLIM_T("Timer"));
	thread = JSThread_New(self);
	JSTHREAD_POP_USAGE(TJSContext_JSClass(self));
	if (!thread)
		return slim_nil;
	if (!TJSThread_Begin(thread))
		goto memory_error;

	reg = TJSThread_LockReg(thread);
	len = TDOMArgsContainer_Length(in_argv) - in_ofs;
	if (len > 0) {
		TDOMArgsContainer_BeginVisit(in_argv, in_ofs, &visit);
		for(i = 0; i < len; i++) {
			vp = TDOMArgsContainer_VisitAt(in_argv, in_ofs + i, &visit);
			if (TJSRegArray_Put(thread, reg, vp) == -1) {
				TDOMArgsContainer_EndVisit(in_argv, &visit);
				TJSThread_UnlockReg(thread);
				TJSThread_End(thread);
				goto memory_error;
			}
		}
		TDOMArgsContainer_EndVisit(in_argv, &visit);
	}
	TJSRegArray_SetArgc(reg, len);
	TJSThread_UnlockReg(thread);
	
	if (!TJSThread_InvokeCall(thread, TJSContext_GObj(self), in_function)) {
		TJSThread_End(thread);
		goto memory_error;
	}

	return thread;
memory_error:
	TJSThread_ThrowError(thread);
	TJSThread_Delete(thread);
	return slim_nil;
}

TScriptEngine
ScriptEngine_NewScript(TScriptEngineContext self, TDOMString in_script)
{
	TJSThread thread = slim_nil;
	slim_char *script_str;
	slim_int script_len;
	TJSScope scope;
	TJSObject gobj;
	
	script_str = TDOMString_Lock(in_script);
	script_len = TDOMString_Length(in_script);
	gobj = TJSContext_GObj(self);
	scope = JSScope_New(gobj, slim_nil);
	if (scope) {
		JSTHREAD_PUSH_USAGE(TJSContext_JSClass(self), SLIM_T("Timer"));
		thread = JSThread_NewSS(self, script_str, script_len, 1,
			JS_CODETYPE_FUNCTIONDECLARATION, SLIM_FLAG_NONE, scope);
		JSTHREAD_POP_USAGE(TJSContext_JSClass(self));
		TJSScope_Delete(scope);
	}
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
	if (!(classe->fFlag & JSCLASS_FLAG_REQUEST_GC) && classe->fGCDelayPeriod >= 0) {
		classe->fFlag |= JSCLASS_FLAG_REQUEST_GC;
		classe->fRequestGCTime = slimGetTickCount() + classe->fGCDelayPeriod;
	}
}

TDOMObj
TScriptEngine_NewDOMObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype)
{
	TDOMObj obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);
    obj = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);
	if (obj) {
		iTDOMObj *iobj;
		iobj = TDOMObj_Locate(classe, obj);
		iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMObjClass);
		iTDOMObj_SetPrototype(iobj, in_prototype);
		iTDOMObj_SetInterface(iobj, in_iftype);
		iTDOMObj_SetBind(iobj, in_bind);
		TDOMObj_Unlocate(classe, obj);
    }
	return obj;
}

TDOMObj
TScriptEngine_NewNobindingObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype)
{
	TDOMObj obj;
	iTDOMObj *iobj;
	TJSClass *classe = TJSThread_JSClass(self);

	obj = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);
	if (obj) {
		iobj = TDOMObj_Locate(classe, obj);
		iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMNobindingClass);
		iTDOMObj_SetPrototype(iobj, in_prototype);
		iTDOMObj_SetInterface(iobj, in_iftype);
		iTDOMObj_SetBind(iobj, in_bind);
		iTDOMObj_SetWindowPix(iobj, in_bind->fSelfWindowPix);
		TDOMObj_Unlocate(classe, obj);
	}
	return obj;
}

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

TDOMObj
TScriptEngine_NewClassObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype)
{
	TDOMObj obj;
	iTDOMObj *iobj;
	TJSObject object_prototype;
	TJSContext context;
	TJSClass *classe = TJSThread_JSClass(self);

	context = TDOMBind_Context(in_bind);
	object_prototype = TJSContext_Prototype(context, JS_CONTEXT_OBJECT_PROTOTYPE);
    obj = JSObject_New(self, SLIM_JSGC_GEN_PERMANENT);
	if (obj) {
		iobj = TDOMObj_Locate(classe, obj);
		iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMClassClass);
		iTDOMObj_SetPrototype(iobj, object_prototype);
		iTDOMObj_SetInterface(iobj, in_iftype);
		iTDOMObj_SetBind(iobj, in_bind);
		TDOMObj_Unlocate(classe, obj);
    }
	return obj;
}

TDOMObj
TScriptEngine_NewProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype)
{
	TDOMObj obj;
	iTDOMObj *iobj;
	TJSObject object_prototype;
	TJSContext context;
	TJSClass *classe = TJSThread_JSClass(self);

	context = TDOMBind_Context(in_bind);
	object_prototype = TJSContext_Prototype(context, JS_CONTEXT_OBJECT_PROTOTYPE);
    obj = JSObject_New(self, SLIM_JSGC_GEN_PERMANENT);
	if (obj) {
		iobj = TDOMObj_Locate(classe, obj);
		iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMProtoClass);
		iTDOMObj_SetPrototype(iobj, object_prototype);
		iTDOMObj_SetInterface(iobj, in_iftype);
		iTDOMObj_SetBind(iobj, in_bind);
		TDOMObj_Unlocate(classe, obj);
    }
	return obj;
}

TDOMObj
TScriptEngine_NewBoxObject(TScriptEngine in_engine, TDOMBind *in_bind, slim_int in_x, slim_int in_y, slim_int in_screen_x, slim_int in_screen_y, slim_int in_width, slim_int in_height)
{
	TDOMObj box_obj, context_object;
	TDOMValue value;

	context_object = TDOMBind_ContextObject(in_bind);
	box_obj = JSObjectObject_New(in_engine, context_object, SLIM_JSGC_GEN_TEMPORARY);
	if (!box_obj)
		return box_obj;

	TDOMValue_SetInt(&value, in_x);
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("x"), 1, &value, JS_A_READONLY))
		goto error;
	TDOMValue_SetInt(&value, in_y);
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("y"), 1, &value, JS_A_READONLY))
		goto error;
	TDOMValue_SetInt(&value, in_screen_x);
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("screenX"), 7, &value, JS_A_READONLY))
		goto error;
	TDOMValue_SetInt(&value, in_screen_y);
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("screenY"), 7, &value, JS_A_READONLY))
		goto error;
	TDOMValue_SetInt(&value, in_width);
	if (!TJSObject_InvokePutXSS(in_engine, box_obj, SLIM_T("width"), 5, &value, JS_A_READONLY))
		goto error;
	TDOMValue_SetInt(&value, in_height);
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
	TJSClass *classe;
	slim_char *name_s, *msg_s;
	slim_int name_len, msg_len;
	TJSValue value;
	
	classe = TJSThread_JSClass(self);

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
	default:
		name_s = msg_s = slim_nil;
		name_len = msg_len = 0;
		break;
	}

	obj = JSUserErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if (obj) {
		TJSValue_SetInt(&value, in_code);
		TJSObject_PutSS(self, obj, SLIM_T("code"), 4, &value, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("name"), 4, name_s, name_len, JS_A_NORMAL);
		TJSObject_PutSS_SS(self, obj, SLIM_T("message"), 7, msg_s, msg_len, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(self, obj);
		TJSObject_GCUnlock(classe, obj);
	}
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

slim_bool
TScriptEngine_SetNewDOMStringSS(TScriptEngine self, TDOMValue *out_val, slim_char *in_s, slim_int in_len)
{
	TDOMString str;
	str = DOMString_NewSS(in_s, in_len);
	if (str) {
		TDOMValue_SetNewDOMString(out_val, str);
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
	TJSValue *vp;
	TJSRegArrayVisit visit;

	length = TJSRegArray_BeginVisit(in_src, in_ofs, &visit);
	if (length <= 0) {
		return slim_true;
	}
	argc = length - in_ofs;
	for(i = 0; i < argc; i++) {
		vp = TJSRegArray_VisitAt(in_src, in_ofs + i, &visit);
		if (TDOMArgsContainer_Append(out_dst, vp) == -1) {
			TJSRegArray_EndVisit(in_src, &visit);
			TScriptEngine_SetMemoryError(self);
			return slim_false;
		}
	}
	TJSRegArray_EndVisit(in_src, &visit);
	return slim_true;
}

/* Below functions assume that TJSValue and TDOMValue are same structures. */

void
TDOMArgsContainer_Finalize(TDOMArgsContainer *self)
{
	slim_int i, len;
	TJSValue *vp;
	TLinearArrayVisit visit;

	len = TDOMArgsContainer_BeginVisit(self, 0, &visit);
	for(i = 0; i < len; i++) {
		vp = TDOMArgsContainer_VisitAt(self, i, &visit);
		if (TJSValue_IsObj(vp))
			TJSObject_GCUnlock(TJSValue_ObjClass(vp), TJSValue_Obj(vp));
		TJSValue_Delete(vp);
	}
	TDOMArgsContainer_EndVisit(self, &visit);
	TLinearArray_Finalize(&self->fBase);
}

slim_int
TDOMArgsContainer_Append(TDOMArgsContainer *self, TDOMValue *in_value)
{
	slim_int i;
	TJSValue value;

	TJSValue_Use(in_value, &value);
	i = TLinearArray_Append3(&self->fBase, &value);
	if (i >= 0) {
		if (TJSValue_IsObj(&value)) {
			TJSObject_GCLock(TJSValue_ObjClass(&value), TJSValue_Obj(&value));
		}
	} else {
		TJSValue_Delete(&value);
	}
	return i;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* !SLIM_CONFIG_LOOM */


