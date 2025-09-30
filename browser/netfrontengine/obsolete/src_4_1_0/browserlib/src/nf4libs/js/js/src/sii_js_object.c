/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>


/*                   */
/* jsFOwnPropertyRef */
/*                   */

jsFValue
jsFOwnPropertyRef__GetUndefined(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    return jsFValue_ValueOfUndefined();
}

sii_bool
jsFOwnPropertyRef__DeleteNone(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    /* 8.6.2.5 [[Delete]] (P) */

    return sii_true;
}

jsFValue
jsFOwnPropertyRef__ObjectGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_ASSERT(jsFValue_IsGetterSetter(self->uHolder.Property->fPropValue) || jsFValue_IsValidJSValue(self->uHolder.Property->fPropValue));
    return self->uHolder.Property->fPropValue;
}

sii_bool
jsFOwnPropertyRef__ObjectPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(jsFValue_IsGetterSetter(in_value) || jsFValue_IsValidJSValue(in_value));
    jsFValue_LocalMark(in_value);
    self->uHolder.Property->fPropValue = in_value;
    return sii_true;
}

sii_bool
jsFOwnPropertyRef__ObjectAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(jsFValue_IsGetterSetter(in_value) || jsFValue_IsValidJSValue(in_value));
    jsFValue_LocalMark(in_value);
    SII_ASSERT(jsFCellString_IsFixedString(self->uKey.String)); /* FixedString never be adapted for LocalGC. */
    return jsFCellObject_AddProperty(self->fPropertyOwner, in_js, self->uKey.String, in_flag, in_value);
}

sii_bool
jsFOwnPropertyRef__ObjectDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_ASSERT(self->fPropertyIndex >= 0);
    jsFCellObject_InvalidateLayoutInfo(self->fPropertyOwner);
    jsFCellObject_DeleteProperty(self->fPropertyOwner, self->fPropertyIndex);
    return sii_true;
}

/* Javascript 1.5 __proto__ */
jsFValue
jsFOwnPropertyRef__ObjectProtoGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFValue v;

    if (self->fPropertyOwner->fPrototype)
        v = jsFValue_ValueOfObject(self->fPropertyOwner->fPrototype);
    else
        v = jsFValue_ValueOfNull();
    return v;
}

sii_bool
jsFOwnPropertyRef__ObjectProtoPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    jsFCellObject *proto, *current, *error;

    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    if (jsFValue_IsPrimitive(in_value)) {
        if (jsFValue_IsNull(in_value))
            self->fPropertyOwner->fPrototype = sii_nil;
        return sii_true;
    }
    SII_ASSERT(jsFValue_IsObject(in_value));
    proto = jsFValue_GetObject(in_value);
    jsFCell_LocalMark(&proto->b); /* write barrier */

    /* cyclic __proto__ value check */
    current = proto;
    while (current) {
        if (current == self->fPropertyOwner) {
            /* throw */
            error = jsFState_NewCellErrorObject(in_js);
            if (!error)
                return sii_false;
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
        current = current->fPrototype;
    }

    self->fPropertyOwner->fPrototype = proto;
    return sii_true;
}


/*                */
/* jsFPropertyRef */
/*                */

#ifdef SII_CONFIG_DEBUG

jsFValue
jsFPropertyRef_Get(jsFPropertyRef *self, jsFState *in_js)
{
    return jsFPropertyRef_Get_(self, in_js);
}

sii_bool
jsFPropertyRef_Put(jsFPropertyRef *self, jsFState *in_js, jsFValue in_value)
{
    return jsFPropertyRef_Put_(self, in_js, in_value);
}

sii_bool
jsFPropertyRef_PutF(jsFPropertyRef *self, jsFState *in_js, jsFValue in_value, sii_int in_flag)
{
    return jsFPropertyRef_PutF_(self, in_js, in_value, in_flag);
}

sii_bool
jsFPropertyRef_Delete(jsFPropertyRef *self, jsFState *in_js)
{
    return jsFPropertyRef_Delete_(self, in_js);
}

sii_bool
jsFPropertyRef_IsReadOnly(jsFPropertyRef *self)
{
    return jsFPropertyRef_IsReadOnly_(self);
}

sii_bool
jsFPropertyRef_IsGetterSetter(jsFPropertyRef *self)
{
    return jsFPropertyRef_IsGetterSetter_(self);
}

jsFCellGetterSetter *
jsFPropertyRef_GetGetterSetter(jsFPropertyRef *self)
{
    return jsFPropertyRef_GetGetterSetter_(self);
}

jsFCellFunction *
jsFPropertyRef_GetGetter(jsFPropertyRef *self)
{
    return jsFPropertyRef_GetGetter_(self);
}

jsFCellFunction *
jsFPropertyRef_GetSetter(jsFPropertyRef *self)
{
    return jsFPropertyRef_GetSetter_(self);
}

sii_bool
jsFPropertyRef_IsArrayLength(jsFPropertyRef *self)
{
    return jsFPropertyRef_IsArrayLength_(self);
}

jsFCellObject *
jsFPropertyRef_QueryTargetObject(jsFPropertyRef *self)
{
    return jsFPropertyRef_QueryTargetObject_(self);
}

jsFCellObject *
jsFPropertyRef_DefiningObject(jsFPropertyRef *self)
{
    return jsFPropertyRef_DefiningObject_(self);
}

#endif


/*               */
/* jsFCellObject */
/*               */

sii_bool
jsFValueObject__BooleanValueOf(jsFValue self)
{
    return sii_true;
}

jsFValue
jsFValueObject__ToObject(jsFValue self, jsFState *in_js)
{
    return self;
}

void
jsFCellObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellObject *o;

    o = sii_down_cast(jsFCellObject *, self);
    if (o->fPropertyTable)
        jsFPropertyTable_Free(o->fPropertyTable, in_gs);
}

void
jsFCellObject__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellObject *o;

    if (jsFCell_GetMarkFlag(self))
        return;
    jsFCell_SetMarkFlag(self);
    o = sii_down_cast(jsFCellObject *, self);
    if (o->fPrototype)
        jsFCellObject_Mark(o->fPrototype, in_gs);
    if (o->fPropertyTable)
        jsFPropertyTable_Mark(o->fPropertyTable, in_gs);
}

sii_int
jsFCellObject__CountChildCells(jsFCell *self)
{
    jsFCellObject *o;

    o = sii_down_cast(jsFCellObject *, self);
    return 1 + (o->fPropertyTable ? jsFPropertyTable_CountChildCells(o->fPropertyTable) : 0);
}

jsFCell **
jsFCellObject__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellObject *o;

    o = sii_down_cast(jsFCellObject *, self);
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fPrototype);
    SII_ASSERT(o->fPropertyTable);
    return jsFPropertyTable_GetNthField(o->fPropertyTable, in_n - 1);
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellObject_gPropRefVTable_Found = {
    jsFOwnPropertyRef__ObjectGet,
    jsFOwnPropertyRef__ObjectPut,
    jsFOwnPropertyRef__ObjectDelete,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellObject_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__GetUndefined,
    jsFOwnPropertyRef__ObjectAdd,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellObject_gPropRefVTable_Proto = {
    jsFOwnPropertyRef__ObjectProtoGet,
    jsFOwnPropertyRef__ObjectProtoPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellObject__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFProperty *prop;
    sii_int prop_idx;

    out_ownpropref->fPropertyOwner = self;
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    out_ownpropref->uKey.String = in_propname;
    prop = jsFCellObject_FindProperty(self, in_propname, &prop_idx);
    if (!prop) {
        if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID___proto__)) {
            out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM;
            out_ownpropref->v = &jsFCellObject_gPropRefVTable_Proto;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_FOUND;
        } else {
            out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
            out_ownpropref->v = &jsFCellObject_gPropRefVTable_NotFound;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_NOTFOUND;
        }
    }
    out_ownpropref->v = &jsFCellObject_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

jsFPropertyRef_EError
jsFCellObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
    return jsFCellObject__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

jsFPropertyRef_EError
jsFCellObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    return jsFCellObject__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

sii_bool
jsFCellObject__DefaultValue(jsFCellObject *self, jsFState *in_js)
{
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDefaultValuePrefNumber);
    jsFState_PushObject(in_js, self);
    return jsFState_DoCall(in_js, 0);
}

/* jsFCellObject__Construct -> js.h */

/* jsFCellObject__Call -> js.h */

/* jsFCellObject__ExecProgress -> js.h */

jsFCellObject *
jsFCellObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    return sii_nil;
}

sii_bool
jsFCellObject__EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset)
{
    return sii_true;
}

SII_ROM jsFObjectClass jsFCellObject_gClass = {
    sii_nil,
    SII_VCNAM_JSID_Object,
};

sii_bool
jsFCellObject_Initialize(jsFCellObject *self, jsFState *in_js)
{
    self->fPrototype = jsFCellObject_InitialPrototype(self, in_js);
    self->fLayoutInfo = sii_nil;
    self->fPropertyTable = sii_nil;
    return sii_true;
}

jsFPropertyRef_EError
jsFCellObject_GetRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref)
{
    jsFPropertyRef_EError e;

    e = jsFCellObject_GetOwnRef(self, in_js, in_propname, &out_propref->fOwnPropertyRef[0]);
    if (e == jsFPropertyRef_E_FATAL) {
        return jsFPropertyRef_E_FATAL;
    } else if (e == jsFPropertyRef_E_FOUND) {
        out_propref->fPropertyIndexForGet = 0;
        goto exit;
    }
    SII_ASSERT(e == jsFPropertyRef_E_NOTFOUND);

    for (;;) {
        if (!self->fPrototype)
            break;
        e = jsFCellObject_GetOwnRef(self->fPrototype, in_js, in_propname, &out_propref->fOwnPropertyRef[1]);
        if (e == jsFPropertyRef_E_FATAL) {
            return jsFPropertyRef_E_FATAL;
        } else if (e == jsFPropertyRef_E_FOUND) {
            out_propref->fPropertyIndexForGet = 1;
            goto exit;
        }
        SII_ASSERT(e == jsFPropertyRef_E_NOTFOUND);
        self = self->fPrototype;
    }

    out_propref->fPropertyIndexForGet = 0;

 exit:
    out_propref->v.get = out_propref->fOwnPropertyRef[out_propref->fPropertyIndexForGet].v->get;
    out_propref->v.put = out_propref->fOwnPropertyRef[0].v->put;
    out_propref->v.delete_ = out_propref->fOwnPropertyRef[0].v->delete_;
    return e;
}

jsFPropertyRef_EError
jsFCellObject_GetRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref)
{
    jsFPropertyRef_EError e;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));

    e = jsFCellObject_GetOwnRefK(self, in_js, in_propname, &out_propref->fOwnPropertyRef[0]);
    if (e == jsFPropertyRef_E_FATAL) {
        return jsFPropertyRef_E_FATAL;
    } else if (e == jsFPropertyRef_E_FOUND) {
        out_propref->fPropertyIndexForGet = 0;
        goto exit;
    }
    SII_ASSERT(e == jsFPropertyRef_E_NOTFOUND);

    for (;;) {
        if (!self->fPrototype)
            break;
        e = jsFCellObject_GetOwnRefK(self->fPrototype, in_js, in_propname, &out_propref->fOwnPropertyRef[1]);
        if (e == jsFPropertyRef_E_FATAL) {
            return jsFPropertyRef_E_FATAL;
        } else if (e == jsFPropertyRef_E_FOUND) {
            out_propref->fPropertyIndexForGet = 1;
            goto exit;
        }
        SII_ASSERT(e == jsFPropertyRef_E_NOTFOUND);
        self = self->fPrototype;
    }

    out_propref->fPropertyIndexForGet = 0;

 exit:
    out_propref->v.get = out_propref->fOwnPropertyRef[out_propref->fPropertyIndexForGet].v->get;
    out_propref->v.put = out_propref->fOwnPropertyRef[0].v->put;
    out_propref->v.delete_ = out_propref->fOwnPropertyRef[0].v->delete_;
    return e;
}

jsFValue
jsFCellObject_Get(jsFCellObject *self, jsFState *in_js, jsFValue in_propname)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFValue v;
	
    err = jsFCellObject_GetRef(self, in_js, in_propname, &propref);
    if (err != jsFPropertyRef_E_FOUND)
        return jsFValue_PropRefErrorToValue(err);
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFCellObject_Get can't call getter/setter");
    v = jsFPropertyRef_Get(&propref, in_js);
    SII_ASSERT(jsFValue_IsValidJSValue(v));
    return v;
}

jsFValue
jsFCellObject_GetK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFValue v;
	
    SII_ASSERT(jsFValue_IsString(in_propname));
	
    err = jsFCellObject_GetRefK(self, in_js, in_propname, &propref);
    if (err != jsFPropertyRef_E_FOUND)
        return jsFValue_PropRefErrorToValue(err);
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFCellObject_Get can't call getter/setter");
    v = jsFPropertyRef_Get(&propref, in_js);
    SII_ASSERT(jsFValue_IsValidJSValue(v));
    return v;
}

jsFPropertyRef_EError
jsFCellObject_HasProperty(jsFCellObject *self, jsFState *in_js, jsFValue in_propname)
{
    jsFPropertyRef propref;

    return jsFCellObject_GetRef(self, in_js, in_propname, &propref);
}

sii_bool
jsFCellObject_Put(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    err = jsFCellObject_GetRef(self, in_js, in_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFCellObject_Put can't call getter/setter");
    return jsFPropertyRef_Put(&propref, in_js, in_value);
}

sii_bool
jsFCellObject_PutK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    err = jsFCellObject_GetRefK(self, in_js, in_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFCellObject_Put can't call getter/setter");
    return jsFPropertyRef_Put(&propref, in_js, in_value);
}

sii_bool
jsFCellObject_PutF(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value, sii_int in_flag)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    err = jsFCellObject_GetRef(self, in_js, in_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFCellObject_PutF can't call getter/setter");
    return jsFPropertyRef_PutF(&propref, in_js, in_value, in_flag);
}

sii_bool
jsFCellObject_Delete(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, sii_bool *out_result)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    err = jsFCellObject_GetRef(self, in_js, in_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    *out_result = jsFPropertyRef_Delete(&propref, in_js);
    return sii_true;
}

sii_bool
jsFCellObject_AddProperty(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFValue in_value)
{
    jsFPropertyTable *table;

    SII_ASSERT(jsFValue_IsGetterSetter(in_value) || jsFValue_IsVarRef(in_value) || jsFValue_IsValidJSValue(in_value));
    if (self->fLayoutInfo) /* PIC */
        if (!jsFLayoutInfo_Transit(self->fLayoutInfo, in_js, in_name, &self->fLayoutInfo))
            return sii_false;

    if (!self->fPropertyTable) {
        self->fPropertyTable = jsFPropertyTable_Alloc(in_js);
        if (!self->fPropertyTable)
            return sii_false;
    }

    table = jsFPropertyTable_AddProperty(self->fPropertyTable, in_js, in_flag, in_name, in_value);
    if (!table)
        return sii_false;
    self->fPropertyTable = table;
    return sii_true;
}

sii_bool
jsFCellObject_AddPropertyProgressive(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag)
{
    jsFCellObject *func;
    jsFCellGetterSetter *cgs;

    cgs = jsFState_NewCellGetterSetter(in_js);
    if (!cgs)
        return sii_false;
    func = jsFState_NewCellFunctionProgressive(in_js, in_getter_proc_array, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!func)
        return sii_false;
    cgs->fGetter = sii_down_cast(jsFCellFunction *, func);
    func = jsFState_NewCellFunctionProgressive(in_js, in_setter_proc_array, sii_nil, SII_VCID_JSID_empty_string, 1);
    if (!func)
        return sii_false;
    cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
    return jsFCellObject_AddProperty(self, in_js, in_name, (jsFProperty_FLAG_GETTERSETTER | in_flag), jsFValue_ValueOfGetterSetter(cgs));
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFCellObject_AddPropertyObject(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFCellObject *in_object)
{
    return jsFCellObject_AddPropertyObject_(self, in_js, in_name, in_flag, in_object);
}

sii_bool
jsFCellObject_AddPropertyNumberInt(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, sii_int in_n)
{
    return jsFCellObject_AddPropertyNumberInt_(self, in_js, in_name, in_flag, in_n);
}

sii_bool
jsFCellObject_AddPropertyBoolean(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, sii_bool in_b)
{
    return jsFCellObject_AddPropertyBoolean_(self, in_js, in_name, in_flag, in_b);
}

sii_bool
jsFCellObject_AddPropertyString(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFCellString *in_s)
{
    return jsFCellObject_AddPropertyString_(self, in_js, in_name, in_flag, in_s);
}

sii_int
jsFCellObject_FindPropertyIndex(jsFCellObject *self, jsFCellString *in_name)
{
    return jsFCellObject_FindPropertyIndex_(self, in_name);
}

jsFProperty *
jsFCellObject_FindProperty(jsFCellObject *self, jsFCellString *in_name, sii_int *out_index)
{
    return jsFCellObject_FindProperty_(self, in_name, out_index);
}

jsFProperty *
jsFCellObject_PeekPropertyByIndex(jsFCellObject *self, sii_int in_index)
{
    SII_ASSERT(self->fPropertyTable);
    return jsFPropertyTable_PeekByIndex(self->fPropertyTable, in_index);
}

jsFValue
jsFCellObject_GetByPropertyIndex(jsFCellObject *self, sii_int in_index)
{
    SII_ASSERT(self->fPropertyTable);
    return jsFCellObject_GetByPropertyIndex_(self, in_index);
}

void
jsFCellObject_PutByPropertyIndex(jsFCellObject *self, sii_int in_index, jsFValue in_value)
{
    SII_ASSERT(self->fPropertyTable);
    jsFCellObject_PutByPropertyIndex_(self, in_index, in_value);
}

void
jsFCellObject_InvalidateLayoutInfo(jsFCellObject *self)
{
    jsFCellObject_InvalidateLayoutInfo_(self);
}

#endif

sii_bool
jsFCellObject_AddNativeMethod(jsFCellObject *self, jsFState *in_js, sii_int in_ident_id, jsFNativeFunctionProc in_proc, sii_int in_len_prop)
{
    jsFCellObject *func;

    func = jsFState_NewCellFunctionNative(in_js, in_proc, sii_nil, in_ident_id, in_len_prop);
    if (!func)
        return sii_false;
    return jsFCellObject_AddPropertyObject(self, in_js, jsFState_StockIdent(in_js, in_ident_id), jsFProperty_FLAG_DONTENUM, func);
}

sii_bool
jsFCellObject_AddProgressiveMethod(jsFCellObject *self, jsFState *in_js, sii_int in_ident_id, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop)
{
    jsFCellObject *func;

    func = jsFState_NewCellFunctionProgressive(in_js, in_call_proc_array, in_construct_proc_array, in_ident_id, in_len_prop);
    if (!func)
        return sii_false;
    return jsFCellObject_AddPropertyObject(self, in_js, jsFState_StockIdent(in_js, in_ident_id), jsFProperty_FLAG_DONTENUM, func);
}

sii_bool
jsFCellObject_BelongsToClass(jsFCellObject *self, SII_ROM jsFObjectClass *in_class)
{
    SII_ROM jsFObjectClass *c;

    c = jsFCellObject_ObjectClass(self);
    for (;;) {
        if (c == in_class)
            return sii_true;
        c = c->fParentClass;
        if (!c)
            break;
    }
    return sii_false;
}

#ifdef SII_CONFIG_DEBUG

SII_ROM jsFCellObject_vtbl *
jsFCellObject_v(jsFCellObject *self)
{
    return jsFCellObject_v_(self);
}

void
jsFCellObject_Tidy(jsFCellObject *self, jsFGlobalState *in_gs)
{
    jsFCellObject_Tidy_(self, in_gs);
}

void
jsFCellObject_Mark(jsFCellObject *self, jsFGlobalState *in_gs)
{
    jsFCellObject_Mark_(self, in_gs);
}

void
jsFCellObject_MarkPR(jsFCellObject *self)
{
    jsFCellObject_MarkPR_(self);
}

jsFPropertyRef_EError
jsFCellObject_GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    return jsFCellObject_GetOwnRef_(self, in_js, in_propname, out_ownpropref);
}

jsFPropertyRef_EError
jsFCellObject_GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    return jsFCellObject_GetOwnRefK_(self, in_js, in_propname, out_ownpropref);
}

sii_bool
jsFCellObject_ImplementsConstruct(jsFCellObject *self)
{
    return jsFCellObject_ImplementsConstruct_(self);
}

sii_bool
jsFCellObject_Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    return jsFCellObject_Construct_(self, in_js, in_nargs);
}

sii_bool
jsFCellObject_ImplementsCall(jsFCellObject *self)
{
    return jsFCellObject_ImplementsCall_(self);
}

sii_bool
jsFCellObject_Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    return jsFCellObject_Call_(self, in_js, in_nargs);
}

jsFState_EError
jsFCellObject_ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    return jsFCellObject_ExecProgress_(self, in_js, in_ctx);
}

jsFObjectClass *
jsFCellObject_ObjectClass(jsFCellObject *self)
{
    return jsFCellObject_ObjectClass_(self);
}

sii_bool
jsFCellObject_DefaultValue(jsFCellObject *self, jsFState *in_js)
{
    return jsFCellObject_DefaultValue_(self, in_js);
}

jsFCellObject *
jsFCellObject_InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    return jsFCellObject_InitialPrototype_(self, in_js);
}

sii_bool
jsFCellObject_EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset)
{
    return jsFCellObject_EnumerateExtraPropertyName_(self, in_js, inout_property_nameset);
}

void
jsFCellObject_DeleteProperty(jsFCellObject *self, sii_int in_index)
{
    jsFCellObject_DeleteProperty_(self, in_index);
}

sii_bool
jsFCellObject_MatchesClass(jsFCellObject *self, SII_ROM jsFObjectClass *in_class)
{
    return jsFCellObject_MatchesClass_(self, in_class);
}

sii_bool
jsFCellObject_BelongsToVariableClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToVariableClass_(self);
}

sii_bool
jsFCellObject_BelongsToGlobalClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToGlobalClass_(self);
}

sii_bool
jsFCellObject_BelongsToLocalClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToLocalClass_(self);
}

sii_bool
jsFCellObject_BelongsToFunctionClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionClass_(self);
}

sii_bool
jsFCellObject_BelongsToFunctionLambdaClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionLambdaClass_(self);
}

sii_bool
jsFCellObject_BelongsToFunctionNativeClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionNativeClass_(self);
}

sii_bool
jsFCellObject_BelongsToFunctionProgressiveClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionProgressiveClass_(self);
}

sii_bool
jsFCellObject_BelongsToFunctionProgressiveFClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionProgressiveFClass_(self);
}

sii_bool
jsFCellObject_BelongsToArgumentClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToArgumentClass_(self);
}

sii_bool
jsFCellObject_BelongsToObjectClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToObjectClass_(self);
}

sii_bool
jsFCellObject_BelongsToDateClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToDateClass_(self);
}

sii_bool
jsFCellObject_BelongsToRegExpClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToRegExpClass_(self);
}

sii_bool
jsFCellObject_BelongsToStringClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToStringClass_(self);
}

sii_bool
jsFCellObject_BelongsToBooleanClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToBooleanClass_(self);
}

sii_bool
jsFCellObject_BelongsToNumberClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToNumberClass_(self);
}

sii_bool
jsFCellObject_BelongsToErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToEvalErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToEvalErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToRangeErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToRangeErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToRefErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToRefErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToSyntaxErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToSyntaxErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToTypeErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToTypeErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToURIErrorClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToURIErrorClass_(self);
}

sii_bool
jsFCellObject_BelongsToArrayClass(jsFCellObject *self)
{
    return jsFCellObject_BelongsToArrayClass_(self);
}

#endif


/*                       */
/* jsFObjectPropertyIter */
/*                       */

static void
jsFObjectPropertyIter_Head(jsFObjectPropertyIter *self, jsFState *in_js, jsFCellObject *in_obj)
{
    SII_ASSERT(in_obj);
    for (;;) {
        if (in_obj->fPropertyTable) {
            jsFPropertyTable_IterHead(in_obj->fPropertyTable, &self->fPropertyTableIter);
            if (jsFPropertyTable_IterValid(in_obj->fPropertyTable, &self->fPropertyTableIter))
                break;
        }

        in_obj = in_obj->fPrototype;
        if (!in_obj)
            break;
    }
    self->fObject = in_obj;
}

static sii_bool
jsFObjectPropertyIter_Valid(jsFObjectPropertyIter *self)
{
    if (self->fObject) {
        SII_ASSERT(self->fObject->fPropertyTable);
        return jsFPropertyTable_IterValid(self->fObject->fPropertyTable, &self->fPropertyTableIter);
    }
    return sii_false;
}

static void
jsFObjectPropertyIter_Next(jsFObjectPropertyIter *self, jsFStringSet *in_string_set)
{
    SII_ASSERT(self->fObject && self->fObject->fPropertyTable);
    jsFPropertyTable_IterNext(self->fObject->fPropertyTable, &self->fPropertyTableIter);
    for (;;) {
        if (jsFPropertyTable_IterValid(self->fObject->fPropertyTable, &self->fPropertyTableIter))
            return;
        for (;;) {
            self->fObject = self->fObject->fPrototype;
            if (!self->fObject)
                return;
            if (self->fObject->fPropertyTable) {
                jsFPropertyTable_IterHead(self->fObject->fPropertyTable, &self->fPropertyTableIter);
                jsFStringSet_SetCheckRepetition(in_string_set, sii_true);
                break;
            }
        }
    }
}

static jsFProperty *
jsFObjectPropertyIter_Peek(jsFObjectPropertyIter *self)
{
    SII_ASSERT(self->fObject && self->fObject->fPropertyTable);
    return jsFPropertyTable_IterPeek(self->fObject->fPropertyTable, &self->fPropertyTableIter);
}


/*                       */
/* jsFCellObjectPropEnum */
/*                       */

#define jsFValueObjectPropEnum__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueObjectPropEnum__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueObjectPropEnum__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueObjectPropEnum__ToObject jsFValue__ToObject

#define jsFCellObjectPropEnum__ValueVTable { jsFValue_TYPE_OBJECTPROPENUM, jsFValueObjectPropEnum__BooleanValueOf, jsFValueObjectPropEnum__PrimitiveToNumber, jsFValueObjectPropEnum__PrimitiveToString, jsFValueObjectPropEnum__ToObject, }

static void
jsFCellObjectPropEnum__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellObjectPropEnum *o;

    o = sii_down_cast(jsFCellObjectPropEnum *, self);
    jsFStringSet_Finalize(&o->fPropertyNameSet, in_gs);
}

static void
jsFCellObjectPropEnum__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellObjectPropEnum *o;
    jsFCellString **head, **tail;

    if (jsFCell_GetMarkFlag(self))
        return;
    jsFCell_SetMarkFlag(self);
    o = sii_down_cast(jsFCellObjectPropEnum *, self);
    jsFCellObject_Mark(o->fObject, in_gs);

    head = &o->fPropertyNameSet.fBuffer[0];
    tail = &o->fPropertyNameSet.fBuffer[o->fPropertyNameSet.fCurrentLength];
    while (head != tail) {
        jsFCellString__Mark(&(*head)->b, in_gs);
        head++;
    }
}

static sii_int
jsFCellObjectPropEnum__CountChildCells(jsFCell *self)
{
    jsFCellObjectPropEnum *o;

    o = sii_down_cast(jsFCellObjectPropEnum *, self);
    return 1 + jsFStringSet_CountChildCells(&o->fPropertyNameSet);
}

static jsFCell **
jsFCellObjectPropEnum__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellObjectPropEnum *o;

    o = sii_down_cast(jsFCellObjectPropEnum *, self);
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fObject);
    return jsFStringSet_GetNthField(&o->fPropertyNameSet, in_n - 1);
}

static void
jsFCellObjectPropEnum__LocalTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellFreeList *free_list;
    jsFStringSet *set;

    set = &(sii_down_cast(jsFCellObjectPropEnum *, self)->fPropertyNameSet);
    set->fCurrentLength = 0;

    free_list = &in_gs->fFreeList;
    jsFCell_SetNextCell(self, in_gs, free_list->fCellObjectPropEnumList);
    free_list->fCellObjectPropEnumList = self;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellObjectPropEnum_gVTable = {
    jsFCellObjectPropEnum__ValueVTable,
    jsFCellObjectPropEnum__Tidy,
    jsFCellObjectPropEnum__Mark,
    jsFCellObjectPropEnum__CountChildCells,
    jsFCellObjectPropEnum__GetNthField,
    jsFCellObjectPropEnum__LocalTidy,
};

#ifdef SII_CONFIG_JS_USE_LOCALGC
jsFCellObjectPropEnum *
jsFState_NewCellObjectPropEnum(jsFState *self, jsFCellObject *in_object)
{
    jsFCellFreeList *free_list;
    jsFCell *cell;
    jsFCellObjectPropEnum *obj;
    jsFGlobalState *gs;

    gs = jsFState_GlobalState(self);
    free_list = &gs->fFreeList;
    cell = free_list->fCellObjectPropEnumList;
    if (cell) {
        SII_ASSERT(cell->v == &jsFCellObjectPropEnum_gVTable);
        free_list->fCellObjectPropEnumList = jsFCell_GetNextCell(cell, gs);
        jsFState_ChainCellToGlobalHeap(self, cell);
        obj = sii_down_cast(jsFCellObjectPropEnum *, cell);
    } else {
        obj = jsFState_NewLocalCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellObjectPropEnum_gVTable);
        if (!jsFStringSet_Initialize(&obj->fPropertyNameSet, self)) {
            return sii_nil;
        }
    }
    obj->fObject = in_object;
    return obj;
}
#else
jsFCellObjectPropEnum *
jsFState_NewCellObjectPropEnum(jsFState *self, jsFCellObject *in_object)
{
    jsFCellObjectPropEnum *obj;

    obj = jsFState_NewLocalCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellObjectPropEnum_gVTable);
    if (!jsFStringSet_Initialize(&obj->fPropertyNameSet, self)) {
        return sii_nil;
    }
    obj->fObject = in_object;
    return obj;
}
#endif

sii_bool
jsFCellObjectPropEnum_IterHead(jsFCellObjectPropEnum *self, jsFState *in_js)
{
    jsFObjectPropertyIter prop_iter;
    jsFProperty *prop;
    jsFCellObject *obj;
    jsFStringSet *name_set;

    obj = self->fObject;
    name_set = &self->fPropertyNameSet;

    /* append class specific property name to name_set */
    for (;;) {
        jsFStringSet_SetCheckRepetition(name_set, !jsFStringSet_IsEmpty(name_set));
        if (!jsFCellObject_EnumerateExtraPropertyName(obj, in_js, name_set))
            return sii_false;
        obj = obj->fPrototype;
        if (!obj)
            break;
    }

    obj = self->fObject;
    jsFStringSet_SetCheckRepetition(name_set, !jsFStringSet_IsEmpty(name_set));

    jsFObjectPropertyIter_Head(&prop_iter, in_js, obj);
    while (jsFObjectPropertyIter_Valid(&prop_iter)) {
        prop = jsFObjectPropertyIter_Peek(&prop_iter);
        if (!(prop->fPropFlag & jsFProperty_FLAG_DONTENUM)) {
            if (!jsFStringSet_Append(name_set, in_js, prop->fPropName))
                return sii_false;
        }
        jsFObjectPropertyIter_Next(&prop_iter, name_set);
    }

    jsFStringSet_IterHead(name_set, &self->fIter);
    return sii_true;
}

void
jsFCellObjectPropEnum_IterNext(jsFCellObjectPropEnum *self, jsFState *in_js)
{
    jsFValue propname;
    jsFPropertyRef_EError err;
    jsFCellObject *obj;
    jsFStringSet *name_set;
    jsFStringSetIter *iter;

    obj = self->fObject;
    name_set = &self->fPropertyNameSet;
    iter = &self->fIter;
    jsFStringSet_IterNext(name_set, iter);
    while (jsFStringSet_IterValid(name_set, iter)) {
        propname = jsFValue_ValueOfString(jsFStringSet_IterPeek(name_set, iter));
        err = jsFCellObject_HasProperty(obj, in_js, propname);
        /** @todo [TBD] take care of the case err == jsFPropertyRef_E_FATAL */
        if (err == jsFPropertyRef_E_FOUND)
            return;
        jsFStringSet_IterNext(name_set, iter);
    }
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFCellObjectPropEnum_IterValid(jsFCellObjectPropEnum *self)
{
    return jsFCellObjectPropEnum_IterValid_(self);
}

jsFCellString *
jsFCellObjectPropEnum_IterPeek(jsFCellObjectPropEnum *self)
{
    return jsFCellObjectPropEnum_IterPeek_(self);
}

#endif
