/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <jsb/jsbinding_refcount.h>
#include <jsb/jsbinding.h>
#include <sii/memory.h>

#ifndef jsbFRefCount_STRUCT_ALIGN
#define jsbFRefCount_STRUCT_ALIGN (sii_sizeof(sii_int) * 2) /* Ugh!: should use config */
#endif

#define jsbFRefCount_HOLDER_SIZE \
    (sii_int)SII_ROUNDUP_P2(sii_sizeof(jsbFRefCount), jsbFRefCount_STRUCT_ALIGN)

#define jsbFRefCount_RefCountToUnknown(in_holder) \
    SII_PTR_BYTEINCR(in_holder, jsbFRefCount_HOLDER_SIZE)

#define jsbFRefCount_UnknownToRefCount(in_item) \
    ((jsbFRefCount *)SII_PTR_BYTEDECR(in_item, jsbFRefCount_HOLDER_SIZE))

struct jsbFRefCount_ {
    sii_int fRefCount;
};
typedef struct jsbFRefCount_ jsbFRefCount;

void *
jsbFRefCount_Alloc(void *in_bindcontext, sii_int in_size)
{
    jsbFRefCount *self;

    self = sii_memory_zeroalloc(jsbFRefCount_HOLDER_SIZE + in_size);
    if (self == sii_nil)
        return sii_nil;
    self->fRefCount = 1;
    return jsbFRefCount_RefCountToUnknown(self);
}

void
jsbFRefCount_Free(void *in_unknown)
{
    sii_memory_free(jsbFRefCount_UnknownToRefCount(in_unknown));
}

void
jsbFRefCount_AddRef(jsbFIUnknown *in_unknown)
{
    jsbFRefCount *self;

    self = jsbFRefCount_UnknownToRefCount(in_unknown);
    SII_ASSERT(self->fRefCount > 0);
    self->fRefCount++;
}

void
jsbFRefCount_DelRef(jsbFIUnknown *in_unknown)
{
    jsbFRefCount *self;

    self = jsbFRefCount_UnknownToRefCount(in_unknown);
    SII_ASSERT(self->fRefCount > 0);
    if (--self->fRefCount <= 0) {
        jsbFIUnknown_Finalize(in_unknown);
        jsbFIUnknown_Free(in_unknown);
    }
}
