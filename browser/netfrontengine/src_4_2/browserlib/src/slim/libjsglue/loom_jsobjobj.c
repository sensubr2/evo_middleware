/*
	loom_jsobjobj.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

/* TJSDelayCCodeObject */
slim_bool
JSDelayCCodeObject_New(TJSThread in_thrd, TJSObject in_owner_obj, jsbFString *in_id, TJSDelayCCodeObject *in_delay_obj, jsFValue *out_v)
{
	TJSDelayCCodeObject *delay_obj = (TJSDelayCCodeObject*)in_delay_obj;
	TJSObject obj;
    jsbFThread *jsb_thrd = sii_reint_cast(jsbFThread *, in_thrd->fThread);
	TJSDelayCCodeObjectContext *context;
	TJSObject context_object;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_DELAYCCODEOBJECT);
	SLIM_ASSERT(in_owner_obj->u.CellObjectObjectF.fDelayedFuncItemHandle);
	context = (TJSDelayCCodeObjectContext *)slim_handle_locate(in_owner_obj->u.CellObjectObjectF.fDelayedFuncItemHandle);
	context_object = context->fContextObject;
	slim_handle_unlocate(in_owner_obj->u.CellObjectObjectF.fDelayedFuncItemHandle);
	obj = JSCCodeObject_New(in_thrd, context_object, JS_OBJ_PERMANENT, slim_nil, slim_nil, &delay_obj->fCCodeInfo, slim_nil);
	if (!obj) {
		SLIM_FROM_POP();
		return slim_false;
	}
    *out_v = jsFValue_ValueOfObject(&obj->u.CellObject);
	if (!jsFCellObject_AddPropertyObject(iTJSObject_CellObject(in_owner_obj), jsb_thrd, in_id, jsFProperty_FLAG_DONTENUM, &obj->u.CellObject)) {
		SLIM_FROM_POP();
		TJSObject_GCUnlock(in_thrd->fClass, obj);
        *out_v = jsFValue_ValueOfVoid(); /* Ugh!: [loom] value of void is not a valid return value! */
		return slim_false;
	}
	SLIM_FROM_POP();
	TJSObject_GCUnlock(in_thrd->fClass, obj);
	return slim_true;
}

/* TJSGlobalObject */
void
TJSGlobalObject_eval(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_argv)
{
	SLIM_ASSERT(0);
}

/* TJSObjectObject */
static jsFPropertyRef_EError
JSObject_ObjectObject_FindDelayedPropItem(jsbFString *in_propname /* FixedString */, TJSDelayCCodeObject *in_list, TJSDelayCCodeObject **out_item)
{
    sii_wchar *name;
    sii_int name_len, i;
    TJSDelayCCodeObject *item;

    name = jsFCellString_GetBuffer(in_propname);
    name_len = jsFCellString_Length(in_propname); SII_ASSERT(name_len > 0);

    /* TODO: need some optimization like jsFPropertyTable_Find */
    item = &in_list[0];
    for (; item->fName; item++) {
        if (item->fLen != name_len) {
            continue;
        }
        i = 0;
        while (i < name_len && name[i] == item->fName[i]) {
            i++;
        }
        if (i == name_len) {
            *out_item = item;
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFPropertyRef_E_NOTFOUND;
}


static jsFPropertyRef_EError
JSObjectObject__GetOwnDomPropRefK2(jsFCellObject *self, jsFState *in_js, jsFValue in_prop, jsbFString *in_propname /* FixedString */, jsFOwnPropertyRef *out_ownpropref)
{
    TJSObject o;
	TJSThread thread;
	TJSDelayCCodeObjectContext *context;
	TJSDelayCCodeObject *func_list, *found_func;
	jsFPropertyRef_EError search_error;
	jsFValue delayed_func_value;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREFK);
    o = (TJSObject)self;
	thread = (TJSThread)jsbFThread_PeekUserData(in_js);

	SLIM_ASSERT(o->u.CellObjectObjectF.fDelayedFuncItemHandle);
	context = (TJSDelayCCodeObjectContext *)slim_handle_locate(o->u.CellObjectObjectF.fDelayedFuncItemHandle);
	func_list = context->fDelayedFuncItem;
	slim_handle_unlocate(o->u.CellObjectObjectF.fDelayedFuncItemHandle);

	if (func_list) {
		search_error = JSObject_ObjectObject_FindDelayedPropItem(in_propname, func_list, &found_func);
		if (search_error == jsFPropertyRef_E_FOUND) {
			if (!((found_func->fDelayNewProc)(thread, o, in_propname, found_func, &delayed_func_value))) {
				SLIM_FROM_POP();
				return jsFPropertyRef_E_FATAL;
			}
			search_error = jsFCellObject_GetOwnRefK(self, in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
		}
	} else {
		search_error = jsFPropertyRef_E_NOTFOUND;
	}

	SLIM_FROM_POP();
	return search_error;
}

static jsFPropertyRef_EError
JSObjectObject__GetOwnDomPropRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	return JSObjectObject__GetOwnDomPropRefK2(self, in_js, in_propname, jsFValue_GetString(in_propname), out_ownpropref);
}

static jsFPropertyRef_EError
JSObjectObject__GetOwnDomPropRef2(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFString *propname;
	jsFPropertyRef_EError ret;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREF);
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
			SLIM_FROM_POP();
            return jsFPropertyRef_E_FATAL;
        }
    }
	ret = JSObjectObject__GetOwnDomPropRefK2(self, in_js, in_propname, propname, out_ownpropref);
	SLIM_FROM_POP();
	return ret;
}

static jsFPropertyRef_EError
JSObjectObject__GetOwnDomPropRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFPropertyRef_EError ret;
	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREF);
    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
		if (jsFValue_Failed(in_propname)) {
			SLIM_FROM_POP();
            return jsFPropertyRef_E_FATAL;
		}
    }
	ret = JSObjectObject__GetOwnDomPropRef2(self, in_js, in_propname, out_ownpropref);
	SLIM_FROM_POP();
	return ret;
}

jsFPropertyRef_EError
JSObjectObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ_GETOWNREF);
    error = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		SLIM_FROM_POP();
        return error;
    }

	error =  JSObjectObject__GetOwnDomPropRef(self, in_js, in_propname, out_ownpropref);
	SLIM_FROM_POP();
	return error;
}

jsFPropertyRef_EError
JSObjectObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError error;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ_GETOWNREFK);
    error = jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
    if (error != jsFPropertyRef_E_NOTFOUND) {
		SLIM_FROM_POP();
        return error;
    }

	error = JSObjectObject__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref);
	SLIM_FROM_POP();
	return error;
}

jsFCellObject *
JSObjectObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

sii_bool
JSObjectObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
    TJSObject o;
	TJSDelayCCodeObjectContext *context;
	TJSDelayCCodeObject *func_list;
    TJSDelayCCodeObject *item;
	jsbFString *id;

    o = (TJSObject)self;
	SLIM_ASSERT(o->u.CellObjectObjectF.fDelayedFuncItemHandle);
	context = (TJSDelayCCodeObjectContext *)slim_handle_locate(o->u.CellObjectObjectF.fDelayedFuncItemHandle);
	func_list = context->fDelayedFuncItem;
	slim_handle_unlocate(o->u.CellObjectObjectF.fDelayedFuncItemHandle);

	if (func_list) {
		item = &func_list[0];
		for (; item->fName; item++) {
			id = jsFState_NewCellFixedStringSS(in_js, item->fName, item->fLen);
			if (!id)
				return sii_false;
			if (!jsFStringSet_AppendWithCheck(inout_property_nameset, in_js, id, !(item->fAttr & JS_A_DONTENUM)))
				return sii_false;
		}
	}

	jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
	return JSObject__EnumeratePropertyName(self, in_js, inout_property_nameset, slim_false);
}

SII_ROM jsFObjectClass JSObjectObject_gClass = {
    &JSObject_gClass,
    SII_VCNAM_JSID_Object,
};

SII_ROM jsFCellObject_vtbl JSObjectObject_gVTable = {
    { JSObjectObject__ValueVTable, JSObjectObject__Tidy, JSObjectObject__CountChildCells, JSObjectObject__GetNthField, sii_nil, },
    JSObjectObject__GetOwnRef,
    JSObjectObject__GetOwnRefK,
    JSObjectObject__DefaultValue,
    JSObjectObject__Construct,
    JSObjectObject__Call,
    JSObjectObject__ExecProgress,
    JSObjectObject__InitialPrototype,
    JSObjectObject__EnumeratePropertyName,
    JSObjectObject__HasInstance,
    JSObjectObject__GetEqValue,
    &JSObjectObject_gClass,
};

slim_bool
JSObjectObject_Initialize(TJSObject self, jsFState *in_js, TJSClass *in_class, TJSObject in_context_object)
{
	slim_handle context_handle;
	TJSDelayCCodeObjectContext *context;
    if (!jsFCellObject_Initialize(iTJSObject_CellObject(self), in_js))
        return slim_false;
	iTJSObject_CellObject(self)->fPrototype = iTJSObject_CellObject(TJSContextObject_ObjectPrototype(in_class, in_context_object));
	context_handle = slim_handle_alloc(sizeof(TJSDelayCCodeObjectContext));
	if (context_handle == slim_nil)
		return slim_false;
	TJSObject_SetClass(in_class, self, &in_class->fJSObjectObjectClass);
	context = (TJSDelayCCodeObjectContext *)slim_handle_locate(context_handle);
	context->fContextObject = in_context_object;
	context->fDelayedFuncItem = slim_nil;
	slim_handle_unlocate(context_handle);
	self->u.CellObjectObjectF.fDelayedFuncItemHandle = context_handle;
    return slim_true;
}

TJSObject
JSObjectObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
    TJSObject o;
	TJSClass *cls;
	
	/* TODO: in_state */

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ);
	cls = TJSThread_JSClass(in_thrd);
	o = JSObject_New(in_thrd, in_state);
    if (!o) {
		SLIM_FROM_POP();
        return slim_nil;
    }
    jsFCell_SetVTable(&o->u.CellObject.b, &JSObjectObject_gVTable.b);
	if (!JSObjectObject_Initialize(o, sii_reint_cast(jsbFThread *, in_thrd->fThread), cls, in_context_object)) {
		TJSObject_GCUnlock(cls, o);
		SLIM_FROM_POP();
		return slim_nil;
	}
	SLIM_FROM_POP();
    return o;
}

slim_int
TJSObjectObject_DefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object)
{
	jsbFBindContext *bind_context;
	jsbFString *prop_string;
    jsFCellGetterSetter *cgs;
	jsFCellObject *obj;
    jsFState *js_state;
	sii_wchar *name;
	slim_int name_len;
	sii_int charset;

	SLIM_ASSERT(in_getter_object || in_setter_object);

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ_DEFINEGETTERSETTER);
	charset = TJSThread_SIICharSet(in_thread);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(TFixedString_Lock(in_prop), TFixedString_Length(in_prop), charset, &name_len);
	TFixedString_Unlock(in_prop);
	if (!name) {
		SLIM_FROM_POP();
		return SLIM_E_NOMEM;
	}

	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thread)->fBindContext);
	prop_string = jsbFBindContext_NewStringSS(bind_context, name, name_len);
	if (!prop_string) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return SLIM_E_NOMEM;
	}

    js_state = sii_reint_cast(jsFState *, in_thread->fThread);
    cgs = jsFState_NewCellGetterSetter(js_state);
    if (!cgs) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return SLIM_E_NOMEM;
	}

	if (in_getter_object) {
		obj = sii_reint_cast(jsFCellObject *, in_getter_object);
		if (jsFCellObject_ImplementsCall(obj)) 
			cgs->fGetter = sii_down_cast(jsFCellFunction *, obj);
	}
	if (in_setter_object) {
		obj = sii_reint_cast(jsFCellObject *, in_setter_object);
		if (jsFCellObject_ImplementsCall(obj)) 
			cgs->fSetter = sii_down_cast(jsFCellFunction *, obj);
	}

    if (!jsFCellObject_AddProperty(sii_reint_cast(jsFCellObject *, self), js_state, prop_string, jsFProperty_FLAG_GETTERSETTER, jsFValue_ValueOfGetterSetter(cgs))) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return SLIM_E_NOMEM;
	}
	jsFCellObject_InvalidateLayoutInfo(sii_reint_cast(jsFCellObject *, self), jsFState_GlobalState(js_state));

	JSUtil_DeleteUTF16SS(name);
	SLIM_FROM_POP();
	return SLIM_E_OK;
}

void
TJSObjectObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
	iTJSObject *iobj;

	iobj = TJSObject_Locate(in_class, in_obj);
	SLIM_ASSERT(iobj->u.CellObjectObjectF.fDelayedFuncItemHandle);
	slim_handle_free(iobj->u.CellObjectObjectF.fDelayedFuncItemHandle);
	TJSObject_Unlocate(in_class, in_obj);
}

sii_bool
jsFOwnPropertyRef__PutNone(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
	return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl JSDormantObject_gPropRefVTable_Doramnt = {
    jsFOwnPropertyRef__GetUndefined,
    jsFOwnPropertyRef__PutNone,
    jsFOwnPropertyRef__DeleteNone,
};

static sii_bool
JSDormantObject__BooleanValueOf(jsFValue self)
{
    return sii_false;
}

#define JSDormantObject__ValueVTable { jsFValue_TYPE_OBJECT, JSDormantObject__BooleanValueOf, jsFValueObject__PrimitiveToNumber, jsFValueObject__PrimitiveToString, jsFValueObject__ToObject, }

#define JSDormantObject__Tidy JSObject__Tidy

#define JSDormantObject__CountChildCells JSObject__CountChildCells

#define JSDormantObject__GetNthField JSObject__GetNthField

#define JSDormantObject__DefaultValue JSObject__DefaultValue

#define JSDormantObject__Construct JSObject__Construct

#define JSDormantObject__Call JSObject__Call

#define JSDormantObject__ExecProgress JSObject__ExecProgress

#define JSDormantObject__InitialPrototype jsFCellObject__InitialPrototype /* CAUTION:[loom] This function will not be called. */

static sii_bool
JSDormantObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	return sii_true;
}

SII_ROM jsFObjectClass JSDormantObject_gClass = {
    &JSObject_gClass,
    SII_VCNAM_JSID_Object,
};

#define JSDormantObject__HasInstance JSObject__HasInstance

#define JSDormantObject__GetEqValue JSObject__GetEqValue

static jsFPropertyRef_EError
JSDormantObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
	out_ownpropref->v = &JSDormantObject_gPropRefVTable_Doramnt;
	return jsFPropertyRef_E_NOTFOUND;
}

#define JSDormantObject__GetOwnRefK JSDormantObject__GetOwnRef

SII_ROM jsFCellObject_vtbl JSDormantObject_gVTable = {
    { JSDormantObject__ValueVTable, JSDormantObject__Tidy, JSDormantObject__CountChildCells, JSDormantObject__GetNthField, sii_nil, },
    JSDormantObject__GetOwnRef,
    JSDormantObject__GetOwnRefK,
    JSDormantObject__DefaultValue,
    JSDormantObject__Construct,
    JSDormantObject__Call,
    JSDormantObject__ExecProgress,
    JSDormantObject__InitialPrototype,
    JSDormantObject__EnumeratePropertyName,
    JSDormantObject__HasInstance,
    JSDormantObject__GetEqValue,
    &JSDormantObject_gClass,
};

void
TJSObject_ResetClass(TJSClass *in_class, TJSObject self, slim_bool in_finalize)
{
	/* NOTE: object tidy will called from JS GC */
	js_method_finalize code;

	if (in_finalize) {
		/* Free a user data's resource. */
		code = TJSObject_Class(in_class, self)->fFinalize;
		if (code)
			(*code)(in_class, self);
	}
	TJSObject_SetPrototype(in_class, self, slim_nil);
	TJSObject_SetClass(in_class, self, &in_class->fJSDormantObjectClass);
	if (jsFCellObject_BelongsToJSObjectClass(iTJSObject_CellObject(self))) {
	    jsFCell_SetVTable(&iTJSObject_CellObject(self)->b, &JSDormantObject_gVTable.b);
	}
}

#endif /* end SLIM_CONFIG_LOOM */
