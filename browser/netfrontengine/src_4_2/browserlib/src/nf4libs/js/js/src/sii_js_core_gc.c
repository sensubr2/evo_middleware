/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                      */
/* jsFContextGCFreeList */
/*                      */

sii_bool
jsFContextGCFreeList_Initialize(jsFContextGCFreeList *self)
{
    self->fCellNumberDoubleList = sii_nil;
    self->fCellNormalStringList = sii_nil;
    self->fCellSmallStringList = sii_nil;
    self->fCellSharedStringList = sii_nil;
    self->fCellObjectPropEnumList = sii_nil;
    self->fCellSubStringArrayList = sii_nil;
    return sii_true;
}

void
jsFContextGCFreeList_MakeEmpty(jsFContextGCFreeList *self, jsFGlobalState *in_gs)
{
    jsFContextGCFreeList_Finalize(self, in_gs);
    SII_VERIFY(jsFContextGCFreeList_Initialize(self));
}

void
jsFContextGCFreeList_Finalize(jsFContextGCFreeList *self, jsFGlobalState *in_gs)
{
    jsFCell *cell, *next;

    /* clean up number free list */
    cell = self->fCellNumberDoubleList;
    while (cell) {
        next = jsFCell_GetNextCell(cell, in_gs);
        jsFCell_Tidy(cell, in_gs);
        jsFGlobalState_DeleteCell(in_gs, cell);
        cell = next;
    }

    /* clean up string free list */
    cell = self->fCellNormalStringList;
    while (cell) {
        next = jsFCell_GetNextCell(cell, in_gs);
        jsFCell_Tidy(cell, in_gs);
        jsFGlobalState_DeleteCell(in_gs, cell);
        cell = next;
    }
    cell = self->fCellSmallStringList;
    while (cell) {
        next = jsFCell_GetNextCell(cell, in_gs);
        jsFCell_Tidy(cell, in_gs);
        jsFGlobalState_DeleteCell(in_gs, cell);
        cell = next;
    }
    cell = self->fCellSharedStringList;
    while (cell) {
        next = jsFCell_GetNextCell(cell, in_gs);
        jsFCell_Tidy(cell, in_gs);
        jsFGlobalState_DeleteCell(in_gs, cell);
        cell = next;
    }

    /* clean up objectpropenum free list */
    cell = self->fCellObjectPropEnumList;
    while (cell) {
        next = jsFCell_GetNextCell(cell, in_gs);
        jsFCell_Tidy(cell, in_gs);
        jsFGlobalState_DeleteCell(in_gs, cell);
        cell = next;
    }

    /* clean up substringarray free list */
    cell = self->fCellSubStringArrayList;
    while (cell) {
        next = jsFCell_GetNextCell(cell, in_gs);
        jsFCell_Tidy(cell, in_gs);
        jsFGlobalState_DeleteCell(in_gs, cell);
        cell = next;
    }
}


/*                    */
/* garbage collection */
/*                    */

void
jsFValue_Mark(jsFValue self, sii_int in_generation)
{
    if (jsFValue_IsCell(self)) {
        if (jsFValue_GetCell(self))   /** @todo [TBD] temporary workaround for delayed arguments object */
            jsFCell_Mark(jsFValue_GetCell(self), in_generation);
    }
}

static void
jsFState_MarkStockObject(jsFGlobalState *in_gs, sii_int in_generation)
{
    jsFGlobalStock *stock;
    sii_int i;

    stock = &in_gs->fGlobalStock;
    SII_ASSERT(stock->fInitialized);
    for (i = 0; i < SII_VCID_JSID_ENUMS; i++)
        jsFCell_Mark(&stock->fIdent[i]->b, in_generation);
    for (i = 0; i < jsFGlobalStock_MAX_ONE_CHAR_STRING; i++)
        jsFCell_Mark(&stock->fOneCharString[i]->b, in_generation);
    for (i = 0; i < jsFGlobalStock_MAX_NUMBER_STRING; i++)
        jsFCell_Mark(&stock->fNumberString[i]->b, in_generation);
    jsFCellObject_Mark(stock->fToPrimitiveHintNone, in_generation);
    jsFCellObject_Mark(stock->fToPrimitiveHintNumber, in_generation);
    jsFCellObject_Mark(stock->fToPrimitiveHintString, in_generation);
    jsFCellObject_Mark(stock->fDefaultValuePrefNumber, in_generation);
    jsFCellObject_Mark(stock->fDefaultValuePrefString, in_generation);
    jsFCellObject_Mark(stock->fToString, in_generation);
    jsFCellObject_Mark(stock->fToNumber, in_generation);
    /* operators */
    jsFCellObject_Mark(stock->fDoPutPropProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoGetPropProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoDelPropProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoInProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoEqualProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoNotEqualProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoAddProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoSubProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoMulProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoDivProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoModProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoLShiftProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoRShiftProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoURShiftProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoLessProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoGreaterProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoLessEqProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoGreaterEqProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoBitAndProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoBitXorProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoBitOrProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoBitNotProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoTypeofIdentProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoTypeofPropProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoToNumberProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoChangeSignProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoIncDecProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoIncDecGlobalProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoIncDecVarSlotProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoIncDecPropProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoPutPropLengthProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoJumpAfterProgressiveCallProgressive, in_generation);
    jsFCellObject_Mark(stock->fDoJumpFalseAfterProgressiveCallProgressive, in_generation);
}

void
jsFCell_Mark(jsFCell *in_cell, sii_int in_generation)
{
    jsFCell *current, *parent, **field, *t;

    if (in_generation < jsFCell_GetGeneration(in_cell) && !jsFCell_GetWriteBarrier(in_cell))
        return;
    if (jsFCell_GetMarkFlag(in_cell))
        return;
    jsFCell_SetMarkFlag(in_cell);

    parent = sii_nil;
    current = in_cell;
    current->fGCCookie = 0;
    for (;;) {
        if (current->fGCCookie != jsFCell_CountChildCells(current)) {
            field = jsFCell_GetNthField(current, current->fGCCookie);
            if (field && *field && !jsFCell_GetMarkFlag(*field)
                    && ( jsFCell_GetWriteBarrier(*field)|| jsFCell_GetGeneration(*field) <= in_generation )) {
                t = *field; *field = parent; parent = current; current = t;
                jsFCell_SetMarkFlag(current);
                current->fGCCookie = 0;
            } else {
                current->fGCCookie += 1;
            }
        } else {
            if (!parent)
                return;
            field = jsFCell_GetNthField(parent, parent->fGCCookie);
            t = current; current = parent; parent = *field; *field = t;
            current->fGCCookie += 1;
        }
    }
}

void
jsFGlobalState_Mark(jsFGlobalState *self)
{
    jsFGCRoot *gcroot;

    if (jsFGlobalState_GCSuspended(self))
        return;

#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
    js_g_n_marked_cells = 0;
#endif

    for (gcroot = self->fGCRootSet; gcroot; gcroot = gcroot->fNext)
        jsFGCRoot_MarkChildCells(gcroot, jsFState_GCGEN_YOUNG);

    jsFState_MarkStockObject(self, jsFState_GCGEN_YOUNG);
    jsFEvalCache_Mark(&self->fEvalCache, jsFState_GCGEN_YOUNG);
}

void
jsFGlobalState_Sweep(jsFGlobalState *self)
{
    jsFCell *cell, *prev, *next;
#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
    sii_int n_swept_cells = 0;
#endif

    if (jsFGlobalState_GCSuspended(self))
        return;

    cell = self->fGlobalHeap[jsFState_GCGEN_YOUNG];
    prev = sii_nil;
    while (cell) {
        next = jsFCell_GetNextCell(cell, self);
#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
        n_swept_cells += 1;
#endif
        if (!jsFCell_GetMarkFlag(cell)) {
            jsFCell_Tidy(cell, self);
            jsFGlobalState_DeleteCell(self, cell);
            if (prev)
                jsFCell_SetNextCell(prev, self, next);
            else
                self->fGlobalHeap[jsFState_GCGEN_YOUNG] = next;
        } else {
            jsFCell_ClearMarkFlag(cell);
            prev = cell;
        }
        cell = next;
    }
    jsFContextGCFreeList_MakeEmpty(&self->fContextGCFreeList, self);
    self->fPropertyCache.fScopePropertyGeneration++;
#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
    SII_DP(("marked/swept %d/%d", js_g_n_marked_cells, n_swept_cells));
#endif
}

void
jsFGlobalState_CollectGarbage(jsFGlobalState *self)
{
    jsFGlobalState_Mark(self);
    jsFGlobalState_Sweep(self);
}

void
jsFState_CollectGarbage(jsFState *self)
{
    jsFGlobalState_CollectGarbage(jsFState_GlobalState(self));
}

void
jsFExecContext_CollectContextGarbage(jsFExecContext *self, jsFState *in_js)
{
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
    jsFGlobalState *gs;
    jsFCell *cell, *prev, *next;

    gs = jsFState_GlobalState(in_js);
    if (jsFState_GCSuspended(in_js))
        goto chain_to_global;   /* Ugh!: is that right way to skip GC? */
    if (self->fVariableObject)
        goto chain_to_global; /* current context is referred by others. give up local gc */

    /* sweep local heap */
    cell = self->fContextGCHeap;
    prev = sii_nil;
    while (cell) {
        next = jsFCell_GetNextCell(cell, gs);
        if (!cell->fContextGCMark) {
            jsFCell_ContextGCTidy(cell, gs);
            if (prev)
                jsFCell_SetNextCell(prev, gs, next);
            else
                self->fContextGCHeap = next;
        } else {
            prev = cell;
        }
        cell = next;
    }
    self->fContextGCHeapTail = prev;
    SII_ASSERT(self->fContextGCHeap ? self->fContextGCHeapTail != sii_nil : sii_true);

 chain_to_global:
    /* chain to global */
    if (self->fContextGCHeap)
        jsFExecContext_ChainContextCellToGlobalHeap(self, in_js);
#endif
}

void
jsFExecContext_ChainContextCellToGlobalHeap(jsFExecContext *self, jsFState *in_js)
{
    jsFGlobalState *gs;

    SII_ASSERT(self->fContextGCHeap && self->fContextGCHeapTail);
    gs = jsFState_GlobalState(in_js);
    jsFCell_SetNextCell(self->fContextGCHeapTail, gs, gs->fGlobalHeap[jsFState_GCGEN_YOUNG]);
    gs->fGlobalHeap[jsFState_GCGEN_YOUNG] = self->fContextGCHeap;
    self->fContextGCHeap = sii_nil;
}

/* This function cleanups nested local heaps when a fatal error occurs */
void
jsFState_CleanupContextGCHeaps(jsFState *self)
{
    sii_int i;
    jsFExecContext *ctx;

    jsFState_SuspendGC(self);
    /* Ugh!: the code below depends on implementation details; need more abstraction */
    for (i = self->fContextStack.fCurrentLength - 1; i > 0; --i) {
        ctx = jsFState_GetContextByContextIndex(self, i);
        jsFExecContext_CollectContextGarbage(ctx, self);
    }
    jsFState_ResumeGC(self);
}

#ifdef SII_CONFIG_DEBUG
void
jsFState_DebugDumpGCInfo(jsFState *self)
{
    jsFCell *o;
    jsFGlobalState *gs;
    sii_int i, n, m;

    gs = jsFState_GlobalState(self);
    n = 0; m = 0;
    for (i = 0; i < jsFState_NGCGENERATIONS; i += 1) {
        o = gs->fGlobalHeap[i];
        while (o) {
            n++;
            if (jsFCell_GetMarkFlag(o))
                m++;
            o = jsFCell_GetNextCell(o, gs);
        }
    }
    SII_DP(("GlobalHeap -> %d/%d", m, n));
}
#endif

void
jsFExecContext_Mark(jsFExecContext *self, sii_int in_generation)
{
    jsFScopeChainIter iter;

    jsFCellObject_Mark(self->fFunction, in_generation); /** @todo [TBD] should call jsFCellFunction__Mark() directly */
    jsFValue_Mark(self->fThis, in_generation);
    if (self->fVariableObject)
        jsFCellObject_Mark(self->fVariableObject, in_generation); /* current context may not be in context chain */
    jsFScopeChain_IterHead(&self->fScopeChain, &iter);
    while (jsFScopeChain_IterValid(&self->fScopeChain, &iter)) {
        jsFCellObject_Mark(jsFScopeChain_IterPeek(&self->fScopeChain, &iter), in_generation);
        jsFScopeChain_IterNext(&self->fScopeChain, &iter);
    }
}

