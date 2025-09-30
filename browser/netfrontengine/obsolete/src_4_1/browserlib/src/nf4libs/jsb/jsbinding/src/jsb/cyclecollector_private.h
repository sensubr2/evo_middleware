/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et fdm=marker:
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef JSB_CYCLECOLLECTOR_PRIVATE_H
#define JSB_CYCLECOLLECTOR_PRIVATE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif

SII_BEGIN_C_LINKAGE

/* config */

/*
#define SII_JSB_CONFIG_ADDREF_DEBUG
#define SII_JSB_CONFIG_DEBUG_DUMP_ROOTS
*/

/* typedef */

typedef struct jsbFCycleCollectorCookie_ jsbFCycleCollectorCookie;

/* glue codes */

#ifndef jsbFCollectable_STRUCT_ALIGN
#define jsbFCollectable_STRUCT_ALIGN (sii_sizeof(sii_int) * 2) /* Ugh!: should use config */
#endif

#define jsbFCollectable_HOLDER_SIZE \
    (sii_int)SII_ROUNDUP_P2(sii_sizeof(jsbFCollectable), jsbFCollectable_STRUCT_ALIGN)

#define jsbFCollectable_uptojsbFIUnknown(self) \
    ((jsbFIUnknown *)SII_PTR_BYTEINCR(jsbFCollectable_TYPECHECK(self), jsbFCollectable_HOLDER_SIZE))

#define jsbFIUnknown_downtojsbFCollectable_(in_item) \
    ((jsbFCollectable *)SII_PTR_BYTEDECR(in_item, (((jsbFIUnknown *)(in_item))->v->off)+jsbFCollectable_HOLDER_SIZE))

/* jsbFCollectable */

sii_enum (jsbFCycleCollector_Color) {
    jsbFCycleCollector_Color_BLACK,
    jsbFCycleCollector_Color_PURPLE,
    jsbFCycleCollector_Color_GRAY,
    jsbFCycleCollector_Color_WHITE
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

#ifdef SII_JSB_CONFIG_ADDREF_DEBUG
typedef struct jsbFAddRefDebug_ jsbFAddRefDebug;
struct jsbFAddRefDebug_ {
    jsbFAddRefDebug *fNext;
};
#endif

struct jsbFCollectable_ {
    sii_word fRefCount;
    jsbFBindContext *fBindContext;
    jsbFCollectable *fNext;  /* Linked list for possible-root and delayed-releasing buffer */
#ifdef SII_JSB_CONFIG_ADDREF_DEBUG
    jsbFAddRefDebug *fAddRefDebug;
#endif
};

#define jsbFCollectable_REFCOUNT_BIT_OFFSET 0
#define jsbFCollectable_REFCOUNT_BIT_MASK 0x0FFFFFFF
#define jsbFCollectable_STACKED_BIT_OFFSET 28
#define jsbFCollectable_STACKED_BIT_MASK 0x10000000
#define jsbFCollectable_COLOR_BIT_OFFSET 29
#define jsbFCollectable_COLOR_BIT_MASK 0x60000000
#define jsbFCollectable_BUFFERED_BIT_OFFSET 31
#define jsbFCollectable_BUFFERED_BIT_MASK 0x80000000

void jsbFCollectable_Initialize(jsbFCollectable *self, jsbFBindContext *in_bindcontext);
#define jsbFCollectable_EnumRef(self, cookie, buf, len) (jsbFIUnknown_EnumRef(jsbFCollectable_uptojsbFIUnknown(self), (cookie), (buf), (len)))
#define jsbFCollectable_SetStacked(self) ((self)->fRefCount |= jsbFCollectable_STACKED_BIT_MASK)
#define jsbFCollectable_ClearStacked(self) ((self)->fRefCount &= ~jsbFCollectable_STACKED_BIT_MASK)
#define jsbFCollectable_IsStacked(self) ((self)->fRefCount & jsbFCollectable_STACKED_BIT_MASK)

#define jsbFCollectable_SetRefCount_(self, count) ((self)->fRefCount = ((self)->fRefCount & ~jsbFCollectable_REFCOUNT_BIT_MASK) | (jsbFCollectable_REFCOUNT_BIT_MASK & ((count) << jsbFCollectable_REFCOUNT_BIT_OFFSET)))
#define jsbFCollectable_GetRefCount_(self) (((self)->fRefCount & jsbFCollectable_REFCOUNT_BIT_MASK) >> jsbFCollectable_REFCOUNT_BIT_OFFSET)
#define jsbFCollectable_IncRefCount_(self) (jsbFCollectable_SetRefCount((self), (jsbFCollectable_GetRefCount(self) + sii_numeric_cast(sii_word, 1))))
#define jsbFCollectable_DecRefCount_(self) (jsbFCollectable_SetRefCount((self), jsbFCollectable_GetRefCount(self) - sii_numeric_cast(sii_word, 1)))
#define jsbFCollectable_SetColor_(self, color) ((self)->fRefCount = ((self)->fRefCount & ~jsbFCollectable_COLOR_BIT_MASK) | (jsbFCollectable_COLOR_BIT_MASK & ((color) << jsbFCollectable_COLOR_BIT_OFFSET)))
#define jsbFCollectable_GetColor_(self) ((jsbFCollectable_COLOR_BIT_MASK & (self)->fRefCount) >> jsbFCollectable_COLOR_BIT_OFFSET)
#define jsbFCollectable_SetBufferedFlag_(self) ((self)->fRefCount |= (sii_numeric_cast(sii_word, 1) << jsbFCollectable_BUFFERED_BIT_OFFSET))
#define jsbFCollectable_ClearBufferedFlag_(self) ((self)->fRefCount &= ~jsbFCollectable_BUFFERED_BIT_MASK)
#define jsbFCollectable_IsBuffered_(self) ((jsbFCollectable_BUFFERED_BIT_MASK & (self)->fRefCount) >> jsbFCollectable_BUFFERED_BIT_OFFSET)

#ifdef SII_CONFIG_DEBUG
jsbFCollectable *jsbFCollectable_TYPECHECK(jsbFCollectable *self);
#else
#define jsbFCollectable_TYPECHECK(self) (self)
#endif

/* {{{ */
#ifndef SII_CONFIG_DEBUG
#define jsbFCollectable_SetRefCount(self, count) jsbFCollectable_SetRefCount_(self, count) 
#define jsbFCollectable_GetRefCount(self) jsbFCollectable_GetRefCount_(self) 
#define jsbFCollectable_IncRefCount(self) jsbFCollectable_IncRefCount_(self) 
#define jsbFCollectable_DecRefCount(self) jsbFCollectable_DecRefCount_(self) 
#define jsbFCollectable_SetColor(self, color) jsbFCollectable_SetColor_(self, color) 
#define jsbFCollectable_GetColor(self) jsbFCollectable_GetColor_(self) 
#define jsbFCollectable_SetBufferedFlag(self) jsbFCollectable_SetBufferedFlag_(self) 
#define jsbFCollectable_ClearBufferedFlag(self) jsbFCollectable_ClearBufferedFlag_(self) 
#define jsbFCollectable_IsBuffered(self) jsbFCollectable_IsBuffered_(self) 
#else
void jsbFCollectable_SetRefCount(jsbFCollectable *self, sii_word count);
sii_word jsbFCollectable_GetRefCount(jsbFCollectable *self);
void jsbFCollectable_IncRefCount(jsbFCollectable *self);
void jsbFCollectable_DecRefCount(jsbFCollectable *self);
void jsbFCollectable_SetColor(jsbFCollectable *self, sii_word color);
jsbFCycleCollector_Color jsbFCollectable_GetColor(jsbFCollectable *self);
void jsbFCollectable_SetBufferedFlag(jsbFCollectable *self);
void jsbFCollectable_ClearBufferedFlag(jsbFCollectable *self);
sii_bool jsbFCollectable_IsBuffered(jsbFCollectable *self);
#endif
/* }}} */

#define jsbFCollectableList_First(self) ((self)->fFirst)

/* jsbFCycleCollector */

struct jsbFCycleCollectorCookie_ {
    sii_int dummy;
};

#define jsbFCycleCollector_ENUM_REF_BUFFER_SIZE 512
#define jsbFCycleCollector_MAX_STAY 1024

#define jsbFCycleCollector_FLAG_RELASEWHITE 0x00000001
#define jsbFCycleCollector_FLAG_RETRYSCAN   0x00000002

/* -- function prototype -- */

sii_bool jsbFCycleCollectorCookie_Initialize(jsbFCycleCollectorCookie *self);
void jsbFCycleCollectorCookie_Finalize(jsbFCycleCollectorCookie *self);

SII_END_C_LINKAGE

#endif
