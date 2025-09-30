/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*              */
/* jsFWormTable */
/*              */

#define jsFWormTable_INIT_BUFSIZE 4

sii_bool
jsFWormTable_Initialize(jsFWormTable *self, jsFState *in_js)
{
    self->fBuffer = sii_nil;
    self->fBufferSize = 0;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFWormTable_Finalize(jsFWormTable *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

static sii_bool
jsFWormTable_EnsureMoreCapacity(jsFWormTable *self, jsFState *in_js, sii_int in_n)
{
    sii_int n;
    jsFValue *p;

    if (self->fCurrentLength + in_n > self->fBufferSize) {
        n = self->fBufferSize == 0 ? jsFWormTable_INIT_BUFSIZE : self->fBufferSize * 2;   /* Ugh: should use symbol */
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize, sii_sizeof(*self->fBuffer) * n);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = n;
    }
    return sii_true;
}

sii_int
jsFWormTable_Append(jsFWormTable *self, jsFState *in_js, jsFValue in_value)
{
    sii_int n;
    jsFCellString *s;

    if (jsFValue_IsString(in_value) && jsFCellString_IsFixedString(jsFValue_GetString(in_value))) {
        s = jsFValue_GetString(in_value);
        for (n = 0; n < self->fCurrentLength; n++) {
            if (jsFValue_IsString(self->fBuffer[n]) && s == jsFValue_GetString(self->fBuffer[n])) {
                SII_ASSERT(jsFCellString_IsFixedString(jsFValue_GetString(self->fBuffer[n])));
                return n;
            }
        }
    }
    if (!jsFWormTable_EnsureMoreCapacity(self, in_js, 1))
        return -1;
    n = self->fCurrentLength++;
    self->fBuffer[n] = in_value;
    jsFValue_ContextGCMark(in_value);
    return n;
}

sii_int
jsFWormTable_AppendLambda(jsFWormTable *self, jsFState *in_js, jsFValue in_name, jsFValue in_lambda)
{
    sii_int n;
#ifdef SLIM_CONIFG_USE_DEBUG
    SII_ASSERT(jsFValue_IsString(in_name) || jsFValue_IsNull(in_name));
    SII_ASSERT(jsFValue_IsLambda(in_lambda));
#endif

    if (!jsFWormTable_EnsureMoreCapacity(self, in_js, 2))
        return -1;
    n = self->fCurrentLength;
    self->fCurrentLength += 2;
    self->fBuffer[n] = in_name;
    self->fBuffer[n + 1] = in_lambda;
    return n + 1;
}

sii_bool
jsFWormTable_Truncate(jsFWormTable *self, jsFState *in_js)
{
    jsFValue *p;

    if (self->fCurrentLength != self->fBufferSize) {
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize, sii_sizeof(*self->fBuffer) * self->fCurrentLength);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = self->fCurrentLength;
    }
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFWormTable_Inertize(jsFWormTable *self)
{
    jsFWormTable_Inertize_(self);
}

jsFValue
jsFWormTable_GetAt(jsFWormTable *self, sii_int in_n)
{
    return jsFWormTable_GetAt_(self, in_n);
}

sii_int
jsFWormTable_Length(jsFWormTable *self)
{
    return jsFWormTable_Length_(self);
}

sii_int
jsFWormTable_CountChildCells(jsFWormTable *self)
{
    return jsFWormTable_CountChildCells_(self);
}

jsFCell **
jsFWormTable_GetNthField(jsFWormTable *self, sii_int in_n)
{
    return jsFWormTable_GetNthField_(self, in_n);
}

void
jsFWormTable_IterHead(jsFWormTable *self, jsFWormTableIter *out_iter)
{
    jsFWormTable_IterHead_(self, out_iter);
}

sii_bool
jsFWormTable_IterValid(jsFWormTable *self, jsFWormTableIter *in_iter)
{
    return jsFWormTable_IterValid_(self, in_iter);
}

jsFValue
jsFWormTable_IterGetAt(jsFWormTable *self, jsFWormTableIter *in_iter)
{
    return jsFWormTable_IterGetAt_(self, in_iter);
}

void
jsFWormTable_IterNext(jsFWormTable *self, jsFWormTableIter *inout_iter)
{
    jsFWormTable_IterNext_(self, inout_iter);
}

#endif


/*              */
/* jsFStringSet */
/*              */

#define jsFStringSet_INIT_BUFSIZE 16

#define jsFStringSet_GetStringBufferSize_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), (self)->fStringBuffer))
#define jsFStringSet_SetStringBufferSize_(self, js, sz) FBag_SetItemUserData(jsFState_GlobalBag(js), (self)->fStringBuffer, sii_reint_cast(sii_opaque, sz))

#ifdef SII_CONFIG_DEBUG

static sii_int
jsFStringSet_GetStringBufferSize(jsFStringSet *self, jsFState *in_js)
{
    SII_ASSERT(self->fStringBuffer);
    return jsFStringSet_GetStringBufferSize_(self, in_js);
}

static void
jsFStringSet_SetStringBufferSize(jsFStringSet *self, jsFState *in_js, sii_int in_sz)
{
    SII_ASSERT(self->fStringBuffer);
    jsFStringSet_SetStringBufferSize_(self, in_js, in_sz);
}

#else
#define jsFStringSet_GetStringBufferSize(self, js) jsFStringSet_GetStringBufferSize_(self, js)
#define jsFStringSet_SetStringBufferSize(self, js, sz) jsFStringSet_SetStringBufferSize_(self, js, sz)
#endif

#define jsFStringSet_GetCheckBufferSize_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), (self)->fCheckBuffer))
#define jsFStringSet_SetCheckBufferSize_(self, js, sz) FBag_SetItemUserData(jsFState_GlobalBag(js), (self)->fCheckBuffer, sii_reint_cast(sii_opaque, sz))

#ifdef SII_CONFIG_DEBUG

static sii_int
jsFStringSet_GetCheckBufferSize(jsFStringSet *self, jsFState *in_js)
{
    SII_ASSERT(self->fCheckBuffer);
    return jsFStringSet_GetCheckBufferSize_(self, in_js);
}

static void
jsFStringSet_SetCheckBufferSize(jsFStringSet *self, jsFState *in_js, sii_int in_sz)
{
    SII_ASSERT(self->fCheckBuffer);
    jsFStringSet_SetCheckBufferSize_(self, in_js, in_sz);
}

#else
#define jsFStringSet_GetCheckBufferSize(self, js) jsFStringSet_GetCheckBufferSize_(self, js)
#define jsFStringSet_SetCheckBufferSize(self, js, sz) jsFStringSet_SetCheckBufferSize_(self, js, sz)
#endif

sii_bool
jsFStringSet_InitializeX(jsFStringSet *self, jsFState *in_js, sii_bool in_check)
{
    self->fStringBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fStringBuffer) * jsFStringSet_INIT_BUFSIZE);
    if (!self->fStringBuffer) {
        goto error_exit;
    }
    jsFStringSet_SetStringBufferSize(self, in_js, jsFStringSet_INIT_BUFSIZE);
    if (in_check) {
        self->fCheckBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fCheckBuffer) * jsFStringSet_INIT_BUFSIZE);
        if (!self->fCheckBuffer) {
            goto error_exit2;
        }
        jsFStringSet_SetCheckBufferSize(self, in_js, jsFStringSet_INIT_BUFSIZE);
    } else {
        self->fCheckBuffer = sii_nil;
    }
    self->fCurrentLength = 0;
    self->fCheckRepetition = sii_false;
    return sii_true;

 error_exit2:
    jsFState_FreeGlobalItem(in_js, self->fStringBuffer);

 error_exit:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

void
jsFStringSet_Finalize(jsFStringSet *self, jsFGlobalState *in_gs)
{
    if (self->fStringBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fStringBuffer);
    if (self->fCheckBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fCheckBuffer);
}

static sii_bool
jsFStringSet_Find(jsFStringSet *self, jsFCellString *in_s)
{
    jsFCellString **head, **tail;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(jsFCellString_IsFixedString(in_s));
#endif

    head = &self->fStringBuffer[0];
    tail = &self->fStringBuffer[self->fCurrentLength];
    while (head != tail) {
        SII_ASSERT(jsFCellString_IsFixedString(*head));
        if (in_s == *head) {
            return sii_true;
        }
        head++;
    }
    return sii_false;
}

static sii_bool
jsFStringSet_Extend(jsFStringSet *self, jsFState *in_js)
{
    void *p;
    sii_int sz;
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(self->fStringBuffer);
    SII_ASSERT(SII_IF_THEN(self->fCheckBuffer, jsFStringSet_GetCheckBufferSize(self, in_js) == jsFStringSet_GetStringBufferSize(self, in_js)));
#endif
    sz = jsFStringSet_GetStringBufferSize(self, in_js); SII_ASSERT(sz == self->fCurrentLength);
    sz *= 2;   /* Ugh: should use symbol */
    p = jsFState_ReallocGlobalItem(in_js, self->fStringBuffer, sii_sizeof(*self->fStringBuffer) * self->fCurrentLength, sii_sizeof(*self->fStringBuffer) * sz);
    if (!p) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fStringBuffer = p;
    jsFStringSet_SetStringBufferSize(self, in_js, sz);
    if (self->fCheckBuffer) {
        p = jsFState_ReallocGlobalItem(in_js, self->fCheckBuffer, sii_sizeof(*self->fCheckBuffer) * self->fCurrentLength, sii_sizeof(*self->fCheckBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fCheckBuffer = p;
        jsFStringSet_SetCheckBufferSize(self, in_js, sz);
    }
    return sii_true;
}

sii_bool
jsFStringSet_AppendX(jsFStringSet *self, jsFState *in_js, jsFCellString *in_s, sii_bool in_check)
{
    SII_ASSERT(SII_IF_THEN(self->fCheckRepetition, jsFCellString_IsFixedString(in_s)));
    SII_ASSERT(self->fStringBuffer);
    if (self->fCheckRepetition && jsFStringSet_Find(self, in_s))
        return sii_true;
    if (self->fCurrentLength == jsFStringSet_GetStringBufferSize(self, in_js)) {
        if (!jsFStringSet_Extend(self, in_js))
            return sii_false;
    }
    self->fStringBuffer[self->fCurrentLength] = in_s;
    if (self->fCheckBuffer)
        self->fCheckBuffer[self->fCurrentLength] = in_check;
    self->fCurrentLength++;
    return sii_true;
}

sii_bool
jsFStringSet_AppendIndexX(jsFStringSet *self, jsFState *in_js, sii_word in_n, sii_bool in_check)
{
    /* Note; This function does not check repetition for performance unlike jsFStringSet_Append(). */

    jsFCellString *s;

    SII_ASSERT(self->fStringBuffer);
    if (self->fCurrentLength == jsFStringSet_GetStringBufferSize(self, in_js)) {
        if (!jsFStringSet_Extend(self, in_js))
            return sii_false;
    }
    if (in_n < jsFGlobalStock_MAX_NUMBER_STRING) {
        s = jsFState_StockNumberString(in_js, sii_numeric_cast(sii_int, in_n));
    } else {
        s = jsFState_NewCellFixedStringUN(in_js, in_n);
        if (!s)
            return sii_false;
    }
    SII_ASSERT(!jsFStringSet_Find(self, s));
    self->fStringBuffer[self->fCurrentLength] = s;
    if (self->fCheckBuffer)
        self->fCheckBuffer[self->fCurrentLength] = in_check;
    self->fCurrentLength++;
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFStringSet_Inertize(jsFStringSet *self)
{
    jsFStringSet_Inertize_(self);
}

sii_bool
jsFStringSet_IsEmpty(jsFStringSet *self)
{
    return jsFStringSet_IsEmpty_(self);
}

void
jsFStringSet_SetCheckRepetition(jsFStringSet *self, sii_bool in_check_repetition)
{
    jsFStringSet_SetCheckRepetition_(self, in_check_repetition);
}

sii_int
jsFStringSet_CountChildCells(jsFStringSet *self)
{
    return jsFStringSet_CountChildCells_(self);
}

jsFCell **
jsFStringSet_GetNthField(jsFStringSet *self, sii_int in_n)
{
    return jsFStringSet_GetNthField_(self, in_n);
}

void
jsFStringSet_IterHead(jsFStringSet *self, jsFStringSetIter *out_iter)
{
    jsFStringSet_IterHead_(self, out_iter);
}

sii_bool
jsFStringSet_IterValid(jsFStringSet *self, jsFStringSetIter *in_iter)
{
    return jsFStringSet_IterValid_(self, in_iter);
}

void
jsFStringSet_IterNext(jsFStringSet *self, jsFStringSetIter *inout_iter)
{
    jsFStringSet_IterNext_(self, inout_iter);
}

jsFCellString *
jsFStringSet_IterPeek(jsFStringSet *self, jsFStringSetIter *in_iter)
{
    return jsFStringSet_IterPeek_(self, in_iter);
}

sii_bool
jsFStringSet_IterPeekCheck(jsFStringSet *self, jsFStringSetIter *in_iter)
{
    return jsFStringSet_IterPeekCheck_(self, in_iter);
}

#endif


