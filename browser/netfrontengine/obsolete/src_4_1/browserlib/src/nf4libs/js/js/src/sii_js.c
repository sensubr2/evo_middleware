/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>
#include <sii/jsparser.h>
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
#include <execinfo.h>
#endif


/*            */
/* jsFProgram */
/*            */

static void
jsFProgram__Mark(jsFGCRoot *self, jsFGlobalState *in_gs)
{
    jsFProgram *program;

    program = sii_down_cast(jsFProgram *, self);
    if (program->fCodeGen.fGeneratedLambda)
        jsFCell_Mark(&program->fCodeGen.fGeneratedLambda->b, in_gs);
}

static void
jsFProgram__MarkChildCells(jsFGCRoot *self)
{
    jsFProgram *program;

    program = sii_down_cast(jsFProgram *, self);
    if (program->fCodeGen.fGeneratedLambda)
        jsFCell_MarkPR(&program->fCodeGen.fGeneratedLambda->b);
}

SII_PRIVATE SII_ROM jsFGCRoot_vtbl jsFProgram_gVTable = {
    jsFProgram__Mark,
    jsFProgram__MarkChildCells,
};

jsFProgram *
jsFProgram_New(jsFState *in_js, jsFExecContext_EType in_type)
{
    jsFProgram *self;

    SII_ASSERT(in_type == jsFExecContext_TYPE_PROGRAM || in_type == jsFExecContext_TYPE_EVAL || in_type == jsFExecContext_TYPE_FUNCTION);
    self = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self));
    if (!self) {
        return sii_nil;
    }
    self->b.v = &jsFProgram_gVTable;
    if (!jsFGCRoot_Initialize(&self->b)) {
        jsFState_FreeGlobalItem(in_js, self);
        return sii_nil;
    }

    if (in_type == jsFExecContext_TYPE_FUNCTION) {
        /* For function constructor ( new Function(...) )                   */
        /*   We use a dummy context to generate a lambda from FunctionBody  */
        /*   because our parser/codegen can't handle it directly.           */
        in_type = jsFExecContext_TYPE_EVAL;
        self->fFunctionConstructor = sii_true;
    } else {
        self->fFunctionConstructor = sii_false;
    }

    self->fEvalAs = in_type;
    self->fParser = jsFParser_New(in_js, self);
    if (!self->fParser) {
        jsFState_FreeGlobalItem(in_js, self);
        jsFGCRoot_Finalize(&self->b);
        return sii_nil;
    }
    if (!jsFSyntaxTree_Initialize(&self->fSyntaxTree, jsFGlobalState_VarBag(jsFState_GlobalState(in_js)))) {
        jsFParser_Delete(self->fParser);
        jsFState_FreeGlobalItem(in_js, self);
        jsFGCRoot_Finalize(&self->b);
        return sii_nil;
    }
    if (!jsFCodeGen_Initialize(&self->fCodeGen, in_js, self)) {
        jsFSyntaxTree_Finalize(&self->fSyntaxTree);
        jsFParser_Delete(self->fParser);
        jsFState_FreeGlobalItem(in_js, self);
        jsFGCRoot_Finalize(&self->b);
        return sii_nil;
    }
    self->fStage = jsFProgram_STAGE_DORMANT;
    self->fState = in_js;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    self->fFunctionSourceCode = sii_nil;
#endif
    jsFGlobalState_AddToGCRootSet(jsFState_GlobalState(in_js), &self->b);
    return self;
}

jsFProgram *
jsFProgram_NewFS(jsFState *in_js, jsFExecContext_EType in_type, FString *in_src)
{
    jsFProgram *program;

    program = jsFProgram_New(in_js, in_type);
    if (!program)
        return sii_nil;
    if (!jsFProgram_AppendText(program, in_src)) {
        jsFProgram_Delete(program);
        return sii_nil;
    }
    return program;
}

void
jsFProgram_Delete(jsFProgram *self)
{
    jsFGlobalState_RemoveFromGCRootSet(jsFState_GlobalState(self->fState), &self->b);
    jsFCodeGen_Finalize(&self->fCodeGen);
    jsFParser_Delete(self->fParser); /* NOTE: must be called before jsFSyntaxTree_Finalize to clean up incomplete tree. */
    jsFSyntaxTree_Finalize(&self->fSyntaxTree);
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    if (self->fFunctionSourceCode)
        FString_Delete(self->fFunctionSourceCode);
#endif
    jsFState_FreeGlobalItem(self->fState, self);
    jsFGCRoot_Finalize(&self->b);
}

sii_bool
jsFProgram_AppendText(jsFProgram *self, FString *in_s)
{
    SII_ASSERT(self->fStage == jsFProgram_STAGE_DORMANT || self->fStage == jsFProgram_STAGE_APPENDING_SOURCE);
    if (!jsFParser_AppendText(self->fParser, in_s)) {
        self->fStage = jsFProgram_STAGE_ERROR_FATAL;
        return sii_false;
    }
    self->fStage = jsFProgram_STAGE_APPENDING_SOURCE;
    return sii_true;
}

jsFProgram_EPoll
jsFProgram_Compile(jsFProgram *self)
{
    jsFParser_POLL poll;

    switch (self->fStage) {
    case jsFProgram_STAGE_DORMANT:
        SII_ASSERT_MSG(sii_false, "You should append source code text first!");
        return jsFProgram_POLL_CONTINUE;
    case jsFProgram_STAGE_APPENDING_SOURCE:
        self->fStage = jsFProgram_STAGE_PARSING;
        /* through */
    case jsFProgram_STAGE_PARSING:
        poll = jsFParser_Progress(self->fParser);
        switch (poll) {
        case jsFParser_POLL_CONTINUE:
            return jsFProgram_POLL_CONTINUE;
        case jsFParser_POLL_DONE:
            self->fStage = jsFProgram_STAGE_COMPILING;
            return jsFProgram_POLL_CONTINUE;
        case jsFParser_POLL_SCANNER_ERROR:
        case jsFParser_POLL_PARSER_ERROR:
            self->fStage = jsFProgram_STAGE_ERROR_SYNTAX;
            return jsFProgram_POLL_ERROR_SYNTAX;
        case jsFParser_POLL_FATAL_ERROR:
            self->fStage = jsFProgram_STAGE_ERROR_FATAL;
            return jsFProgram_POLL_ERROR_FATAL;
        default:
            SII_ASSERT(sii_false);
        }
        break;
    case jsFProgram_STAGE_COMPILING:
        if (jsFCodeGen_GenerateCode(&self->fCodeGen)) {
            self->fStage = jsFProgram_STAGE_COMPILED;
            return jsFProgram_POLL_DONE;
        } else {
            switch (jsFCodeGen_LastError(&self->fCodeGen)) {
            case jsFCodeGen_E_SYNTAX:
                self->fStage = jsFProgram_STAGE_ERROR_SYNTAX;
                return jsFProgram_POLL_ERROR_SYNTAX;
            case jsFCodeGen_E_FATAL:
                self->fStage = jsFProgram_STAGE_ERROR_FATAL;
                return jsFProgram_POLL_ERROR_FATAL;
            default:
                SII_ASSERT(sii_false);
            }
        }
    case jsFProgram_STAGE_COMPILED:
        return jsFProgram_POLL_DONE;
    case jsFProgram_STAGE_ERROR_SYNTAX:
        return jsFProgram_POLL_ERROR_SYNTAX;
    case jsFProgram_STAGE_ERROR_FATAL:
        return jsFProgram_POLL_ERROR_FATAL;
    default:
        SII_ASSERT(sii_false);
    }
    return jsFProgram_POLL_ERROR_FATAL;
}

sii_bool
jsFProgram_IsFunctionExpressionOnly(jsFProgram *self)
{
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_Root(&self->fSyntaxTree);
    if (!node || node->fNodeType != jsFSyntaxNode_TYPE_PROGRAM || jsFSyntaxTree_CountChildren(&self->fSyntaxTree, node) != 1)
        return sii_false;
    node = jsFSyntaxTree_FirstChild(&self->fSyntaxTree, node);
    if (!node || node->fNodeType != jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST || jsFSyntaxTree_CountChildren(&self->fSyntaxTree, node) != 1)
        return sii_false;
    node = jsFSyntaxTree_FirstChild(&self->fSyntaxTree, node);
    if (!node || node->fNodeType != jsFSyntaxNode_TYPE_EXPRESSION || jsFSyntaxTree_CountChildren(&self->fSyntaxTree, node) != 1)
        return sii_false;
    node = jsFSyntaxTree_FirstChild(&self->fSyntaxTree, node);
    if (!node || node->fNodeType != jsFSyntaxNode_TYPE_FUNC_EXPRESSION)
        return sii_false;
    return sii_true;
}

jsFCellLambda *
jsFProgram_GeneratedLambda(jsFProgram *self)
{
    jsFCellLambda *lambda;

    if (self->fStage == jsFProgram_STAGE_COMPILED) {
        if (self->fFunctionConstructor) {
            /* The top level lambda is not used */
            if (!jsFProgram_IsFunctionExpressionOnly(self))
                return sii_nil;
            lambda = self->fCodeGen.fGeneratedLambda;
            if (!lambda)
                return sii_nil;

            /* Ugh!: Dirty! this code depends on the structure of fLambdaTable */
            SII_ASSERT(jsFWormTable_Length(&lambda->fLambdaTable) == 2);
            SII_ASSERT(jsFValue_IsNull(jsFWormTable_GetAt(&lambda->fLambdaTable, 0)));
            lambda = jsFValue_GetLambda(jsFWormTable_GetAt(&lambda->fLambdaTable, 1));
            return lambda;
        } else {
            return self->fCodeGen.fGeneratedLambda;
        }
    } else {
        return sii_nil;
    }
}

#ifdef SII_CONFIG_DEBUG

jsFSyntaxTree *
jsFProgram_SyntaxTree(jsFProgram *self)
{
    return jsFProgram_SyntaxTree_(self);
}

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT

FString *
jsFProgram_FunctionSourceCode(jsFProgram *self)
{
    return jsFProgram_FunctionSourceCode_(self);
}

void
jsFProgram_SetFunctionSourceCode(jsFProgram *self, FString *in_function_sourcecode)
{
    jsFProgram_SetFunctionSourceCode_(self, in_function_sourcecode);
}

void
jsFProgram_DeleteFunctionSourceCode(jsFProgram *self)
{
    jsFProgram_DeleteFunctionSourceCode_(self);
}


#endif


#endif


/*           */
/* jsFGCRoot */
/*           */

#ifdef SII_CONFIG_DEBUG

void
jsFGCRoot_Mark(jsFGCRoot *self, jsFGlobalState *in_gs)
{
    jsFGCRoot_Mark_(self, in_gs);
}

void
jsFGCRoot_MarkChildCells(jsFGCRoot *self)
{
    jsFGCRoot_MarkChildCells_(self);
}

sii_bool
jsFGCRoot_Initialize(jsFGCRoot *self)
{
    return jsFGCRoot_Initialize_(self);
}

void
jsFGCRoot_Finalize(jsFGCRoot *self)
{
    jsFGCRoot_Finalize_(self);
}


#endif


/*                   */
/* jsFUniversalState */
/*                   */

sii_bool
jsFUniversalState_Initialize(jsFUniversalState *self)
{
    if (!jsutil_random_initialize(&self->fRandomState, sii_get_tick_count()))
        return sii_false;
    if (!FVarBag_Initialize(&self->fVarBag)) {
        jsutil_random_finalize(&self->fRandomState);
        return sii_false;
    }
    if (!FBag_Initialize(&self->fBag, &self->fVarBag)) {
        FVarBag_Finalize(&self->fVarBag);
        jsutil_random_finalize(&self->fRandomState);
        return sii_false;
    }
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    self->fVMLabelAddressTable = sii_reint_cast(void **, jsFCellFunctionLambda__ExecProgress(sii_nil, sii_nil, sii_nil));
#endif
    return sii_true;
}

void
jsFUniversalState_Finalize(jsFUniversalState *self)
{
    FBag_Finalize(&self->fBag);
    FVarBag_Finalize(&self->fVarBag);
    jsutil_random_finalize(&self->fRandomState);
}

#ifdef SII_CONFIG_DEBUG

void *
jsFUniversalState_AllocItem(jsFUniversalState *self, sii_int in_nbytes)
{
    return jsFUniversalState_AllocItem_(self, in_nbytes);
}

void
jsFUniversalState_FreeItem(jsFUniversalState *self, void *in_item)
{
    jsFUniversalState_FreeItem_(self, in_item);
}

#endif


/*                */
/* jsFGlobalState */
/*                */

static sii_bool
jsFGlobalState_Initialize(jsFGlobalState *self, jsFUniversalState *in_univ_state)
{
    sii_int i;

    if (!FVarBag_Initialize(&self->fVarBag))
        goto error_exit0;
    if (!FBag_Initialize(&self->fBag, &self->fVarBag))
        goto error_exit1;
    self->fGCSuspendedCount = 0;
    self->fNAllocatedItems = 0;
    self->fNAllocatedBytes = 0;
    if (!jsFEvalCache_Initialize(&self->fEvalCache))
        goto error_exit2;
    if (!jsFCellFreeList_Initialize(&self->fFreeList))
        goto error_exit3;
    if (!jsFLayoutInfoBag_Initialize(&self->fLayoutInfoTable, self))
        goto error_exit4;

    self->fUniversalState = in_univ_state;
#ifdef SII_CONFIG_DEBUG
    sii_memset(&self->fGlobalStock, 0, sizeof(self->fGlobalStock));
#endif
    self->fGlobalStock.fInitialized = sii_false;
    self->fGCRootSet = sii_nil;
    self->fGlobalHeap = sii_nil;
    self->fPropertyCache.fScopePropertyGeneration = 0;
    for (i = 0; i < jsFCellFixedStringTree_ROOT_SIZE; i++) {
        self->fCellFixedStringTree.fRoot[i] = sii_nil;
    }
    self->fNRefs = 1;

#ifdef SII_CONFIG_JS_USE_STATISTICS
    sii_memset(&self->fStatistics, 0, sizeof(self->fStatistics));
#endif
    return sii_true;

 error_exit4:
    jsFCellFreeList_Finalize(&self->fFreeList, self);
 error_exit3:
    jsFEvalCache_Finalize(&self->fEvalCache);
 error_exit2:
    FBag_Finalize(&self->fBag);
 error_exit1:
    FVarBag_Finalize(&self->fVarBag);
 error_exit0:
    return sii_false;
}

static void
jsFGlobalState_Tidy(jsFGlobalState *self)
{
    jsFCell *cell, *next;

    cell = self->fGlobalHeap;
    while (cell) {
        next = jsFCell_GetNextCell(cell, self);
        jsFCell_Tidy(cell, self);
        jsFGlobalState_DeleteCell(self, cell);
        cell = next;
    }
    jsFLayoutInfoBag_Finalize(&self->fLayoutInfoTable, self);
}

static void
jsFGlobalState_Finalize(jsFGlobalState *self, jsFState *in_js)
{
    SII_ASSERT(in_js == sii_nil || jsFState_GlobalState(in_js) == self);
    jsFCellFreeList_Finalize(&self->fFreeList, self);
    jsFGlobalState_Tidy(self);
    if (in_js)
        jsFGlobalState_FreeItem(self, in_js);
    jsFEvalCache_Finalize(&self->fEvalCache);

    SII_ASSERT(self->fNAllocatedItems == 0);
    SII_ASSERT(self->fNAllocatedBytes == 0);
    FBag_Finalize(&self->fBag);
    FVarBag_Finalize(&self->fVarBag);
}

jsFGlobalState *
jsFGlobalState_New(jsFUniversalState *in_us)
{
    jsFGlobalState *self;

    self = jsFUniversalState_AllocItem(in_us, sii_sizeof(*self));
    if (!self)
        return sii_nil;
    if (!jsFGlobalState_Initialize(self, in_us)) {
        jsFUniversalState_FreeItem(in_us, self);
        return sii_nil;
    }
    return self;
}

void
jsFGlobalState_Delete(jsFGlobalState *self, jsFState *in_js)
{
    jsFGlobalState_Finalize(self, in_js);
    jsFUniversalState_FreeItem(self->fUniversalState, self);
}

void *
jsFGlobalState_AllocItem(jsFGlobalState *self, sii_int in_nbytes)
{
    FBag *bag;
    void *p;

    bag = jsFGlobalState_Bag(self);
    p = FBag_NewItem(bag, in_nbytes);
    if (p) {
        self->fNAllocatedItems++;
        self->fNAllocatedBytes += FBag_GetItemHolderSize(bag, p);
    }
    return p;
}

void
jsFGlobalState_FreeItem(jsFGlobalState *self, void *in_item)
{
    FBag *bag;

    bag = jsFGlobalState_Bag(self);
    self->fNAllocatedItems--;
    self->fNAllocatedBytes -= FBag_GetItemHolderSize(bag, in_item);
    FBag_DeleteItem(bag, in_item);
}

void *
jsFGlobalState_ReallocItem(jsFGlobalState *self, void *in_cur_item, sii_int in_cur_size, sii_int in_new_size)
{
    FBag *bag;
    void *p;
    sii_int cur_allocated_size;

    if (in_cur_item) {
        bag = jsFGlobalState_Bag(self);
        cur_allocated_size = FBag_GetItemHolderSize(bag, in_cur_item);
        p = FBag_ResizeItem(bag, in_cur_item, in_cur_size, in_new_size);
        if (p)
            self->fNAllocatedBytes += FBag_GetItemHolderSize(bag, p) - cur_allocated_size;
    } else {
        p = jsFGlobalState_AllocItem(self, in_new_size);
    }
    return p;
}

void *
jsFGlobalState_NewCell(jsFGlobalState *self, sii_int in_nbytes)
{
    jsFCell *cell;

    cell = jsFGlobalState_AllocItem(self, in_nbytes);
    if (!cell)
        return sii_nil;
    jsFCell_SetNextCell(cell, self, self->fGlobalHeap);
    self->fGlobalHeap = cell;
    jsFCell_ClearMarkFlag(cell);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    self->fStatistics.fNCell++;
#endif
    return cell;
}

void
jsFGlobalState_AddToGCRootSet(jsFGlobalState *self, jsFGCRoot *in_gc_root)
{
    SII_ASSERT_MSG(!in_gc_root->fNext, "in_gc_root should not be in the other root set.");
    in_gc_root->fNext = self->fGCRootSet;
    self->fGCRootSet = in_gc_root;
}

void
jsFGlobalState_RemoveFromGCRootSet(jsFGlobalState *self, jsFGCRoot *in_gc_root)
{
    jsFGCRoot *prev, *cur;

    prev = sii_nil;
    cur = self->fGCRootSet;
    while (cur) {
        if (cur == in_gc_root) {
            if (prev) {
                prev->fNext = cur->fNext;
            } else {
                self->fGCRootSet = cur->fNext;
            }
            cur->fNext = sii_nil;
            return;
        }
        prev = cur;
        cur = prev->fNext;
    }
    SII_ASSERT_MSG(sii_false, "The item in_gc_root should be in the root set");
}

#ifdef SII_CONFIG_DEBUG

void
jsFGlobalState_AddRef(jsFGlobalState *self)
{
    jsFGlobalState_AddRef_(self);
}

void
jsFGlobalState_Release(jsFGlobalState *self)
{
    jsFGlobalState_Release_(self);
}

void
jsFGlobalState_DeleteCell(jsFGlobalState *self, void *in_cell)
{
    jsFGlobalState_DeleteCell_(self, in_cell);
}

FVarBag *
jsFGlobalState_VarBag(jsFGlobalState *self)
{
    return jsFGlobalState_VarBag_(self);
}

FBag *
jsFGlobalState_Bag(jsFGlobalState *self)
{
    return jsFGlobalState_Bag_(self);
}

sii_bool
jsFGlobalState_GCSuspended(jsFGlobalState *self)
{
    return jsFGlobalState_GCSuspended_(self);
}

void
jsFGlobalState_SuspendGC(jsFGlobalState *self)
{
    jsFGlobalState_SuspendGC_(self);
}

void
jsFGlobalState_ResumeGC(jsFGlobalState *self)
{
    jsFGlobalState_ResumeGC_(self);
    SII_ASSERT(self->fGCSuspendedCount >= 0);
}

#endif


/*              */
/* jsFHostState */
/*              */

static void
jsFHostState__Mark(jsFGCRoot *self, jsFGlobalState *in_gs)
{
    jsFHostState *hs;
    jsFHostStock *stock;

    hs = sii_down_cast(jsFHostState *, self);
    stock = &hs->fHostStock;
    SII_ASSERT(stock->fInitialized);
    jsFCellObject_Mark(stock->fObjectFunc, in_gs);
    jsFCellObject_Mark(stock->fObjectProto, in_gs);
    jsFCellObject_Mark(stock->fFunctionFunc, in_gs);
    jsFCellObject_Mark(stock->fFunctionProto, in_gs);
    jsFCellObject_Mark(stock->fArrayFunc, in_gs);
    jsFCellObject_Mark(stock->fArrayProto, in_gs);
    jsFCellObject_Mark(stock->fDateFunc, in_gs);
    jsFCellObject_Mark(stock->fDateProto, in_gs);
    jsFCellObject_Mark(stock->fBooleanFunc, in_gs);
    jsFCellObject_Mark(stock->fBooleanProto, in_gs);
    jsFCellObject_Mark(stock->fNumberFunc, in_gs);
    jsFCellObject_Mark(stock->fNumberProto, in_gs);
    jsFCellObject_Mark(stock->fStringFunc, in_gs);
    jsFCellObject_Mark(stock->fStringProto, in_gs);
    jsFCellObject_Mark(stock->fRegExpFunc, in_gs);
    jsFCellObject_Mark(stock->fRegExpProto, in_gs);
    jsFCellObject_Mark(stock->fErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fErrorProto, in_gs);
    jsFCellObject_Mark(stock->fEvalErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fEvalErrorProto, in_gs);
    jsFCellObject_Mark(stock->fRangeErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fRangeErrorProto, in_gs);
    jsFCellObject_Mark(stock->fRefErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fRefErrorProto, in_gs);
    jsFCellObject_Mark(stock->fSyntaxErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fSyntaxErrorProto, in_gs);
    jsFCellObject_Mark(stock->fTypeErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fTypeErrorProto, in_gs);
    jsFCellObject_Mark(stock->fURIErrorFunc, in_gs);
    jsFCellObject_Mark(stock->fURIErrorProto, in_gs);
    jsFCellObject_Mark(stock->fEvalFunc, in_gs);
}

static void
jsFHostState__MarkChildCells(jsFGCRoot *self)
{
    jsFHostState *hs;
    jsFHostStock *stock;

    hs = sii_down_cast(jsFHostState *, self);
    stock = &hs->fHostStock;
    SII_ASSERT(stock->fInitialized);
    jsFCellObject_MarkPR(stock->fObjectFunc);
    jsFCellObject_MarkPR(stock->fObjectProto);
    jsFCellObject_MarkPR(stock->fFunctionFunc);
    jsFCellObject_MarkPR(stock->fFunctionProto);
    jsFCellObject_MarkPR(stock->fArrayFunc);
    jsFCellObject_MarkPR(stock->fArrayProto);
    jsFCellObject_MarkPR(stock->fDateFunc);
    jsFCellObject_MarkPR(stock->fDateProto);
    jsFCellObject_MarkPR(stock->fBooleanFunc);
    jsFCellObject_MarkPR(stock->fBooleanProto);
    jsFCellObject_MarkPR(stock->fNumberFunc);
    jsFCellObject_MarkPR(stock->fNumberProto);
    jsFCellObject_MarkPR(stock->fStringFunc);
    jsFCellObject_MarkPR(stock->fStringProto);
    jsFCellObject_MarkPR(stock->fRegExpFunc);
    jsFCellObject_MarkPR(stock->fRegExpProto);
    jsFCellObject_MarkPR(stock->fErrorFunc);
    jsFCellObject_MarkPR(stock->fErrorProto);
    jsFCellObject_MarkPR(stock->fEvalErrorFunc);
    jsFCellObject_MarkPR(stock->fEvalErrorProto);
    jsFCellObject_MarkPR(stock->fRangeErrorFunc);
    jsFCellObject_MarkPR(stock->fRangeErrorProto);
    jsFCellObject_MarkPR(stock->fRefErrorFunc);
    jsFCellObject_MarkPR(stock->fRefErrorProto);
    jsFCellObject_MarkPR(stock->fSyntaxErrorFunc);
    jsFCellObject_MarkPR(stock->fSyntaxErrorProto);
    jsFCellObject_MarkPR(stock->fTypeErrorFunc);
    jsFCellObject_MarkPR(stock->fTypeErrorProto);
    jsFCellObject_MarkPR(stock->fURIErrorFunc);
    jsFCellObject_MarkPR(stock->fURIErrorProto);
    jsFCellObject_MarkPR(stock->fEvalFunc);
}

SII_PRIVATE SII_ROM jsFGCRoot_vtbl jsFHostState_gVTable = {
    jsFHostState__Mark,
    jsFHostState__MarkChildCells,
};

static sii_bool
jsFHostState_Initialize(jsFHostState *self, jsFGlobalState *in_gs)
{
    self->b.v = &jsFHostState_gVTable;
    if (!jsFGCRoot_Initialize(&self->b))
        return sii_false;
    self->fHostStock.fInitialized = sii_false;
    self->fGlobalState = in_gs;
    self->fGlobalObject = sii_nil;
    self->fNRefs = 1;
    jsFGlobalState_AddToGCRootSet(in_gs, &self->b);
    return sii_true;
}

static void
jsFHostState_Finalize(jsFHostState *self)
{
    jsFGlobalState_RemoveFromGCRootSet(self->fGlobalState, &self->b);
    jsFGCRoot_Finalize(&self->b);
}

jsFHostState *
jsFHostState_New(jsFGlobalState *in_gs)
{
    jsFHostState *self;

    self = jsFGlobalState_AllocItem(in_gs, sii_sizeof(*self));
    if (!self) {
        return sii_nil;
    }
    if (!jsFHostState_Initialize(self, in_gs)) {
        jsFGlobalState_FreeItem(in_gs, self);
        return sii_nil;
    }
    return self;
}

void
jsFHostState_Delete(jsFHostState *self)
{
    jsFHostState_Finalize(self);
    jsFGlobalState_FreeItem(jsFHostState_GlobalState(self), self);
}

#ifdef SII_CONFIG_DEBUG

void
jsFHostState_AddRef(jsFHostState *self)
{
    jsFHostState_AddRef_(self);
}

void
jsFHostState_Release(jsFHostState *self)
{
    jsFHostState_Release_(self);
}

jsFGlobalState *
jsFHostState_GlobalState(jsFHostState *self)
{
    return jsFHostState_GlobalState_(self);
}

#endif


/*          */
/* jsFState */
/*          */

static void
jsFState__Mark(jsFGCRoot *self, jsFGlobalState *in_gs)
{
    jsFState *js;
    sii_int i;
    jsFExecContext *ctx;

    js = sii_down_cast(jsFState *, self);
    jsFContextChain_Mark(&js->fContextChain, js, sii_nil);
    jsFValue_Mark(js->fLastStatementValue, sii_nil);
    jsFCellObject_Mark(js->fGlobalObject, sii_nil);

    /* chain all local heap to global heap */
    for (i = 1; i < js->fContextChain.fContextStack.fCurrentLength; i++) {
        /* Ugh!: okey to skip the sentinel context? */
        ctx = &js->fContextChain.fContextStack.fBuffer[i];
        if (ctx->fLocalHeap) {
            SII_ASSERT(ctx->fLocalHeapTail);
            jsFCell_SetNextCell(ctx->fLocalHeapTail, in_gs, in_gs->fGlobalHeap);
            in_gs->fGlobalHeap = ctx->fLocalHeap;
            ctx->fLocalHeap = sii_nil;
        }
    }    /** @todo [TBD] need abstraction */
}

static void
jsFState__MarkChildCells(jsFGCRoot *self)
{
    jsFState *js;
    jsFGlobalState *gs;
    sii_int i;
    jsFExecContext *ctx;

    js = sii_down_cast(jsFState *, self);
    jsFContextChain_MarkPR(&js->fContextChain, js);
    jsFValue_MarkPR(js->fLastStatementValue);
    jsFCellObject_MarkPR(js->fGlobalObject);

    /* chain all local heap to global heap */
    gs = jsFState_GlobalState(js);
    for (i = 1; i < js->fContextChain.fContextStack.fCurrentLength; i++) {
        /* Ugh!: okey to skip the sentinel context? */
        ctx = &js->fContextChain.fContextStack.fBuffer[i];
        if (ctx->fLocalHeap) {
            SII_ASSERT(ctx->fLocalHeapTail);
            jsFCell_SetNextCell(ctx->fLocalHeapTail, gs, gs->fGlobalHeap);
            gs->fGlobalHeap = ctx->fLocalHeap;
            ctx->fLocalHeap = sii_nil;
        }
    }    /** @todo [TBD] need abstraction */
}

SII_PRIVATE SII_ROM jsFGCRoot_vtbl jsFState_gVTable = {
    jsFState__Mark,
    jsFState__MarkChildCells,
};

static sii_bool
jsFState_Initialize(jsFState *self, jsFHostState *in_hs)
{
    jsFExecContext *ctx;

    self->b.v = &jsFState_gVTable;
    if (!jsFGCRoot_Initialize(&self->b))
        return sii_false;
    self->fGlobalState = jsFHostState_GlobalState(in_hs); /* Must be initilized first. */
    if (!jsFContextChain_Initialize(&self->fContextChain, self)) {
        jsFGCRoot_Finalize(&self->b);
        return sii_false;
    }
    /* create the dummy context, which is used as the sentinel */
    ctx = jsFContextChain_EnterContext(&self->fContextChain, self, jsFExecContext_TYPE_PROGRAM, sii_nil, 0, 0);
    if (!ctx) {
        jsFContextChain_Finalize(&self->fContextChain, self);
        jsFGCRoot_Finalize(&self->b);
        return sii_false;
    }
    self->fStage = jsFState_STAGE_DORMANT;
    self->fPC = 0;
    self->fHostState = in_hs;
    self->fProgram = sii_nil;
    self->fLastStatementValue = jsFValue_ValueOfVoid();
    self->fLastError = jsFState_E_EXCEPTION;
    self->fFlag = SII_FLAG_NONE;
    self->fUserData = sii_nil;
    self->fObjectLiteralLayoutInfoRoot = jsFLayoutInfo_NewRoot(self);
#if 0 /* Temporary disabled LayoutInfo to avoid memory leak */
    if (!self->fObjectLiteralLayoutInfoRoot)
        return sii_false;
#endif
    jsFGlobalState_AddToGCRootSet(self->fGlobalState, &self->b);
#ifdef SII_CONFIG_JS_USE_TRACE
    self->fTraceProc = sii_nil;
    if (!jsFProfiler_Initialize(&self->fProfiler, self)) {
        jsFContextChain_ExitContext(&self->fContextChain, self);
        jsFContextChain_Finalize(&self->fContextChain, self);
        jsFGCRoot_Finalize(&self->b);
        return sii_false;
    }
#endif
#ifdef SII_CONFIG_JS_USE_STATISTICS
    sii_memset(&self->fStatistics, 0, sii_sizeof(self->fStatistics));
#endif
    return sii_true;
}

jsFState *
jsFState_NewDefaultState(jsFUniversalState *in_us, jsFState *in_opener)
{
    jsFState *self;
    jsFHostState *hs;
    jsFGlobalState *gs;

    if (in_opener) {
        gs = jsFState_GlobalState(in_opener);
        jsFGlobalState_AddRef(gs);
    } else {
        gs = jsFGlobalState_New(in_us);
        if (!gs) {
            return sii_nil;
        }
    }
    hs = jsFHostState_New(gs);
    if (!hs) {
        jsFGlobalState_Release(gs);
        return sii_nil;
    }
    self = jsFGlobalState_AllocItem(gs, sii_sizeof(*self));
    if (!self) {
        jsFHostState_Delete(hs);
        jsFGlobalState_Release(gs);
        return sii_nil;
    }
    if (!jsFState_Initialize(self, hs)) {
        jsFGlobalState_FreeItem(gs, self);
        jsFHostState_Delete(hs);
        jsFGlobalState_Release(gs);
        return sii_nil;
    }
    return self;
}

jsFState *
jsFState_NewMoreState(jsFState *self)
{
    jsFState *js;

    js = jsFState_AllocGlobalItem(self, sii_sizeof(*js));
    if (!js) {
        return sii_nil;
    }
    if (!jsFState_Initialize(js, jsFState_HostState(self))) {
        jsFState_FreeGlobalItem(self, js);
        return sii_nil;
    }
    jsFGlobalState_AddRef(jsFState_GlobalState(js));
    jsFHostState_AddRef(jsFState_HostState(js));
    return js;
}

void
jsFState_Delete(jsFState *self)
{
    jsFGlobalState *gs;

    jsFGlobalState_RemoveFromGCRootSet(self->fGlobalState, &self->b);
#ifdef SII_CONFIG_JS_USE_TRACE
    jsFProfiler_Finalize(&self->fProfiler);
#endif
    while (!jsFState_IsInSysLevel(self)) {
        jsFState_DoReturn(self, jsFValue_ValueOfUndefined());
    }
    jsFContextChain_ExitContext(&self->fContextChain, self);
    jsFContextChain_Finalize(&self->fContextChain, self);
    jsFHostState_Release(jsFState_HostState(self));
    jsFGCRoot_Finalize(&self->b);
    gs = jsFState_GlobalState(self);
    if (gs->fNRefs == 1) {
        jsFGlobalState_Delete(gs, self);
    } else {
        --gs->fNRefs;
        jsFGlobalState_FreeItem(gs, self);
    }
}

static sii_bool
jsFState_PrepareSharedObjects(jsFState *self)
{
    jsFGlobalState *gs;
    jsFHostState *hs;
    sii_int i;

    hs = jsFState_HostState(self);
    if (hs->fHostStock.fInitialized)
        return sii_true;
    gs = jsFState_GlobalState(self);
    for (i = 0; i < SII_VCID_JSID_ENUMS; i++) {
        SII_JS_TRY_ASSIGN(gs->fGlobalStock.fIdent[i], jsFState_NewCellFixedStringSS(self, jsFFamousIdent_Name(i), jsFFamousIdent_NameLen(i)));
    }
    for (i = 0; i < jsFGlobalStock_MAX_ONE_CHAR_STRING; i++) {
        SII_JS_TRY_ASSIGN(gs->fGlobalStock.fOneCharString[i], jsFState_NewCellFixedStringChar(self, i));
    }
    for (i = 0; i < jsFGlobalStock_MAX_NUMBER_STRING; i++) {
        SII_JS_TRY_ASSIGN(gs->fGlobalStock.fNumberString[i], jsFState_NewCellFixedStringUN(self, sii_numeric_cast(sii_word, i)));
    }

    /* Initialize prototype objects
     * Do not change the order of initializations below */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fObjectProto, jsFState_NewCellObjectProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fFunctionProto, jsFState_NewCellFunctionProto(self));

    SII_JS_TRY_BOOL(jsFState_PrepareInternalFunctions(self, &gs->fGlobalStock));
    SII_JS_TRY_BOOL(jsFState_PrepareOperatorFunctions(self, &gs->fGlobalStock));

    /* Initialize 'Object' constructer and 'Function' constructor
     * Do not change the order of initializations below */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fObjectFunc, jsFState_NewCellObjectFunc(self));
    SII_JS_TRY_BOOL(jsFCellObjectProto_PrepareStdProps(hs->fHostStock.fObjectProto, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fFunctionFunc, jsFState_NewCellFunctionFunc(self));
    SII_JS_TRY_BOOL(jsFCellFunctionProto_PrepareStdProps(hs->fHostStock.fFunctionProto, self));

    SII_JS_TRY_BOOL(jsFCellObjectFunc_PrepareStdProps(hs->fHostStock.fObjectFunc, self));
    SII_JS_TRY_BOOL(jsFCellFunctionFunc_PrepareStdProps(hs->fHostStock.fFunctionFunc, self));

    /* 'Error' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fErrorProto, jsFState_NewCellErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fErrorFunc, jsFState_NewCellErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellErrorProto_PrepareStdProps(hs->fHostStock.fErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellErrorFunc_PrepareStdProps(hs->fHostStock.fErrorFunc, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fEvalErrorProto, jsFState_NewCellEvalErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fEvalErrorFunc, jsFState_NewCellEvalErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellEvalErrorProto_PrepareStdProps(hs->fHostStock.fEvalErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellEvalErrorFunc_PrepareStdProps(hs->fHostStock.fEvalErrorFunc, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fRangeErrorProto, jsFState_NewCellRangeErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fRangeErrorFunc, jsFState_NewCellRangeErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellRangeErrorProto_PrepareStdProps(hs->fHostStock.fRangeErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellRangeErrorFunc_PrepareStdProps(hs->fHostStock.fRangeErrorFunc, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fRefErrorProto, jsFState_NewCellRefErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fRefErrorFunc, jsFState_NewCellRefErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellRefErrorProto_PrepareStdProps(hs->fHostStock.fRefErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellRefErrorFunc_PrepareStdProps(hs->fHostStock.fRefErrorFunc, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fSyntaxErrorProto, jsFState_NewCellSyntaxErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fSyntaxErrorFunc, jsFState_NewCellSyntaxErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellSyntaxErrorProto_PrepareStdProps(hs->fHostStock.fSyntaxErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellSyntaxErrorFunc_PrepareStdProps(hs->fHostStock.fSyntaxErrorFunc, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fTypeErrorProto, jsFState_NewCellTypeErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fTypeErrorFunc, jsFState_NewCellTypeErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellTypeErrorProto_PrepareStdProps(hs->fHostStock.fTypeErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellTypeErrorFunc_PrepareStdProps(hs->fHostStock.fTypeErrorFunc, self));

    SII_JS_TRY_ASSIGN(hs->fHostStock.fURIErrorProto, jsFState_NewCellURIErrorProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fURIErrorFunc, jsFState_NewCellURIErrorFunc(self));
    SII_JS_TRY_BOOL(jsFCellURIErrorProto_PrepareStdProps(hs->fHostStock.fURIErrorProto, self));
    SII_JS_TRY_BOOL(jsFCellURIErrorFunc_PrepareStdProps(hs->fHostStock.fURIErrorFunc, self));

    /* 'Array' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fArrayProto, jsFState_NewCellArrayProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fArrayFunc, jsFState_NewCellArrayFunc(self));
    SII_JS_TRY_BOOL(jsFCellArrayProto_PrepareStdProps(hs->fHostStock.fArrayProto, self));
    SII_JS_TRY_BOOL(jsFCellArrayFunc_PrepareStdProps(hs->fHostStock.fArrayFunc, self));

    /* 'Date' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fDateProto, jsFState_NewCellDateProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fDateFunc, jsFState_NewCellDateFunc(self));
    SII_JS_TRY_BOOL(jsFCellDateProto_PrepareStdProps(hs->fHostStock.fDateProto, self));
    SII_JS_TRY_BOOL(jsFCellDateFunc_PrepareStdProps(hs->fHostStock.fDateFunc, self));

    /* 'Boolean' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fBooleanProto, jsFState_NewCellBooleanProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fBooleanFunc, jsFState_NewCellBooleanFunc(self));
    SII_JS_TRY_BOOL(jsFCellBooleanProto_PrepareStdProps(hs->fHostStock.fBooleanProto, self));
    SII_JS_TRY_BOOL(jsFCellBooleanFunc_PrepareStdProps(hs->fHostStock.fBooleanFunc, self));

    /* 'Number' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fNumberProto, jsFState_NewCellNumberProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fNumberFunc, jsFState_NewCellNumberFunc(self));
    SII_JS_TRY_BOOL(jsFCellNumberProto_PrepareStdProps(hs->fHostStock.fNumberProto, self));
    SII_JS_TRY_BOOL(jsFCellNumberFunc_PrepareStdProps(hs->fHostStock.fNumberFunc, self));

    /* 'String' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fStringProto, jsFState_NewCellStringProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fStringFunc, jsFState_NewCellStringFunc(self));
    SII_JS_TRY_BOOL(jsFCellStringProto_PrepareStdProps(hs->fHostStock.fStringProto, self));
    SII_JS_TRY_BOOL(jsFCellStringFunc_PrepareStdProps(hs->fHostStock.fStringFunc, self));

    /* 'RegExp' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fRegExpProto, jsFState_NewCellRegExpProto(self));
    SII_JS_TRY_ASSIGN(hs->fHostStock.fRegExpFunc, jsFState_NewCellRegExpFunc(self));
    SII_JS_TRY_BOOL(jsFCellRegExpProto_PrepareStdProps(hs->fHostStock.fRegExpProto, self));
    SII_JS_TRY_BOOL(jsFCellRegExpFunc_PrepareStdProps(hs->fHostStock.fRegExpFunc, self));

    /* 'eval' */
    SII_JS_TRY_ASSIGN(hs->fHostStock.fEvalFunc, jsFState_NewCellEvalFunc(self));

    hs->fHostStock.fInitialized = sii_true;
    gs->fGlobalStock.fInitialized = sii_true;
    return sii_true;
}

sii_bool
jsFState_PrepareStandardObjects(jsFState *self)
{
    jsFCellObject *gobj;

    SII_JS_TRY_BOOL(jsFState_PrepareSharedObjects(self));
    if (!jsFState_HostState(self)->fGlobalObject) {
        SII_JS_TRY_ASSIGN(gobj, jsFState_NewCellGlobal(self));
        SII_JS_TRY_BOOL(jsFCellGlobal_PrepareStdProps(gobj, self));
        jsFState_HostState(self)->fGlobalObject = gobj;
    }
    self->fGlobalObject = jsFState_HostState(self)->fGlobalObject;
    return sii_true;
}

static sii_bool
jsFCellGlobal_Method_print_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int i;

    if (in_nargs == 0)
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    for (i = in_nargs - 1; i >= 0; --i)
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, i));
    return sii_true;
}

static sii_bool
jsFCellGlobal_Method_print_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        jsFState_PushValue(in_js, v);
        return sii_true;
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellGlobal_Method_print_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    (*in_js->fPrintProc)(jsFCellString_GetBuffer(jsFValue_GetString(v)), jsFCellString_Length(jsFValue_GetString(v)), sii_false);
    if (jsFState_IsStackEmpty(in_js)) {
        (*in_js->fPrintProc)(SII_VCNAM_JSID_empty_string, SII_VCLEN_JSID_empty_string, sii_true);
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    }
    (*in_js->fPrintProc)(SII_VCNAM_JSID_print_WhiteSpace, SII_VCLEN_JSID_print_WhiteSpace, sii_false);
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_Method_print[] = {
    jsFCellGlobal_Method_print_00,
    jsFCellGlobal_Method_print_01,
    jsFCellGlobal_Method_print_02,
};

sii_bool
jsFState_PreparePrintGlobalFunction(jsFState *self, void (*in_print_proc)(sii_wchar *, sii_int, sii_bool))
{
    self->fPrintProc = in_print_proc;
    SII_JS_TRY_ADD_METHOD(self->fGlobalObject, self, print, jsFCellGlobal_Method_print, sii_nil, 0);
    return sii_true;
}

static sii_bool
jsFCellGlobal_Method_gc(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

sii_bool
jsFState_PrepareGCGlobalFunction(jsFState *self)
{
    SII_JS_TRY_ADD_METHOD_NATIVE(self->fGlobalObject, self, gc, jsFCellGlobal_Method_gc, 0);
    return sii_true;
}

void *
jsFState_NewCell(jsFState *self, sii_int in_nbytes)
{
    jsFCell *cell;

    cell = jsFGlobalState_NewCell(jsFState_GlobalState(self), in_nbytes);
    if (!cell) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    cell->fCellTraceInfo.fBacktraceLength = backtrace(&cell->fCellTraceInfo.fBacktrace[0], SII_ARRAYSIZE(cell->fCellTraceInfo.fBacktrace));
#endif
    return cell;
}

#ifdef SII_CONFIG_JS_USE_LOCALGC
void *
jsFState_NewLocalCell_(jsFState *self, sii_int in_nbytes)
{
    jsFCell *cell;

    cell = jsFGlobalState_AllocItem(jsFState_GlobalState(self), in_nbytes);
    if (!cell) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    cell->fCellTraceInfo.fBacktraceLength = backtrace(&cell->fCellTraceInfo.fBacktrace[0], SII_ARRAYSIZE(cell->fCellTraceInfo.fBacktrace));
#endif
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCell++;
#endif
    jsFCell_ClearMarkFlag(cell);
    cell->fLocalMark = 0;
    jsFState_ChainCellToGlobalHeap(self, cell);
    return cell;
}

void
jsFState_ChainCellToGlobalHeap(jsFState *self, jsFCell *in_cell)
{
    jsFGlobalState *gs;
    jsFExecContext *ctx;

    gs = jsFState_GlobalState(self);
    ctx = jsFState_CurrentContext(self);
    if (ctx->fVariableObject || ctx->fLastFunctionLambdaContextIndex < 0) {
        /* chain to global heap */
        jsFCell_SetNextCell(in_cell, gs, gs->fGlobalHeap);
        gs->fGlobalHeap = in_cell;
    } else {
        ctx = jsFContextChain_GetByContextIndex(&self->fContextChain, ctx->fLastFunctionLambdaContextIndex);
        /* chain to local heap */
        if (!ctx->fLocalHeap)
            ctx->fLocalHeapTail = in_cell;
        jsFCell_SetNextCell(in_cell, gs, ctx->fLocalHeap);
        ctx->fLocalHeap = in_cell;
    }
}
#endif

static jsFState_EError
jsFState_CallProgram(jsFState *self)
{
    jsFCellObject *function;

    function = jsFState_NewCellFunctionLambda(self, jsFProgram_GeneratedLambda(self->fProgram));
    if (!function)
        return jsFState_E_FATAL;
    jsFState_PushObject(self, function);
    jsFState_PushNull(self);
    if (!jsFState_DoCall(self, 0))
        return jsFState_LastError(self);
    return jsFState_E_OK;
}

jsFState_EError
jsFState_Execute(jsFState *self)
{
    jsFProgram_EPoll prog_poll;
    jsFState_EError state_err;

    switch (self->fStage) {
    case jsFState_STAGE_DORMANT:
        SII_ASSERT(sii_false);
        return jsFState_E_POLL_CONTINUE;
    case jsFState_STAGE_COMPILING:
        prog_poll = jsFProgram_Compile(self->fProgram);
        switch (prog_poll) {
        case jsFProgram_POLL_CONTINUE:
            return jsFState_E_POLL_CONTINUE;
        case jsFProgram_POLL_DONE:
            state_err = jsFState_CallProgram(self);
            switch (state_err) {
            case jsFState_E_OK:
                self->fStage = jsFState_STAGE_EXECUTING;
                return jsFState_E_POLL_CONTINUE;
            case jsFState_E_EXCEPTION:
                self->fStage = jsFState_STAGE_ERROR_EXCEPTION;
                return jsFState_E_EXCEPTION;
            case jsFState_E_FATAL:
                self->fStage = jsFState_STAGE_ERROR_FATAL;
                return jsFState_E_FATAL;
            default:
                SII_ASSERT(sii_false);
            }
        case jsFProgram_POLL_ERROR_SYNTAX:
            self->fStage = jsFState_STAGE_ERROR_SYNTAX;
            return jsFState_E_SYNTAX;
        case jsFProgram_POLL_ERROR_FATAL:
            self->fStage = jsFState_STAGE_ERROR_FATAL;
            return jsFState_E_FATAL;
        default:
            SII_ASSERT(sii_false);
        }
    case jsFState_STAGE_EXECUTING:
        state_err = jsFState_VMExec(self);
        switch (state_err) {
        case jsFState_E_POLL_CONTINUE:
            return jsFState_E_POLL_CONTINUE;
        case jsFState_E_OK:
            self->fStage = jsFState_STAGE_EXECUTED;
            return jsFState_E_OK;
        case jsFState_E_EXCEPTION:
            self->fStage = jsFState_STAGE_ERROR_EXCEPTION;
            return jsFState_E_EXCEPTION;
        case jsFState_E_FATAL:
            self->fStage = jsFState_STAGE_ERROR_FATAL;
            return jsFState_E_FATAL;
        default:
            SII_ASSERT(sii_false);
        }
    case jsFState_STAGE_EXECUTED:
        return jsFState_E_OK;
    case jsFState_STAGE_ABORTED:
        SII_ASSERT(sii_false);
        return jsFState_E_OK;
    case jsFState_STAGE_ERROR_FATAL:
        return jsFState_E_FATAL;
    case jsFState_STAGE_ERROR_EXCEPTION:
        return jsFState_E_EXCEPTION;
    case jsFState_STAGE_ERROR_SYNTAX:
        return jsFState_E_SYNTAX;
    }
    SII_ASSERT(sii_false);
    return jsFState_E_FATAL;
}

void
jsFState_Abort(jsFState *self)
{
    switch (self->fStage) {
    case jsFState_STAGE_DORMANT:
        return;
    case jsFState_STAGE_COMPILING:
       /** @todo [TBD] you should tidy parser/codegen resources here */
        self->fStage = jsFState_STAGE_ABORTED;
        return;
    case jsFState_STAGE_EXECUTING:
        /** @todo [TBD] you should tidy jsFState resources here */
        self->fStage = jsFState_STAGE_ABORTED;
        return;
    case jsFState_STAGE_EXECUTED:
    case jsFState_STAGE_ABORTED:
    case jsFState_STAGE_ERROR_FATAL:
    case jsFState_STAGE_ERROR_EXCEPTION:
    case jsFState_STAGE_ERROR_SYNTAX:
        return;
    default:
        SII_ASSERT(sii_false);
    }
}

void
jsFState_AttachProgram(jsFState *self, jsFProgram *in_program)
{
    SII_ASSERT(self->fProgram == sii_nil);
    SII_ASSERT(self->fStage == jsFProgram_STAGE_DORMANT);
    self->fProgram = in_program;
    self->fStage = jsFState_STAGE_COMPILING;
}

void
jsFState_AttachProgramAfterCustomCall(jsFState *self, jsFProgram *in_program)
{
    SII_ASSERT(self->fProgram == sii_nil);
    SII_ASSERT(self->fStage == jsFProgram_STAGE_DORMANT);
    SII_ASSERT(in_program->fStage == jsFProgram_STAGE_COMPILED);
    self->fProgram = in_program;
    self->fStage = jsFState_STAGE_EXECUTING;
}

jsFProgram *
jsFState_DetachProgram(jsFState *self)
{
    jsFProgram *program;

    jsFState_Abort(self);
    program = self->fProgram;
    SII_ASSERT(program);
    self->fProgram = sii_nil;
    self->fStage = jsFState_STAGE_DORMANT;
    return program;
}

jsFValue
jsFState_ResultOfExecution(jsFState *self)
{
    switch (self->fStage) {
    case jsFState_STAGE_DORMANT:
    case jsFState_STAGE_COMPILING:
    case jsFState_STAGE_EXECUTING:
    case jsFState_STAGE_ABORTED:
        return jsFValue_ValueOfVoid();
    case jsFState_STAGE_EXECUTED:
    case jsFState_STAGE_ERROR_EXCEPTION:
        return jsFState_StackGetAt(self, -1);
    case jsFState_STAGE_ERROR_FATAL:
        return jsFValue_ValueOfError();
    case jsFState_STAGE_ERROR_SYNTAX:
        return jsFValue_ValueOfError();
    default:
        SII_ASSERT(sii_false);
    }
    return jsFValue_ValueOfVoid();
}

jsFCellLambda *
jsFState_GenerateCode(jsFState *self, jsFCellString *in_source, sii_bool in_as_function)
{
    jsFProgram *program;
    jsFCellObject *error;
    sii_int ret;
    sii_bool cacheable;
    jsFCellLambda *lambda;
    jsFCellString *source;
    FString *fs;

    jsFState_SetLastError(self, jsFState_E_FATAL);
    cacheable = sii_false;
    source = sii_nil;
    if (!in_as_function && jsFEvalCache_IsCacheable(in_source)) {
        if (!jsFCellString_IsFixedString(in_source)) {
            source = jsFState_NewCellFixedStringFCS(self, in_source);
            if (!source)
                return sii_nil;
        } else {
            source = in_source;
        }

        /* Find in_source in Eval Cache */
        lambda = jsFEvalCache_Find(&jsFState_GlobalState(self)->fEvalCache, source);
        if (lambda)
            return lambda;
        cacheable = sii_true;   /* Cache miss, but in_source is chacheable. */
    }

    fs = FString_NewSS(jsFCellString_GetBuffer(in_source), jsFCellString_Length(in_source));
    if (!fs)
        return sii_nil;
    program = jsFProgram_NewFS(self, in_as_function ? jsFExecContext_TYPE_FUNCTION : jsFExecContext_TYPE_EVAL, fs);
    if (!program) {
        FString_Delete(fs);
        return sii_nil;
    }
    /** @todo [TBD] should use jsFProgram_Compile. */
    do {
        ret = jsFParser_Progress(program->fParser); 
    } while (ret == jsFParser_POLL_CONTINUE);
    switch (ret) {
    case jsFParser_POLL_DONE:
        break;
    case jsFParser_POLL_PARSER_ERROR:
        SII_DP(("SyntaxError: Parser rejected at line:%d, pos:%d.", jsFParser_GetLineNumber(program->fParser) + 1, jsFParser_GetLinePos(program->fParser) + 1));
        /* throw SyntaxError */
        /** @todo [TBD] Should confirm line number. */
        goto exception_exit;
    case jsFParser_POLL_SCANNER_ERROR:
        SII_DP(("SyntaxError: Scanner rejected at line %d, pos:%d.", jsFParser_GetLineNumber(program->fParser) + 1, jsFParser_GetLinePos(program->fParser) + 1));
        /* throw SyntaxError */
        /** @todo [TBD] Should confirm line number. */
        goto exception_exit;
	default:
		SII_DP(("FatalError: Parser stops parsing with error."));
		goto error_exit;
    }
    if (in_as_function) {
        if (!jsFProgram_IsFunctionExpressionOnly(program))
            goto exception_exit;
    }

    if (!jsFCodeGen_GenerateCode(&program->fCodeGen)) {
        switch (jsFCodeGen_LastError(&program->fCodeGen)) {
        case jsFCodeGen_E_FATAL:
            goto error_exit;
        case jsFCodeGen_E_SYNTAX:
            goto exception_exit;
        default:
            SII_ASSERT(sii_false);
            goto error_exit;
        }
    }

    /** @todo [TBD] should use jsFProgram_GeneratedLambda. */
    lambda = program->fCodeGen.fGeneratedLambda;
    if (cacheable) {
        SII_ASSERT(source);
        jsFEvalCache_Register(&jsFState_GlobalState(self)->fEvalCache, source, lambda);
    }
    jsFProgram_Delete(program);
    return lambda;

 exception_exit:
    jsFProgram_Delete(program);
    error = jsFState_NewCellSyntaxErrorObject(self);
    if (!error)
        return sii_nil;
    jsFState_PushObject(self, error);
    jsFState_SetLastError(self, jsFState_E_EXCEPTION);
    return sii_nil;

 error_exit:
    jsFProgram_Delete(program);
    return sii_nil;
}

#ifdef SII_CONFIG_DEBUG

jsFHostState *
jsFState_HostState(jsFState *self)
{
    return jsFState_HostState_(self);
}

jsFGlobalState *
jsFState_GlobalState(jsFState *self)
{
    return jsFState_GlobalState_(self);
}

jsFHostStock *
jsFState_HostStock(jsFState *self)
{
    return jsFState_HostStock_(self);
}

jsFGlobalStock *
jsFState_GlobalStock(jsFState *self)
{
    return jsFState_GlobalStock_(self);
}

jsFUniversalState *
jsFState_UniversalState(jsFState *self)
{
    return jsFState_UniversalState_(self);
}

void *
jsFState_AllocUniversalItem(jsFState *self, sii_int in_nbytes)
{
    return jsFState_AllocUniversalItem_(self, in_nbytes);
}

void
jsFState_FreeUniversalItem(jsFState *self, void *in_item)
{
    jsFState_FreeUniversalItem_(self, in_item);
}

void *
jsFState_AllocGlobalItem(jsFState *self, sii_int in_nbytes)
{
    return jsFState_AllocGlobalItem_(self, in_nbytes);
}

void
jsFState_FreeGlobalItem(jsFState *self, void *in_item)
{
    jsFState_FreeGlobalItem_(self, in_item);
}

void *
jsFState_ReallocGlobalItem(jsFState *self, void *in_cur_item, sii_int in_cur_size, sii_int in_new_size)
{
    return jsFState_ReallocGlobalItem_(self, in_cur_item, in_cur_size, in_new_size);
}

void
jsFState_DeleteCell(jsFState *self, void *in_cell)
{
    jsFState_DeleteCell_(self, in_cell);
}

void
jsFState_PushValue(jsFState *self, jsFValue in_v)
{
    jsFState_PushValue_(self, in_v);
}

void
jsFState_PushUndefined(jsFState *self)
{
    jsFState_PushUndefined_(self);
}

void
jsFState_PushNull(jsFState *self)
{
    jsFState_PushNull_(self);
}

void
jsFState_PushVoid(jsFState *self)
{
    jsFState_PushVoid_(self);
}

void
jsFState_PushNumberNaN(jsFState *self)
{
    jsFState_PushNumberNaN_(self);
}

void
jsFState_PushNumberNegativeZero(jsFState *self)
{
    jsFState_PushNumberNegativeZero_(self);
}

void
jsFState_PushNumberInteger(jsFState *self, sii_int in_n)
{
    jsFState_PushNumberInteger_(self, in_n);
}

void
jsFState_PushObject(jsFState *self, jsFCellObject *in_o)
{
    jsFState_PushObject_(self, in_o);
}

void
jsFState_PushString(jsFState *self, jsFCellString *in_s)
{
    jsFState_PushString_(self, in_s);
}

void
jsFState_PushBoolean(jsFState *self, sii_bool in_b)
{
    jsFState_PushBoolean_(self, in_b);
}

void
jsFState_PushOpaque(jsFState *self, sii_opaque in_o)
{
    jsFState_PushOpaque_(self, in_o);
}

jsFValue
jsFState_StackGetAt(jsFState *self, sii_int in_index)
{
    return jsFState_StackGetAt_(self, in_index);
}

void
jsFState_StackSetAt(jsFState *self, sii_int in_index, jsFValue in_v)
{
    jsFState_StackSetAt_(self, in_index, in_v);
}

jsFValue
jsFState_GetArgument(jsFState *self, sii_int in_index)
{
    return jsFState_GetArgument_(self, in_index);
}

void
jsFState_SetArgument(jsFState *self, sii_int in_index, jsFValue in_v)
{
    jsFState_SetArgument_(self, in_index, in_v);
}

jsFValue
jsFState_GetContextArgument(jsFState *self, jsFExecContext *in_ctx, sii_int in_index)
{
    return jsFState_GetContextArgument_(self, in_ctx, in_index);
}

jsFValue
jsFState_GetContextRegister(jsFState *self, jsFExecContext *ctx, sii_int n)
{
    return jsFState_GetContextRegister_(self, ctx, n);
}

void
jsFState_SetContextRegister(jsFState *self, jsFExecContext *ctx, sii_int n, jsFValue v)
{
    jsFState_SetContextRegister_(self, ctx, n, v);
}

jsFValue *
jsFState_PThis(jsFState *self)
{
    return jsFState_PThis_(self);
}

jsFValue
jsFState_GetThis(jsFState *self)
{
    return jsFState_GetThis_(self);
}

jsFValue
jsFState_StackPop(jsFState *self)
{
    return jsFState_StackPop_(self);
}

void
jsFState_StackDrop(jsFState *self)
{
    jsFState_StackDrop_(self);
}

sii_bool
jsFState_IsStackEmpty(jsFState *self)
{
    return jsFState_IsStackEmpty_(self);
}

jsFExecContext *
jsFState_CurrentContext(jsFState *self)
{
    return jsFState_CurrentContext_(self);
}

jsFExecContext *
jsFState_CallingContext(jsFState *self)
{
    return jsFState_CallingContext_(self);
}

jsFExecContext *
jsFState_EvalCallingContext(jsFState *self)
{
    return jsFState_EvalCallingContext_(self);
}

jsFExecContext *
jsFState_GetContextByContextIndex(jsFState *self, sii_int in_index)
{
    return jsFState_GetContextByContextIndex_(self, in_index);
}

jsFExecContext *
jsFState_EnterContext(jsFState *self, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_arg_base, sii_int in_nargs)
{
    return jsFState_EnterContext_(self, in_type, in_func, in_arg_base, in_nargs);
}

void
jsFState_ExitContext(jsFState *self)
{
    jsFState_ExitContext_(self);
}

sii_bool
jsFState_IsInSysLevel(jsFState *self)
{
    return jsFState_IsInSysLevel_(self);
}

void
jsFState_SetLastStatementValue(jsFState *self, jsFValue in_v)
{
    jsFState_SetLastStatementValue_(self, in_v);
}

void
jsFState_SetLastError(jsFState *self, jsFState_EError in_err)
{
    jsFState_SetLastError_(self, in_err);
}

jsFState_EError
jsFState_LastError(jsFState *self)
{
    return jsFState_LastError_(self);
}

jsFProgram *
jsFState_Program(jsFState *self)
{
    return jsFState_Program_(self);
}

jsFCellString *
jsFState_StockIdent(jsFState *self, sii_int in_n)
{
    SII_ASSERT(0 <= in_n && in_n < SII_VCID_JSID_ENUMS);
    return jsFState_StockIdent_(self, in_n);
}

jsFValue
jsFState_StockIdentValue(jsFState *self, sii_int in_n)
{
    SII_ASSERT(0 <= in_n && in_n < SII_VCID_JSID_ENUMS);
    return jsFState_StockIdentValue_(self, in_n);
}

jsFCellString *
jsFState_StockOneCharString(jsFState *self, sii_int in_n)
{
    SII_ASSERT(0 <= in_n && in_n < jsFGlobalStock_MAX_ONE_CHAR_STRING);
    return jsFState_StockOneCharString_(self, in_n);
}

jsFCellString *
jsFState_StockNumberString(jsFState *self, sii_int in_n)
{
    SII_ASSERT(0 <= in_n && in_n < jsFGlobalStock_MAX_NUMBER_STRING);
    return jsFState_StockNumberString_(self, in_n);
}

jsFCellString *
jsFState_NewOrUseStockFixedCellStringUN(jsFState *self, sii_word i)
{
    return jsFState_NewOrUseStockFixedCellStringUN_(self, i);
}

jsFState *
jsFState_New(jsFUniversalState *in_us)
{
    return jsFState_New_(in_us);
}

void
jsFState_StoreExecStateAfterCall(jsFState *self, sii_int in_nitems_for_call)
{
    jsFState_StoreExecStateAfterCall_(self, in_nitems_for_call);
}

void
jsFState_RestoreExecState(jsFState *self)
{
    jsFState_RestoreExecState_(self);
}

void
jsFState_UpdateStackBaseAddress(jsFState *self)
{
    SII_ASSERT(jsFState_CurrentContext(self)->fStackBaseAddress - jsFState_CurrentContext(self)->fStackBase != self->fContextChain.fStack.fBuffer);
    jsFState_UpdateStackBaseAddress_(self);
}

sii_int
jsFState_SetLocalVariableRegisterFlag(sii_int lid)
{
    SII_ASSERT(!jsFState_IsLocalVariableRegister(lid));
    return jsFState_SetLocalVariableRegisterFlag_(lid);
}

sii_bool
jsFState_IsLocalVariableRegister(sii_int er)
{
    return jsFState_IsLocalVariableRegister_(er);
}

sii_int
jsFState_ClearLocalVariableRegisterFlag(sii_int r)
{
    SII_ASSERT(jsFState_IsLocalVariableRegister(r));
    return jsFState_ClearLocalVariableRegisterFlag_(r);
}

void
jsFState_ResetEscapeCondition(jsFState *self)
{
    jsFState_ResetEscapeCondition_(self);
}

sii_bool
jsFState_CheckEscapeCondition(jsFState *self)
{
    return jsFState_CheckEscapeCondition_(self);
}

jsFLayoutInfoBag *
jsFState_LayoutInfoTable(jsFState *self)
{
    return jsFState_LayoutInfoTable_(self);
}

FVarBag *
jsFState_GlobalVarBag(jsFState *self)
{
    return jsFState_GlobalVarBag_(self);
}

FBag *
jsFState_GlobalBag(jsFState *self)
{
    return jsFState_GlobalBag_(self);
}

sii_bool
jsFState_GCSuspended(jsFState *self)
{
    return jsFState_GCSuspended_(self);
}

void
jsFState_SuspendGC(jsFState *self)
{
    jsFState_SuspendGC_(self);
}

void
jsFState_ResumeGC(jsFState *self)
{
    jsFState_ResumeGC_(self);
}

#ifdef SII_CONFIG_JS_USE_TRACE
void
jsFState_SetTraceProc(jsFState *self, jsFTraceProc in_proc)
{
    jsFState_SetTraceProc_(self, in_proc);
}
#endif

#endif


/*              */
/* jsFEvalCache */
/*              */

sii_bool
jsFEvalCache_Initialize(jsFEvalCache *self)
{
    self->fNEntries = 0;
    self->fOldestEntry = 0;
    return sii_true;
}

sii_bool
jsFEvalCache_Finalize(jsFEvalCache *self)
{
    return sii_true;
}

void
jsFEvalCache_MarkPR(jsFEvalCache *self)
{
    sii_int i;

    for (i = 0; i < self->fNEntries; i++) {
        jsFCell_MarkPR(&self->fEntry[i].fSource->b);
        jsFCell_MarkPR(&self->fEntry[i].fLambda->b);
    }
}

void
jsFEvalCache_Mark(jsFEvalCache *self, jsFGlobalState *in_gs)
{
    sii_int i;

    for (i = 0; i < self->fNEntries; i++) {
        jsFCell_Mark(&self->fEntry[i].fSource->b, in_gs);
        jsFCell_Mark(&self->fEntry[i].fLambda->b, in_gs);
    }
}

jsFCellLambda *
jsFEvalCache_Find(jsFEvalCache *self, jsFCellString *in_source)
{
    sii_int i;

    SII_ASSERT(jsFCellString_IsFixedString(in_source));

    for (i = 0; i < self->fNEntries; i++) {
        if (self->fEntry[i].fSource == in_source)
            return self->fEntry[i].fLambda;
    }
    return sii_nil;
}

void
jsFEvalCache_Register(jsFEvalCache *self, jsFCellString *in_source, jsFCellLambda *in_lambda)
{
    /* Check cacheable with jsFEvalCache_IsCacheableCode() before call this function */
    SII_ASSERT(jsFCellString_IsFixedString(in_source));
    SII_ASSERT(jsFEvalCache_IsCacheable(in_source));

    jsFCell_LocalMark(&in_source->b);
    if (self->fNEntries < jsFEvalCache_MAX_ENTRY) {
        self->fEntry[self->fNEntries].fSource = in_source;
        self->fEntry[self->fNEntries].fLambda = in_lambda;
        self->fNEntries++;
    } else {
        SII_ASSERT(self->fNEntries == jsFEvalCache_MAX_ENTRY);
        self->fEntry[self->fOldestEntry].fSource = in_source;
        self->fEntry[self->fOldestEntry].fLambda = in_lambda;
        self->fOldestEntry++;
        if (self->fOldestEntry == jsFEvalCache_MAX_ENTRY)
            self->fOldestEntry = 0;
    }
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFEvalCache_IsCacheable(jsFCellString *in_source)
{
    return jsFEvalCache_IsCacheable_(in_source);
}

#endif


/*                 */
/* jsFCellFreeList */
/*                 */

sii_bool
jsFCellFreeList_Initialize(jsFCellFreeList *self)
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
jsFCellFreeList_MakeEmpty(jsFCellFreeList *self, jsFGlobalState *in_gs)
{
    jsFCellFreeList_Finalize(self, in_gs);
    SII_VERIFY(jsFCellFreeList_Initialize(self));
}

void
jsFCellFreeList_Finalize(jsFCellFreeList *self, jsFGlobalState *in_gs)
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
jsFValue_MarkPR(jsFValue self)
{
    if (jsFValue_IsCell(self)) {
        if (jsFValue_GetCell(self))   /** @todo [TBD] temporary workaround for delayed arguments object */
            jsFCell_MarkPR(jsFValue_GetCell(self));
    }
}

void
jsFValue_Mark(jsFValue self, jsFGlobalState *in_gs)
{
    if (jsFValue_IsCell(self)) {
        if (jsFValue_GetCell(self))   /** @todo [TBD] temporary workaround for delayed arguments object */
            jsFCell_Mark(jsFValue_GetCell(self), in_gs);
    }
}

void
jsFWormTable_Mark(jsFWormTable *self, jsFGlobalState *in_gs)
{
    jsFWormTableIter iter;

    jsFWormTable_IterHead(self, &iter);
    while (jsFWormTable_IterValid(self, &iter)) {
        jsFValue_Mark(jsFWormTable_IterGetAt(self, &iter), in_gs);
        jsFWormTable_IterNext(self, &iter);
    }
}

void
jsFPropertyTable_Mark(jsFPropertyTable *self, jsFGlobalState *in_gs)
{
    jsFPropertyTableIter iter;
    jsFProperty *prop;

    jsFPropertyTable_IterHead(self, &iter);
    while (jsFPropertyTable_IterValid(self, &iter)) {
        prop = jsFPropertyTable_IterPeek(self, &iter);
        jsFCellString__Mark(&prop->fPropName->b, in_gs);
        jsFValue_Mark(prop->fPropValue, in_gs);
        jsFPropertyTable_IterNext(self, &iter);
    }
}

static void
jsFState_MarkStockObjectPR(jsFGlobalState *in_gs)
{
    jsFGlobalStock *stock;
    sii_int i;

    stock = &in_gs->fGlobalStock;
    SII_ASSERT(stock->fInitialized);
    for (i = 0; i < SII_VCID_JSID_ENUMS; i++)
        jsFCell_MarkPR(&stock->fIdent[i]->b);
    for (i = 0; i < jsFGlobalStock_MAX_ONE_CHAR_STRING; i++)
        jsFCell_MarkPR(&stock->fOneCharString[i]->b);
    for (i = 0; i < jsFGlobalStock_MAX_NUMBER_STRING; i++)
        jsFCell_MarkPR(&stock->fNumberString[i]->b);
    jsFCellObject_MarkPR(stock->fToPrimitiveHintNone);
    jsFCellObject_MarkPR(stock->fToPrimitiveHintNumber);
    jsFCellObject_MarkPR(stock->fToPrimitiveHintString);
    jsFCellObject_MarkPR(stock->fDefaultValuePrefNumber);
    jsFCellObject_MarkPR(stock->fDefaultValuePrefString);
    jsFCellObject_MarkPR(stock->fToString);
    jsFCellObject_MarkPR(stock->fToNumber);
    /* operators */
    jsFCellObject_MarkPR(stock->fDoPutPropProgressive);
    jsFCellObject_MarkPR(stock->fDoGetPropProgressive);
    jsFCellObject_MarkPR(stock->fDoDelPropProgressive);
    jsFCellObject_MarkPR(stock->fDoInProgressive);
    jsFCellObject_MarkPR(stock->fDoEqualProgressive);
    jsFCellObject_MarkPR(stock->fDoNotEqualProgressive);
    jsFCellObject_MarkPR(stock->fDoAddProgressive);
    jsFCellObject_MarkPR(stock->fDoSubProgressive);
    jsFCellObject_MarkPR(stock->fDoMulProgressive);
    jsFCellObject_MarkPR(stock->fDoDivProgressive);
    jsFCellObject_MarkPR(stock->fDoModProgressive);
    jsFCellObject_MarkPR(stock->fDoLShiftProgressive);
    jsFCellObject_MarkPR(stock->fDoRShiftProgressive);
    jsFCellObject_MarkPR(stock->fDoURShiftProgressive);
    jsFCellObject_MarkPR(stock->fDoLessProgressive);
    jsFCellObject_MarkPR(stock->fDoGreaterProgressive);
    jsFCellObject_MarkPR(stock->fDoLessEqProgressive);
    jsFCellObject_MarkPR(stock->fDoGreaterEqProgressive);
    jsFCellObject_MarkPR(stock->fDoBitAndProgressive);
    jsFCellObject_MarkPR(stock->fDoBitXorProgressive);
    jsFCellObject_MarkPR(stock->fDoBitOrProgressive);
    jsFCellObject_MarkPR(stock->fDoBitNotProgressive);
	jsFCellObject_MarkPR(stock->fDoTypeofIdentProgressive);
    jsFCellObject_MarkPR(stock->fDoTypeofPropProgressive);
    jsFCellObject_MarkPR(stock->fDoToNumberProgressive);
    jsFCellObject_MarkPR(stock->fDoChangeSignProgressive);
    jsFCellObject_MarkPR(stock->fDoIncDecProgressive);
    jsFCellObject_MarkPR(stock->fDoIncDecGlobalProgressive);
    jsFCellObject_MarkPR(stock->fDoIncDecRegisterProgressive);
    jsFCellObject_MarkPR(stock->fDoIncDecPropProgressive);
    jsFCellObject_MarkPR(stock->fDoPutPropLengthProgressive);
    jsFCellObject_MarkPR(stock->fDoJumpAfterProgressiveCallProgressive);
    jsFCellObject_MarkPR(stock->fDoJumpFalseAfterProgressiveCallProgressive);
}

static void
jsFState_MarkStockObject(jsFGlobalState *in_gs)
{
    jsFGlobalStock *stock;
    sii_int i;

    stock = &in_gs->fGlobalStock;
    SII_ASSERT(stock->fInitialized);
    for (i = 0; i < SII_VCID_JSID_ENUMS; i++)
        jsFCellString__Mark(&stock->fIdent[i]->b, in_gs);
    for (i = 0; i < jsFGlobalStock_MAX_ONE_CHAR_STRING; i++)
        jsFCellString__Mark(&stock->fOneCharString[i]->b, in_gs);
    for (i = 0; i < jsFGlobalStock_MAX_NUMBER_STRING; i++)
        jsFCellString__Mark(&stock->fNumberString[i]->b, in_gs);
    jsFCellObject_Mark(stock->fToPrimitiveHintNone, in_gs);
    jsFCellObject_Mark(stock->fToPrimitiveHintNumber, in_gs);
    jsFCellObject_Mark(stock->fToPrimitiveHintString, in_gs);
    jsFCellObject_Mark(stock->fDefaultValuePrefNumber, in_gs);
    jsFCellObject_Mark(stock->fDefaultValuePrefString, in_gs);
    jsFCellObject_Mark(stock->fToString, in_gs);
    jsFCellObject_Mark(stock->fToNumber, in_gs);
    /* operators */
    jsFCellObject_Mark(stock->fDoPutPropProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoGetPropProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoDelPropProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoInProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoEqualProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoNotEqualProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoAddProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoSubProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoMulProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoDivProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoModProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoLShiftProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoRShiftProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoURShiftProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoLessProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoGreaterProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoLessEqProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoGreaterEqProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoBitAndProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoBitXorProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoBitOrProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoBitNotProgressive, in_gs);
	jsFCellObject_Mark(stock->fDoTypeofIdentProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoTypeofPropProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoToNumberProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoChangeSignProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoIncDecProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoIncDecGlobalProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoIncDecRegisterProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoIncDecPropProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoPutPropLengthProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoJumpAfterProgressiveCallProgressive, in_gs);
    jsFCellObject_Mark(stock->fDoJumpFalseAfterProgressiveCallProgressive, in_gs);
}

static void
jsFState_MarkHostStockObjectPR(jsFHostState *in_hs)
{
    jsFHostStock *stock;

    stock = &in_hs->fHostStock;
    SII_ASSERT(stock->fInitialized);
    jsFCellObject_MarkPR(stock->fObjectFunc);
    jsFCellObject_MarkPR(stock->fObjectProto);
    jsFCellObject_MarkPR(stock->fFunctionFunc);
    jsFCellObject_MarkPR(stock->fFunctionProto);
    jsFCellObject_MarkPR(stock->fArrayFunc);
    jsFCellObject_MarkPR(stock->fArrayProto);
    jsFCellObject_MarkPR(stock->fDateFunc);
    jsFCellObject_MarkPR(stock->fDateProto);
    jsFCellObject_MarkPR(stock->fBooleanFunc);
    jsFCellObject_MarkPR(stock->fBooleanProto);
    jsFCellObject_MarkPR(stock->fNumberFunc);
    jsFCellObject_MarkPR(stock->fNumberProto);
    jsFCellObject_MarkPR(stock->fStringFunc);
    jsFCellObject_MarkPR(stock->fStringProto);
    jsFCellObject_MarkPR(stock->fRegExpFunc);
    jsFCellObject_MarkPR(stock->fRegExpProto);
    jsFCellObject_MarkPR(stock->fErrorFunc);
    jsFCellObject_MarkPR(stock->fErrorProto);
    jsFCellObject_MarkPR(stock->fEvalErrorFunc);
    jsFCellObject_MarkPR(stock->fEvalErrorProto);
    jsFCellObject_MarkPR(stock->fRangeErrorFunc);
    jsFCellObject_MarkPR(stock->fRangeErrorProto);
    jsFCellObject_MarkPR(stock->fRefErrorFunc);
    jsFCellObject_MarkPR(stock->fRefErrorProto);
    jsFCellObject_MarkPR(stock->fSyntaxErrorFunc);
    jsFCellObject_MarkPR(stock->fSyntaxErrorProto);
    jsFCellObject_MarkPR(stock->fTypeErrorFunc);
    jsFCellObject_MarkPR(stock->fTypeErrorProto);
    jsFCellObject_MarkPR(stock->fURIErrorFunc);
    jsFCellObject_MarkPR(stock->fURIErrorProto);
}

void
jsFCell_MarkPR(jsFCell *in_cell)
{
    jsFCell *current, *parent, **field, *t;

    if (jsFCell_GetMarkFlag(in_cell))
        return;
    jsFCell_SetMarkFlag(in_cell);

    parent = sii_nil;
    current = in_cell;
    current->fGCCookie = 0;
    for (;;) {
        if (current->fGCCookie != jsFCell_CountChildCells(current)) {
            field = jsFCell_GetNthField(current, current->fGCCookie);
            if (field && *field && !jsFCell_GetMarkFlag(*field)) {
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
jsFGlobalState_MarkLivingPR(jsFGlobalState *self)
{
    jsFGCRoot *gcroot;

    if (jsFGlobalState_GCSuspended(self))
        return;

    for (gcroot = self->fGCRootSet; gcroot; gcroot = gcroot->fNext)
        jsFGCRoot_MarkChildCells(gcroot);

    jsFState_MarkStockObjectPR(self);
    jsFEvalCache_MarkPR(&self->fEvalCache);
}

void
jsFGlobalState_SweepGarbagePR(jsFGlobalState *self)
{
    jsFCell *cell, *prev, *next;

    cell = self->fGlobalHeap;
    prev = sii_nil;
    while (cell) {
        next = jsFCell_GetNextCell(cell, self);
        if (!jsFCell_GetMarkFlag(cell)) {
            jsFCell_Tidy(cell, self);
            jsFGlobalState_DeleteCell(self, cell);
            if (prev)
                jsFCell_SetNextCell(prev, self, next);
            else
                self->fGlobalHeap = next;
        } else {
            jsFCell_ClearMarkFlag(cell);
            prev = cell;
        }
        cell = next;
    }
    jsFCellFreeList_MakeEmpty(&self->fFreeList, self);
    self->fPropertyCache.fScopePropertyGeneration++;
}

void
jsFGlobalState_CollectGarbagePR(jsFGlobalState *self)
{
	jsFGlobalState_MarkLivingPR(self);
	jsFGlobalState_SweepGarbagePR(self);
}

void
jsFGlobalState_CollectGarbage(jsFGlobalState *self)
{
    jsFGCRoot *gcroot;
    jsFCell *cell, *prev, *next;

    if (jsFGlobalState_GCSuspended(self))
        return;

    for (gcroot = self->fGCRootSet; gcroot; gcroot = gcroot->fNext)
        jsFGCRoot_Mark(gcroot, self);

    jsFState_MarkStockObject(self);
    jsFEvalCache_Mark(&self->fEvalCache, self);

    cell = self->fGlobalHeap;
    prev = sii_nil;
    while (cell) {
        next = jsFCell_GetNextCell(cell, self);
        if (!jsFCell_GetMarkFlag(cell)) {
            jsFCell_Tidy(cell, self);
            jsFGlobalState_DeleteCell(self, cell);
            if (prev)
                jsFCell_SetNextCell(prev, self, next);
            else
                self->fGlobalHeap = next;
        } else {
            jsFCell_ClearMarkFlag(cell);
            prev = cell;
        }
        cell = next;
    }
    jsFCellFreeList_MakeEmpty(&self->fFreeList, self);
    self->fPropertyCache.fScopePropertyGeneration++;
}

void
jsFState_CollectGarbagePR(jsFState *self)
{
    jsFGlobalState_CollectGarbagePR(jsFState_GlobalState(self));
}

void
jsFState_CollectGarbage(jsFState *self)
{
    jsFGlobalState_CollectGarbage(jsFState_GlobalState(self));
}

void
jsFState_MarkLivingPR(jsFState *self)
{
    jsFGlobalState_MarkLivingPR(jsFState_GlobalState(self));
}

void
jsFState_SweepGarbagePR(jsFState *self)
{
    jsFGlobalState_SweepGarbagePR(jsFState_GlobalState(self));
}

void
jsFExecContext_CollectLocalGarbage(jsFExecContext *self, jsFState *in_js)
{
#ifdef SII_CONFIG_JS_USE_LOCALGC
    jsFGlobalState *gs;
    jsFCell *cell, *prev, *next;

    gs = jsFState_GlobalState(in_js);
    if (jsFState_GCSuspended(in_js))
        goto chain_to_global;   /* Ugh!: is that right way to skip GC? */
    if (self->fVariableObject)
        goto chain_to_global; /* current context is referred by others. give up local gc */

    /* sweep local heap */
    cell = self->fLocalHeap;
    prev = sii_nil;
    while (cell) {
        next = jsFCell_GetNextCell(cell, gs);
        if (!cell->fLocalMark) {
            jsFCell_LocalTidy(cell, gs);
            if (prev)
                jsFCell_SetNextCell(prev, gs, next);
            else
                self->fLocalHeap = next;
        } else {
            prev = cell;
        }
        cell = next;
    }
    self->fLocalHeapTail = prev;
    SII_ASSERT(self->fLocalHeap ? self->fLocalHeapTail != sii_nil : sii_true);

 chain_to_global:
    /* chain to global */
    if (self->fLocalHeap) {
        SII_ASSERT(self->fLocalHeapTail);
        jsFCell_SetNextCell(self->fLocalHeapTail, gs, gs->fGlobalHeap);
        gs->fGlobalHeap = self->fLocalHeap;
        self->fLocalHeap = sii_nil;
    }
#endif
}

/* This function cleanups nested local heaps when a fatal error occurs */
void
jsFState_CleanupLocalHeaps(jsFState *self)
{
    sii_int i;
    jsFExecContext *ctx;
	
    jsFState_SuspendGC(self);
    /* Ugh!: the code below depends on implementation details; need more abstraction */
    for (i = self->fContextChain.fContextStack.fCurrentLength - 1; i > 0; --i) {
        ctx = jsFState_GetContextByContextIndex(self, i);
        jsFExecContext_CollectLocalGarbage(ctx, self);
    }
    jsFState_ResumeGC(self);
}

#ifdef SII_CONFIG_DEBUG
void
jsFState_DebugDumpGCInfo(jsFState *self)
{
    jsFCell *o;
    jsFGlobalState *gs;
    sii_int n, m;

    gs = jsFState_GlobalState(self);
    o = gs->fGlobalHeap;
    n = 0; m = 0;
    while (o) {
        n++;
        if (jsFCell_GetMarkFlag(o))
            m++;
        o = jsFCell_GetNextCell(o, gs);
    }
    SII_DP(("GlobalHeap -> %d/%d", m, n));
}
#endif

void
jsFExecContext_MarkPR(jsFExecContext *self)
{
    jsFScopeChainIter iter;

    jsFCellObject_MarkPR(self->fFunction); /** @todo [TBD] should call jsFCellFunction__Mark() directly */
    jsFValue_MarkPR(self->fThis);
    if (self->fVariableObject)
        jsFCellObject_MarkPR(self->fVariableObject); /* current context may not be in context chain */
    jsFScopeChain_IterHead(&self->fScopeChain, &iter);
    while (jsFScopeChain_IterValid(&self->fScopeChain, &iter)) {
        jsFCellObject_MarkPR(jsFScopeChain_IterPeek(&self->fScopeChain, &iter));
        jsFScopeChain_IterNext(&self->fScopeChain, &iter);
    }
}

void
jsFExecContext_Mark(jsFExecContext *self, jsFGlobalState *in_gs)
{
    jsFScopeChainIter iter;

    jsFCellObject_Mark(self->fFunction, in_gs); /** @todo [TBD] should call jsFCellFunction__Mark() directly */
    jsFValue_Mark(self->fThis, in_gs);
    if (self->fVariableObject)
        jsFCellObject_Mark(self->fVariableObject, in_gs); /* current context may not be in context chain */
    jsFScopeChain_IterHead(&self->fScopeChain, &iter);
    while (jsFScopeChain_IterValid(&self->fScopeChain, &iter)) {
        jsFCellObject_Mark(jsFScopeChain_IterPeek(&self->fScopeChain, &iter), in_gs);
        jsFScopeChain_IterNext(&self->fScopeChain, &iter);
    }
}

void
jsFContextChain_MarkPR(jsFContextChain *self, jsFState *in_js)
{
    sii_int i;

    for (i = 1; i < self->fContextStack.fCurrentLength; i++)    /* Ugh!: okey to skip the sentinel context? */
        jsFExecContext_MarkPR(&self->fContextStack.fBuffer[i]);
    /** @todo [TBD] need abstraction */
    for (i = 0; i < self->fStack.fCurrentLength; i++)
        jsFValue_MarkPR(self->fStack.fBuffer[i]);
}

void
jsFContextChain_Mark(jsFContextChain *self, jsFState *in_js, jsFGlobalState *in_gs)
{
    sii_int i;

    for (i = 1; i < self->fContextStack.fCurrentLength; i++)    /* Ugh!: okey to skip the sentinel context? */
        jsFExecContext_Mark(&self->fContextStack.fBuffer[i], in_gs);
    for (i = 0; i < self->fStack.fCurrentLength; i++)
        jsFValue_Mark(self->fStack.fBuffer[i], in_gs);
}

void
jsFLocalVarSpecTable_Mark(jsFLocalVarSpecTable *self, jsFGlobalState *in_gs)
{
    jsFLocalVarSpec *spec, *tail;

    spec = &self->fBuffer[0];
    tail = &self->fBuffer[self->fCurrentLength];
    SII_ASSERT(spec < tail);
    do {
        jsFCell_Mark(&spec->fLocalVarName->b, in_gs);
    } while (++spec < tail);
}


/*                             */
/* stock progressive functions */
/*                             */

/* ToPrimitive(hint = none) */
static sii_bool
jsFState_ToPrimitiveHintNone_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_IsObject(*in_this)) {
        return jsFState_DoReturn(in_js, *in_this);
    }
    return jsFCellObject_DefaultValue(jsFValue_GetObject(*in_this), in_js);
}

static sii_bool
jsFState_ToPrimitiveHintNone_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToPrimitiveHintNoneProcArray[] = {
    jsFState_ToPrimitiveHintNone_00,
    jsFState_ToPrimitiveHintNone_01,
};

/* ToPrimitive(hint = Number) */
static sii_bool
jsFState_ToPrimitiveHintNumber_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_IsObject(*in_this)) {
        return jsFState_DoReturn(in_js, *in_this);
    }
    return sii_true;
}

static sii_bool
jsFState_ToPrimitiveHintNumber_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_valueOf), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }
}

static sii_bool
jsFState_ToPrimitiveHintNumber_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;

    v_method = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsVoid(v_method) || !jsFValue_IsObject(v_method)) {
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 2);
    }
    /* Ugh!: should check if it implements [[Call]] */
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFState_ToPrimitiveHintNumber_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackGetAt(in_js, -1);
    if (!jsFValue_IsObject(v))
        return jsFState_DoReturn(in_js, v);
    return sii_true;
}

static sii_bool
jsFState_ToPrimitiveHintNumber_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toString), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }
}


static sii_bool
jsFState_ToPrimitiveHintNumber_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFCellObject *error;

    v_method = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsVoid(v_method) || !jsFValue_IsObject(v_method)) {
        error = jsFState_NewCellTypeErrorObject(in_js);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    /* Ugh!: should check if it implements [[Call]] */
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFState_ToPrimitiveHintNumber_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *error;
    jsFValue v;

    v = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsObject(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToPrimitiveHintNumberProcArray[] = {
    jsFState_ToPrimitiveHintNumber_00,
    jsFState_ToPrimitiveHintNumber_01,
    jsFState_ToPrimitiveHintNumber_02,
    jsFState_ToPrimitiveHintNumber_03,
    jsFState_ToPrimitiveHintNumber_04,
    jsFState_ToPrimitiveHintNumber_05,
    jsFState_ToPrimitiveHintNumber_06,
};

/* ToPrimitive(hint = String) */
#define jsFState_ToPrimitiveHintString_00 jsFState_ToPrimitiveHintNumber_00

static sii_bool
jsFState_ToPrimitiveHintString_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toString), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }

}

#define jsFState_ToPrimitiveHintString_02 jsFState_ToPrimitiveHintNumber_02
#define jsFState_ToPrimitiveHintString_03 jsFState_ToPrimitiveHintNumber_03

static sii_bool
jsFState_ToPrimitiveHintString_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_valueOf), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }
}


#define jsFState_ToPrimitiveHintString_05 jsFState_ToPrimitiveHintNumber_05
#define jsFState_ToPrimitiveHintString_06 jsFState_ToPrimitiveHintNumber_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToPrimitiveHintStringProcArray[] = {
    jsFState_ToPrimitiveHintString_00,
    jsFState_ToPrimitiveHintString_01,
    jsFState_ToPrimitiveHintString_02,
    jsFState_ToPrimitiveHintString_03,
    jsFState_ToPrimitiveHintString_04,
    jsFState_ToPrimitiveHintString_05,
    jsFState_ToPrimitiveHintString_06,
};

/* object.[[DefaultValue]] (preferring Number) */
#define jsFCellObject_DefaultValuePrefNumber_00 jsFState_ToPrimitiveHintNumber_01
#define jsFCellObject_DefaultValuePrefNumber_01 jsFState_ToPrimitiveHintNumber_02
#define jsFCellObject_DefaultValuePrefNumber_02 jsFState_ToPrimitiveHintNumber_03
#define jsFCellObject_DefaultValuePrefNumber_03 jsFState_ToPrimitiveHintNumber_04
#define jsFCellObject_DefaultValuePrefNumber_04 jsFState_ToPrimitiveHintNumber_05
#define jsFCellObject_DefaultValuePrefNumber_05 jsFState_ToPrimitiveHintNumber_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObject_gDefaultValuePrefNumberProcArray[] = {
    jsFCellObject_DefaultValuePrefNumber_00,
    jsFCellObject_DefaultValuePrefNumber_01,
    jsFCellObject_DefaultValuePrefNumber_02,
    jsFCellObject_DefaultValuePrefNumber_03,
    jsFCellObject_DefaultValuePrefNumber_04,
    jsFCellObject_DefaultValuePrefNumber_05,
};

/* object.[[DefaultValue]] (preferring String) */
#define jsFCellObject_DefaultValuePrefString_00 jsFState_ToPrimitiveHintString_01
#define jsFCellObject_DefaultValuePrefString_01 jsFState_ToPrimitiveHintString_02
#define jsFCellObject_DefaultValuePrefString_02 jsFState_ToPrimitiveHintString_03
#define jsFCellObject_DefaultValuePrefString_03 jsFState_ToPrimitiveHintString_04
#define jsFCellObject_DefaultValuePrefString_04 jsFState_ToPrimitiveHintString_05
#define jsFCellObject_DefaultValuePrefString_05 jsFState_ToPrimitiveHintString_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObject_gDefaultValuePrefStringProcArray[] = {
    jsFCellObject_DefaultValuePrefString_00,
    jsFCellObject_DefaultValuePrefString_01,
    jsFCellObject_DefaultValuePrefString_02,
    jsFCellObject_DefaultValuePrefString_03,
    jsFCellObject_DefaultValuePrefString_04,
    jsFCellObject_DefaultValuePrefString_05,
};

static sii_bool
jsFState_ToString_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = *in_this;
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, self);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        return jsFState_DoReturn(self, v);
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_ToString_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    *in_this = jsFState_StackPop(self);
    return jsFState_DoJumpRel(self, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToStringProcArray[] = {
    jsFState_ToString_00,
    jsFState_ToString_01,
};

static sii_bool
jsFState_ToNumber_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = *in_this;
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, self);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        return jsFState_DoReturn(self, v);
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_ToNumber_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    *in_this = jsFState_StackPop(self);
    return jsFState_DoJumpRel(self, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToNumberProcArray[] = {
    jsFState_ToNumber_00,
    jsFState_ToNumber_01,
};

sii_bool
jsFState_PrepareInternalFunctions(jsFState *self, jsFGlobalStock *in_stock)
{
    in_stock->fToPrimitiveHintNone = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToPrimitiveHintNoneProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToPrimitiveHintNone)
        return sii_false;
    in_stock->fToPrimitiveHintNumber = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToPrimitiveHintNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToPrimitiveHintNumber)
        return sii_false;
    in_stock->fToPrimitiveHintString = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToPrimitiveHintStringProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToPrimitiveHintString)
        return sii_false;
    in_stock->fDefaultValuePrefNumber = jsFState_NewCellFunctionProgressiveInternal(self, jsFCellObject_gDefaultValuePrefNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDefaultValuePrefNumber)
        return sii_false;
    in_stock->fDefaultValuePrefString = jsFState_NewCellFunctionProgressiveInternal(self, jsFCellObject_gDefaultValuePrefStringProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDefaultValuePrefString)
        return sii_false;
    in_stock->fToString = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToStringProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToString)
        return sii_false;
    in_stock->fToNumber = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToNumber)
        return sii_false;
    return sii_true;
}


/*         */
/* scratch */
/*         */

static void
print(sii_wchar *in_s, sii_int in_len, sii_bool in_newline)
{
    if (in_newline)
        SII_DP(("%.*w", in_len, in_s));
    else
        SII_DPW(("%.*w", in_len, in_s));
}

#ifdef SII_CONFIG_ENABLE_UNITTEST

void
jsFState_Test0001(void)
{
    jsFUniversalState us;
    jsFState *js;
    jsFCellLambda *lambda;
    jsFCellObject *function;
    sii_bool ok;
    jsFParser_POLL ret;
    sii_int err;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);
    jsFState_PreparePrintGlobalFunction(js, print);

    js->fProgram = jsFProgram_New(js, jsFExecContext_TYPE_PROGRAM);
    jsFProgram_AppendText(js->fProgram, FString_NewCSA(SII_T("function f(a) { return a } f(1);")));
    do {
        ret = jsFParser_Progress(js->fProgram->fParser);
    } while (ret == jsFParser_POLL_CONTINUE);
    SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);

    SII_D(jsFSyntaxTree_DebugDump(&js->fProgram->fSyntaxTree));
    if (jsFCodeGen_GenerateCode(&js->fProgram->fCodeGen)) {
        lambda = js->fProgram->fCodeGen.fGeneratedLambda;
#ifdef SII_CONFIG_DEBUG
        jsFCellLambda_DebugDumpCodeAll(lambda);
#endif
        function = jsFState_NewCellFunctionLambda(js, lambda);
        jsFState_PushObject(js, function);
        jsFState_PushNull(js);    /* this */
        ok = jsFState_DoCall(js, 0); SII_ASSERT(ok);
        do {
            err = jsFState_VMExec(js);
        } while (err == jsFState_E_POLL_CONTINUE);
        if (err != jsFState_E_OK) {
            switch (jsFState_LastError(js)) {
            case jsFState_E_FATAL:      SII_DP(("VMExec: Fatal Error"));   break;
            case jsFState_E_EXCEPTION:  SII_DP(("VMExec: Exception"));     break;
            default:                    SII_ASSERT(sii_false);
            }
        }
        jsFState_DebugDumpStack(js);
    } else {
        if (js->fProgram->fCodeGen.fLastError == jsFCodeGen_E_FATAL)
            SII_DP(("CodeGen: Fatal Error"));
        else
            SII_DP(("CodeGen: Syntax Error"));
    }

    jsFState_DebugDumpGCInfo(js);
    jsFState_CollectGarbagePR(js);
    jsFState_DebugDumpGCInfo(js);

    jsFProgram_Delete(js->fProgram);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

void
jsFState_Test0002(jsFUniversalState *in_us)
{
    jsFProgram *prog, *prog2;
    jsFState *js_default, *js;
    jsFCellObject *function;
    jsFParser_POLL ret;
    sii_int err;

    js_default = jsFState_New(in_us);
    jsFState_PrepareStandardObjects(js_default);

    prog = jsFProgram_NewFS(js_default, jsFExecContext_TYPE_PROGRAM, FString_NewCSA(SII_T("isNaN(Math.atan2(NaN, 0))")));
    do {
        ret = jsFParser_Progress(prog->fParser);
    } while (ret != jsFParser_POLL_DONE);
    /* SII_D(jsFSyntaxTree_DebugDump(&prog->fSyntaxTree)); */

    jsFCodeGen_GenerateCode(&prog->fCodeGen);
#ifdef SII_CONFIG_DEBUG
    /* jsFCellLambda_DebugDumpCodeAll(prog->fCodeGen.fGeneratedLambda); */
#endif

    js = jsFState_NewMoreState(js_default);
    jsFState_PrepareStandardObjects(js);
    js->fProgram = prog;

    function = jsFState_NewCellFunctionLambda(js, prog->fCodeGen.fGeneratedLambda);
    jsFState_PushObject(js, function);
    jsFState_PushNull(js);    /* this */
    jsFState_DoCall(js, 0);
    do {
        err = jsFState_VMExec(js);
    } while (err == jsFState_E_POLL_CONTINUE);

    prog2 = jsFProgram_NewFS(js_default, jsFExecContext_TYPE_PROGRAM, FString_NewCSA(SII_T("isNaN(Math.atan2(NaN, 0))")));
    do {
        ret = jsFParser_Progress(prog2->fParser);
    } while (ret != jsFParser_POLL_DONE);
    /* SII_D(jsFSyntaxTree_DebugDump(&prog2->fSyntaxTree)); */

    jsFCodeGen_GenerateCode(&prog2->fCodeGen);
#ifdef SII_CONFIG_DEBUG
    /* jsFCellLambda_DebugDumpCodeAll(prog2->fCodeGen.fGeneratedLambda); */
#endif
    js->fProgram = prog2;

    function = jsFState_NewCellFunctionLambda(js, prog2->fCodeGen.fGeneratedLambda);
    jsFState_PushObject(js, function);
    jsFState_PushNull(js);    /* this */
    jsFState_DoCall(js, 0);
    do {
        err = jsFState_VMExec(js);
    } while (err == jsFState_E_POLL_CONTINUE);

    jsFState_DebugDumpGCInfo(js);
    jsFState_CollectGarbagePR(js);
    jsFState_DebugDumpGCInfo(js);

    jsFState_Delete(js);
    jsFProgram_Delete(prog);
    jsFProgram_Delete(prog2);

    jsFState_Delete(js_default);
}

void
jsFState_Test0003(void)
{
    jsFUniversalState us;
    jsFState *js;
    jsFState_EError err;
    FString *src;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);
    jsFState_PreparePrintGlobalFunction(js, print);

    src = FString_NewCSA(SII_T("var f = 1; eval('function f(){return 2;}'); f();"));
    jsFState_AttachProgram(js, jsFProgram_NewFS(js, jsFExecContext_TYPE_PROGRAM, src));
    do {
        err = jsFState_Execute(js);
    } while (err == jsFState_E_POLL_CONTINUE);
    switch (err) {
    case jsFState_E_OK:
        SII_DP(("jsFState_E_OK"));
        break;
    case jsFState_E_EXCEPTION:
        SII_DP(("jsFState_E_EXCEPTION"));
        break;
    case jsFState_E_SYNTAX:
        SII_DP(("jsFState_E_SYNTAX"));
        break;
    case jsFState_E_FATAL:
        SII_DP(("jsFState_E_FATAL"));
        break;
    default:
        SII_ASSERT(sii_false);
    }
#ifdef SII_CONFIG_DEBUG
    SII_DPW(("Result -> "));
    jsFValue_DebugDump(jsFState_ResultOfExecution(js));
    SII_DP((""));
#endif

    jsFState_DebugDumpGCInfo(js);
    jsFState_CollectGarbagePR(js);
    jsFState_DebugDumpGCInfo(js);

    jsFProgram_Delete(jsFState_DetachProgram(js));
    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

void
jsFState_Test0004(void)
{
    jsFUniversalState us;
    jsFState *js;
    jsFProgram_EPoll prog_poll;
    jsFState_EError err;
    FString *src;
    jsFProgram *program;
    jsFCellObject *function;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);
    jsFState_PreparePrintGlobalFunction(js, print);

    /* compile */
    src = FString_NewCSA(SII_T("print('Customized this -> ' + this);"));
    program = jsFProgram_NewFS(js, jsFExecContext_TYPE_PROGRAM, src);
    do {
        prog_poll = jsFProgram_Compile(program);
    } while (prog_poll == jsFProgram_POLL_CONTINUE);

    /* customized call */
    jsFState_SuspendGC(js);
    function = jsFState_NewCellFunctionLambda(js, jsFProgram_GeneratedLambda(program));
    jsFState_PushObject(js, function);
    jsFState_PushNumberInteger(js, 3);
    jsFState_DoCall(js, 0);
    jsFState_ResumeGC(js);

    /* execution */
    jsFState_AttachProgramAfterCustomCall(js, program);
    do {
        err = jsFState_Execute(js);
    } while (err == jsFState_E_POLL_CONTINUE);

    /* result */
    switch (err) {
    case jsFState_E_OK:
        SII_DP(("Execution Finished."));
        break;
    case jsFState_E_EXCEPTION:
        SII_DP(("Unhandled Exception."));
        break;
    case jsFState_E_SYNTAX:
        SII_DP(("Syntax Error."));
        break;
    case jsFState_E_FATAL:
        SII_DP(("Fatal Error."));
        break;
    default:
        SII_ASSERT(sii_false);
    }
#ifdef SII_CONFIG_DEBUG
    SII_DPW(("Result -> "));
    jsFValue_DebugDump(jsFState_ResultOfExecution(js));
    SII_DP((""));
#endif

    jsFState_DebugDumpGCInfo(js);
    jsFState_CollectGarbagePR(js);
    jsFState_DebugDumpGCInfo(js);

    jsFProgram_Delete(jsFState_DetachProgram(js));
    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

/* test for usage of 'var in multiple programs */
void
jsFState_Test0005(jsFUniversalState *in_us)
{
    jsFProgram *prog, *prog2;
    jsFState *js_default, *js;
    jsFCellObject *function;
    jsFParser_POLL ret;
    sii_int err;

    js_default = jsFState_New(in_us);
    jsFState_PrepareStandardObjects(js_default);

    prog = jsFProgram_NewFS(js_default, jsFExecContext_TYPE_PROGRAM, FString_NewCSA(SII_T("this.__proto__.a = 5;")));
    do {
        ret = jsFParser_Progress(prog->fParser);
    } while (ret != jsFParser_POLL_DONE);
    /* SII_D(jsFSyntaxTree_DebugDump(&prog->fSyntaxTree)); */

    jsFCodeGen_GenerateCode(&prog->fCodeGen);
#ifdef SII_CONFIG_DEBUG
    /* jsFCellLambda_DebugDumpCodeAll(prog->fCodeGen.fGeneratedLambda); */
#endif

    js = jsFState_NewMoreState(js_default);
    jsFState_PrepareStandardObjects(js);
    js->fProgram = prog;

    function = jsFState_NewCellFunctionLambda(js, prog->fCodeGen.fGeneratedLambda);
    jsFState_PushObject(js, function);
    jsFState_PushNull(js);    /* this */
    jsFState_DoCall(js, 0, jsFExecContext_TYPE_PROGRAM);
    do {
        err = jsFState_VMExec(js);
    } while (err == jsFState_E_POLL_CONTINUE);

    prog2 = jsFProgram_NewFS(js_default, jsFExecContext_TYPE_PROGRAM, FString_NewCSA(SII_T("var a; a = 5;")));
    do {
        ret = jsFParser_Progress(prog2->fParser);
    } while (ret != jsFParser_POLL_DONE);
    /* SII_D(jsFSyntaxTree_DebugDump(&prog2->fSyntaxTree)); */

    jsFCodeGen_GenerateCode(&prog2->fCodeGen);
#ifdef SII_CONFIG_DEBUG
    /* jsFCellLambda_DebugDumpCodeAll(prog2->fCodeGen.fGeneratedLambda); */
#endif
    js->fProgram = prog2;

    function = jsFState_NewCellFunctionLambda(js, prog2->fCodeGen.fGeneratedLambda);
    jsFState_PushObject(js, function);
    jsFState_PushNull(js);    /* this */
    jsFState_DoCall(js, 0, jsFExecContext_TYPE_PROGRAM);
    do {
        err = jsFState_VMExec(js);
    } while (err == jsFState_E_POLL_CONTINUE);

    jsFState_DebugDumpGCInfo(js);
    jsFState_CollectGarbagePR(js);
    jsFState_DebugDumpGCInfo(js);

    function = jsFState_NewCellFunctionLambda(js, prog2->fCodeGen.fGeneratedLambda);
    jsFState_PushObject(js, function);
    jsFState_PushNull(js);    /* this */
    jsFState_DoCall(js, 0, jsFExecContext_TYPE_PROGRAM);
    do {
        err = jsFState_VMExec(js);
    } while (err == jsFState_E_POLL_CONTINUE);

    jsFState_DebugDumpGCInfo(js);
    jsFState_CollectGarbagePR(js);
    jsFState_DebugDumpGCInfo(js);

    jsFState_Delete(js);
    jsFProgram_Delete(prog);
    jsFProgram_Delete(prog2);

    jsFState_Delete(js_default);
}

#endif  /* SII_CONFIG_ENABLE_UNITTEST */


#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
sii_int js_g_n_marked_cells = 0;
sii_int js_g_gc_count = 0;
#endif

