/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef JSB_CYCLECOLLECTOR_H
#include <jsb/cyclecollector.h>
#endif
#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#include "jsb/cyclecollector_private.h"
#include <sii/memory.h>

static void jsbFCycleCollector_AppendToRoots(jsbFCycleCollector *self, jsbFCollectable *in_item);
static void jsbFCycleCollector_Release(jsbFCycleCollector *self);

/* jsbFCollectable */

static jsbFCollectable *
jsbFIUnknown_downtojsbFCollectable(jsbFIUnknown *self)
{
    jsbFCollectable *item;

    item = jsbFIUnknown_downtojsbFCollectable_(self);
    return item;
}

void
jsbFCollectable_Initialize(jsbFCollectable *self, jsbFBindContext *in_bindcontext)
{
    jsbFCollectable_SetRefCount(self, 1);
    jsbFCollectable_SetColor(self, jsbFCycleCollector_Color_BLACK);
    jsbFCollectable_ClearBufferedFlag(self);
    self->fBindContext = in_bindcontext;
    self->fNext = sii_nil;
#ifdef SII_JSB_CONFIG_ADDREF_DEBUG
    self->fAddRefDebug = sii_nil;
#endif
}

#ifdef SII_CONFIG_DEBUG
jsbFCollectable *
jsbFCollectable_TYPECHECK(jsbFCollectable *self)
{
    return self;
}
#endif

#ifdef SII_CONFIG_DEBUG

void
jsbFCollectable_SetRefCount(jsbFCollectable *self, sii_word count)
{
    jsbFCollectable_SetRefCount_(self, count);
}

sii_word
jsbFCollectable_GetRefCount(jsbFCollectable *self)
{
    return jsbFCollectable_GetRefCount_(self);
}

void
jsbFCollectable_IncRefCount(jsbFCollectable *self)
{
    jsbFCollectable_IncRefCount_(self);
}

void
jsbFCollectable_DecRefCount(jsbFCollectable *self)
{
    jsbFCollectable_DecRefCount_(self);
}

void
jsbFCollectable_SetColor(jsbFCollectable *self, sii_word color)
{
    jsbFCollectable_SetColor_(self, color);
}

jsbFCycleCollector_Color
jsbFCollectable_GetColor(jsbFCollectable *self)
{
    return sii_reint_cast(jsbFCycleCollector_Color, jsbFCollectable_GetColor_(self));
}

void
jsbFCollectable_SetBufferedFlag(jsbFCollectable *self)
{
    jsbFCollectable_SetBufferedFlag_(self);
}

void
jsbFCollectable_ClearBufferedFlag(jsbFCollectable *self)
{
    jsbFCollectable_ClearBufferedFlag_(self);
}

sii_bool
jsbFCollectable_IsBuffered(jsbFCollectable *self)
{
    return sii_reint_cast(sii_bool, jsbFCollectable_IsBuffered_(self));
}

#endif /* SII_CONFIG_DEBUG */

#ifdef SII_CONFIG_DEBUG
void
jsbFCollectable_DebugPrint(jsbFCollectable *self)
{
    sii_bool buf, stack;
    jsbFIUnknown *unknown;

    buf = jsbFCollectable_IsBuffered(self) ? sii_true : sii_false;
    stack = jsbFCollectable_IsStacked(self) ? sii_true : sii_false;
    SII_DPW(("jsbFCollectable(%p): refcount=%d buf=%d stack=%d ", self, jsbFCollectable_GetRefCount(self), buf, stack));
    switch (jsbFCollectable_GetColor(self)) {
    case jsbFCycleCollector_Color_BLACK:    SII_DPW(("black  ")); break;
    case jsbFCycleCollector_Color_PURPLE:   SII_DPW(("purple ")); break;
    case jsbFCycleCollector_Color_GRAY:     SII_DPW(("gray   ")); break;
    case jsbFCycleCollector_Color_WHITE:    SII_DPW(("white  ")); break;
    default:                                SII_DPW(("?????? ")); break;
    }
    unknown = jsbFCollectable_uptojsbFIUnknown(self);
    SII_DP((" class %s ", jsbFIUnknown_GetClassInfo(unknown)->fDebugName));
}
#endif /* SII_CONFIG_DEBUG */

/* jsbFCollectableList */

static void
jsbFCollectableList_Initialize(jsbFCollectableList *self)
{
    self->fFirst = sii_nil;
    self->fLast = sii_nil;
}

static void
jsbFCollectableList_Append(jsbFCollectableList *self, jsbFCollectable *in_item)
{
    SII_ASSERT(!jsbFCollectable_IsBuffered(in_item));
    jsbFCollectable_SetBufferedFlag(in_item);

    if (self->fLast == sii_nil) {
        self->fFirst = in_item;
        self->fLast = in_item;
    } else {
        self->fLast->fNext = in_item;
        self->fLast = in_item;
    }
}

static jsbFCollectable *
jsbFCollectableList_Next(jsbFCollectableList *self, jsbFCollectable *in_item)
{
    return (in_item == sii_nil) ? self->fFirst : in_item->fNext;
}

static void
jsbFCollectableList_Unchain(jsbFCollectableList *self, jsbFCollectable *in_after_this, jsbFCollectable *in_item)
{
    SII_ASSERT(jsbFCollectable_IsBuffered(in_item));
    SII_ASSERT(SII_IF_THEN(in_after_this == sii_nil, self->fFirst == in_item));
    SII_ASSERT(SII_IF_THEN(in_after_this != sii_nil, in_after_this->fNext == in_item));

    if (in_after_this == sii_nil) {
        self->fFirst = in_item->fNext;
    } else {
        in_after_this->fNext = in_item->fNext;
    }
    if (self->fLast == in_item)
        self->fLast = in_after_this;
    in_item->fNext = sii_nil;
    jsbFCollectable_ClearBufferedFlag(in_item);
}

/* jsbFCollectableStack */

#define jsbFCollectableStack_IsEmpty(self) ((self)->fUsed == 0)

static void
jsbFCollectableStack_Initialize(jsbFCollectableStack *self)
{
    self->fUsed = 0;
}

sii_bool
jsbFCollectableStack_Push(jsbFCollectableStack *self, jsbFCollectable *in_item)
{
    SII_ASSERT(!jsbFCollectable_IsStacked(in_item));
    
    if (self->fUsed < jsbFCollectableStack_BUF_SIZE) {
        self->fItems[self->fUsed] = in_item;
        self->fUsed++;
        jsbFCollectable_SetStacked(in_item);
        return sii_true;
    } else {
        return sii_false;
    }
}

jsbFCollectable *
jsbFCollectableStack_Pop(jsbFCollectableStack *self)
{
    jsbFCollectable *item;

    SII_ASSERT(!jsbFCollectableStack_IsEmpty(self));
    item = self->fItems[--self->fUsed];
    SII_ASSERT(jsbFCollectable_IsStacked(item));
    jsbFCollectable_ClearStacked(item);
    return item;
}

#ifdef SII_CONFIG_DEBUG

struct jsbFCollectableTravItem_ {
    jsbFCollectable *fItem;
    sii_int fDepth;
};
typedef struct jsbFCollectableTravItem_ jsbFCollectableTravItem;

#define jsbFCollectableQueue_BUFFER_SIZE 512

struct jsbFCollectableQueue_ {
    jsbFCollectableTravItem fItems[jsbFCollectableQueue_BUFFER_SIZE];
    sii_int fTop;
    sii_int fBottom;
};
typedef struct jsbFCollectableQueue_ jsbFCollectableQueue;

static void
jsbFCollectableQueue_Initialize(jsbFCollectableQueue *self)
{
    self->fTop = self->fBottom = 0;
}

static sii_bool
jsbFCollectableQueue_Enqueue(jsbFCollectableQueue *self, jsbFCollectable *in_item, sii_int in_depth)
{
    SII_ASSERT(!jsbFCollectable_IsStacked(in_item));

    if (self->fTop >= jsbFCollectableQueue_BUFFER_SIZE)
        return sii_false;
    self->fItems[self->fTop].fItem = in_item;
    self->fItems[self->fTop].fDepth = in_depth;
    self->fTop++;
    jsbFCollectable_SetStacked(in_item);
    return sii_true;
}

static sii_bool
jsbFCollectableQueue_Dequeue(jsbFCollectableQueue *self, jsbFCollectable **out_item, sii_int *out_depth)
{
    if (self->fBottom >= self->fTop)
        return sii_false;
    *out_item = self->fItems[self->fBottom].fItem;
    *out_depth = self->fItems[self->fBottom].fDepth;
    self->fBottom++;
    jsbFCollectable_ClearStacked(*out_item);
    return sii_true;
}

static sii_bool
jsbFCollectableQueue_Peek(jsbFCollectableQueue *self, sii_int in_i, jsbFCollectable **out_item, sii_int *out_depth)
{
    if (in_i >= self->fTop)
        return sii_false;
    *out_item = self->fItems[in_i].fItem;
    *out_depth = self->fItems[in_i].fDepth;
    return sii_true;
}

#endif /* SII_CONFIG_DEBUG */

/************************/
/*  jsbFCycleCollector  */
/************************/

sii_bool
jsbFCycleCollector_Initialize(jsbFCycleCollector *self, jsbFConstructingObjectList *in_list)
{
    jsbFCollectableList_Initialize(&self->fRootsList);
    jsbFCollectableStack_Initialize(&self->fStack);
    self->fConstructingObjectList = in_list;
    self->fFlag = SII_FLAG_NONE;
    return sii_true;
}

void
jsbFCycleCollector_Finalize(jsbFCycleCollector *self)
{
    /* do nothing. */
}

#ifdef SII_CONFIG_DEBUG
typedef void (jsbFCycleCollector_TraverseCollectableProc)(jsbFCollectable *in_item, sii_int in_depth, sii_opaque in_userdata);

static void
jsbFCycleCollector_DebugTraverseCollectables(jsbFCycleCollector *self, jsbFCycleCollector_TraverseCollectableProc in_proc, sii_opaque in_userdata)
{
    jsbFEnumRefCookie cookie;
    jsbFEnumRefBuffer unknown_buf[jsbFCycleCollector_ENUM_REF_BUFFER_SIZE];
    jsbFCollectable *current_item, *item, *child_item;
    sii_int received;
    sii_int i;
    sii_bool ok;
    jsbFCollectableQueue queue;
    sii_int depth;
    sii_int peeked = 0;

    SII_ASSERT(jsbFCollectableStack_IsEmpty(&self->fStack)); /* stack must empty because below codes use stacked flag... */
    jsbFCollectableQueue_Initialize(&queue);
    current_item = jsbFCollectableList_First(&self->fRootsList);
    while (current_item != sii_nil) {
        if (!jsbFCollectable_IsStacked(current_item)) {
            ok = jsbFCollectableQueue_Enqueue(&queue, current_item, 0);
            if (!ok)
                break;
            while (jsbFCollectableQueue_Peek(&queue, peeked, &item, &depth)) {
                (*in_proc)(item, depth, in_userdata);
                peeked++;
                if (jsbFCollectable_GetColor(current_item) == jsbFCycleCollector_Color_BLACK &&
                    jsbFCollectable_GetRefCount(current_item) == 0) {
                    /* current_item is always finalized */
                    continue;
                }
                jsbFEnumRefCookie_Initialize(&cookie);
                cookie.fUserData = jsbFConstructingObjectList_FindState(self->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(item));
                do {
                    received = jsbFCollectable_EnumRef(item, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
                    for (i = 0; i < received; ++i) {
                        if (unknown_buf[i] == sii_nil)
                            continue;
                        child_item = jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]);
                        if (!jsbFCollectable_IsStacked(child_item)) {
                            ok = jsbFCollectableQueue_Enqueue(&queue, child_item, depth);
                            if (!ok)
                                break;
                        }
                    }
                } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
            }
        }
        current_item = jsbFCollectableList_Next(&self->fRootsList, current_item);
    }
    while (jsbFCollectableQueue_Dequeue(&queue, &item, &depth)) {
    }
}
#endif

#ifdef SII_CONFIG_DEBUG
static void
jsbFCollectable_DebugDumpChildren(jsbFCollectable *self, sii_int in_depth, sii_opaque in_userdata)
{
    jsbFEnumRefCookie cookie;
    jsbFEnumRefBuffer unknown_buf[jsbFCycleCollector_ENUM_REF_BUFFER_SIZE];
    jsbFCollectable *child_item;
    sii_int received;
    sii_int i;

    jsbFCollectable_DebugPrint(self);
    if (jsbFCollectable_GetColor(self) == jsbFCycleCollector_Color_BLACK &&
        jsbFCollectable_GetRefCount(self) == 0) {
        /* self is always finalized */
        return;
    }
    jsbFEnumRefCookie_Initialize(&cookie);
    cookie.fUserData = jsbFConstructingObjectList_FindState(sii_reint_cast(jsbFCycleCollector *, in_userdata)->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(self));
    do {
        received = jsbFCollectable_EnumRef(self, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
        for (i = 0; i < received; ++i) {
            if (unknown_buf[i] == sii_nil)
                continue;
            child_item = jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]);
            SII_DPW(("    "));
            jsbFCollectable_DebugPrint(child_item);
        }
    } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
}
void
jsbFCycleCollector_DebugDump(jsbFCycleCollector *self)
{
    SII_DP(("---- Roots Start ----"));
    jsbFCycleCollector_DebugTraverseCollectables(self, jsbFCollectable_DebugDumpChildren, sii_reint_cast(sii_opaque, self));
    SII_DP(("---- Roots End ----"));
}
#endif

#ifdef SII_CONFIG_DEBUG
static void
jsbFCycleCollector_CheckSuspectedCollectable(jsbFCollectable *in_item, sii_int in_depth, sii_opaque in_userdata)
{
    sii_int *found = sii_reint_cast(sii_int *, in_userdata);

    if (jsbFCollectable_GetRefCount(in_item) > 0) {
        *found = sii_true;
    }
#ifdef SII_JSB_CONFIG_ADDREF_DEBUG
    else {
        jsbFAddRefDebug *debug_item, *next_item;
        debug_item = in_item->fAddRefDebug;
        while (debug_item != sii_nil) {
            next_item = debug_item->fNext;
            sii_memory_free(debug_item);
            debug_item = next_item;
        }
        in_item->fAddRefDebug = sii_nil;
    }
#endif
}

static void
jsbFCycleCollector_DebugDumpSuspectedCollectable(jsbFCollectable *in_item, sii_int in_depth, sii_opaque in_userdata)
{
    if (jsbFCollectable_GetRefCount(in_item) > 0) {
        jsbFCollectable_DebugPrint(in_item);
    }
}

void
jsbFCycleCollector_DebugDumpSuspectedCollectables(jsbFCycleCollector *self)
{
    sii_bool found = sii_false;
    /* dump out between MarkRoots and ScanRoots */
    jsbFCycleCollector_DebugTraverseCollectables(self, jsbFCycleCollector_CheckSuspectedCollectable, sii_reint_cast(sii_opaque, &found));
    if (found) {
        SII_DP(("---- Memory Leak Start ----"));
        jsbFCycleCollector_DebugTraverseCollectables(self, jsbFCycleCollector_DebugDumpSuspectedCollectable, sii_nil);
        SII_DP(("---- Memory Leak End ----"));
    }
}
#endif

void
jsbFCycleCollector_Increment(jsbFCycleCollector *self, jsbFCollectable *in_item)
{
    SII_ASSERT(jsbFCollectable_GetRefCount(in_item) > 0);
#ifdef SII_CONFIG_DEBUG
    if (!(jsbFCollectable_GetRefCount(in_item) > 0)) {
        SII_DP(("incorrect refcount: %s", jsbFIUnknown_GetClassInfo(jsbFCollectable_uptojsbFIUnknown(in_item))->fDebugName));
    }
#endif
    jsbFCollectable_IncRefCount(in_item);
    jsbFCollectable_SetColor(in_item, jsbFCycleCollector_Color_BLACK);
}

void
jsbFCycleCollector_Decrement(jsbFCycleCollector *self, jsbFCollectable *in_item)
{
    sii_bool ok;

    SII_ASSERT(jsbFCollectable_GetRefCount(in_item) > 0);
#ifdef SII_CONFIG_DEBUG
    if (!(jsbFCollectable_GetRefCount(in_item) > 0)) {
        SII_DP(("incorrect refcount: %s", jsbFIUnknown_GetClassInfo(jsbFCollectable_uptojsbFIUnknown(in_item))->fDebugName));
    }
#endif

    jsbFCollectable_DecRefCount(in_item);
    if (jsbFCollectable_GetRefCount(in_item) > 0) {
        /* PossibleRoot */
        if (jsbFCollectable_GetColor(in_item) != jsbFCycleCollector_Color_PURPLE) {
            jsbFCollectable_SetColor(in_item, jsbFCycleCollector_Color_PURPLE);
            if (!jsbFCollectable_IsBuffered(in_item)){
                jsbFCycleCollector_AppendToRoots(self, in_item);
            }
        }
    } else {
        /* prepare for Release */
        ok = jsbFCollectableStack_Push(&self->fStack, in_item);
        if (!ok) {
            SII_ASSERT(jsbFCollectable_GetColor(in_item) != jsbFCycleCollector_Color_WHITE);
            jsbFCollectable_SetColor(in_item, jsbFCycleCollector_Color_WHITE);
            if (!jsbFCollectable_IsBuffered(in_item)) {
                jsbFCycleCollector_AppendToRoots(self, in_item);
            }
            self->fFlag |= jsbFCycleCollector_FLAG_RELASEWHITE;
        }
    }
}

static void
jsbFCycleCollector_DecrementOnTrial(jsbFCycleCollector *self, jsbFCollectable *in_item)
{
    SII_ASSERT(jsbFCollectable_GetRefCount(in_item) > 0);
	
    jsbFCollectable_DecRefCount(in_item);
    /* PossibleRoot */
    if (jsbFCollectable_GetColor(in_item) != jsbFCycleCollector_Color_PURPLE) {
        jsbFCollectable_SetColor(in_item, jsbFCycleCollector_Color_PURPLE);
        if (!jsbFCollectable_IsBuffered(in_item)){
            jsbFCycleCollector_AppendToRoots(self, in_item);
        }
    }
}

static void
jsbFCycleCollector_Release(jsbFCycleCollector *self)
{
    jsbFEnumRefCookie cookie;
    jsbFEnumRefBuffer unknown_buf[jsbFCycleCollector_ENUM_REF_BUFFER_SIZE];
    jsbFCollectable *top_item;
    sii_int received;
    sii_int i;

    while (!jsbFCollectableStack_IsEmpty(&self->fStack)) {
        top_item = jsbFCollectableStack_Pop(&self->fStack);
        jsbFEnumRefCookie_Initialize(&cookie);
        cookie.fUserData = jsbFConstructingObjectList_FindState(self->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(top_item));
        do {
            received = jsbFCollectable_EnumRef(top_item, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
            if (received > 0) {
                for (i = 0; i < received; ++i) {
                    if (unknown_buf[i] != sii_nil) {
                        jsbFCycleCollector_Decrement(self, jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]));
                    }
                }
            }
        } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
        jsbFCollectable_SetColor(top_item, jsbFCycleCollector_Color_BLACK);
        jsbFIUnknown_Finalize(jsbFCollectable_uptojsbFIUnknown(top_item), top_item->fBindContext);
        if (!jsbFCollectable_IsBuffered(top_item)) {
            jsbFIUnknown_Free(jsbFCollectable_uptojsbFIUnknown(top_item));
        }
    }
}

void
jsbFCycleCollector_ExecuteRelease(jsbFCycleCollector *self)
{
    jsbFCollectable *current_item, *prev_item;

    if (!jsbFCollectableStack_IsEmpty(&self->fStack)) {
        jsbFCycleCollector_Release(self);
    }
    while (self->fFlag & jsbFCycleCollector_FLAG_RELASEWHITE) {
        self->fFlag &= ~jsbFCycleCollector_FLAG_RELASEWHITE;
        prev_item = sii_nil;
        current_item = jsbFCollectableList_First(&self->fRootsList);
        while (current_item != sii_nil) {
            if (jsbFCollectable_GetColor(current_item) == jsbFCycleCollector_Color_WHITE) {
                SII_VERIFY(jsbFCollectableStack_Push(&self->fStack, current_item));
                jsbFCycleCollector_Release(self);
                jsbFCollectableList_Unchain(&self->fRootsList, prev_item, current_item);
                jsbFIUnknown_Free(jsbFCollectable_uptojsbFIUnknown(current_item));
                current_item = jsbFCollectableList_Next(&self->fRootsList, prev_item);
                continue;
            }
            current_item = jsbFCollectableList_Next(&self->fRootsList, current_item);
        }
    }
}

sii_bool
jsbFCycleCollector_PrepareCollectCycle(jsbFCycleCollector *self)
{
    self->fState = jsbFCycleCollector_State_MARK_ROOTS;
    return sii_true;
}

static sii_int
jsbFCycleCollector_MarkGray(jsbFCycleCollector *self)
{
    jsbFEnumRefCookie cookie;
    jsbFEnumRefBuffer unknown_buf[jsbFCycleCollector_ENUM_REF_BUFFER_SIZE];
    jsbFCollectable *child_item;
    jsbFCollectable *top_item;
    sii_int received;
    sii_int i;
    sii_bool ok;

    while (!jsbFCollectableStack_IsEmpty(&self->fStack)) {
        top_item = jsbFCollectableStack_Pop(&self->fStack);
        if (jsbFCollectable_GetColor(top_item) == jsbFCycleCollector_Color_GRAY)
            continue;
        jsbFCollectable_SetColor(top_item, jsbFCycleCollector_Color_GRAY);
        jsbFEnumRefCookie_Initialize(&cookie);
        cookie.fUserData = jsbFConstructingObjectList_FindState(self->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(top_item));
        do {
            received = jsbFCollectable_EnumRef(top_item, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
            for (i = 0; i < received; ++i) {
                if (unknown_buf[i] == sii_nil)
                    continue;
                child_item = jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]);
                SII_ASSERT(jsbFCollectable_GetRefCount(child_item) > 0);
                jsbFCollectable_DecRefCount(child_item);
                if (!jsbFCollectable_IsStacked(child_item)) {
                    ok = jsbFCollectableStack_Push(&self->fStack, child_item);
                    if (!ok) {
                        if (jsbFCollectable_GetColor(child_item) == jsbFCycleCollector_Color_GRAY)
                            continue;
                        jsbFCollectable_SetColor(child_item, jsbFCycleCollector_Color_PURPLE);
                        if (!jsbFCollectable_IsBuffered(child_item)) {
                            jsbFCycleCollector_AppendToRoots(self, child_item);
                        } else {
                            /* Retrying is unnecessary because all preceding items are gray. */
                        }
                    }
                }
            }
        } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
    }
    return SII_E_OK;
}

static sii_int
jsbFCycleCollector_Scan(jsbFCycleCollector *self)
{
    jsbFEnumRefCookie cookie;
    jsbFEnumRefBuffer unknown_buf[jsbFCycleCollector_ENUM_REF_BUFFER_SIZE];
    jsbFCollectable *child_item;
    jsbFCollectable *top_item;
    sii_int received;
    sii_int i;
    sii_bool ok;
    sii_int color;

    while (!jsbFCollectableStack_IsEmpty(&self->fStack)) {
        top_item = jsbFCollectableStack_Pop(&self->fStack);
        color = jsbFCollectable_GetColor(top_item);
        if ((color == jsbFCycleCollector_Color_GRAY || color == jsbFCycleCollector_Color_WHITE) &&
            (jsbFCollectable_GetRefCount(top_item) > 0)) {
            /* ScanBlack */
            jsbFCollectable_SetColor(top_item, jsbFCycleCollector_Color_BLACK);
            jsbFEnumRefCookie_Initialize(&cookie);
            cookie.fUserData = jsbFConstructingObjectList_FindState(self->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(top_item));
            do {
                received = jsbFCollectable_EnumRef(top_item, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
                for (i = 0; i < received; ++i) {
                    if (unknown_buf[i] == sii_nil)
                        continue;
                    child_item = jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]);
                    jsbFCollectable_IncRefCount(child_item);
                    if (!jsbFCollectable_IsStacked(child_item)) {
                        ok = jsbFCollectableStack_Push(&self->fStack, child_item);
                        if (!ok) {
                            if (!jsbFCollectable_IsBuffered(child_item)) {
                                jsbFCycleCollector_AppendToRoots(self, child_item);
                            } else {
                                self->fFlag |= jsbFCycleCollector_FLAG_RETRYSCAN;
                            }
                        }
                    }
                }
            } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
        } else if ((color == jsbFCycleCollector_Color_GRAY) && (jsbFCollectable_GetRefCount(top_item) == 0)) {
            /* ScanWhite */
            jsbFCollectable_SetColor(top_item, jsbFCycleCollector_Color_WHITE);
            jsbFEnumRefCookie_Initialize(&cookie);
            cookie.fUserData = jsbFConstructingObjectList_FindState(self->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(top_item));
            do {
                received = jsbFCollectable_EnumRef(top_item, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
                for (i = 0; i < received; ++i) {
                    if (unknown_buf[i] == sii_nil)
                        continue;
                    child_item = jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]);
                    if (!jsbFCollectable_IsStacked(child_item)) {
                        ok = jsbFCollectableStack_Push(&self->fStack, child_item);
                        if (!ok) {
                            if (!jsbFCollectable_IsBuffered(child_item)) {
                                jsbFCycleCollector_AppendToRoots(self, child_item);
                            } else {
                                /* Retrying is unnecessary because all preceding items are black or white */
                            }
                        }
                    }
                }
            } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
        }
    }
    return SII_E_OK;
}

static void
jsbFCycleCollector_CollectWhite(jsbFCycleCollector *self, jsbFCollectable *in_item)
{
    jsbFEnumRefCookie cookie;
    jsbFEnumRefBuffer unknown_buf[jsbFCycleCollector_ENUM_REF_BUFFER_SIZE];
    jsbFCollectable *child_item;
    sii_int received;
    sii_int i;

    jsbFEnumRefCookie_Initialize(&cookie);
    cookie.fUserData = jsbFConstructingObjectList_FindState(self->fConstructingObjectList, jsbFCollectable_uptojsbFIUnknown(in_item));
    do {
        received = jsbFCollectable_EnumRef(in_item, &cookie, unknown_buf, jsbFCycleCollector_ENUM_REF_BUFFER_SIZE);
        for (i = 0; i < received; ++i) {
            if (unknown_buf[i] == sii_nil)
                continue;
            child_item = jsbFIUnknown_downtojsbFCollectable(unknown_buf[i]);
            if (jsbFCollectable_GetColor(child_item) == jsbFCycleCollector_Color_WHITE) {
                if (!jsbFCollectable_IsBuffered(child_item)) {
                    jsbFCycleCollector_AppendToRoots(self, child_item);
                }
            }
        }
    } while (received > 0 && jsbFEnumRefCookie_IsDirty(&cookie));
}

#define jsbFCycleCollector_IsYielding(self) (++(self)->fElapsed > jsbFCycleCollector_MAX_STAY)

sii_int
jsbFCycleCollector_CollectCycle(jsbFCycleCollector *self)
{
    self->fElapsed = 0; /* for jsbFCycleCollector_IsYielding */
    SII_ASSERT(!(self->fFlag & jsbFCycleCollector_FLAG_RELASEWHITE));

    switch (self->fState) {
    case jsbFCycleCollector_State_MARK_ROOTS:
#ifdef SII_CONFIG_DEBUG
        if (self->fFlag & jsbFCycleCollector_FLAG_DUMPLEAK) {
#ifdef SII_JSB_CONFIG_DEBUG_DUMP_ROOTS
            jsbFCycleCollector_DebugDump(self);
#endif
        }
#endif
        self->fPrevItem = sii_nil;
        self->fCurrentItem = jsbFCollectableList_First(&self->fRootsList);
        /* fall throgth */
    case jsbFCycleCollector_State_MARK_ROOTS_ITERATION:
        while (self->fCurrentItem != sii_nil) {
            if (jsbFCycleCollector_IsYielding(self)) {
                self->fState = jsbFCycleCollector_State_MARK_ROOTS_ITERATION;
                return SII_E_WOULDBLOCK;
            }
            switch (jsbFCollectable_GetColor(self->fCurrentItem)) {
            case jsbFCycleCollector_Color_PURPLE:
                SII_VERIFY(jsbFCollectableStack_Push(&self->fStack, self->fCurrentItem));
                jsbFCycleCollector_MarkGray(self);
                break;
            case jsbFCycleCollector_Color_BLACK:
                /* remove */
                jsbFCollectableList_Unchain(&self->fRootsList, self->fPrevItem, self->fCurrentItem);
                if (jsbFCollectable_GetRefCount(self->fCurrentItem) == 0) {
                    jsbFIUnknown_Free(jsbFCollectable_uptojsbFIUnknown(self->fCurrentItem));
                }
                self->fCurrentItem = self->fPrevItem;
                break;
            case jsbFCycleCollector_Color_GRAY:
                break;
            default:
                SII_ASSERT(sii_false);
                break;
            }
            self->fPrevItem = self->fCurrentItem;
            self->fCurrentItem = jsbFCollectableList_Next(&self->fRootsList, self->fCurrentItem);
        }
#ifdef SII_CONFIG_DEBUG
        if (self->fFlag & jsbFCycleCollector_FLAG_DUMPLEAK) {
#ifdef SII_JSB_CONFIG_DEBUG_DUMP_ROOTS
            jsbFCycleCollector_DebugDump(self);
#endif
            jsbFCycleCollector_DebugDumpSuspectedCollectables(self);
        }
#endif
        /* fall throgth */
    case jsbFCycleCollector_State_SCAN_ROOTS:
        self->fFlag &= ~jsbFCycleCollector_FLAG_RETRYSCAN;
        self->fCurrentItem = jsbFCollectableList_First(&self->fRootsList);
        /* fall throgth */
    case jsbFCycleCollector_State_SCAN_ROOTS_ITERATION:
        while (self->fCurrentItem != sii_nil) {
            if (jsbFCycleCollector_IsYielding(self)) {
                self->fState = jsbFCycleCollector_State_SCAN_ROOTS_ITERATION;
                return SII_E_WOULDBLOCK;
            }
            SII_VERIFY(jsbFCollectableStack_Push(&self->fStack, self->fCurrentItem));
            jsbFCycleCollector_Scan(self);
            self->fCurrentItem = jsbFCollectableList_Next(&self->fRootsList, self->fCurrentItem);
        }
        if (self->fFlag & jsbFCycleCollector_FLAG_RETRYSCAN) {
            self->fFlag &= ~jsbFCycleCollector_FLAG_RETRYSCAN;
            self->fState = jsbFCycleCollector_State_SCAN_ROOTS;
            return SII_E_WOULDBLOCK;
        }
        /* fall throgth */
    case jsbFCycleCollector_State_COLLECT_ROOTS:
        /* CollectRoots */
        self->fPrevItem = sii_nil;
        self->fCurrentItem = jsbFCollectableList_First(&self->fRootsList);
        /* fall throgth */
    case jsbFCycleCollector_State_COLLECT_ROOTS_ITERATION:
        while (self->fCurrentItem != sii_nil) {
            if (jsbFCycleCollector_IsYielding(self)) {
                self->fState = jsbFCycleCollector_State_COLLECT_ROOTS_ITERATION;
                return SII_E_WOULDBLOCK;
            }
            if (jsbFCollectable_GetColor(self->fCurrentItem) == jsbFCycleCollector_Color_WHITE) {
                jsbFCycleCollector_CollectWhite(self, self->fCurrentItem);
                self->fPrevItem = self->fCurrentItem;
                self->fCurrentItem = jsbFCollectableList_Next(&self->fRootsList, self->fCurrentItem);
            } else {
                jsbFCollectableList_Unchain(&self->fRootsList, self->fPrevItem, self->fCurrentItem);
                self->fCurrentItem = jsbFCollectableList_Next(&self->fRootsList, self->fPrevItem);
            }
        }
        /* Delete items */
        self->fCurrentItem = jsbFCollectableList_First(&self->fRootsList);
        while (self->fCurrentItem != sii_nil) {
            self->fPrevItem = self->fCurrentItem;
            self->fCurrentItem = jsbFCollectableList_Next(&self->fRootsList, self->fCurrentItem);
            jsbFIUnknown_Finalize(jsbFCollectable_uptojsbFIUnknown(self->fPrevItem), self->fPrevItem->fBindContext);
            jsbFIUnknown_Free(jsbFCollectable_uptojsbFIUnknown(self->fPrevItem));
        }
        self->fRootsList.fFirst = self->fRootsList.fLast = sii_nil;
        self->fState = jsbFCycleCollector_State_DORMANT;
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
    return SII_E_OK;
}

static void
jsbFCycleCollector_AppendToRoots(jsbFCycleCollector *self, jsbFCollectable *in_item)
{
    jsbFCollectableList_Append(&self->fRootsList, in_item);
}

/* */
void
jsbFCycleCollector_CollectAll(jsbFCycleCollector *self)
{
    sii_int err;

    self->fFlag |= jsbFCycleCollector_FLAG_COLLECTING;
    jsbFCycleCollector_PrepareCollectCycle(self);
    do {
        err = jsbFCycleCollector_CollectCycle(self);
    } while (err == SII_E_WOULDBLOCK);
    SII_ASSERT(err == SII_E_OK);
    self->fFlag &= ~jsbFCycleCollector_FLAG_COLLECTING;
}

/* glue codes */

void *
jsbFCollectable_Alloc(jsbFBindContext *in_bindcontext, sii_int in_size)
{
    jsbFCollectable *item;

    item = FBag_NewItem(&in_bindcontext->fBag, jsbFCollectable_HOLDER_SIZE + in_size);
    if (item == sii_nil)
        return sii_nil;
    sii_memset(item, 0, jsbFCollectable_HOLDER_SIZE + in_size);
    jsbFCollectable_Initialize(item, in_bindcontext);
    return jsbFCollectable_uptojsbFIUnknown(item);
}

void
jsbFCollectable_Free(void *in_unknown)
{
    jsbFCollectable *item;

    item = jsbFIUnknown_downtojsbFCollectable(in_unknown);
    SII_ASSERT(sii_reint_cast(jsbFIUnknown *, in_unknown)->v->off == 0);
    jsbFBindContext_NotifyHostObjectFreed(item->fBindContext, in_unknown);
#ifdef SII_JSB_CONFIG_ADDREF_DEBUG
    {
        jsbFAddRefDebug *debug_item, *next_item;
        debug_item = item->fAddRefDebug;
        while (debug_item != sii_nil) {
            next_item = debug_item->fNext;
            sii_memory_free(debug_item);
            debug_item = next_item;
        }
    }
#endif
    FBag_DeleteItem(&item->fBindContext->fBag, item);
}

void
jsbFCollectable_AddRef(jsbFIUnknown *in_unknown)
{
    jsbFCollectable *item;
    jsbFBindContext *bindcontext;

    item = jsbFIUnknown_downtojsbFCollectable(in_unknown);
    bindcontext = item->fBindContext;
    SII_ASSERT(!(bindcontext->fCollector.fFlag & jsbFCycleCollector_FLAG_COLLECTING));
#ifdef SII_CONFIG_DEBUG
    if (bindcontext->fCollector.fFlag & jsbFCycleCollector_FLAG_COLLECTING) {
        SII_DP(("bad usage: %s_AddRef()", jsbFIUnknown_GetClassInfo(in_unknown)->fDebugName));
    }
#endif
    jsbFCycleCollector_Increment(&bindcontext->fCollector, item);
#ifdef SII_JSB_CONFIG_ADDREF_DEBUG
    {
        jsbFAddRefDebug *debug_item;

        debug_item = sii_memory_alloc(sii_sizeof(jsbFAddRefDebug));
        if (debug_item == sii_nil)
            return;
        debug_item->fNext = item->fAddRefDebug;
        item->fAddRefDebug = debug_item;
    }
#endif
}

void
jsbFCollectable_DelRef(jsbFIUnknown *in_unknown)
{
    jsbFCollectable *item;
    jsbFBindContext *bindcontext;

    item = jsbFIUnknown_downtojsbFCollectable(in_unknown);
    bindcontext = item->fBindContext;
    SII_ASSERT(!(bindcontext->fCollector.fFlag & jsbFCycleCollector_FLAG_COLLECTING));
#ifdef SII_CONFIG_DEBUG
    if (bindcontext->fCollector.fFlag & jsbFCycleCollector_FLAG_COLLECTING) {
        SII_DP(("bad usage: %s_DelRef()", jsbFIUnknown_GetClassInfo(in_unknown)->fDebugName));
    }
#endif
    jsbFCycleCollector_Decrement(&bindcontext->fCollector, item);
    jsbFCycleCollector_ExecuteRelease(&bindcontext->fCollector);
}

/* Decrement a reference count and append to roots. */
void
jsbFIUnknown_DelRefOnTrial(jsbFIUnknown *in_unknown)
{
    jsbFCollectable *item;
    jsbFBindContext *bindcontext;

    item = jsbFIUnknown_downtojsbFCollectable(in_unknown);
    bindcontext = item->fBindContext;
    SII_ASSERT(!(bindcontext->fCollector.fFlag & jsbFCycleCollector_FLAG_COLLECTING));
    jsbFCycleCollector_DecrementOnTrial(&bindcontext->fCollector, item);
}

jsbFBindContext *
jsbFCollectable_PeekBindContext(jsbFIUnknown *in_unknown)
{
    return jsbFIUnknown_downtojsbFCollectable(in_unknown)->fBindContext;
}
