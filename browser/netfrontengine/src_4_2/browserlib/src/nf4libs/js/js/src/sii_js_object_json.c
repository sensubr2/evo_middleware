/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2010-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*             */
/* jsFCellJSON */
/*             */

#define jsFCellJSON__ValueVTable jsFCellObject__ValueVTable

#define jsFCellJSON__Tidy jsFCellObject__Tidy

#define jsFCellJSON__CountChildCells jsFCellObject__CountChildCells

#define jsFCellJSON__GetNthField jsFCellObject__GetNthField

#define jsFCellJSON__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellJSON__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellJSON__DefaultValue jsFCellObject__DefaultValue

#define jsFCellJSON__Construct jsFCellObject__Construct

#define jsFCellJSON__Call jsFCellObject__Call

#define jsFCellJSON__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellJSON__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellJSON__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellJSON__HasInstance jsFCellObject__HasInstance

#define jsFCellJSON__GetEqValue jsFCellObject__GetEqValue

SII_PRIVATE SII_ROM jsFObjectClass jsFCellJSON_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_JSON,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellJSON_gVTable = {
    { jsFCellJSON__ValueVTable, jsFCellJSON__Tidy, jsFCellJSON__CountChildCells, jsFCellJSON__GetNthField, sii_nil, },
    jsFCellJSON__GetOwnRef,
    jsFCellJSON__GetOwnRefK,
    jsFCellJSON__DefaultValue,
    jsFCellJSON__Construct,
    jsFCellJSON__Call,
    jsFCellJSON__ExecProgress,
    jsFCellJSON__InitialPrototype,
    jsFCellJSON__EnumeratePropertyName,
    jsFCellJSON__HasInstance,
    jsFCellJSON__GetEqValue,
    &jsFCellJSON_gClass,
};

static sii_bool
jsFCellJSON_Initialize(jsFCellJSON *self, jsFState *in_js)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellJSON(jsFState *self)
{
    jsFCellJSON *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellJSON_gVTable.b);
    if (!jsFCellJSON_Initialize(o, self))
        return sii_nil;
    return &o->b;
}

static sii_int
jsFCellJSON_NamesItemKeyHash(void *in_key)
{
    return jsFCellString_FixedStringHash(sii_reint_cast(jsFCellString *, in_key));
}

static sii_int
jsFCellJSON_NamesArgKeyHash(void *in_key)
{
    return sii_reint_cast(sii_int, in_key);
}

static sii_bool
jsFCellJSON_NamesKeyEqual(void *in_key0, void *in_key1)
{
    return in_key0 == in_key1;
}

SII_PRIVATE SII_ROM FBinTreeHashMapTraits jsFCellJSON_NamesHashTraits = {
    jsFCellJSON_NamesItemKeyHash,
    jsFCellJSON_NamesArgKeyHash,
    jsFCellJSON_NamesKeyEqual,
    jsFCellJSON_NamesKeyEqual,
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil
};

/*                      */
/* jsFJSONParsingObject */
/*                      */

static void
jsFJSONParsingObject_Finalize(jsFJSONParsingObject *self)
{
    if (self->fType == jsFCellJSON_PARSETYPE_PARSE_OBJECT)
        FBinTreeHashMap_Finalize(&self->fNames);
}

/*                   */
/* jsFCellJSONParser */
/*                   */

#define jsFCellJSONParser_Top_(self) (&((self)->fBuffer[(self)->fCurrentLength - 1]))
#define jsFCellJSONParser_Drop_(self) (jsFJSONParsingObject_Finalize(jsFCellJSONParser_Top((self))), (void)(((self))->fCurrentLength--))
#define jsFCellJSONParser_IsEmpty_(self) ((self)->fCurrentLength == 0)

#define jsFCellJSONParser_IsParsingObject_(self) (!jsFCellJSONParser_IsEmpty((self)) && jsFCellJSONParser_Top((self))->fType == jsFCellJSON_PARSETYPE_PARSE_OBJECT)
#define jsFCellJSONParser_IsParsingArray_(self) (!jsFCellJSONParser_IsEmpty((self)) && jsFCellJSONParser_Top((self))->fType == jsFCellJSON_PARSETYPE_PARSE_ARRAY)
#define jsFCellJSONParser_IsWalking_(self) (!jsFCellJSONParser_IsEmpty((self)) && (jsFCellJSONParser_Top((self))->fType == jsFCellJSON_PARSETYPE_WALK_OBJECT || jsFCellJSONParser_Top((self))->fType == jsFCellJSON_PARSETYPE_WALK_ARRAY))
#define jsFCellJSONParser_IsPropertyNameParsed_(self) (jsFCellJSONParser_Top((self))->u.PropertyName != sii_nil)

#define jsFCellJSONParser_WalkingIterPeek_(self, js) (jsFCellJSONParser_Top((self))->fType == jsFCellJSON_PARSETYPE_WALK_OBJECT ? jsFValue_ValueOfString(jsFCellObjectPropEnum_IterPeek(jsFCellJSONParser_Top((self))->u.PropEnum)) : jsFValue_NumberUInt32ToValue(jsFCellJSONParser_Top((self))->u.ArrayIter.fIndex, (js)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
static jsFJSONParsingObject *jsFCellJSONParser_Top(jsFCellJSONParser *self);
static void jsFCellJSONParser_Drop(jsFCellJSONParser *self);
static sii_bool jsFCellJSONParser_IsEmpty(jsFCellJSONParser *self);
static sii_bool jsFCellJSONParser_IsParsingObject(jsFCellJSONParser *self);
static sii_bool jsFCellJSONParser_IsParsingArray(jsFCellJSONParser *self);
static sii_bool jsFCellJSONParser_IsWalking(jsFCellJSONParser *self);
static sii_bool jsFCellJSONParser_IsPropertyNameParsed(jsFCellJSONParser *self);
static jsFValue jsFCellJSONParser_WalkingIterPeek(jsFCellJSONParser *self, jsFState *in_js);
#else
#define jsFCellJSONParser_Top(self) jsFCellJSONParser_Top_((self))
#define jsFCellJSONParser_Drop(self) jsFCellJSONParser_Drop_((self))
#define jsFCellJSONParser_IsEmpty(self) jsFCellJSONParser_IsEmpty_((self))
#define jsFCellJSONParser_IsParsingObject(self) jsFCellJSONParser_IsParsingObject_((self))
#define jsFCellJSONParser_IsParsingArray(self) jsFCellJSONParser_IsParsingArray_((self))
#define jsFCellJSONParser_IsWalking(self) jsFCellJSONParser_IsWalking_((self))
#define jsFCellJSONParser_IsPropertyNameParsed(self) jsFCellJSONParser_IsPropertyNameParsed_((self))
#define jsFCellJSONParser_WalkingIterPeek(self, js) jsFCellJSONParser_WalkingIterPeek_(self, js) 
#endif
/* }}} */

static sii_bool jsFCellJSONParser_Push(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value, jsFCellJSON_ParseType in_type);
static sii_bool jsFCellJSONParser_StartParsingObject(jsFCellJSONParser *self, jsFState *in_js);
static sii_bool jsFCellJSONParser_StartParsingArray(jsFCellJSONParser *self, jsFState *in_js);
static void jsFCellJSONParser_SetPropertyNameToCurrentObject(jsFCellJSONParser *self, jsFValue in_propname);
static sii_bool jsFCellJSONParser_AppendPropertyToCurrentObject(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value);
static sii_bool jsFCellJSONParser_AppendToCurrentArray(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value);
static sii_bool jsFCellJSONParser_StartWalking(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value);
static jsFValue jsFCellJSONParser_FinishCurrentWalking(jsFCellJSONParser *self);
static sii_bool jsFCellJSONParser_WalkingIterValid(jsFCellJSONParser *self);
static void jsFCellJSONParser_WalkingIterNext(jsFCellJSONParser *self, jsFState *in_js);

#define jsFCellJSON_INITIAL_ARRAY_SIZE 8

#define jsFValueJSONParser__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueJSONParser__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueJSONParser__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueJSONParser__ToObject jsFValue__ToObject

#define jsFCellJSONParser__ValueVTable { jsFValue_TYPE_JSONPARSER, jsFValueJSONParser__BooleanValueOf, jsFValueJSONParser__PrimitiveToNumber, jsFValueJSONParser__PrimitiveToString, jsFValueJSONParser__ToObject, }

static void
jsFCellJSONParser_Dispose(jsFCellJSONParser *self, jsFGlobalState *in_gs)
{
    while (!jsFCellJSONParser_IsEmpty(self)) {
        jsFCellJSONParser_Drop(self);
    }
    if (self->fBuffer) {
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
        self->fBuffer = sii_nil;
        self->fBufferSize = 0;
    }
}

static void
jsFCellJSONParser__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellJSONParser *o;

    o = sii_down_cast(jsFCellJSONParser *, self);
    jsFCellJSONParser_Dispose(o, in_gs);
}

static sii_int
jsFCellJSONParser__CountChildCells(jsFCell *self)
{
    jsFCellJSONParser *o;

    o = sii_down_cast(jsFCellJSONParser *, self);
    return (o->fCurrentLength * 2) + 2;   /* Two for o->fSource and o->fResult */
}

static jsFCell **
jsFCellJSONParser__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellJSONParser *o;
    jsFJSONParsingObject *po;

    o = sii_down_cast(jsFCellJSONParser *, self);

    if (in_n == 0) {
        return sii_reint_cast(jsFCell **, &o->fSource);
    } else if (in_n == 1) {
        return jsFValue_PGetCellField(&o->fResult);
    }

    in_n -= 2;
    SII_ASSERT((in_n / 2) < o->fCurrentLength);
    po = &(o->fBuffer[in_n / 2]);
    switch (SII_POSITIVE_MOD(in_n, 2)) {
    case 0:
        return sii_reint_cast(jsFCell **, &po->fValue);
    case 1:
        switch (po->fType) {
        case jsFCellJSON_PARSETYPE_PARSE_OBJECT:
            return sii_reint_cast(jsFCell **, &po->u.PropertyName);
        case jsFCellJSON_PARSETYPE_WALK_OBJECT:
            return sii_reint_cast(jsFCell **, &po->u.PropEnum);
        default:
            return sii_nil;
        }
    default:
        SII_ASSERT(sii_false);
    }
    return sii_nil;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellJSONParser_gVTable = {
    jsFCellJSONParser__ValueVTable,
    jsFCellJSONParser__Tidy,
    jsFCellJSONParser__CountChildCells,
    jsFCellJSONParser__GetNthField,
    sii_nil,
};

jsFCellJSONParser *
jsFState_NewCellJSONParser(jsFState *self, jsFCellString *in_source)
{
    jsFCellJSONParser *obj;

    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellJSONParser_gVTable);

    /* Initialize the members */
    obj->fState = jsFCellJSON_PARSESTATE_VALUE;
    obj->fBuffer = jsFState_AllocGlobalItem(self, sii_sizeof(*obj->fBuffer) * jsFCellJSONParser_INIT_BUFSIZE);
    if (!obj->fBuffer) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
    obj->fBufferSize = jsFCellJSONParser_INIT_BUFSIZE;
    obj->fCurrentLength = 0;
    obj->fSource = in_source;
    obj->fResult = jsFValue_ValueOfError();

    return obj;
}

#ifdef SII_CONFIG_DEBUG
static jsFJSONParsingObject *
jsFCellJSONParser_Top(jsFCellJSONParser *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    return jsFCellJSONParser_Top_(self);
}

static void
jsFCellJSONParser_Drop(jsFCellJSONParser *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    jsFCellJSONParser_Drop_(self);
}

static sii_bool
jsFCellJSONParser_IsEmpty(jsFCellJSONParser *self)
{
    SII_ASSERT(self->fCurrentLength >= 0);
    return jsFCellJSONParser_IsEmpty_(self);
}

static sii_bool
jsFCellJSONParser_IsParsingObject(jsFCellJSONParser *self)
{
    sii_bool is_parsing_obj;
    SII_ASSERT(self->fCurrentLength >= 0);

    is_parsing_obj = jsFCellJSONParser_IsParsingObject_(self);
    SII_ASSERT(SII_IF_THEN(is_parsing_obj, jsFValue_BelongsToObjectClass(jsFCellJSONParser_Top((self))->fValue)));
    return is_parsing_obj;
}

static sii_bool
jsFCellJSONParser_IsParsingArray(jsFCellJSONParser *self)
{
    sii_bool is_parsing_array;
    SII_ASSERT(self->fCurrentLength >= 0);

    is_parsing_array = jsFCellJSONParser_IsParsingArray_(self);
    SII_ASSERT(SII_IF_THEN(is_parsing_array, jsFValue_BelongsToArrayClass(jsFCellJSONParser_Top((self))->fValue)));
    return is_parsing_array;
}

static sii_bool
jsFCellJSONParser_IsWalking(jsFCellJSONParser *self)
{
    return jsFCellJSONParser_IsWalking_(self);
}

static sii_bool
jsFCellJSONParser_IsPropertyNameParsed(jsFCellJSONParser *self)
{
    SII_ASSERT(self->fCurrentLength >= 0);
    SII_ASSERT(jsFCellJSONParser_IsParsingObject(self));
    return jsFCellJSONParser_IsPropertyNameParsed_(self);
}

static jsFValue
jsFCellJSONParser_WalkingIterPeek(jsFCellJSONParser *self, jsFState *in_js)
{
    SII_ASSERT(jsFCellJSONParser_IsWalking(self));
    return jsFCellJSONParser_WalkingIterPeek_(self, in_js);
}

#endif /* SII_CONFIG_DEBUG */

static sii_bool
jsFCellJSONParser_Push(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value, jsFCellJSON_ParseType in_type)
{
    jsFJSONParsingObject *p;
    sii_int n;

    SII_ASSERT(jsFValue_BelongsToArrayClass(in_value) || jsFValue_BelongsToObjectClass(in_value));

    if (self->fCurrentLength == self->fBufferSize) {
        n = self->fBufferSize * 2;
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * n);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = n;
    }
    p = &self->fBuffer[self->fCurrentLength++];
    p->fValue = in_value;
    p->fType = in_type;
    return sii_true;
}

static sii_bool
jsFCellJSONParser_StartParsingObject(jsFCellJSONParser *self, jsFState *in_js)
{
    jsFCellObject *obj;
    jsFJSONParsingObject *current;

    obj = jsFState_NewCellObjectObject(in_js, in_js->fObjectLiteralLayoutInfoRoot);
    if (!obj)
        return sii_false;
    if (!jsFCellJSONParser_Push(self, in_js, jsFValue_ValueOfObject(obj), jsFCellJSON_PARSETYPE_PARSE_OBJECT))
        return sii_false;
    current = jsFCellJSONParser_Top(self);
    if (!FBinTreeHashMap_Initialize(&current->fNames, jsFState_GlobalVarBag(in_js), &jsFCellJSON_NamesHashTraits, 64)) /* Ugh! magic number */
        return sii_false;
    current->u.PropertyName = sii_nil;
    return sii_true;
}

static sii_bool
jsFCellJSONParser_StartParsingArray(jsFCellJSONParser *self, jsFState *in_js)
{
    jsFCellObject *array;
    jsFJSONParsingObject *current;

    array = jsFState_NewCellArrayObject(in_js, jsFCellJSON_INITIAL_ARRAY_SIZE, sii_nil);
    if (!array)
        return sii_false;
    if (!jsFCellJSONParser_Push(self, in_js, jsFValue_ValueOfObject(array), jsFCellJSON_PARSETYPE_PARSE_ARRAY))
        return sii_false;
    current = jsFCellJSONParser_Top(self);
    current->u.CurrentIndex = 0;
    return sii_true;
}

static jsFValue
jsFCellJSONParser_FinishCurrentObject(jsFCellJSONParser *self, jsFState *in_js)
{
    jsFValue v_result;
    jsFJSONParsingObject *current;
    SII_ASSERT(!jsFCellJSONParser_IsEmpty(self));
    SII_ASSERT(jsFCellJSONParser_IsParsingObject(self));

    current = jsFCellJSONParser_Top(self);
    v_result = current->fValue;
    jsFCellJSONParser_Drop(self);
    return v_result;
}

static jsFValue
jsFCellJSONParser_FinishCurrentArray(jsFCellJSONParser *self, jsFState *in_js)
{
    jsFValue v_result;
    jsFJSONParsingObject *current;
    jsFCellArrayObject *array;
    SII_ASSERT(!jsFCellJSONParser_IsEmpty(self));
    SII_ASSERT(jsFCellJSONParser_IsParsingArray(self));

    current = jsFCellJSONParser_Top(self);
    v_result = current->fValue;
    array = sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(v_result));
    if (current->u.CurrentIndex < jsFCellJSON_INITIAL_ARRAY_SIZE) {
        if (!jsFCellArrayObject_Shrink(array, in_js, current->u.CurrentIndex))
            return jsFValue_ValueOfError();
    }
    jsFCellJSONParser_Drop(self);
    return v_result;
}

static void
jsFCellJSONParser_SetPropertyNameToCurrentObject(jsFCellJSONParser *self, jsFValue in_propname)
{
    jsFJSONParsingObject *current;

    SII_ASSERT(jsFCellJSONParser_IsParsingObject(self));
    SII_ASSERT(jsFValue_IsString(in_propname));

    current = jsFCellJSONParser_Top(self);
    SII_ASSERT(!current->u.PropertyName);
    current->u.PropertyName = jsFValue_GetString(in_propname);
}

static sii_bool
jsFCellJSONParser_AppendPropertyToCurrentObject(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value)
{
    jsFCellObject* obj;
    jsFJSONParsingObject *current;
    jsFCellString* propname;

    SII_ASSERT(jsFCellJSONParser_IsParsingObject(self));

    current = jsFCellJSONParser_Top(self);
    SII_ASSERT(current->u.PropertyName);
    obj = jsFValue_GetObject(current->fValue);
    propname = jsFState_NewCellFixedStringFCS(in_js, current->u.PropertyName);
    current->u.PropertyName = sii_nil;
    if (!propname)
        return sii_false;

    if (FBinTreeHashMap_FindByItemKey(&current->fNames, propname)) {
        return jsFCellObject_PutK(obj, in_js, jsFValue_ValueOfString(propname), in_value);
    } else {
        if (!FBinTreeHashMap_Insert(&current->fNames, propname, sii_reint_cast(void *, 1)))
            return sii_false;
		jsFValue_ContextGCMark(in_value);
        return jsFCellObject_AddProperty(obj, in_js, propname, jsFProperty_FLAG_NONE, in_value);
    }
}

static sii_bool
jsFCellJSONParser_AppendToCurrentArray(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value)
{
    jsFCellObject *array;
    jsFJSONParsingObject *current;

    SII_ASSERT(jsFCellJSONParser_IsParsingArray(self));

    current = jsFCellJSONParser_Top(self);
    array = jsFValue_GetObject(current->fValue);
    if (!jsFCellArrayObject_PutByIndex(array, in_js, current->u.CurrentIndex, in_value))
        return sii_false;
    ++current->u.CurrentIndex;
    return sii_true;
}

static sii_bool
jsFCellJSONParser_StartWalking(jsFCellJSONParser *self, jsFState *in_js, jsFValue in_value)
{
    jsFJSONParsingObject *current;

    if (jsFValue_BelongsToObjectClass(in_value)) {
        if (!jsFCellJSONParser_Push(self, in_js, in_value, jsFCellJSON_PARSETYPE_WALK_OBJECT))
            return sii_false;
        current = jsFCellJSONParser_Top(self);
        current->u.PropEnum = jsFState_NewCellObjectPropEnum(in_js, jsFValue_GetObject(in_value), sii_true);
        if (!current->u.PropEnum)
            return sii_false;
        return jsFCellObjectPropEnum_IterHead(current->u.PropEnum, in_js);
    } else {
        SII_ASSERT(jsFValue_BelongsToArrayClass(in_value));
        if (!jsFCellJSONParser_Push(self, in_js, in_value, jsFCellJSON_PARSETYPE_WALK_ARRAY))
            return sii_false;
        current = jsFCellJSONParser_Top(self);
        current->u.ArrayIter.fIndex = 0;
        current->u.ArrayIter.fLength = jsFValue_GetArrayObject(in_value)->fLength;  /* Should use jsFCellArrayObject_GetLengthSpecific? */
        return sii_true;
    }
}

static jsFValue
jsFCellJSONParser_FinishCurrentWalking(jsFCellJSONParser *self)
{
    jsFValue v_result;
    jsFJSONParsingObject *current;

    SII_ASSERT(jsFCellJSONParser_IsWalking(self));
    SII_ASSERT(!jsFCellJSONParser_WalkingIterValid(self));

    current = jsFCellJSONParser_Top(self);
    v_result = current->fValue;
    jsFCellJSONParser_Drop(self);
    return v_result;
}

static sii_bool
jsFCellJSONParser_WalkingIterValid(jsFCellJSONParser *self)
{
    jsFJSONParsingObject *current;

    SII_ASSERT(!jsFCellJSONParser_IsEmpty(self));

    current = jsFCellJSONParser_Top(self);
    if (current->fType == jsFCellJSON_PARSETYPE_WALK_OBJECT) {
        SII_ASSERT(jsFValue_BelongsToObjectClass(current->fValue));
        return jsFCellObjectPropEnum_IterValid(current->u.PropEnum);
    } else {
        SII_ASSERT(current->fType == jsFCellJSON_PARSETYPE_WALK_ARRAY);
        SII_ASSERT(jsFValue_BelongsToArrayClass(current->fValue));
        return (current->u.ArrayIter.fIndex < current->u.ArrayIter.fLength);
    }
}

static void
jsFCellJSONParser_WalkingIterNext(jsFCellJSONParser *self, jsFState *in_js)
{
    jsFJSONParsingObject *current;

    SII_ASSERT(!jsFCellJSONParser_IsEmpty(self));

    current = jsFCellJSONParser_Top(self);
    if (current->fType == jsFCellJSON_PARSETYPE_WALK_OBJECT) {
        SII_ASSERT(jsFValue_BelongsToObjectClass(current->fValue));
        jsFCellObjectPropEnum_IterNext(jsFCellJSONParser_Top(self)->u.PropEnum, in_js);
    } else {
        SII_ASSERT(current->fType == jsFCellJSON_PARSETYPE_WALK_ARRAY);
        SII_ASSERT(jsFValue_BelongsToArrayClass(current->fValue));
        jsFCellJSONParser_Top(self)->u.ArrayIter.fIndex++;
    }
}

/*              */
/* JSON.parse() */
/*              */

/*
 * See ECMA 262 5th 15.12.2 parse( text [, reviver] )
 * 
 *  00: Initialize: call toString() to the string
 *  01: Initialize: prepare the parser
 *  02: The Main part of the parser
 *  03-07: The abstract operation Walk(holder, name)  
 */

static sii_bool
jsFCellJSON_Method_parse_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *error;

    if (in_nargs == 0) {
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

    v = jsFState_GetArgument(in_js, 0);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v); /* this */
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellJSON_Method_parse_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_text;
    jsFCellJSONParser *parser;

    /* Stack (-1) : text */

    v_text = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_text));
    parser = jsFState_NewCellJSONParser(in_js, jsFValue_GetString(v_text));
    if (!parser) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    jsFState_PushValue(in_js, jsFValue_ValueOfJSONParser(parser));
    jsFState_PushNumberInteger(in_js, jsFCellString_Length(parser->fSource));
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG
#define jsFCellJSON_PARSE_MAX_PROGRESS_CHARS 4
#else
#define jsFCellJSON_PARSE_MAX_PROGRESS_CHARS 4096
#endif

/* Ugh!: Stallen from jsFScanner */
#define jsFCellJSON_IsDigit(c) ((c) & ~(0x7f) ? sii_false : sii_uc_isdigit_latin1((c)))
#define jsFCellJSON_IsHexDigit(c) ((c) & ~(0x7f) ? sii_false : sii_uc_isxdigit_latin1((c)))
#define jsFCellJSON_CharToLong16(c) ((c) >= '0' && (c) <= '9' ? (c) - '0' : ((c) >= 'a' && (c) <= 'z' ? (c) - 'a' + 10 : ((c) >= 'A' && (c) <= 'Z' ? (c) - 'A' + 10 : 0)))
#define jsFCellJSON_Long16ToChar(n) ((n) > 9 ? 'a' + ((n) - 10) : '0' + (n))

static sii_int
jsFCellJSON_ParseJSONString(jsFState *in_js, sii_wchar* in_s, sii_int *inout_chars, jsFCellString *inout_result)
{
    sii_int i, ch, c, diff;
    sii_wchar *p, *pp;

    SII_ASSERT(*inout_chars >= 1 && *in_s == '"');
    SII_UC_SS_INC(in_s, *inout_chars);
    p = pp = in_s;

    while (*inout_chars > 0) {
        ch = *p;
        switch (ch) {
        case '"':  /* End of String */
            diff = p - pp;
            if (!jsFCellString_AppendSS(inout_result, in_js, pp, diff))
                return SII_E_NOMEM;
            --*inout_chars; /* for '"' */
            return SII_E_OK;
        case '\\': /* Escape Sequence */
            diff = p - pp;
            if (!jsFCellString_AppendSS(inout_result, in_js, pp, diff))
                return SII_E_NOMEM;
            SII_UC_SS_INC(p, *inout_chars); /* for '\\' */
            if (*inout_chars == 0)
                return SII_E_INVAL;
            pp = p;
            ch = *p;
            SII_UC_SS_INC(p, *inout_chars); /* for the next character */
            switch (ch) {
                case 'b': ch = '\b'; break;
                case 'f': ch = '\f'; break;
                case 't': ch = '\t'; break;
                case 'r': ch = '\r'; break;
                case 'n': ch = '\n'; break;
                case '\\': case '/': case '"':
                    /* do nothing */
                    break;
                case 'u':
                    if (*inout_chars < 4)
                        return SII_E_INVAL;
                    ch = 0;
                    for (i = 0; i < 4; ++i) {
                        c = *p;
                        if (!jsFCellJSON_IsHexDigit(c)) 
                            return SII_E_INVAL;
                        ch = (ch << 4) + jsFCellJSON_CharToLong16(c);
                        SII_UC_SS_INC(p, *inout_chars);
                    }
                    break;
                default:
                    return SII_E_INVAL;
            }
            if (!jsFCellString_AppendChar(inout_result, in_js, ch))
                return SII_E_NOMEM;
            pp = p;
            break;
        default:
            if (ch <= 0x001F)
                return SII_E_INVAL;
            SII_UC_SS_INC(p, *inout_chars);
            break;
        }
    }

    return SII_E_INVAL;
}

static sii_bool
jsFCellJSON_Method_parse_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_parser, v_remain, v_result, v_reviver, v_root;
    jsFCellJSONParser *parser;
    jsFCellObject *root;
    sii_int remain, stop, new_remain;
    sii_wchar *p;
    sii_int c, rc, len, n;
    sii_bool neg;
    sii_double dbl, dd;
    jsFCellString *cell_str;
    jsFCellObject *error;
    sii_int err_msg_id = jsFState_ERROR_NO_MESSAGE;

    /* Stack (-1) : remain  */
    /* Stack (-2) : parser   */

    v_result = jsFValue_ValueOfError(); /* As default value */
    v_remain = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberIntegerPositive(v_remain));
    v_parser = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsJSONParser(v_parser));
    jsFState_StackDrop(in_js); /* drop remain */
    parser = jsFValue_GetJSONParser(v_parser);
    remain = jsFValue_GetNumberInteger(v_remain);

    len = jsFCellString_Length(parser->fSource);
    p = jsFCellString_GetBuffer(parser->fSource) + (len - remain);
    stop = SII_MAX(0, remain - jsFCellJSON_PARSE_MAX_PROGRESS_CHARS);

cont:
    /* Skip spaces */
    while (remain > stop) {
        c = *p;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            SII_UC_SS_INC(p, remain);
            continue;
        } else {
            break;
        }
    }

    if (remain <= stop) {
        if (remain == 0) {
            if (parser->fState == jsFCellJSON_PARSESTATE_FINISHED)
                goto finish;
            else
                goto unexpected_eoi_exit;
        } else {
            goto save_and_exit;
        }
    }

    switch (parser->fState) {
    case jsFCellJSON_PARSESTATE_VALUE: /* JSONValue */
    case jsFCellJSON_PARSESTATE_VALUE_FIRST_OF_ARRAY: /* JSONValue */
        switch (*p) {
        case '"':  /* JSONString */
            goto string_literal;
        case 't':  /* JSONBooleanLiteral: true */
            if (remain < 4)
                goto unexpected_eoi_exit;
            if (*(p + 1) != 'r' || *(p + 2) != 'u' || *(p + 3) != 'e') 
                goto unexpected_ident_exit;
            SII_UC_SS_FORWARD(p, remain, 4);
            v_result = jsFValue_ValueOfBooleanTrue();
            goto parsed;
        case 'f':  /* JSONBooleanLiteral: false */
            if (remain < 5)
                goto unexpected_eoi_exit;
            if (*(p + 1) != 'a' || *(p + 2) != 'l' || *(p + 3) != 's' || *(p + 4) != 'e') 
                goto unexpected_ident_exit;
            SII_UC_SS_FORWARD(p, remain, 5);
            v_result = jsFValue_ValueOfBooleanFalse();
            goto parsed;
        case 'n':  /* JSONNullLiteral: null */
            if (remain < 4)
                goto unexpected_eoi_exit;
            if (*(p + 1) != 'u' || *(p + 2) != 'l' || *(p + 3) != 'l') 
                goto unexpected_ident_exit;
            SII_UC_SS_FORWARD(p, remain, 4);
            v_result = jsFValue_ValueOfNull();
            goto parsed;
        case '{': /* JSONObject */
            if (!jsFCellJSONParser_StartParsingObject(parser, in_js))
                goto memory_error_exit;
            parser->fState = jsFCellJSON_PARSESTATE_PROPNAME_FIRST;
            SII_UC_SS_INC(p, remain);
            goto cont;
        case '[': /* JSONArray */
            if (!jsFCellJSONParser_StartParsingArray(parser, in_js))
                goto memory_error_exit;
            parser->fState = jsFCellJSON_PARSESTATE_VALUE_FIRST_OF_ARRAY;
            SII_UC_SS_INC(p, remain);
            goto cont;
        case ']':
            if (!jsFCellJSONParser_IsParsingArray(parser))
                goto syntax_error_exit;
            if (parser->fState != jsFCellJSON_PARSESTATE_VALUE_FIRST_OF_ARRAY) 
                goto syntax_error_exit; /* JSON inhibits elided elements */
            SII_UC_SS_INC(p, remain);
            v_result = jsFCellJSONParser_FinishCurrentArray(parser, in_js);
            goto parsed;
        default:
            if (jsFCellJSON_IsDigit(*p) || *p == '-') {  /* JSONNumber */
                goto number_literal;
            }
            goto syntax_error_exit;
        }
        break;
    case jsFCellJSON_PARSESTATE_PROPNAME_FIRST:
    case jsFCellJSON_PARSESTATE_PROPNAME:
        SII_ASSERT(jsFCellJSONParser_IsParsingObject(parser));
        SII_ASSERT(!jsFCellJSONParser_IsPropertyNameParsed(parser));
        switch (*p) {
        case '"':
            goto string_literal;
        case '}':
            if (parser->fState != jsFCellJSON_PARSESTATE_PROPNAME_FIRST)
                goto syntax_error_exit;  /* JSON inhibits trailing comma */
            v_result = jsFCellJSONParser_FinishCurrentObject(parser, in_js);
            SII_UC_SS_INC(p, remain);
            goto parsed;
        default:
            goto syntax_error_exit;
        }
        /* never reach */
        break;
    case jsFCellJSON_PARSESTATE_COLON:
        SII_ASSERT(jsFCellJSONParser_IsParsingObject(parser));
        SII_ASSERT(jsFCellJSONParser_IsPropertyNameParsed(parser));
        if (*p == ':') {
            SII_UC_SS_INC(p, remain);
            parser->fState = jsFCellJSON_PARSESTATE_VALUE;
            goto cont;
        } else {
            goto syntax_error_exit;
        }
        /* never reach */
        break;
    case jsFCellJSON_PARSESTATE_COMMA_OBJECT:
        SII_ASSERT(jsFCellJSONParser_IsParsingObject(parser));
        c = *p;
        SII_UC_SS_INC(p, remain); /* Any valid input consumes one character */
        switch (c) {
        case ',':
            parser->fState = jsFCellJSON_PARSESTATE_PROPNAME;
            goto cont;
        case '}':
            v_result = jsFCellJSONParser_FinishCurrentObject(parser, in_js);
            goto parsed;
        default:
            goto syntax_error_exit;
        }
        /* never reach */
        break;
    case jsFCellJSON_PARSESTATE_COMMA_ARRAY:
        SII_ASSERT(jsFCellJSONParser_IsParsingArray(parser));
        c = *p;
        SII_UC_SS_INC(p, remain); /* Any valid input consumes one character */
        switch (c) {
        case ',':
            parser->fState = jsFCellJSON_PARSESTATE_VALUE;
            goto cont;
        case ']':
            v_result = jsFCellJSONParser_FinishCurrentArray(parser, in_js);
            goto parsed;
        default:
            goto syntax_error_exit;
        }
        /* never reach */
        break;
    case jsFCellJSON_PARSESTATE_FINISHED:
        goto syntax_error_exit;
    default:
        SII_ASSERT(sii_false);
    }

    SII_ASSERT(sii_false);  /* never reach */
    goto cont;

number_literal:
    new_remain = jsutil_parseJSONNumber(p, remain, &neg, &dbl);
    if (new_remain < 0)
        goto syntax_error_exit;
    if (neg)
        dbl = -dbl;
    if (jsFMath_modf(dbl, &dd) == 0.0 && SII_JS_INT_MIN <= dd && dd <= SII_JS_INT_MAX) {
        n = sii_numeric_cast(sii_int, dd);
        if (neg && n == 0) {
            v_result = jsFValue_ValueOfNumberNegativeZero();
        } else {
            v_result = jsFValue_ValueOfNumberInteger(n);
        }
    } else {
        v_result = jsFValue_NumberDoubleToValue(dbl, in_js);
    }
    SII_UC_SS_FORWARD(p, remain, (remain - new_remain));
    goto parsed;

string_literal:
    cell_str = jsFState_NewCellString(in_js, 16);  /* Ugh!: Magic number */
    if (!cell_str)
        goto memory_error_exit;
    new_remain = remain;
    rc = jsFCellJSON_ParseJSONString(in_js, p, &new_remain, cell_str);
    switch (rc) {
    case SII_E_NOMEM:
        goto memory_error_exit;
    case SII_E_INVAL:
        goto syntax_error_exit;
    case SII_E_OK: 
        /* do nothing */
        break;
    default:
        SII_ASSERT(sii_false); /* never reach */
    }
    jsFCellString_TrimToLength(cell_str, in_js);
    v_result = jsFValue_ValueOfString(cell_str);
    SII_UC_SS_FORWARD(p, remain, (remain - new_remain));

    if (parser->fState == jsFCellJSON_PARSESTATE_PROPNAME || parser->fState == jsFCellJSON_PARSESTATE_PROPNAME_FIRST) {
        SII_ASSERT(jsFCellJSONParser_IsParsingObject(parser) && !jsFCellJSONParser_IsPropertyNameParsed(parser));
        jsFCellJSONParser_SetPropertyNameToCurrentObject(parser, v_result);
        parser->fState = jsFCellJSON_PARSESTATE_COLON;
        goto cont;
    }
    /* fall through */

parsed:
    if (jsFValue_Failed(v_result))
        goto memory_error_exit;

    if (jsFCellJSONParser_IsParsingObject(parser)) {
        SII_ASSERT(jsFCellJSONParser_IsPropertyNameParsed(parser));
        if (!jsFCellJSONParser_AppendPropertyToCurrentObject(parser, in_js, v_result))
            goto memory_error_exit;
        parser->fState = jsFCellJSON_PARSESTATE_COMMA_OBJECT;

    } else if (jsFCellJSONParser_IsParsingArray(parser)) {
        if (!jsFCellJSONParser_AppendToCurrentArray(parser, in_js, v_result))
            goto memory_error_exit;
        parser->fState = jsFCellJSON_PARSESTATE_COMMA_ARRAY;

    } else {
        /* finish */
        SII_ASSERT(jsFCellJSONParser_IsEmpty(parser));
        SII_ASSERT(jsFValue_Failed(parser->fResult));
        parser->fResult = v_result;
        parser->fState = jsFCellJSON_PARSESTATE_FINISHED;
    }

    goto cont;

finish:
    SII_ASSERT(!jsFValue_Failed(parser->fResult));
    if (in_nargs >= 2) {
        v_reviver = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsObject(v_reviver) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v_reviver))) {
            jsFState_PushValue(in_js, v_reviver);
            root = jsFState_NewCellObjectObject(in_js, in_js->fObjectLiteralLayoutInfoRoot);
            if (!root || !jsFCellObject_AddPropertyValue(root, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string), jsFProperty_FLAG_NONE, parser->fResult))
                goto memory_error_exit;
            v_root = jsFValue_ValueOfObject(root);
            if (!jsFCellJSONParser_StartWalking(parser, in_js, v_root))
                goto memory_error_exit;
            jsFState_PushValue(in_js, v_root);
            jsFState_PushValue(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string));
            return sii_true;
        }
    }
    jsFState_StackPop(in_js);
    v_result = parser->fResult;
    jsFCellJSONParser_Dispose(parser, jsFState_GlobalState(in_js));
    return jsFState_DoReturn(in_js, v_result);

save_and_exit:
    jsFState_PushNumberInteger(in_js, remain);
    return jsFState_DoJumpRel(in_js, 0);

unexpected_ident_exit:
    err_msg_id = SII_VCID_JSERRMSGID_SyntaxError_UnexpectedIdentifier;
    goto syntax_error_exit;

unexpected_eoi_exit:
    err_msg_id = SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput;
    /* fall through */

syntax_error_exit:
    while (!jsFCellJSONParser_IsEmpty(parser)) {
        jsFCellJSONParser_Drop(parser);
    }
    error = jsFState_NewCellSyntaxErrorObject(in_js, err_msg_id, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;

memory_error_exit:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_common_get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_holder, v_name;
    jsFCellObject *holder;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellFunction *getter;

    /* Stack (-1) : name    */
    /* Stack (-2) : holder  */

    v_name = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
    v_holder = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObject(v_holder));

    holder = jsFValue_GetObject(v_holder);
    err = jsFCellObject_GetRef(holder, in_js, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        goto fatal;

    SII_ASSERT(err == jsFPropertyRef_E_FOUND || err == jsFPropertyRef_E_NOTFOUND);
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (!getter)
            return sii_false;
        jsFState_PushObject(in_js, &getter->b); /* func */
        jsFState_PushValue(in_js, v_holder); /* this */
        return jsFState_DoCall(in_js, 0);
    }
    v = jsFPropertyRef_Get(&propref, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    SII_ASSERT(!jsFValue_IsGetterSetter(v));
    jsFState_PushValue(in_js, v);
    return sii_true;

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

#define jsFCellJSON_Method_parse_03 jsFCellJSON_Method_common_get
    /* From: name (-1),  holder (-2) */
    /* To: value(-1), name(-2), holder(-3) */

static sii_bool
jsFCellJSON_Method_parse_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_val, v_parser;
    jsFCellJSONParser *parser;

    /* Stack (-1) : val     */
    /* Stack (-2) : name    */
    /* Stack (-3) : holder  */
    /* Stack (-4) : reviver */
    /* Stack (-5) : parser  */

    v_val = jsFState_StackGetAt(in_js, -1);
    v_parser = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsJSONParser(v_parser));
    parser = jsFValue_GetJSONParser(v_parser);
    SII_ASSERT(jsFCellJSONParser_IsWalking(parser));

    if (jsFValue_IsObject(v_val)) {
        if (!jsFCellJSONParser_StartWalking(parser, in_js, v_val))
            return sii_false;

        if (jsFCellJSONParser_WalkingIterValid(parser)) {
            jsFState_StackDrop(in_js);
            jsFState_StackSetAt(in_js, -1, jsFCellJSONParser_WalkingIterPeek(parser, in_js));
            jsFState_StackSetAt(in_js, -2, v_val);
            return jsFState_DoJumpRel(in_js, -1);
        }
    }

    return sii_true;
}

static sii_bool
jsFCellJSON_Method_parse_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_holder, v_name, v_val, v_reviver, v_parser;
    jsFCellJSONParser *parser;
    jsFCellString *s;
    sii_word n;

    /* Stack (-1) : val     */
    /* Stack (-2) : name    */
    /* Stack (-3) : holder  */
    /* Stack (-4) : reviver */
    /* Stack (-5) : parser  */

    v_val = jsFState_StackPop(in_js);
    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
    v_holder = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsObject(v_holder));
    v_reviver = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsObject(v_reviver) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v_reviver)));
    v_parser = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsJSONParser(v_parser));
    parser = jsFValue_GetJSONParser(v_parser);
    SII_ASSERT(jsFCellJSONParser_IsWalking(parser));

    /* Make the first argument of the reviver is a string. */
    /* NOTE: Opera 10.62 omits this step and then violates the specification.
             But it may require less space than rigorous browsers. */
    if (jsFValue_IsNumber(v_name)) {
        n = jsFValue_NumberToUInt32(v_name);
        if (n < jsFGlobalStock_MAX_NUMBER_STRING) {
            s = jsFState_StockNumberString(in_js, sii_numeric_cast(sii_int, n));
        } else {
            s = jsFState_NewCellFixedStringUN(in_js, n);
            if (!s)
                return sii_false;
        }
        v_name = jsFValue_ValueOfString(s);
    }
    SII_ASSERT(jsFValue_IsString(v_name));

    /* call reviver */
    jsFState_PushValue(in_js, v_reviver);
    jsFState_PushValue(in_js, v_holder); /* this */
    jsFState_PushValue(in_js, v_name);
    jsFState_PushValue(in_js, v_val);
    return jsFState_DoCall(in_js, 2);
}

static sii_bool
jsFCellJSON_Method_parse_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_revived, v_holder, v_name, v_parser;
    jsFCellObject *holder;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellJSONParser *parser;
    jsFCellFunction *setter;

    /* Stack (-1) : revived */
    /* Stack (-2) : reviver */
    /* Stack (-3) : parser  */

    v_revived = jsFState_StackGetAt(in_js, -1);
    v_parser = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsJSONParser(v_parser));
    parser = jsFValue_GetJSONParser(v_parser);

    SII_ASSERT(jsFCellJSONParser_IsWalking(parser));

    v_holder = jsFCellJSONParser_Top(parser)->fValue;
    v_name = jsFCellJSONParser_WalkingIterPeek(parser, in_js);
    holder = jsFValue_GetObject(v_holder);

    err = jsFCellObject_GetRef(holder, in_js, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        goto fatal;

    SII_ASSERT(err == jsFPropertyRef_E_FOUND || jsFPropertyRef_E_NOTFOUND);
    if (!jsFValue_IsUndefined(v_revived)) {
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            setter = jsFPropertyRef_GetSetter(&propref);
            if (!setter)
                return sii_false;
            jsFState_PushObject(in_js, &setter->b); /* func */
            jsFState_PushValue(in_js, v_holder); /* this */
            jsFState_PushValue(in_js, v_revived);
            return jsFState_DoCall(in_js, 1);
        } else {
            if (!jsFPropertyRef_PutF(&propref, in_js, v_revived, jsFProperty_FLAG_NONE))
                return sii_false;
        }
    } else {
        if (!jsFPropertyRef_Delete(&propref, in_js))
            return sii_false;
    }
    jsFState_PushUndefined(in_js); /* Ugh!: Just a dummy marker. Will be dropped soon. */
    return sii_true;

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_parse_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_revived, v_reviver, v_parser, v_result;
    jsFCellJSONParser *parser;

    /* Stack (-1) : dummy / return value of setter */
    /* Stack (-2) : revived */
    /* Stack (-3) : reviver */
    /* Stack (-4) : parser  */

    jsFState_StackDrop(in_js);
    v_revived = jsFState_StackGetAt(in_js, -1);
    v_reviver = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObject(v_reviver) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v_reviver)));
    v_parser = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsJSONParser(v_parser));
    parser = jsFValue_GetJSONParser(v_parser);

    SII_ASSERT(jsFCellJSONParser_IsWalking(parser));

    jsFCellJSONParser_WalkingIterNext(parser, in_js);
    if (jsFCellJSONParser_WalkingIterValid(parser)) {
        jsFState_StackDrop(in_js);
        jsFState_PushValue(in_js, jsFCellJSONParser_Top(parser)->fValue);
        jsFState_PushValue(in_js, jsFCellJSONParser_WalkingIterPeek(parser, in_js));
        return jsFState_DoJumpRel(in_js, -4);

    } else {
        v_result = jsFCellJSONParser_FinishCurrentWalking(parser);
        if (jsFCellJSONParser_IsWalking(parser)) {
            jsFState_StackDrop(in_js);
            jsFState_PushValue(in_js, jsFCellJSONParser_Top(parser)->fValue);  /* this */
            jsFState_PushValue(in_js, jsFCellJSONParser_WalkingIterPeek(parser, in_js));
            jsFState_PushValue(in_js, v_result);
            return jsFState_DoJumpRel(in_js, -2);
        } else {
            jsFCellJSONParser_Dispose(parser, jsFState_GlobalState(in_js));
            return jsFState_DoReturn(in_js, v_revived);
        }
    }
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellJSON_gParseProcArray[] = {
    jsFCellJSON_Method_parse_00,
    jsFCellJSON_Method_parse_01,
    jsFCellJSON_Method_parse_02,
    jsFCellJSON_Method_parse_03,
    jsFCellJSON_Method_parse_04,
    jsFCellJSON_Method_parse_05,
    jsFCellJSON_Method_parse_06,
    jsFCellJSON_Method_parse_07
};

/*                        */
/* jsFCellJSONStringifier */
/*                        */

#define jsFCellJSONStringifier_Top_(self) (&((self)->fBuffer[(self)->fCurrentLength - 1]))
#define jsFCellJSONStringifier_Drop_(self) ((self)->fCurrentLength--)
#define jsFCellJSONStringifier_IsEmpty_(self) ((self)->fCurrentLength == 0)
#define jsFCellJSONStringifier_DecrementIndent_(self) ((self)->fIndentLevel--)
#define jsFCellJSONStringifier_GetIndentLength_(self) ((self)->fIndentLevel * jsFCellString_Length((self)->fGap))
#define jsFCellJSONStringifier_CurrentHasProperty_(self) (!((self)->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_READY) || ((self)->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_NEED_COMMA))
#define jsFCellJSONStringifier_IsStringifyingObject_(self) ((jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT) || (jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST))

#define jsFCellJSONStringifier_IterPeek_(self, js) (jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT ? jsFValue_ValueOfString(jsFCellObjectPropEnum_IterPeek(jsFCellJSONStringifier_Top((self))->u.PropEnum)) : (jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY ? jsFValue_NumberUInt32ToValue(jsFCellJSONStringifier_Top((self))->u.ArrayIter.fIndex, (js)) : jsFValue_ValueOfString(jsFStringSet_IterPeek(&(self)->fPropertyList, &jsFCellJSONStringifier_Top((self))->u.PropertyListIter))))

/* {{{ */
#ifndef SII_CONFIG_DEBUG
#define jsFCellJSONStringifier_Top(self) jsFCellJSONStringifier_Top_((self))
#define jsFCellJSONStringifier_Drop(self) jsFCellJSONStringifier_Drop_((self))
#define jsFCellJSONStringifier_IsEmpty(self) jsFCellJSONStringifier_IsEmpty_((self))
#define jsFCellJSONStringifier_DecrementIndent(self) jsFCellJSONStringifier_DecrementIndent_((self))
#define jsFCellJSONStringifier_GetIndentLength(self) jsFCellJSONStringifier_GetIndentLength_((self))
#define jsFCellJSONStringifier_CurrentHasProperty(self) jsFCellJSONStringifier_CurrentHasProperty_((self))
#define jsFCellJSONStringifier_IsStringifyingObject(self) jsFCellJSONStringifier_IsStringifyingObject_((self))
#define jsFCellJSONStringifier_IterPeek(self, js) jsFCellJSONStringifier_IterPeek_((self), (js))
#else
static jsFJSONParsingObject *jsFCellJSONStringifier_Top(jsFCellJSONStringifier *self);
static void jsFCellJSONStringifier_Drop(jsFCellJSONStringifier *self);
static sii_bool jsFCellJSONStringifier_IsEmpty(jsFCellJSONStringifier *self);
static void jsFCellJSONStringifier_DecrementIndent(jsFCellJSONStringifier *self);
static sii_int jsFCellJSONStringifier_GetIndentLength(jsFCellJSONStringifier *self);
static sii_bool jsFCellJSONStringifier_CurrentHasProperty(jsFCellJSONStringifier *self);
static sii_bool jsFCellJSONStringifier_IsStringifyingObject(jsFCellJSONStringifier *self);
static jsFValue jsFCellJSONStringifier_IterPeek(jsFCellJSONStringifier *self, jsFState *in_js);
#endif
/* }}} */


#define jsFValueJSONStringifier__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueJSONStringifier__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueJSONStringifier__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueJSONStringifier__ToObject jsFValue__ToObject

#define jsFCellJSONStringifier__ValueVTable { jsFValue_TYPE_JSONSTRINGIFIER, jsFValueJSONStringifier__BooleanValueOf, jsFValueJSONStringifier__PrimitiveToNumber, jsFValueJSONStringifier__PrimitiveToString, jsFValueJSONStringifier__ToObject, }

static void 
jsFCellJSONStringifier_Dispose(jsFCellJSONStringifier *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer) {
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
        self->fBuffer = sii_nil;
        self->fCurrentLength = 0;
        self->fBufferSize = 0;
    }
}

static void
jsFCellJSONStringifier__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellJSONStringifier *o;

    o = sii_down_cast(jsFCellJSONStringifier *, self);
    jsFCellJSONStringifier_Dispose(o, in_gs);
    jsFStringSet_Finalize(&o->fPropertyList, in_gs);
}

static sii_int
jsFCellJSONStringifier__CountChildCells(jsFCell *self)
{
    jsFCellJSONStringifier *o;

    o = sii_down_cast(jsFCellJSONStringifier *, self);
    return (o->fCurrentLength * 2) + 5;
}

static jsFCell **
jsFCellJSONStringifier__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellJSONStringifier *o;
    jsFJSONParsingObject *po;

    o = sii_down_cast(jsFCellJSONStringifier *, self);

    switch (in_n) {
    case 0:
        return sii_reint_cast(jsFCell **, &o->fResult);
    case 1:
        return jsFValue_PGetCellField(&o->fReplacerFunction);
    case 2:
        return sii_reint_cast(jsFCell **, &o->fPropertyName);
    case 3:
        return sii_reint_cast(jsFCell **, &o->fGap);
    case 4:
        return sii_reint_cast(jsFCell **, &o->fIndent);
    default:
        /* through */
        break;
    }

    in_n -= 5;
    SII_ASSERT((in_n / 2) < o->fCurrentLength);
    po = &(o->fBuffer[in_n / 2]);
    switch (SII_POSITIVE_MOD(in_n, 2)) {
    case 0:
        return sii_reint_cast(jsFCell **, &po->fValue);
    case 1:
        switch (po->fType) {
        case jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT:
            return sii_reint_cast(jsFCell **, &po->u.PropEnum);
        case jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST:
        case jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY:
            return sii_nil;
        default:
            SII_ASSERT(sii_false);
            return sii_nil;
        }
    default:
        SII_ASSERT(sii_false);
    }
    return sii_nil;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellJSONStringifier_gVTable = {
    jsFCellJSONStringifier__ValueVTable,
    jsFCellJSONStringifier__Tidy,
    jsFCellJSONStringifier__CountChildCells,
    jsFCellJSONStringifier__GetNthField,
    sii_nil,
};

jsFCellJSONStringifier *
jsFState_NewCellJSONStringifier(jsFState *self)
{
    jsFCellJSONStringifier *obj;

    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellJSONStringifier_gVTable);

    obj->fResult = jsFState_NewCellString(self, 128);  /* Ugh! magic number */
    if (!obj->fResult) {
        return sii_nil;
    }

    obj->fUsePropertyList = sii_false;
    if (!jsFStringSet_InitializeWithCheck(&obj->fPropertyList, self)) {
        return sii_nil;
    }
    obj->fReplacerFunction = jsFValue_ValueOfError();
    obj->fSeparatorFlag &= ~(jsFCellJSONStringifier_SEPARATOR_READY | jsFCellJSONStringifier_SEPARATOR_NEED_COMMA | jsFCellJSONStringifier_SEPARATOR_NEED_INDENT);
    obj->fPropertyName = sii_nil;

    obj->fGap = sii_nil;
    obj->fIndent = jsFState_NewCellString(self, 20); /* Ugh! magic number */
    if (!obj->fIndent) {
        return sii_nil;
    }
    obj->fIndentLevel = 0;
    obj->fPreparedIndentLevel = 0;

    obj->fBuffer = jsFState_AllocGlobalItem(self, sii_sizeof(*obj->fBuffer) * jsFCellJSONStringifier_INIT_BUFSIZE);
    if (!obj->fBuffer) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
    obj->fBufferSize = jsFCellJSONStringifier_INIT_BUFSIZE;
    obj->fCurrentLength = 0;
    return obj;
}

#ifdef SII_CONFIG_DEBUG
static jsFJSONParsingObject *
jsFCellJSONStringifier_Top(jsFCellJSONStringifier *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    return jsFCellJSONStringifier_Top_(self);
}

static void
jsFCellJSONStringifier_Drop(jsFCellJSONStringifier *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    jsFCellJSONStringifier_Drop_(self);
}

static sii_bool
jsFCellJSONStringifier_IsEmpty(jsFCellJSONStringifier *self)
{
    return jsFCellJSONStringifier_IsEmpty_(self);
}

static void
jsFCellJSONStringifier_DecrementIndent(jsFCellJSONStringifier *self)
{
    SII_ASSERT(self->fGap);
    SII_ASSERT(self->fIndentLevel > 0);
    jsFCellJSONStringifier_DecrementIndent_(self);
}

static sii_int
jsFCellJSONStringifier_GetIndentLength(jsFCellJSONStringifier *self)
{
    SII_ASSERT(self->fGap);
    return jsFCellJSONStringifier_GetIndentLength_(self);
}

static sii_bool
jsFCellJSONStringifier_CurrentHasProperty(jsFCellJSONStringifier *self)
{
    return jsFCellJSONStringifier_CurrentHasProperty_(self);
}

static sii_bool
jsFCellJSONStringifier_IsStringifyingObject(jsFCellJSONStringifier *self)
{
    SII_ASSERT(!jsFCellJSONStringifier_IsEmpty(self));
    return jsFCellJSONStringifier_IsStringifyingObject_(self);
}

static jsFValue
jsFCellJSONStringifier_IterPeek(jsFCellJSONStringifier *self, jsFState *in_js)
{
    SII_ASSERT(jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT
            || jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST
            || jsFCellJSONStringifier_Top((self))->fType == jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY);
    return jsFCellJSONStringifier_IterPeek_(self, in_js);
}
#endif /* SII_CONFIG_DEBUG */

static sii_bool
jsFCellJSONStringifier_IsCyclic(jsFCellJSONStringifier *self, jsFValue in_value)
{
    sii_int i;
    SII_ASSERT(jsFValue_IsObject(in_value));

    for (i = 0; i < self->fCurrentLength; ++i) {
        SII_ASSERT(jsFValue_IsObject(self->fBuffer[i].fValue));
        if (jsFValue_GetObject(self->fBuffer[i].fValue) == jsFValue_GetObject(in_value))
            return sii_true;
    }
    return sii_false;
}

static sii_bool
jsFCellJSONStringifier_IncrementIndent(jsFCellJSONStringifier *self, jsFState *in_js)
{
    SII_ASSERT(self->fGap);
    ++self->fIndentLevel;

    SII_ASSERT(jsFCellString_Length(self->fIndent) == jsFCellString_Length(self->fGap) * self->fPreparedIndentLevel);
    SII_ASSERT(self->fIndentLevel <= self->fPreparedIndentLevel + 1);
    if (self->fIndentLevel > self->fPreparedIndentLevel) {
        if (!jsFCellString_AppendFCS(self->fIndent, in_js, self->fGap))
            return sii_false;
        ++self->fPreparedIndentLevel;
    }
    return sii_true;
}

static sii_bool
jsFCellJSONStringifier_Push(jsFCellJSONStringifier *self, jsFState *in_js, jsFValue in_value, jsFCellJSON_ParseType in_type)
{
    jsFJSONParsingObject *p;
    sii_int n;

    SII_ASSERT(jsFValue_IsObject(in_value));

    if (self->fCurrentLength == self->fBufferSize) {
        n = self->fBufferSize * 2;
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * n);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = n;
    }
    p = &self->fBuffer[self->fCurrentLength++];
    p->fValue = in_value;
    p->fType = in_type;
    return sii_true;
}

static sii_bool
jsFCellJSONStringifier_PushObject(jsFCellJSONStringifier *self, jsFState *in_js, jsFValue in_value)
{
    jsFJSONParsingObject *current;

    if (self->fUsePropertyList) {
        if (!jsFCellJSONStringifier_Push(self, in_js, in_value, jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST))
            return sii_false;
        current = jsFCellJSONStringifier_Top(self);
        jsFStringSet_IterHead(&self->fPropertyList, &current->u.PropertyListIter);
    } else {
        if (!jsFCellJSONStringifier_Push(self, in_js, in_value, jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT))
            return sii_false;
        current = jsFCellJSONStringifier_Top(self);
        current->u.PropEnum = jsFState_NewCellObjectPropEnum(in_js, jsFValue_GetObject(in_value), sii_true);
        if (!current->u.PropEnum)
            return sii_false;
        if (!jsFCellObjectPropEnum_IterHead(current->u.PropEnum, in_js))
            return sii_false;
    }

    if (self->fGap) {
        if (!jsFCellJSONStringifier_IncrementIndent(self, in_js))
            return sii_false;
    }
    return sii_true;
}

static sii_bool
jsFCellJSONStringifier_PushArray(jsFCellJSONStringifier *self, jsFState *in_js, jsFValue in_value, jsFValue in_length)
{
    jsFJSONParsingObject *current;

    if (!jsFCellJSONStringifier_Push(self, in_js, in_value, jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY))
        return sii_false;
    current = jsFCellJSONStringifier_Top(self);
    current->u.ArrayIter.fIndex = 0;
    current->u.ArrayIter.fLength = jsFValue_GetUInt32(in_length);

    if (self->fGap) {
        if (!jsFCellJSONStringifier_IncrementIndent(self, in_js))
            return sii_false;
    }
    return sii_true;
}

static void
jsFCellJSONStringifier_SetSeparator(jsFCellJSONStringifier *self, sii_bool in_with_comma)
{
    if (in_with_comma)
        self->fSeparatorFlag |= jsFCellJSONStringifier_SEPARATOR_NEED_COMMA;
    else
        self->fSeparatorFlag &= ~jsFCellJSONStringifier_SEPARATOR_NEED_COMMA;
    if (self->fGap)
        self->fSeparatorFlag |= jsFCellJSONStringifier_SEPARATOR_NEED_INDENT;
    else
        self->fSeparatorFlag &= ~jsFCellJSONStringifier_SEPARATOR_NEED_INDENT;
    self->fSeparatorFlag |= jsFCellJSONStringifier_SEPARATOR_READY;
}

static sii_bool
jsFCellJSONStringifier_FlushSeparator(jsFCellJSONStringifier *self, jsFState *in_js)
{
    SII_ASSERT(self->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_READY);

    if (self->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_NEED_COMMA) {
        if (!jsFCellString_AppendChar(self->fResult, in_js, ','))
            return sii_false;
    }
    if (self->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_NEED_INDENT) {
        if (!jsFCellString_AppendChar(self->fResult, in_js, '\n'))
            return sii_false;
        if (!jsFCellString_AppendSS(self->fResult, in_js, jsFCellString_GetBuffer(self->fIndent), jsFCellJSONStringifier_GetIndentLength(self)))
            return sii_false;
    }
    self->fSeparatorFlag &= ~jsFCellJSONStringifier_SEPARATOR_READY;
    return sii_true;
}

static sii_bool
jsFCellJSONStringifier_IterValid(jsFCellJSONStringifier *self)
{
    jsFJSONParsingObject *current;
    SII_ASSERT(!jsFCellJSONStringifier_IsEmpty(self));

    current = jsFCellJSONStringifier_Top(self);
    if (current->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT) {
        SII_ASSERT(jsFValue_IsObject(current->fValue));
        return jsFCellObjectPropEnum_IterValid(jsFCellJSONStringifier_Top(self)->u.PropEnum);
    } else if (current->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST) {
        SII_ASSERT(jsFValue_IsObject(current->fValue));
        return jsFStringSet_IterValid(&self->fPropertyList, &jsFCellJSONStringifier_Top(self)->u.PropertyListIter);
    } else {
        SII_ASSERT(current->fType == jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY);
        SII_ASSERT(jsFValue_BelongsToArrayClass(current->fValue));
        return (current->u.ArrayIter.fIndex < current->u.ArrayIter.fLength);
    }
}

static void
jsFCellJSONStringifier_IterNext(jsFCellJSONStringifier *self, jsFState *in_js)
{
    jsFJSONParsingObject *current;
    SII_ASSERT(!jsFCellJSONStringifier_IsEmpty(self));

    current = jsFCellJSONStringifier_Top(self);
    if (current->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT) {
        SII_ASSERT(jsFValue_IsObject(current->fValue));
        jsFCellObjectPropEnum_IterNext(jsFCellJSONStringifier_Top(self)->u.PropEnum, in_js);
    } else if (current->fType == jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST) {
        SII_ASSERT(jsFValue_IsObject(current->fValue));
        jsFStringSet_IterNext(&self->fPropertyList, &jsFCellJSONStringifier_Top(self)->u.PropertyListIter);
    } else {
        SII_ASSERT(current->fType == jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY);
        SII_ASSERT(jsFValue_BelongsToArrayClass(current->fValue));
        jsFCellJSONStringifier_Top(self)->u.ArrayIter.fIndex++;
    }
}


/*                */
/* JSON.stringify */
/*                */

/*
 * See ECMA 262 5th 15.12.3 stringify( text [, replacer [, space] ] ) 
 *
 * stringify
 *   00:    Initialize / check the second argument
 *   01-03: Process the second argument: initialize PropertyList 
 *   04-05: Process the third argument: initialize Gap
 *   06:    Call Str() for the root object
 * 
 * The abstract operation Str(key, holder)
 *   07:    1. value = holder[key]
 *   08-09: 2.a. toJSON = value.toJSON   if value is an object
 *   10:    2.b. value = toJSON.apply(value, [key])   if toJSON is a function
 *   11:    3. value = replacer.apply(holder, [key, value])   if replacer is given
 *   12:    4. Convert value to a primitive
 *   13:    5-11. stringify value
 *   15:    - Output stringified value
 *
 * The abstract operation Quote(value)
 *   14:    1-4. quote value
 *
 * The abstract operation JO, JA
 *   16:    Common part of JO and JA
 *   17:    start JO
 *   18-19: start JA
 */

static sii_bool
jsFCellJSON_Method_stringify_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_replacer;
    jsFCellObject *error;
    jsFCellJSONStringifier *stringifier;
    jsFCellObjectPropEnum *propenum;

    if (in_nargs == 0) {
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

    stringifier = jsFState_NewCellJSONStringifier(in_js);
    if (!stringifier)
        goto fatal;
    jsFState_PushValue(in_js, jsFValue_ValueOfJSONStringifier(stringifier));

    if (in_nargs >= 2) {
        v_replacer = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsObject(v_replacer)) {
            if (jsFCellObject_ImplementsCall(jsFValue_GetObject(v_replacer))) {
                stringifier->fReplacerFunction = v_replacer;
            } else if (jsFValue_BelongsToArrayClass(v_replacer)) {
                propenum = jsFState_NewCellObjectPropEnum(in_js, jsFValue_GetObject(v_replacer), sii_true);
                if (!propenum || !jsFCellObjectPropEnum_IterHead(propenum, in_js))
                    goto fatal;
                jsFState_PushValue(in_js, v_replacer);
                jsFState_PushValue(in_js, jsFValue_ValueOfObjectPropEnum(propenum));
                return sii_true;
            }
        }
    }

    return jsFState_DoJumpRel(in_js, 4);

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_stringify_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_replacer, v_stringifier, v_propenum;
    jsFCellJSONStringifier *stringifier;
    jsFCellObjectPropEnum *propenum;
    jsFCellString *name;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellFunction *getter;

    /* Stack(-1) : propenum    */
    /* Stack(-2) : replacer    */
    /* Stack(-3) : stringifier */

    v_propenum = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsObjectPropEnum(v_propenum));
    v_replacer = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObject(v_replacer) && jsFValue_BelongsToArrayClass(v_replacer));
    v_stringifier = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));

    propenum = jsFValue_GetObjectPropEnum(v_propenum);
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);

    if (!jsFCellObjectPropEnum_IterValid(propenum)) {
        SII_ASSERT(stringifier->fGap == sii_nil);
        jsFState_StackDrop(in_js);  /* drop propenum */
        jsFState_StackDrop(in_js);  /* drop replacer */
        stringifier->fUsePropertyList = sii_true;
        return jsFState_DoJumpRel(in_js, 3);
    }

    name = jsFCellObjectPropEnum_IterPeek(propenum);
    err = jsFCellObject_GetRef(jsFValue_GetObject(v_replacer), in_js, jsFValue_ValueOfString(name), &propref);
    switch (err) {
    case jsFPropertyRef_E_FOUND:
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter) {
                jsFState_PushObject(in_js, &getter->b); /* func */
                jsFState_PushValue(in_js, v_replacer); /* this */
                return jsFState_DoCall(in_js, 0);
            } else {
                jsFCellObjectPropEnum_IterNext(propenum, in_js);
                return jsFState_DoJumpRel(in_js, 0);
            }
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        SII_ASSERT(!jsFValue_IsGetterSetter(v));
        jsFState_PushValue(in_js, v);
        return sii_true;
    case jsFPropertyRef_E_NOTFOUND:
        jsFCellObjectPropEnum_IterNext(propenum, in_js);
        return jsFState_DoJumpRel(in_js, 0);
    case jsFPropertyRef_E_FATAL:
    default:
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
}

static sii_bool
jsFCellJSON_Method_stringify_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_replacer, v_item, v_stringifier, v_propenum;
    jsFCellJSONStringifier *stringifier;
    jsFCellObjectPropEnum *propenum;

    /* Stack(-1) : a value in replacer  */
    /* Stack(-2) : propenum             */
    /* Stack(-3) : replacer             */
    /* Stack(-4) : stringifier          */

    v = jsFState_StackGetAt(in_js, -1);
    v_propenum = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObjectPropEnum(v_propenum));
    v_replacer = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(v_replacer) && jsFValue_BelongsToArrayClass(v_replacer));
    v_stringifier = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    jsFState_StackDrop(in_js);

    propenum = jsFValue_GetObjectPropEnum(v_propenum);
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);
    SII_ASSERT(jsFCellObjectPropEnum_IterValid(propenum));

    v_item = jsFValue_ValueOfUndefined();
    if (jsFValue_IsString(v)) {
        v_item = v;
    } else if (jsFValue_IsNumber(v)) {
        v_item = jsFValue_PrimitiveToString(v, in_js);
        if (jsFValue_Failed(v_item)) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
    } else if (jsFValue_IsObject(v)) {
        if (jsFValue_BelongsToStringClass(v) || jsFValue_BelongsToNumberClass(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
    }

    if (!jsFValue_IsUndefined(v_item)){
        SII_ASSERT(jsFValue_IsString(v_item));
        if (!jsFStringSet_Append(&stringifier->fPropertyList, in_js, jsFValue_GetString(v_item))) {
            return sii_false;
        }
    }

    jsFCellObjectPropEnum_IterNext(propenum, in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellJSON_Method_stringify_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_item, v_stringifier, v_propenum;
    jsFCellJSONStringifier *stringifier;
    jsFCellObjectPropEnum *propenum;

    /* Stack(-1) : a value in replacer  */
    /* Stack(-2) : propenum             */
    /* Stack(-3) : replacer             */
    /* Stack(-4) : stringifier          */

    v_item = jsFState_StackGetAt(in_js, -1);
    v_propenum = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObjectPropEnum(v_propenum));
    v_stringifier = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));

    propenum = jsFValue_GetObjectPropEnum(v_propenum);
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);
    SII_ASSERT(jsFCellObjectPropEnum_IterValid(propenum));

    if (!jsFValue_IsUndefined(v_item)){
        SII_ASSERT(jsFValue_IsString(v_item));
        if (!jsFStringSet_Append(&stringifier->fPropertyList, in_js, jsFValue_GetString(v_item)))
            return sii_false;
    }

    jsFState_StackDrop(in_js);
    jsFCellObjectPropEnum_IterNext(propenum, in_js);
    return jsFState_DoJumpRel(in_js, -2);
}

static sii_bool
jsFCellJSON_Method_stringify_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_space;

    /* Stack(-1) : stringifier          */

    if (in_nargs < 3) {
        return jsFState_DoJumpRel(in_js, 2);
    }

    v_space = jsFState_GetArgument(in_js, 2);
    if (jsFValue_IsObject(v_space)) {
        if (jsFValue_BelongsToNumberClass(v_space)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
            jsFState_PushValue(in_js, v_space);
            return jsFState_DoCall(in_js, 0);
        } else if (jsFValue_BelongsToStringClass(v_space)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v_space);
            return jsFState_DoCall(in_js, 0);
        }
    }

    jsFState_PushValue(in_js, v_space);
    return sii_true;
}

static sii_bool
jsFCellJSON_Method_stringify_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue  v_stringifier, v_space;
    jsFCellJSONStringifier *stringifier;
    jsFCellString *s;
    sii_int i, n;

    /* Stack(-1) : space       */
    /* Stack(-2) : stringifier */

    v_space = jsFState_StackGetAt(in_js, -1);
    v_stringifier = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);
    SII_ASSERT(in_nargs >= 3);

    s = sii_nil;
    if (jsFValue_IsNumber(v_space)) {
        if (!jsFValue_PrimitiveToInteger(v_space, in_js, &n))
            goto fatal;
        n = SII_MIN(10, n);   /* Ten is required by the specification. */
        s = jsFState_NewCellString(in_js, n);
        if (!s)
            goto fatal;
        for (i = 0; i < n; ++i)
            SII_VERIFY(jsFCellString_AppendChar(s, in_js, ' '));  /* Never fail since we have allocated enough space. */
    } else if (jsFValue_IsString(v_space)) {
        s = jsFValue_GetString(v_space);
        if (jsFCellString_Length(s) > 10) {   /* Ten is required by the specification. */
            s = jsFCellString_MakeSubstring(s, in_js, 0, 10);
            if (!s)
                goto fatal;
        }
    } else {
        /* do nothing: we use sii_nil instead of `the empty String' in the specification */
    }

    if (s && jsFCellString_Length(s) > 0) {
        stringifier->fGap = s;
    } else {
        SII_ASSERT(stringifier->fGap == sii_nil);
    }
    jsFState_StackDrop(in_js); /* drop space */
    return sii_true;

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_stringify_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_stringifier, v_wrapper, v_obj;
    jsFCellJSONStringifier *stringifier;
    jsFCellObject *wrapper;
    jsFJSONParsingObject *current;

    /* Stack(-2) : stringifier          */

    v_stringifier = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);

    v_obj = jsFState_GetArgument(in_js, 0);
    wrapper = jsFState_NewCellObjectObject(in_js, in_js->fObjectLiteralLayoutInfoRoot);
    if (!wrapper || !jsFCellObject_AddPropertyValue(wrapper, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string), jsFProperty_FLAG_NONE, v_obj))
        goto fatal;
    v_wrapper = jsFValue_ValueOfObject(wrapper);

    if (!jsFCellJSONStringifier_Push(stringifier, in_js, v_wrapper, jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT))
        goto fatal;
    current = jsFCellJSONStringifier_Top(stringifier);
    current->u.PropEnum = jsFState_NewCellObjectPropEnum(in_js, wrapper, sii_true);
    if (!current->u.PropEnum)
        goto fatal;
    if (!jsFCellObjectPropEnum_IterHead(current->u.PropEnum, in_js))
        goto fatal;

    jsFState_PushValue(in_js, v_wrapper);
    jsFState_PushValue(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string));
    jsFState_PushValue(in_js, v_obj);
    return jsFState_DoJumpRel(in_js, 2);

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

#define jsFCellJSON_Method_stringify_07 jsFCellJSON_Method_common_get
    /* From: name (-1),  holder (-2) */
    /* To: value (-1), name (-2), holder (-3) */

static sii_bool
jsFCellJSON_Method_stringify_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_value;

    /* Stack(-1) : value        */
    /* Stack(-2) : key          */
    /* Stack(-3) : holder       */
    /* Stack(-4) : stringifier  */

    v_value = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsObject(v_value)) {
        jsFState_PushValue(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toJSON));
        return sii_true;
    }

    return jsFState_DoJumpRel(in_js, 3);
}

#define jsFCellJSON_Method_stringify_09 jsFCellJSON_Method_common_get
    /* From: "toJSON" (-1),  value (-2) */
    /* To: toJSON (-1), "toJSON" (-2), value (-3) */

static sii_bool
jsFCellJSON_Method_stringify_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_value, v_toJSON, v_key;

    /* Stack(-1) : toJSON       */
    /* Stack(-2) : "toJSON"     */
    /* Stack(-3) : value        */
    /* Stack(-4) : key          */
    /* Stack(-5) : holder       */
    /* Stack(-6) : stringifier  */

    v_toJSON = jsFState_StackGetAt(in_js, -1);
    v_value = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(v_value));
    v_key = jsFState_StackGetAt(in_js, -4);
    jsFState_StackDrop(in_js); /* drop toJSON */
    jsFState_StackDrop(in_js); /* drop "toJSON" */

    if (jsFValue_IsObject(v_toJSON) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v_toJSON))) {
        jsFState_StackDrop(in_js); /* drop value */
        jsFState_PushValue(in_js, v_toJSON); /* func */
        jsFState_PushValue(in_js, v_value); /* this */
        jsFState_PushValue(in_js, v_key);
        return jsFState_DoCall(in_js, 1);
    }

    return sii_true;
}

static sii_bool
jsFCellJSON_Method_stringify_11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_value, v_key, v_holder, v_stringifier;
    jsFCellJSONStringifier *stringifier;

    /* Stack(-1) : value        */
    /* Stack(-2) : key          */
    /* Stack(-3) : holder       */
    /* Stack(-4) : stringifier  */

    v_stringifier = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);

    if (!jsFValue_Failed(stringifier->fReplacerFunction)) {
        v_value = jsFState_StackGetAt(in_js, -1); 
        v_key = jsFState_StackGetAt(in_js, -2);
        v_holder = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(v_holder));
        jsFState_StackDrop(in_js); /* drop value */
        jsFState_PushValue(in_js, stringifier->fReplacerFunction);
        jsFState_PushValue(in_js, v_holder);
        jsFState_PushValue(in_js, v_key);
        jsFState_PushValue(in_js, v_value);
        return jsFState_DoCall(in_js, 2);
    }

    return sii_true;
}

static sii_bool
jsFCellJSON_Method_stringify_12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_value;

    /* Stack(-1) : value        */
    /* Stack(-2) : key          */
    /* Stack(-3) : holder       */
    /* Stack(-4) : stringifier  */

    v_value = jsFState_StackGetAt(in_js, -1); 
    jsFState_StackDrop(in_js); /* drop value */
    jsFState_StackDrop(in_js); /* drop key */
    jsFState_StackDrop(in_js); /* drop holder */

    if (jsFValue_IsObject(v_value)) {
        if (jsFValue_BelongsToNumberClass(v_value)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
            jsFState_PushValue(in_js, v_value);
            return jsFState_DoCall(in_js, 0);
        } else if (jsFValue_BelongsToStringClass(v_value)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v_value);
            return jsFState_DoCall(in_js, 0);
        } else if (jsFValue_BelongsToBooleanClass(v_value)) {
            v_value = jsFValue_GetBooleanObject(v_value)->fBoolean;
        }
    }
    jsFState_PushValue(in_js, v_value);
    return sii_true;
}

static sii_bool
jsFCellJSON_Method_stringify_13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_value, v_stringifier;
    jsFCellJSONStringifier *stringifier;

    /* Stack(-1) : value        */
    /* Stack(-2) : stringifier  */

    v_value = jsFState_StackGetAt(in_js, -1); 
    v_stringifier = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);

    if (jsFValue_IsNull(v_value)) {
        jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_null));
    } else if (jsFValue_IsBooleanTrue(v_value)) {
        jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_true));
    } else if (jsFValue_IsBooleanFalse(v_value)) {
        jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_false));
    } else if (jsFValue_IsString(v_value)) {
        jsFState_PushUndefined(in_js);  /* push undefined to adjust the stack and to notify that v_value is not quoted by Quote() yet. */
    } else if (jsFValue_IsNumber(v_value)) {
        if (jsFValue_IsNumberFinite(v_value)) {
            v = jsFValue_PrimitiveToString(v_value, in_js);
            if (jsFValue_Failed(v))
                goto fatal;
            jsFState_PushValue(in_js, v);
        } else {
            jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_null));
        }
    } else if (jsFValue_IsObject(v_value) && !jsFCellObject_ImplementsCall(jsFValue_GetObject(v_value))) {
        jsFState_PushUndefined(in_js); /* push undefined to adjust the stack and to notify that v_value is not stringified yet. */
    } else {
        if (jsFCellJSONStringifier_IsStringifyingObject(stringifier)) {
            jsFState_StackDrop(in_js); /* drop value */
            jsFCellJSONStringifier_IterNext(stringifier, in_js);
            return jsFState_DoJumpRel(in_js, 3);
        } else {
            jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_null));
        }
    }

    if (stringifier->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_READY) {
        if (!jsFCellJSONStringifier_FlushSeparator(stringifier, in_js))
            goto fatal;
    }
    if (stringifier->fPropertyName) {
        jsFState_PushValue(in_js, v_stringifier);
        jsFState_PushValue(in_js, jsFValue_ValueOfString(stringifier->fPropertyName));
        jsFState_PushNumberInteger(in_js, jsFCellString_Length(stringifier->fPropertyName));
        return sii_true;
    }
    jsFState_PushBoolean(in_js, sii_false);  /* marker to indicate skip quote */
    return jsFState_DoJumpRel(in_js, 2);

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

#ifdef SII_CONFIG_DEBUG
#define jsFCellJSON_STRINGIFY_MAX_PROGRESS_CHARS 4
#else
#define jsFCellJSON_STRINGIFY_MAX_PROGRESS_CHARS 4096
#endif

static sii_bool
jsFCellJSON_Method_stringify_14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* ECMA 262 5th 15.12.3 stringify(), The abstract operation Quote(value) */

    jsFValue v_remain, v_value, v_stringifier;
    jsFCellJSONStringifier *stringifier;
    sii_int remain, len, stop, n, i;
    sii_wchar *p, *pp;
    sii_wchar c, ch;

    /* Stack(-1) : remain       */
    /* Stack(-2) : value        */
    /* Stack(-3) : stringifier  */

    v_remain = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberIntegerPositive(v_remain));  /* Ugh! Is there more suitable type? */
    v_value = jsFState_StackGetAt(in_js, -2);
    v_stringifier = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    remain = jsFValue_GetNumberInteger(v_remain);
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);
    jsFState_StackDrop(in_js); /* drop remain */

    SII_ASSERT(jsFValue_IsString(v_value));
    len = jsFCellString_Length(jsFValue_GetString(v_value));
    p = jsFCellString_GetBuffer(jsFValue_GetString(v_value));
    SII_ASSERT(remain <= len);
    p += len - remain;

    if (len == remain) {
        if (!jsFCellString_AppendChar(stringifier->fResult, in_js, '"'))
            goto fatal;
    }

    pp = p;
    stop = SII_MAX(0, remain - jsFCellJSON_STRINGIFY_MAX_PROGRESS_CHARS);
    while (remain > stop) {
        c = *p;
        switch (c) {
        case '"': case '\\': ch = c; break;
        case '\b': ch = 'b'; break;
        case '\n': ch = 'n'; break;
        case '\f': ch = 'f'; break;
        case '\r': ch = 'r'; break;
        case '\t': ch = 't'; break;
        default:
            if (c < ' ') {
                if (!jsFCellString_AppendSS(stringifier->fResult, in_js, pp, p - pp))
                    goto fatal;
                if (!jsFCellString_AppendChar(stringifier->fResult, in_js, '\\'))
                    goto fatal;
                if (!jsFCellString_AppendChar(stringifier->fResult, in_js, 'u'))
                    goto fatal;
                for (i = 0; i < 4; ++i) {
                    n = (c >> (3 - i) * 4) & 0xF;
                    ch = jsFCellJSON_Long16ToChar(n);
                    if (!jsFCellString_AppendChar(stringifier->fResult, in_js, ch))
                        goto fatal;
                }
                SII_UC_SS_INC(p, remain);
                pp = p;
            } else {
                SII_UC_SS_INC(p, remain);
            }
            continue;
        }
        if (!jsFCellString_AppendSS(stringifier->fResult, in_js, pp, p - pp))
            goto fatal;
        if (!jsFCellString_AppendChar(stringifier->fResult, in_js, '\\'))
            goto fatal;
        if (!jsFCellString_AppendChar(stringifier->fResult, in_js, ch))
            goto fatal;
        SII_UC_SS_INC(p, remain);
        pp = p;
    }

    if (pp < p) {
        if (!jsFCellString_AppendSS(stringifier->fResult, in_js, pp, p - pp))
            goto fatal;
    }

    if (remain == 0) {
        /* finish */
        if (!jsFCellString_AppendChar(stringifier->fResult, in_js, '"'))
            goto fatal;
        jsFState_StackDrop(in_js); /* drop value */
        jsFState_StackDrop(in_js); /* drop stringifier */
        jsFState_PushBoolean(in_js, sii_true);  /* marker to indicate come from quote */
        return sii_true;
    } else {
        jsFState_PushNumberInteger(in_js, remain);
        return jsFState_DoJumpRel(in_js, 0);
    }

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_stringify_15(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* After Quote() */

    jsFValue v, v_value, v_stringifier, v_from_quote;
    jsFCellJSONStringifier *stringifier;
    sii_bool yet;

    /* Stack(-1) : from_quote     */  /* true if we came here through Quote() (jsFCellJSON_Method_stringify_14) */
    /* Stack(-2) : str/undefined  */  /* The stringified version of value(Stack(-2)) when it is simple. Otherwise undefined. */
    /* Stack(-3) : value          */
    /* Stack(-4) : stringifier    */

    v_from_quote = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsBoolean(v_from_quote));
    v = jsFState_StackGetAt(in_js, -2);  SII_ASSERT(jsFValue_IsString(v) || jsFValue_IsUndefined(v));
    v_value = jsFState_StackGetAt(in_js, -3); 
    v_stringifier = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);
    jsFState_StackDrop(in_js); /* drop from_quote */

    yet = (stringifier->fPropertyName != sii_nil) || jsFValue_IsBooleanFalse(v_from_quote);

    if (stringifier->fPropertyName) {
        /* After quoting a property name. */
        SII_ASSERT(jsFValue_IsBooleanTrue(v_from_quote));

        stringifier->fPropertyName = sii_nil;

        if (!jsFCellString_AppendChar(stringifier->fResult, in_js, ':'))
            goto fatal;
        if (stringifier->fGap) {
            if (!jsFCellString_AppendChar(stringifier->fResult, in_js, ' '))
                goto fatal;
        }
    }

    if (yet) {
        if (jsFValue_IsString(v)) {
            /* v_value is simple and already stringified as v */
            if (!jsFCellString_AppendFCS(stringifier->fResult, in_js, jsFValue_GetString(v)))
                goto fatal;
            jsFState_StackDrop(in_js); /* drop str/undefined */
            jsFState_StackDrop(in_js); /* drop value */
            jsFCellJSONStringifier_IterNext(stringifier, in_js);
            return sii_true;
        } else {
            /* v_value is not simple and not stringified yet. */
            SII_ASSERT(jsFValue_IsString(v_value) ||
                       (jsFValue_IsObject(v_value) && !jsFCellObject_ImplementsCall(jsFValue_GetObject(v_value))));  /* See _Method_stringify_13 */
            if (jsFValue_IsString(v_value)) {
                jsFState_PushValue(in_js, v_stringifier);
                jsFState_PushValue(in_js, v_value);
                jsFState_PushNumberInteger(in_js, jsFCellString_Length(jsFValue_GetString(v_value)));
                return jsFState_DoJumpRel(in_js, -1);
            } else {
                jsFState_StackDrop(in_js); /* drop str/undefined */
                if (jsFValue_BelongsToArrayClass(v_value)) {
                    jsFState_PushValue(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));
                    return jsFState_DoJumpRel(in_js, 3);
                } else {
                    return jsFState_DoJumpRel(in_js, 2);
                }
            }
        }
    } else {
        /* After quotintg a string value */
        jsFState_StackDrop(in_js); /* drop str/undefined */
        jsFState_StackDrop(in_js); /* drop value */
        jsFCellJSONStringifier_IterNext(stringifier, in_js);
        return sii_true;
    }

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_stringify_16(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_stringifier, v_key, v_result;
    jsFCellJSONStringifier *stringifier;
    jsFJSONParsingObject *current;
    sii_wchar close_char;

    /* Stack(-1) : stringifier    */

    v_stringifier = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);

    /* After stringify a value */

    if (!jsFCellJSONStringifier_IterValid(stringifier)) {
        if (stringifier->fCurrentLength > 1) {
            if (stringifier->fGap) {
                jsFCellJSONStringifier_DecrementIndent(stringifier);
                if (jsFCellJSONStringifier_CurrentHasProperty(stringifier)) {
                    jsFCellJSONStringifier_SetSeparator(stringifier, sii_false);
                    if (!jsFCellJSONStringifier_FlushSeparator(stringifier, in_js))
                        goto fatal;
                }
            }
            close_char = jsFCellJSONStringifier_IsStringifyingObject(stringifier) ? '}' : ']';
            if (!jsFCellString_AppendChar(stringifier->fResult, in_js, close_char))
                goto fatal;
            jsFCellJSONStringifier_Drop(stringifier);
            jsFCellJSONStringifier_SetSeparator(stringifier, sii_true);
            stringifier->fPropertyName = sii_nil;
            jsFCellJSONStringifier_IterNext(stringifier, in_js);
            return jsFState_DoJumpRel(in_js, 0);
        } else {
            jsFCellString_TrimToLength(stringifier->fResult, in_js);
            v_result = (jsFCellString_Length(stringifier->fResult) > 0) ? jsFValue_ValueOfString(stringifier->fResult) : jsFValue_ValueOfUndefined();
            jsFCellJSONStringifier_Dispose(stringifier, jsFState_GlobalState(in_js));
            return jsFState_DoReturn(in_js, v_result);
        }
    } else {
        if (!(stringifier->fSeparatorFlag & jsFCellJSONStringifier_SEPARATOR_READY)) {
            jsFCellJSONStringifier_SetSeparator(stringifier, sii_true);
        }
        v_key = jsFCellJSONStringifier_IterPeek(stringifier, in_js);
        if (jsFValue_Failed(v_key))
            goto fatal;
        if (jsFValue_IsString(v_key)) {
            SII_ASSERT(jsFCellJSONStringifier_IsStringifyingObject(stringifier));
            stringifier->fPropertyName = jsFValue_GetString(v_key);
        }
        current = jsFCellJSONStringifier_Top(stringifier);
        jsFState_PushValue(in_js, current->fValue);
        jsFState_PushValue(in_js, v_key);
        return jsFState_DoJumpRel(in_js, -9);
    }

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

static sii_bool
jsFCellJSON_Method_stringify_17(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_value, v_stringifier;
    jsFCellJSONStringifier *stringifier;
    jsFCellObject *error;

    /* Stack(-1) : value          */
    /* Stack(-2) : stringifier    */

    v_value = jsFState_StackGetAt(in_js, -1);  SII_ASSERT(jsFValue_IsObject(v_value) && !jsFCellObject_BelongsToArrayClass(jsFValue_GetObject(v_value)));
    v_stringifier = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);

    /* JO */

    if (jsFCellJSONStringifier_IsCyclic(stringifier, v_value)) {
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

    if (!jsFCellJSONStringifier_PushObject(stringifier, in_js, v_value))
        goto fatal;
    if (!jsFCellString_AppendChar(stringifier->fResult, in_js, '{'))
        goto fatal;
    jsFCellJSONStringifier_SetSeparator(stringifier, sii_false);
    jsFState_StackDrop(in_js); /* drop value */
    return jsFState_DoJumpRel(in_js, -1);

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

#define jsFCellJSON_Method_stringify_18 jsFCellJSON_Method_common_get
    /* From: "length" (-1),  value (-2) */
    /* To: length (-1), "length" (-2), value (-3) */

static sii_bool
jsFCellJSON_Method_stringify_19(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_value, v_stringifier, v_length;
    jsFCellJSONStringifier *stringifier;
    jsFCellObject *error;

    /* Stack(-1) : length         */
    /* Stack(-2) : "length"       */
    /* Stack(-3) : value          */
    /* Stack(-4) : stringifier    */

    v_length = jsFState_StackGetAt(in_js, -1);  SII_ASSERT(jsFValue_IsArrayLength(v_length));  /* We can assume v_length is a number since length of Array cannot be overridden. */
    v_value = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_IsObject(v_value) && jsFCellObject_BelongsToArrayClass(jsFValue_GetObject(v_value)));
    v_stringifier = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsJSONStringifier(v_stringifier));
    stringifier = jsFValue_GetJSONStringifier(v_stringifier);
    jsFState_StackDrop(in_js); /* drop length */
    jsFState_StackDrop(in_js); /* drop "length" */

    /* JA */

    if (jsFCellJSONStringifier_IsCyclic(stringifier, v_value)) {
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

    if (!jsFCellJSONStringifier_PushArray(stringifier, in_js, v_value, v_length))
        goto fatal;
    if (!jsFCellString_AppendChar(stringifier->fResult, in_js, '['))
        goto fatal;
    jsFCellJSONStringifier_SetSeparator(stringifier, sii_false);
    jsFState_StackDrop(in_js); /* drop value */
    return jsFState_DoJumpRel(in_js, -3);

fatal:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellJSON_gStringifyProcArray[] = {
    jsFCellJSON_Method_stringify_00,
    jsFCellJSON_Method_stringify_01,
    jsFCellJSON_Method_stringify_02,
    jsFCellJSON_Method_stringify_03,
    jsFCellJSON_Method_stringify_04,
    jsFCellJSON_Method_stringify_05,
    jsFCellJSON_Method_stringify_06,
    jsFCellJSON_Method_stringify_07,
    jsFCellJSON_Method_stringify_08,
    jsFCellJSON_Method_stringify_09,
    jsFCellJSON_Method_stringify_10,
    jsFCellJSON_Method_stringify_11,
    jsFCellJSON_Method_stringify_12,
    jsFCellJSON_Method_stringify_13,
    jsFCellJSON_Method_stringify_14,
    jsFCellJSON_Method_stringify_15,
    jsFCellJSON_Method_stringify_16,
    jsFCellJSON_Method_stringify_17,
    jsFCellJSON_Method_stringify_18,
    jsFCellJSON_Method_stringify_19
};

sii_bool
jsFCellJSON_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_METHOD(self, in_js, parse, jsFCellJSON_gParseProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, stringify, jsFCellJSON_gStringifyProcArray, sii_nil, 3);
    return sii_true;
}
