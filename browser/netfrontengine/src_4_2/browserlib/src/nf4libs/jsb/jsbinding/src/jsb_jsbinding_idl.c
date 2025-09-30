/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#include <jsb/jsbinding_idl.h>

/* jsbFIUnknown */

void *
jsbFIUnknown__queryInterface(jsbFIUnknown *self, sii_iid *in_iid)
{
    void *ptr;

    ptr = jsbFIUnknown__dynamicCast(self, in_iid);
    if (ptr)
        jsbFIUnknown_AddRef(self);
    return ptr;
}

void *
jsbFIUnknown__dynamicCast(jsbFIUnknown *self, sii_iid *in_iid)
{
    sii_iid *self_typeinfo;
    SII_ROM jsbFTypeInfoEntry *i, *j;
    sii_int query_unique_id;

    query_unique_id = in_iid->fUniqueId;
    self_typeinfo = jsbFIUnknown_GetClassInfo(self);
    i = &self_typeinfo->fEntryTable[self_typeinfo->fHashTable[in_iid->fHashCode]];
    j = &self_typeinfo->fEntryTable[self_typeinfo->fHashTable[in_iid->fHashCode + 1]];
    for (; i < j; i++) {
        if (i->fUniqueId == query_unique_id) {
            return SII_PTR_BYTEINCR(SII_PTR_BYTEDECR(self, self->v->off), i->fOffset);
        }
    }
    return sii_nil;
}

/* jsbFConstructingObjectList */

void
jsbFConstructingObjectList_Finalize(jsbFConstructingObjectList *self)
{
#ifdef SII_CONFIG_DEBUG
    sii_int i;

    for (i = 0; i < self->fUsed; i++) {
        SII_ASSERT(self->fItems[i].fObject == sii_nil);
    }
#endif
}

sii_bool
jsbFConstructingObjectList_Reserve(jsbFConstructingObjectList *self, sii_int in_capacity)
{
    if (self->fUsed + in_capacity <= jsbFConstructingObjectList_BUF_SIZE)
        return sii_true;
    /** @todo [TBD] compaction */
    return sii_false;
}

void
jsbFConstructingObjectList_Append(jsbFConstructingObjectList *self, jsbFIUnknown *in_object)
{
    SII_ASSERT(in_object->v->off == 0);
    SII_ASSERT(self->fUsed < jsbFConstructingObjectList_BUF_SIZE);

    self->fItems[self->fUsed].fObject = in_object;
    self->fItems[self->fUsed].fState = jsbFConstructingObject_STATE_UNCERTAIN;
    self->fUsed++;
}

sii_int
jsbFConstructingObjectList_RemoveX(jsbFConstructingObjectList *self, jsbFIUnknown *in_object)
{
    sii_int i;

    SII_ASSERT(in_object->v->off == 0);
    SII_ASSERT(!jsbFConstructingObjectList_IsEmpty(self));

    /* Check the last item, because this list is used as stack */
    if (self->fItems[self->fUsed - 1].fObject == in_object) {
        self->fUsed--;
        return self->fItems[self->fUsed].fState;
    }
    for (i = 0; i < self->fUsed; i++) {
        if (self->fItems[i].fObject == in_object) {
            self->fItems[i].fObject = sii_nil;
            return self->fItems[i].fState;
        }
    }
    return jsbFConstructingObject_STATE_COMPLETE;
}

void
jsbFConstructingObjectList_SetState(jsbFConstructingObjectList *self, jsbFIUnknown *in_object, sii_int in_state)
{
    sii_int i;

    SII_ASSERT(in_object->v->off == 0);

    for (i = self->fUsed - 1; i >= 0; i--) {
        if (self->fItems[i].fObject == in_object) {
            self->fItems[i].fState = in_state;
            return;
        }
    }
    SII_ASSERT(sii_false);
}

sii_int
jsbFConstructingObjectList_FindStateX(jsbFConstructingObjectList *self, jsbFIUnknown *in_object)
{
    sii_int i;

    SII_ASSERT(in_object->v->off == 0);

    for (i = 0; i < self->fUsed; i++) {
        if (self->fItems[i].fObject == in_object) {
            return self->fItems[i].fState;
        }
    }
    return jsbFConstructingObject_STATE_COMPLETE;
}

/* jsbFInternalException */

SII_ROM jsbFInternalException jsbFInternalException_cTable_NOT_IMPLEMENTED = {
    jsbFException_TYPE_jsbFInternalException,
    SII_T("NOT_IMPLEMENTED"),
    jsbFInternalException_NOT_IMPLEMENTED,
};

SII_ROM jsbFInternalException jsbFInternalException_cTable_NEVER_CALLED = {
    jsbFException_TYPE_jsbFInternalException,
    SII_T("NEVER_CALLED"),
    jsbFInternalException_NEVER_CALLED,
};

SII_ROM jsbFInternalException jsbFInternalException_cTable_INVALID_ARGUMENT = {
    jsbFException_TYPE_jsbFInternalException,
    SII_T("INVALID_ARGUMENT"),
    jsbFInternalException_INVALID_ARGUMENT,
};

SII_ROM jsbFInternalException jsbFInternalException_cTable_INVALID_OBJECT = {
    jsbFException_TYPE_jsbFInternalException,
    SII_T("INVALID_OBJECT"),
    jsbFInternalException_INVALID_OBJECT,
};

SII_ROM jsbFInternalException jsbFInternalException_cTable_SECURITY_ERR = {
    jsbFException_TYPE_jsbFInternalException,
    SII_T("SECURITY_ERR"),
    jsbFInternalException_SECURITY_ERR,
};

