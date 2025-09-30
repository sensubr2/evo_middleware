/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                  */
/* jsFPropertyTable */
/*                  */

#define jsFPropertyTable_CHUNK_SIZE 4

#define jsFPropertyTable_HashIndex(s) (sii_reint_cast(sii_word, jsFCellString_FixedStringHash(s)) % jsFPropertyTable_HASH_SIZE)

jsFPropertyTable *
jsFPropertyTable_Alloc(jsFState *in_js)
{
    jsFPropertyTable *table;
    sii_int i;

    table = jsFState_AllocGlobalItem(in_js, SII_OFFSETOF(jsFPropertyTable, fBuffer) + sii_sizeof(jsFProperty) * jsFPropertyTable_CHUNK_SIZE);
    if (!table) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_nil;
    }
    table->fBufferSize = jsFPropertyTable_CHUNK_SIZE;
    table->fCurrentLength = 0;
    table->fNDeletedSlots = 0;
    for (i = 0; i < jsFPropertyTable_HASH_SIZE; i++)
        table->fHashTable[i] = -1;
    return table;
}

void
jsFPropertyTable_Free(jsFPropertyTable *self, jsFGlobalState *in_gs)
{
    SII_ASSERT(self);
    jsFGlobalState_FreeItem(in_gs, self);
}

jsFPropertyTable *
jsFPropertyTable_AddProperty(jsFPropertyTable *self, jsFState *in_js, sii_int in_flag, jsFCellString *in_name, jsFValue in_value)
{
    void *p;
    jsFProperty *prop;
    sii_int i, idx, sz;

    if (self->fCurrentLength == self->fBufferSize) {
        if (self->fNDeletedSlots != 0) {
            self->fNDeletedSlots--;
            for (prop = &self->fBuffer[0], i = 0; i < self->fCurrentLength; prop++, i++) {
                if (prop->fPropName == sii_nil)
                    break;
            }
            SII_ASSERT(i < self->fCurrentLength);
        } else {
            sz = self->fBufferSize + jsFPropertyTable_CHUNK_SIZE;
            p = jsFState_ReallocGlobalItem(in_js, self, SII_OFFSETOF(jsFPropertyTable, fBuffer) + sii_sizeof(jsFProperty) * self->fCurrentLength, SII_OFFSETOF(jsFPropertyTable, fBuffer) + sii_sizeof(jsFProperty) * sz);
            if (!p) {
                jsFState_SetLastError(in_js, jsFState_E_FATAL);
                return sii_nil;
            }
            self = p;
            self->fBufferSize = sz;
            i = self->fCurrentLength++;
        }
    } else {
        i = self->fCurrentLength++;
    }
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    SII_ASSERT(jsFPropertyTable_FindPropertyIndex(self, in_name) == jsFPropertyTable_INVALID_INDEX);
#endif
    prop = &self->fBuffer[i];
    prop->fPropFlag = in_flag;
    prop->fPropName = in_name;
    prop->fPropValue = in_value;

    idx = jsFPropertyTable_HashIndex(prop->fPropName);
    prop->fNext = self->fHashTable[idx];
    self->fHashTable[idx] = i;

    return self;
}

sii_int
jsFPropertyTable_FindPropertyIndex(jsFPropertyTable *self, jsFCellString *in_name)
{
    sii_int prop_idx, prev_idx, idx;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(self);
    SII_ASSERT(jsFCellString_IsFixedString(in_name));
#endif
    idx = jsFPropertyTable_HashIndex(in_name);
    prop_idx = self->fHashTable[idx];
    prev_idx = jsFPropertyTable_INVALID_INDEX;
    while (prop_idx != jsFPropertyTable_INVALID_INDEX) {
        if (in_name == self->fBuffer[prop_idx].fPropName) {
            /* sort as Most Recently Used (MRU) list */
            if (prev_idx != jsFPropertyTable_INVALID_INDEX) {
                self->fBuffer[prev_idx].fNext = self->fBuffer[prop_idx].fNext;
                self->fBuffer[prop_idx].fNext = self->fHashTable[idx];
                self->fHashTable[idx] = prop_idx;
            }
            return prop_idx;
        }
        prev_idx = prop_idx;
        prop_idx = self->fBuffer[prop_idx].fNext;
    }

    return jsFPropertyTable_INVALID_INDEX;
}

jsFProperty *
jsFPropertyTable_FindProperty(jsFPropertyTable *self, jsFCellString *in_name, sii_int *out_index)
{
    sii_int index;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(self);
#endif
    index = jsFPropertyTable_FindPropertyIndex(self, in_name);
    *out_index = index;
    if (index != jsFPropertyTable_INVALID_INDEX)
        return &self->fBuffer[index];
    else
        return sii_nil;
}

void
jsFPropertyTable_DeleteProperty(jsFPropertyTable *self, sii_int in_index)
{
    sii_int prop_idx, prev_idx, idx;
    jsFProperty *prop;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(self);
    SII_ASSERT(in_index != jsFPropertyTable_INVALID_INDEX);
#endif
    prop = &self->fBuffer[in_index];
    idx = jsFPropertyTable_HashIndex(prop->fPropName);
    prop_idx = self->fHashTable[idx];
    prev_idx = jsFPropertyTable_INVALID_INDEX;
    while (in_index != prop_idx) {
        prev_idx = prop_idx;
        prop_idx = self->fBuffer[prop_idx].fNext;
#ifdef SLIM_CONFIG_USE_DEBUG
        SII_ASSERT(prop_idx < self->fCurrentLength);
#endif
    }
    if (prev_idx != jsFPropertyTable_INVALID_INDEX)
        self->fBuffer[prev_idx].fNext = self->fBuffer[prop_idx].fNext;
    else
        self->fHashTable[idx] = self->fBuffer[prop_idx].fNext;

    prop->fPropName = sii_nil;
    prop->fPropValue = jsFValue_ValueOfVoid();
        /* this value should be always set because GC marks this value */
    self->fNDeletedSlots++;
}

jsFCell **
jsFPropertyTable_GetNthField(jsFPropertyTable *self, sii_int in_n)
{
    jsFProperty *prop;

    prop = &self->fBuffer[in_n / 2];
    if (SII_POSITIVE_MOD_P2(in_n, 2) == 0)
        return sii_reint_cast(jsFCell **, &prop->fPropName);
    else
        return jsFValue_PGetCellField(&prop->fPropValue);
}

void
jsFPropertyTable_IterHead(jsFPropertyTable *self, jsFPropertyTableIter *out_iter)
{
    sii_int i;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(self);
#endif
    if (self->fNDeletedSlots == 0) {
        out_iter->fIndex = 0;
    } else {
        for (i = 0; i < self->fCurrentLength; i++) {
            if (self->fBuffer[i].fPropName) {
                break;
            }
        }
        out_iter->fIndex = i;
    }
}

void
jsFPropertyTable_IterNext(jsFPropertyTable *self, jsFPropertyTableIter *inout_iter)
{
    sii_int i;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(self);
#endif
    if (self->fNDeletedSlots == 0) {
        inout_iter->fIndex++;
    } else {
        for (i = inout_iter->fIndex + 1; i < self->fCurrentLength; i++) {
            if (self->fBuffer[i].fPropName) {
                break;
            }
        }
        inout_iter->fIndex = i;
    }
}

#ifdef SII_CONFIG_DEBUG

sii_int
jsFPropertyTable_CountChildCells(jsFPropertyTable *self)
{
    return jsFPropertyTable_CountChildCells_(self);
}

jsFProperty *
jsFPropertyTable_PeekByIndex(jsFPropertyTable *self, sii_int in_index)
{
    SII_ASSERT(self);
    SII_ASSERT(0 <= in_index && in_index < self->fCurrentLength);
    return jsFPropertyTable_PeekByIndex_(self, in_index);
}

sii_bool
jsFPropertyTable_IterValid(jsFPropertyTable *self, jsFPropertyTableIter *in_iter)
{
    SII_ASSERT(self);
    return jsFPropertyTable_IterValid_(self, in_iter);
}

jsFProperty *
jsFPropertyTable_IterPeek(jsFPropertyTable *self, jsFPropertyTableIter *in_iter)
{
    SII_ASSERT(self);
    return jsFPropertyTable_IterPeek_(self, in_iter);
}

#endif


/*                   */
/* jsFOwnPropertyRef */
/*                   */

jsFValue
jsFOwnPropertyRef__GetUndefined(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_JS_INFO(("Property '%.*w' is not available.", jsFCellString_Length(self->uKey.String), jsFCellString_GetBuffer(self->uKey.String)));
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
    jsFValue_ContextGCMark(in_value);
    self->uHolder.Property->fPropValue = in_value;
    return sii_true;
}

sii_bool
jsFOwnPropertyRef__ObjectAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(jsFValue_IsGetterSetter(in_value) || jsFValue_IsValidJSValue(in_value));
    jsFValue_ContextGCMark(in_value);
    SII_ASSERT(jsFCellString_IsFixedString(self->uKey.String)); /* FixedString never be adapted for ContextGC. */
    return jsFCellObject_AddProperty(self->fPropertyOwner, in_js, self->uKey.String, in_flag, in_value);
}

sii_bool
jsFOwnPropertyRef__ObjectDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_ASSERT(self->fPropertyIndex >= 0);
    if (self->fPropertyOwner->fLayoutInfo)
        jsFCellObject_InvalidateLayoutInfo(self->fPropertyOwner, jsFState_GlobalState(in_js));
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
    jsFCell_ContextGCMark(&proto->b); /* write barrier */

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
/* jsFLayoutInfo */
/*               */

static jsFLayoutInfo *
jsFLayoutInfo_New(jsFState *in_js, sii_int in_nprop, jsFLayoutInfo *in_parent)
{
    jsFLayoutInfoBag *bag;
    jsFLayoutInfo *self;

    bag = jsFState_LayoutInfoBag(in_js);
    self = FList_NewItem(&bag->fList, sii_sizeof(*self) + sii_sizeof(jsFCellString *) * (in_nprop - 1)); /** @todo cast? */
    if (!self) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_nil;
    }
    self->fParent = in_parent;
    self->fTransitionTableLength = 0;
    self->fLength = in_nprop;
    self->fRefCount = 1;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    ++jsFState_GlobalState(in_js)->fStatistics.fNLayoutInfo;
#endif
    return self;
}

static void
jsFLayoutInfo_Delete(jsFLayoutInfo *self, jsFGlobalState *in_gs)
{
    jsFLayoutInfoBag *bag;

    bag = &in_gs->fLayoutInfoBag;
    FList_DeleteItem(&bag->fList, self);
    ++bag->fGeneration;
}

jsFLayoutInfo *
jsFLayoutInfo_NewRootFromPrototype(jsFState *in_js, jsFCellObject *in_proto)
{
    jsFLayoutInfo *root;
    jsFPropertyTable *proptable;
    sii_int i;

    proptable = in_proto->fPropertyTable;
    SII_ASSERT(proptable->fNDeletedSlots == 0);
    root = jsFLayoutInfo_New(in_js, proptable->fCurrentLength, sii_nil);
    if (!root)
        return sii_nil;
    for (i = 0; i < proptable->fCurrentLength; i++)
        root->fBuffer[i] = proptable->fBuffer[i].fPropName;
    return root;
}

jsFLayoutInfo *
jsFLayoutInfo_NewRoot(jsFState *in_js)
{
    return jsFLayoutInfo_New(in_js, 0, sii_nil);
}

sii_int
jsFLayoutInfo_Find(jsFLayoutInfo *self, jsFCellString *in_name)
{
    jsFCellString *name;
    sii_int i;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    for (i = 0; i < self->fLength; i++) {
        name = self->fBuffer[i];
        if (name == in_name)
            return i;
    }
    return -1;
}

static jsFLayoutInfo *
jsFLayoutInfo_FindTransitionTarget(jsFLayoutInfo *self, jsFCellString *in_name)
{
    sii_int i;
    jsFLayoutTransition *te;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    for (i = 0; i < self->fTransitionTableLength; i++) {
        te = &self->fTransitionTable[i];
        if (te->fName == in_name)
            return te->fTo;
    }

    return sii_nil;
}

static sii_bool
jsFLayoutInfo_AppendTransition(jsFLayoutInfo *self, jsFCellString *in_name, jsFLayoutInfo *in_si)
{
    jsFLayoutTransition *tte;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    SII_ASSERT(self->fTransitionTableLength < jsFLayoutInfo_TRANSITION_TABLE_SIZE);

    tte = &self->fTransitionTable[self->fTransitionTableLength++];
    tte->fName = in_name;
    tte->fTo = in_si;
    return sii_true;
}

static void
jsFLayoutInfo_RemoveTransition(jsFLayoutInfo *self, jsFLayoutInfo *in_si)
{
    sii_int i;
    jsFLayoutTransition *tte, *tte_next;

    for (i = 0; i < self->fTransitionTableLength; i++) {
        tte = &self->fTransitionTable[i];
        if (tte->fTo == in_si)
            break;
    }
    SII_ASSERT(i < self->fTransitionTableLength);
    i++;
    /* shift */
    for (; i < self->fTransitionTableLength; i++) {
        tte = &self->fTransitionTable[i - 1];
        tte_next = &self->fTransitionTable[i];
        tte->fName = tte_next->fName;
        tte->fTo = tte_next->fTo;
    }
    self->fTransitionTableLength--;
}

sii_bool
jsFLayoutInfo_Transit(jsFState *in_js, jsFLayoutInfo **inout_layout, jsFCellString *in_name)
{
    jsFLayoutInfo *from, *to;
    sii_int i;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));

    from = *inout_layout;
    to = jsFLayoutInfo_FindTransitionTarget(from, in_name);
    if (to) {
        /* transit reference */
        jsFLayoutInfo_DecRefCount(from, jsFState_GlobalState(in_js));
        jsFLayoutInfo_IncRefCount(to);
        goto exit;
    }

    if (from->fTransitionTableLength > jsFLayoutInfo_TRANSITION_TABLE_SIZE - 1 || from->fLength > jsFLayoutInfo_MAX_LENGTH - 1) {
        jsFLayoutInfo_DecRefCount(from, jsFState_GlobalState(in_js));
        to = sii_nil;
        goto exit;
    }

    /* NOTE                                                                                 */
    /* On transition, we do not care about reference count.                                 */
    /* Because newly created LayoutInfo has RefCount 1 and original LayoutInfo will take    */
    /* following steps in formal way.                                                       */
    /* 1. jsFLayoutInfo_DecRefCount(from) <- because it losts reference from the object.    */
    /* 2. jsFLayoutInfo_IncRefCount(from) <- because it gets reference from new LayoutInfo. */

    /* Add new transition */
    to = jsFLayoutInfo_New(in_js, from->fLength + 1, from);
    if (!to)
        return sii_false;
    for (i = 0; i < from->fLength; i++)
        to->fBuffer[i] = from->fBuffer[i];
    to->fBuffer[from->fLength] = in_name;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    if (to->fLength > in_js->fGlobalState->fStatistics.fLayoutInfoMaxLevel)
        in_js->fGlobalState->fStatistics.fLayoutInfoMaxLevel = to->fLength;
#endif

    if (!jsFLayoutInfo_AppendTransition(from, in_name, to))
        return sii_false;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    if (from->fTransitionTableLength > in_js->fGlobalState->fStatistics.fLayoutInfoMaxTransit)
        in_js->fGlobalState->fStatistics.fLayoutInfoMaxTransit = from->fTransitionTableLength;
#endif

 exit:
    *inout_layout = to;
    return sii_true;
}

void
jsFLayoutInfo_DecRefCount(jsFLayoutInfo *self, jsFGlobalState *in_gs)
{
    self->fRefCount--;
    SII_ASSERT(self->fRefCount >= 0);
    if (self->fRefCount == 0) {
        /* remove from parent's transition table */
        if (self->fParent) {
            jsFLayoutInfo_RemoveTransition(self->fParent, self);
            jsFLayoutInfo_DecRefCount(self->fParent, in_gs);
        }
        jsFLayoutInfo_Delete(self, in_gs);
    }
}

#ifdef SII_CONFIG_DEBUG
void
jsFLayoutInfo_IncRefCount(jsFLayoutInfo *self)
{
    SII_ASSERT(self->fRefCount >= 0);
    jsFLayoutInfo_IncRefCount_(self);
}
#endif

sii_bool
jsFLayoutInfoBag_Initialize(jsFLayoutInfoBag *self, jsFGlobalState *in_gs)
{
    self->fGeneration = 0;
    SII_VERIFY(FList_Initialize(&self->fList, &in_gs->fVarBag));
    return sii_true;
}

void
jsFLayoutInfoBag_Finalize(jsFLayoutInfoBag *self)
{
#ifdef SII_CONFIG_DEBUG
    SII_ASSERT(FList_IsEmpty(&self->fList));
    jsFLayoutInfoBag_DebugDumpTree(self);
#endif
    FList_Finalize(&self->fList);
}

#ifdef SII_CONFIG_DEBUG

static void
jsFLayoutInfo_DebugLayoutInfoTree(jsFLayoutInfo *self, sii_int in_level)
{
    sii_int i, j;

    for (j = 0; j < in_level; j++)
        SII_DPW(("  "));
    SII_DP(("--------------------"));
    for (i = 0; i < self->fLength; i++) {
        for (j = 0; j < in_level; j++)
            SII_DPW(("  "));
        SII_DP(("field %d: %.*w", i, jsFCellString_Length(self->fBuffer[i]), jsFCellString_GetBuffer(self->fBuffer[i])));
    }
    for (j = 0; j < in_level; j++)
        SII_DPW(("  "));
    SII_DP(("--------------------"));

    for (i = 0 ; i < self->fTransitionTableLength; i++)
        jsFLayoutInfo_DebugLayoutInfoTree(self->fTransitionTable[i].fTo, in_level + 1); /* Ugh!: recursion */
}

void
jsFLayoutInfoBag_DebugDumpTree(jsFLayoutInfoBag *self)
{
    jsFLayoutInfo *layout;

    layout = FList_First(&self->fList);
    while (layout) {
        if (!layout->fParent)
            jsFLayoutInfo_DebugLayoutInfoTree(layout, 0);
        layout = FList_Next(&self->fList, layout);
    }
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
    if (o->fLayoutInfo)
        jsFCellObject_InvalidateLayoutInfo(o, in_gs);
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
jsFCellObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype)
{
    jsFPropertyTableIter prop_iter;
    jsFProperty *prop;

    if (in_keys_prototype)
        return sii_true;

    if (self->fPropertyTable) {
        jsFPropertyTable_IterHead(self->fPropertyTable, &prop_iter);
        while (jsFPropertyTable_IterValid(self->fPropertyTable, &prop_iter)) {
            prop = jsFPropertyTable_IterPeek(self->fPropertyTable, &prop_iter);
            if (!jsFStringSet_AppendWithCheck(inout_property_nameset, in_js, prop->fPropName, !(prop->fPropFlag & jsFProperty_FLAG_DONTENUM)))
                return sii_false;
            jsFPropertyTable_IterNext(self->fPropertyTable, &prop_iter);
        }
    }
    return sii_true;
}

sii_bool
jsFCellObject__HasInstance(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result)
{
    jsFCellObject *error;

    /* ECMA 262 5th 11.8.6 The instanceof operator */
    /* step 6. */

    error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidInstanceofOperand, sii_nil);
    if (!error)
        return sii_false;
    jsFState_SwitchToStackModeForException(in_js); /* The method is always called in the register mode. */
    jsFState_PushObject(in_js, error);
    return sii_false;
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

#ifdef STB_PATCHES_206
/* [Ticket: 2011041310000107]: crash */
    if (e != jsFPropertyRef_E_NOTFOUND)
        return jsFPropertyRef_E_FATAL;
#endif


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

#ifdef STB_PATCHES_206
/* [Ticket: 2011041310000107]: crash */
    if (e != jsFPropertyRef_E_NOTFOUND)
        return jsFPropertyRef_E_FATAL;
#endif
        self = self->fPrototype;
    }

    SII_ASSERT(e == jsFPropertyRef_E_NOTFOUND);
    out_propref->fPropertyIndexForGet = 0;
    /* To perform jsFPropertyRef_IsXXX, fPropetyFlag must be initialized in case E_NOTFOUND. */
    SII_ASSERT(out_propref->fOwnPropertyRef[out_propref->fPropertyIndexForGet].fPropertyFlag == jsFProperty_FLAG_NONE);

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

    SII_ASSERT(e == jsFPropertyRef_E_NOTFOUND);
    out_propref->fPropertyIndexForGet = 0;
    /* To perform jsFPropertyRef_IsXXX, fPropetyFlag must be initialized in case E_NOTFOUND. */
    SII_ASSERT(out_propref->fOwnPropertyRef[out_propref->fPropertyIndexForGet].fPropertyFlag == jsFProperty_FLAG_NONE);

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
        if (!jsFLayoutInfo_Transit(in_js, &self->fLayoutInfo, in_name))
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

void
jsFCellObject_InvalidateLayoutInfo(jsFCellObject *self, jsFGlobalState *in_gs)
{
    SII_ASSERT(self->fLayoutInfo);
    jsFLayoutInfo_DecRefCount(self->fLayoutInfo, in_gs);
    self->fLayoutInfo = sii_nil;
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
jsFCellObject_Mark(jsFCellObject *self, sii_int in_generation)
{
    jsFCellObject_Mark_(self, in_generation);
}

jsFPropertyRef_EError
jsFCellObject_GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError err;

    err = jsFCellObject_GetOwnRef_(self, in_js, in_propname, out_ownpropref);
#ifdef SII_CONFIG_LOOM
    SII_ASSERT(SII_IF_THEN(err == jsFPropertyRef_E_NOTFOUND, out_ownpropref->v->get == jsFOwnPropertyRef__GetUndefined || out_ownpropref->v->get == jsFOwnPropertyRef__ArrayGetUndefined || out_ownpropref->v->get == jsFOwnPropertyRef__WindowGlobalGet_NotFound));
#else
    SII_ASSERT(SII_IF_THEN(err == jsFPropertyRef_E_NOTFOUND, out_ownpropref->v->get == jsFOwnPropertyRef__GetUndefined || out_ownpropref->v->get == jsFOwnPropertyRef__ArrayGetUndefined));
#endif
    return err;
}

jsFPropertyRef_EError
jsFCellObject_GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError err;

    err = jsFCellObject_GetOwnRefK_(self, in_js, in_propname, out_ownpropref);
#ifdef SII_CONFIG_LOOM
    SII_ASSERT(SII_IF_THEN(err == jsFPropertyRef_E_NOTFOUND, out_ownpropref->v->get == jsFOwnPropertyRef__GetUndefined || out_ownpropref->v->get == jsFOwnPropertyRef__WindowGlobalGet_NotFound));
#else
    SII_ASSERT(SII_IF_THEN(err == jsFPropertyRef_E_NOTFOUND, out_ownpropref->v->get == jsFOwnPropertyRef__GetUndefined));
#endif
    return err;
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

sii_opaque
jsFCellObject_GetEqValue(jsFCellObject *self, jsFState *in_js)
{
    return jsFCellObject_GetEqValue_(self, in_js);
}

sii_bool
jsFCellObject_EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype)
{
    return jsFCellObject_EnumeratePropertyName_(self, in_js, inout_property_nameset, in_keys_prototype);
}

sii_bool
jsFCellObject_HasInstance(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result)
{
    return jsFCellObject_HasInstance_(self, in_js, in_value, out_result);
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
jsFCellObjectPropEnum__ContextGCTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFContextGCFreeList *free_list;
    jsFStringSet *set;

    set = &(sii_down_cast(jsFCellObjectPropEnum *, self)->fPropertyNameSet);
    set->fCurrentLength = 0;

    free_list = &in_gs->fContextGCFreeList;
    jsFCell_SetNextCell(self, in_gs, free_list->fCellObjectPropEnumList);
    free_list->fCellObjectPropEnumList = self;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellObjectPropEnum_gVTable = {
    jsFCellObjectPropEnum__ValueVTable,
    jsFCellObjectPropEnum__Tidy,
    jsFCellObjectPropEnum__CountChildCells,
    jsFCellObjectPropEnum__GetNthField,
    jsFCellObjectPropEnum__ContextGCTidy,
};

#ifdef SII_CONFIG_JS_USE_CONTEXTGC
jsFCellObjectPropEnum *
jsFState_NewCellObjectPropEnum(jsFState *self, jsFCellObject *in_object, sii_bool in_as_keys)
{
    jsFContextGCFreeList *free_list;
    jsFCell *cell;
    jsFCellObjectPropEnum *obj;
    jsFGlobalState *gs;

    gs = jsFState_GlobalState(self);
    free_list = &gs->fContextGCFreeList;
    cell = free_list->fCellObjectPropEnumList;
    if (cell) {
        SII_ASSERT(cell->v == &jsFCellObjectPropEnum_gVTable);
        free_list->fCellObjectPropEnumList = jsFCell_GetNextCell(cell, gs);
        jsFState_ChainCellToGlobalHeap(self, cell);
        obj = sii_down_cast(jsFCellObjectPropEnum *, cell);
    } else {
        obj = jsFState_NewContextGCAwareCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellObjectPropEnum_gVTable);
        if (!jsFStringSet_InitializeWithCheck(&obj->fPropertyNameSet, self)) {
            return sii_nil;
        }
    }
    obj->fObject = in_object;
    obj->fAsKeys = in_as_keys;
    return obj;
}
#else
jsFCellObjectPropEnum *
jsFState_NewCellObjectPropEnum(jsFState *self, jsFCellObject *in_object, sii_bool in_as_keys)
{
    jsFCellObjectPropEnum *obj;

    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellObjectPropEnum_gVTable);
    if (!jsFStringSet_InitializeWithCheck(&obj->fPropertyNameSet, self)) {
        return sii_nil;
    }
    obj->fObject = in_object;
    obj->fAsKeys = in_as_keys;
    return obj;
}
#endif

/*                       */
/* jsFObjectPropertyIter */
/*                       */

sii_bool
jsFCellObjectPropEnum_IterHead(jsFCellObjectPropEnum *self, jsFState *in_js)
{
    jsFCellObject *obj;
    jsFStringSet *name_set;

    obj = self->fObject;
    name_set = &self->fPropertyNameSet;

    if (!obj) {
        return sii_true; /* Hmm... */
    }

    jsFStringSet_SetCheckRepetition(name_set, !jsFStringSet_IsEmpty(name_set));
    if (!jsFCellObject_EnumeratePropertyName(obj, in_js, name_set, sii_false))
        return sii_false;

    obj = obj->fPrototype;
    while (obj) {
        jsFStringSet_SetCheckRepetition(name_set, !jsFStringSet_IsEmpty(name_set));
        if (!jsFCellObject_EnumeratePropertyName(obj, in_js, name_set, self->fAsKeys))
            return sii_false;
        obj = obj->fPrototype;
    }

    jsFStringSet_IterHead(name_set, &self->fIter);
    while (jsFStringSet_IterValid(name_set, &self->fIter)) {
        if (jsFStringSet_IterPeekCheck(name_set, &self->fIter))
            break;
        jsFStringSet_IterNext(name_set, &self->fIter);
    }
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
        if (jsFStringSet_IterPeekCheck(name_set, iter)) {
            propname = jsFValue_ValueOfString(jsFStringSet_IterPeek(name_set, iter));
            if (self->fAsKeys)
                return;
            err = jsFCellObject_HasProperty(obj, in_js, propname);
            /** @todo [TBD] take care of the case err == jsFPropertyRef_E_FATAL */
            if (err == jsFPropertyRef_E_FOUND)
                return;
        }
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
