/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/memory.h>
#include <sii/clib.h>
#include <sii/unicode.h>
#include <sii/string.h>

sii_bool
FStringBuilder_Initialize(FStringBuilder *self)
{
    self->fBufferSize = 0;
    self->fStringEntity = sii_nil;
    return sii_true;
}

void
FStringBuilder_Finalize(FStringBuilder *self)
{
    if (self->fStringEntity) {
        sii_memory_free(self->fStringEntity);
    }
}

#define FStringBuilder_IsEnoughCapacity(self, n) ((self)->fBufferSize > (n))

static sii_bool
FStringBuilder_ReserveCapacity(FStringBuilder *self, sii_int in_new_capacity)
{
    FStringEntity *e;

    in_new_capacity += 1; /* for zero terminator */
    SII_ASSERT(self->fBufferSize < in_new_capacity);
    e = sii_memory_realloc(self->fStringEntity, SII_OFFSETOF(FStringEntity, fString) + in_new_capacity * sii_sizeof(sii_wchar));
    if (!e) {
        return sii_false;
    }
    if (!self->fStringEntity) {
        FStringEntity_SetLength(e, 0);
    }
    self->fStringEntity = e;
    self->fBufferSize = in_new_capacity;
    return sii_true;
}

sii_bool
FStringBuilder_EnsureCapacity(FStringBuilder *self, sii_int in_new_capacity)
{
    if (FStringBuilder_IsEnoughCapacity(self, in_new_capacity)) {
        return sii_true;
    }
    return FStringBuilder_ReserveCapacity(self, in_new_capacity);
}

sii_bool
FStringBuilder_AppendChar(FStringBuilder *self, sii_int in_c)
{
    FStringEntity *e;
    sii_wchar *p;
    sii_int cur_len, need_len;

    cur_len = FStringBuilder_Length(self);
    need_len = cur_len + 1;
    if (!FStringBuilder_IsEnoughCapacity(self, need_len)) {
        if (!FStringBuilder_ReserveCapacity(self, need_len)) {
            return sii_false;
        }
    }
    e = self->fStringEntity;
    SII_ASSERT(e);
    FStringEntity_SetLength(e, need_len);
    p = FStringEntity_GetBuffer(e) + cur_len;
    *p = sii_reint_cast(sii_wchar, in_c);
    return sii_true;
}

sii_bool
FStringBuilder_AppendSS(FStringBuilder *self, sii_wchar *in_s, sii_int in_len)
{
    FStringEntity *e;
    sii_wchar *p;
    sii_int cur_len, need_len;

    SII_ASSERT(in_len >= 0);
    cur_len = FStringBuilder_Length(self);
    need_len = cur_len + in_len;
    if (!FStringBuilder_IsEnoughCapacity(self, need_len)) {
        if (!FStringBuilder_ReserveCapacity(self, need_len)) {
            return sii_false;
        }
    }
    e = self->fStringEntity;
    SII_ASSERT(e);
    FStringEntity_SetLength(e, need_len);
    p = FStringEntity_GetBuffer(e) + cur_len;
    sii_memcpy(p, in_s, in_len * sii_sizeof(sii_wchar));
    return sii_true;
}

sii_bool
FStringBuilder_AppendSSA(FStringBuilder *self, sii_char *in_s, sii_int in_len)
{
    /* Append ascii substring (in_s, in_len). The substring must contain only 0x00--0x7F. */

    FStringEntity *e;
    sii_wchar *p;
    sii_int cur_len, need_len;

    SII_ASSERT(in_len >= 0);
    cur_len = FStringBuilder_Length(self);
    need_len = cur_len + in_len;
    if (!FStringBuilder_IsEnoughCapacity(self, need_len)) {
        if (!FStringBuilder_ReserveCapacity(self, need_len)) {
            return sii_false;
        }
    }
    e = self->fStringEntity;
    SII_ASSERT(e);
    FStringEntity_SetLength(e, need_len);
    p = FStringEntity_GetBuffer(e) + cur_len;
    while (in_len-- > 0) {
        SII_ASSERT((*in_s & ~0x7F) == 0);
        *p++ = *in_s++;
    }
    return sii_true;
}

sii_bool
FStringBuilder_AppendInt(FStringBuilder *self, sii_int in_n)
{
    FStringEntity *e;
    sii_wchar *p;
    sii_int cur_len, len;

    cur_len = FStringBuilder_Length(self);
    len = cur_len + 11;
    if (!FStringBuilder_IsEnoughCapacity(self, len)) {
        if (!FStringBuilder_ReserveCapacity(self, len)) {
            return sii_false;
        }
    }
    e = self->fStringEntity;
    SII_ASSERT(e);
    p = FStringEntity_GetBuffer(e) + cur_len;
    len = sii_uc_format_int_radix10(p, in_n);
    FStringEntity_SetLength(e, cur_len + len);
    return sii_true;
}

FString *
FStringBuilder_ExportString(FStringBuilder *self)
{
    FStringEntity *e;

    e = self->fStringEntity;
    if (!e) {
        return FString_NewSS(sii_nil, 0);
    }
    return FString_NewSS(FStringEntity_GetBuffer(e), FStringEntity_Length(e));
}

FString *
FStringBuilder_ToString(FStringBuilder *self)
{
    FStringEntity *e;
    sii_wchar *p;
    sii_int cur_len;

    e = self->fStringEntity;
    if (!e) {
        return FString_NewSS(sii_nil, 0);
    }
    cur_len = FStringEntity_Length(e);
    p = FStringEntity_GetBuffer(e) + cur_len;
    *p = '\0';
    e = sii_memory_realloc(e, SII_OFFSETOF(FStringEntity, fString) + (cur_len + 1) * sii_sizeof(sii_wchar));
    SII_ASSERT(e); /* We assume that the shrinkage never fail. */
    SII_VERIFY(FStringBuilder_Initialize(self));
    return FStringEntity_ToFString(e);
}

