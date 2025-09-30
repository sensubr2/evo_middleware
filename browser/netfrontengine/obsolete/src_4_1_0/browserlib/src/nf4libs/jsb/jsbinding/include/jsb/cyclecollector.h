/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et fdm=marker:
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef JSB_CYCLECOLLECTOR_H
#define JSB_CYCLECOLLECTOR_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif

SII_BEGIN_C_LINKAGE

/* typedef */

typedef struct jsbFCycleCollector_ jsbFCycleCollector;
typedef struct jsbFCollectable_ jsbFCollectable;

struct jsbFCollectableList_ {
    jsbFCollectable *fFirst;
    jsbFCollectable *fLast;
};
typedef struct jsbFCollectableList_ jsbFCollectableList;

#define jsbFCollectableStack_BUF_SIZE    512

struct jsbFCollectableStack_ {
    sii_int fUsed;
    jsbFCollectable *fItems[jsbFCollectableStack_BUF_SIZE];
};
typedef struct jsbFCollectableStack_ jsbFCollectableStack;

/* jsbFCycleCollector */

sii_enum (jsbFCycleCollector_State) {
    jsbFCycleCollector_State_MARK_ROOTS,
    jsbFCycleCollector_State_MARK_ROOTS_ITERATION,
    jsbFCycleCollector_State_SCAN_ROOTS,
    jsbFCycleCollector_State_SCAN_ROOTS_ITERATION,
    jsbFCycleCollector_State_COLLECT_ROOTS,
    jsbFCycleCollector_State_COLLECT_ROOTS_ITERATION,
    jsbFCycleCollector_State_DORMANT,
    jsbFCycleCollector_States
};

struct jsbFCycleCollector_ {
    jsbFCollectableList fRootsList;
    jsbFCycleCollector_State fState;
    sii_int fFlag;
    jsbFCollectable *fPrevItem;
    jsbFCollectable *fCurrentItem;
    jsbFCollectableStack fStack;
    sii_int fElapsed;
};

/* -- function prototype -- */

sii_bool jsbFCycleCollector_Initialize(jsbFCycleCollector *self);
void jsbFCycleCollector_Finalize(jsbFCycleCollector *self);
void jsbFCycleCollector_Increment(jsbFCycleCollector *self, jsbFCollectable *in_holder);
void jsbFCycleCollector_Decrement(jsbFCycleCollector *self, jsbFCollectable *in_holder);
void jsbFCycleCollector_ExecuteRelease(jsbFCycleCollector *self);
sii_bool jsbFCycleCollector_PrepareCollectCycle(jsbFCycleCollector *self);
sii_int  jsbFCycleCollector_CollectCycle(jsbFCycleCollector *self);
void jsbFCycleCollector_CollectAll(jsbFCycleCollector *self);

/* glue codes */

void *jsbFCollectable_Alloc(jsbFBindContext *in_bindcontext, sii_int in_size);
void jsbFCollectable_Free(void *in_unknown);
void jsbFCollectable_AddRef(jsbFIUnknown *in_unknown);
void jsbFCollectable_DelRef(jsbFIUnknown *in_unknown);
jsbFBindContext *jsbFCollectable_PeekBindContext(jsbFIUnknown *in_unknown);

SII_END_C_LINKAGE

#endif
