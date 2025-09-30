/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/jsbinding.h>
#include <jsb/jsbinding_glue_util.h>

/*                     */
/* jsbFExceptionObject */
/*                     */

static SII_ROM sii_wchar c_sii_jsbinding_string_code[] = {'c', 'o', 'd', 'e'};

static jsFValue
jsFOwnPropertyRef__ExceptionObjectPropertiesGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsbFExceptionObject *exception;
    jsFCellString *propname;
    jsFCellString *s;

    exception = sii_down_cast(jsbFExceptionObject *, self->fPropertyOwner);
    propname = self->uKey.String; SII_ASSERT(jsFCellString_IsFixedString(propname));

    if (propname == jsFState_StockIdent(in_js, SII_VCID_JSID_message)) {
        s = jsFState_NewCellStringCSA(in_js, exception->fException->fMessage);
        if (!s)
            return jsFValue_ValueOfError();
        return jsFValue_ValueOfString(s);
    } else {
        SII_ASSERT(jsFCellString_EqualSS(propname, sii_const_cast(sii_wchar *, c_sii_jsbinding_string_code), 4));
        return jsFValue_NumberUInt32ToValue(exception->fException->fCode, in_js);
    }
}

static sii_bool
jsFOwnPropertyRef__ExceptionObjectPropertiesPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(sii_false);
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsbFExceptionObject_gPropRefVTable = {
    jsFOwnPropertyRef__ExceptionObjectPropertiesGet,
    jsFOwnPropertyRef__ExceptionObjectPropertiesPut,
    jsFOwnPropertyRef__DeleteNone,
};

#define jsbFExceptionObject__ValueVTable jsFCellErrorObject__ValueVTable

#define jsbFExceptionObject__Tidy jsFCellErrorObject__Tidy

#define jsbFExceptionObject__CountChildCells jsFCellErrorObject__CountChildCells

#define jsbFExceptionObject__GetNthField jsFCellErrorObject__GetNthField

static jsFPropertyRef_EError
jsbFExceptionObject__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_message)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY;
    } else if (jsFCellString_EqualSS(in_propname, sii_const_cast(sii_wchar *, c_sii_jsbinding_string_code), 4)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY;
    } else {
        return jsFPropertyRef_E_NOTFOUND;
    }
    out_ownpropref->fPropertyOwner = self;
    out_ownpropref->uKey.String = in_propname;
    out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
    out_ownpropref->v = &jsbFExceptionObject_gPropRefVTable;
    return jsFPropertyRef_E_FOUND;
}

static jsFPropertyRef_EError
jsbFExceptionObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (jsFValue_IsString(in_propname)) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname) {
                return jsFPropertyRef_E_FATAL;
            }
        }
        if (jsbFExceptionObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFCellErrorObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsbFExceptionObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    if (jsbFExceptionObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
        return jsFPropertyRef_E_FOUND;
    }
    return jsFCellErrorObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
}


#define jsbFExceptionObject__DefaultValue jsFCellErrorObject__DefaultValue

#define jsbFExceptionObject__Construct jsFCellErrorObject__Construct

#define jsbFExceptionObject__Call jsFCellErrorObject__Call

#define jsbFExceptionObject__ExecProgress jsFCellErrorObject__ExecProgress

#define jsbFExceptionObject__InitialPrototype jsFCellErrorObject__InitialPrototype

/** @todo [GM] enumerate */
#define jsbFExceptionObject__EnumeratePropertyName jsFCellErrorObject__EnumeratePropertyName

#define jsbFExceptionObject__HasInstance jsFCellErrorObject__HasInstance

#define jsbFExceptionObject__GetEqValue jsFCellErrorObject__GetEqValue

SII_ROM jsFObjectClass jsbFExceptionObject_gClass = {
    &jsFCellErrorObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFExceptionObject_gVTable = {
    { jsbFExceptionObject__ValueVTable, jsbFExceptionObject__Tidy, jsbFExceptionObject__CountChildCells, jsbFExceptionObject__GetNthField, sii_nil, },
    jsbFExceptionObject__GetOwnRef,
    jsbFExceptionObject__GetOwnRefK,
    jsbFExceptionObject__DefaultValue,
    jsbFExceptionObject__Construct,
    jsbFExceptionObject__Call,
    jsbFExceptionObject__ExecProgress,
    jsbFExceptionObject__InitialPrototype,
    jsbFExceptionObject__EnumeratePropertyName,
    jsbFExceptionObject__HasInstance,
    jsbFExceptionObject__GetEqValue,
    &jsbFExceptionObject_gClass,
};

static sii_bool
jsbFExceptionObject_Initialize(jsbFExceptionObject *self, jsFState *in_js, jsbFException *in_exception)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fException = in_exception;
    return sii_true;
}

jsbFExceptionObject *
jsbFThread_NewExceptionObject(jsbFThread *self, jsbFException *in_exception)
{
    jsbFExceptionObject *o;

    SII_ASSERT(in_exception != sii_nil);

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsbFExceptionObject_gVTable.b);
    if (!jsbFExceptionObject_Initialize(o, sii_reint_cast(jsFState *, self), in_exception))
        return sii_nil;
    return o;
}
