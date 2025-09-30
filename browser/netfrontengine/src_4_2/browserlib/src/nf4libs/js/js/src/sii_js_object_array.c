/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */


#include <sii/js.h>
#include "js/js_private.h"

/*                    */
/* jsFCellArrayObject */
/*                    */

/* -- Number Util for Array -- */

/* NOTE: ArrayArgument is normalized integer value that is reasonable for array arguments */
/* mostly based on 9.4 ToInteger, but value is restricted to array range */
/* ArrayArgument is -0xffffffff to 0xffffff, which is prefer to be interger */

static sii_bool
jsFValue_PrimitiveToArrayArgument(jsFValue self, jsFState *in_js, jsFValue *out_value)
{
    sii_double dbl, integral;

    SII_ASSERT(jsFValue_IsPrimitive(self));
    if (!jsFValue_IsNumber(self)) {
        self = jsFValue_PrimitiveToNumber(self, in_js);
        if (jsFValue_Failed(self))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(self));

    if (jsFValue_IsNumberInteger(self)) {
        *out_value = self;
        return sii_true;
    } else if (jsFValue_IsNumberNaN(self) || jsFValue_IsNumberNegativeZero(self)) {
        *out_value = jsFValue_ValueOfNumberInteger(0);
        return sii_true;
    } else if (jsFValue_IsNumberDouble(self)) {
        dbl = jsFValue_GetNumberDouble(self);
        if (jsFMath_modf(dbl, &integral) == 0) {
            if (-SII_JS_ARRAYLENGTH_MAX <= dbl && dbl <= SII_JS_ARRAYLENGTH_MAX) {
                *out_value = self;
                return sii_true;
            }
        }
    } else if (jsFValue_IsNumberPositiveInfinity(self)) {
        integral = SII_JS_ARRAYLENGTH_MAX;
    } else {
        SII_ASSERT(jsFValue_IsNumberNegativeInfinity(self));
        integral = -SII_JS_ARRAYLENGTH_MAX;
    }

    *out_value = jsFValue_NumberFiniteDoubleToValue(integral, in_js);
    if (jsFValue_Failed(*out_value))
        return sii_false;
    return sii_true;
}

/* NOTE: ArrayIndex is normalized unsigned integer value (<= 0xffffffff - 1) */

sii_bool
jsFValue_PrimitiveToArrayIndex(jsFValue self, sii_word *out_index)
{
    jsFCellString *s;
    sii_wchar *ps;
    sii_int len, n;
    sii_word un;
    sii_double dbl;
    sii_bool neg;

    SII_ASSERT(jsFValue_IsPrimitive(self));

    if (jsFValue_IsNumberIntegerPositive(self)) {
        *out_index = sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(self));
        SII_ASSERT(*out_index <= SII_JS_ARRAYINDEX_MAX);
        return sii_true;
    } else if (jsFValue_IsNumberDouble(self)) {
        if (jsFMath_modf(jsFValue_GetNumberDouble(self), &dbl) == 0.0 && 0.0 <= dbl && dbl <= SII_JS_ARRAYINDEX_MAX) {
            *out_index = sii_numeric_cast(sii_word, dbl);
            return sii_true;
        }
    } else if (jsFValue_IsNumberNegativeZero(self)) {
        *out_index = 0;
        return sii_true;
    } else if (jsFValue_IsString(self)) {
        s = jsFValue_GetString(self);
        ps = jsFCellString_GetBuffer(s);
        len = jsFCellString_Length(s);
        if (jsutil_parseInt(ps, len, 10, &neg, &dbl) == 0 && !neg && dbl <= SII_JS_ARRAYINDEX_MAX) {
            un = sii_numeric_cast(sii_word, dbl);
            *out_index = un;
            for (n = 1; (un /= 10) != 0; n++) { /* do nothing */ }
            if (len == n) {
                return sii_true;
            }
        }
    }
    return sii_false;
}


/* NOTE: ArrayLength is normalized unsigned integer value (<= 0xffffffff) */

static SII_INLINE sii_bool
jsFValue_NumberToArrayLength(jsFValue self, sii_word *out_value)
{
    sii_double integral;

    SII_ASSERT(jsFValue_IsNumber(self));

    if (jsFValue_IsNumberIntegerPositive(self)) {
        *out_value = sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(self));
        return sii_true;
    } else if (jsFValue_IsNumberDouble(self)) {
        if (jsFMath_modf(jsFValue_GetNumberDouble(self), &integral) != 0)
            return sii_false;
        if (integral < 0 || integral > SII_JS_ARRAYLENGTH_MAX)
            return sii_false;
        *out_value = sii_numeric_cast(sii_word, integral);
        return sii_true;
    } else if (jsFValue_IsNumberNegativeZero(self)) {
        *out_value = 0;
        return sii_true;
    }
    return sii_false;
}

static SII_INLINE sii_bool
jsFValue_PrimitiveToArrayLengthX(jsFValue self, jsFState *in_js, sii_word *out_value)
{
    jsFValue val_num;

    SII_ASSERT(jsFValue_IsPrimitive(self));

    if (jsFValue_IsNumberIntegerPositive(self)) {
        *out_value = sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(self));
        return sii_true;
    } else if (jsFValue_IsNumber(self)) {
        return jsFValue_NumberToArrayLength(self, out_value);
    } else if (jsFValue_IsString(self)) {
        /* See also 15.4.5.1 [[Put]] (P, V) */
        val_num = jsFValue_PrimitiveToNumber(self, in_js);
        if (jsFValue_Failed(val_num))
            return sii_false;
        return jsFValue_NumberToArrayLength(val_num, out_value);
    } else if (!jsFValue_IsUndefined(self)) {
        SII_ASSERT(jsFValue_IsBoolean(self) || jsFValue_IsNull(self));
        return jsFValue_PrimitiveToInteger(self, in_js, sii_reint_cast(sii_int *, out_value));
    }
    return sii_false;
}

static sii_bool
jsFValue_PrimitiveToArrayLengthGeneric(jsFValue self, jsFState *in_js, sii_word *out_value)
{
    jsFValue val_num;

    SII_ASSERT(jsFValue_IsPrimitive(self));

    if (jsFValue_IsNumberIntegerPositive(self)) {
        *out_value = sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(self));
        return sii_true;
    } else if (jsFValue_IsNumber(self)) {
        *out_value = jsFValue_NumberToUInt32(self);
        return sii_true;
    } else if (jsFValue_IsString(self)) {
        /* See also 15.4.5.1 [[Put]] (P, V) */
        val_num = jsFValue_PrimitiveToNumber(self, in_js);
        if (jsFValue_Failed(val_num))
            return sii_false;
        *out_value = jsFValue_NumberToUInt32(val_num);
        return sii_true;
    } else {
        SII_ASSERT(jsFValue_IsUndefined(self) || jsFValue_IsBoolean(self) || jsFValue_IsNull(self));
        return jsFValue_PrimitiveToInteger(self, in_js, sii_reint_cast(sii_int *, out_value));
    }
}


static sii_bool
jsFState_TryPushUInt32(jsFState *self, sii_word in_value)
{
    jsFValue v;

    v = jsFValue_NumberUInt32ToValue(in_value, self);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(self, v);
    return sii_true;
}

/* -- jsFCellObject extension for Array -- */

static jsFValue
jsFCellObject_GetGeneric(jsFCellObject *self, jsFState *in_js, jsFValue in_propname)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    /* NOTE: the only difference with jsFCellObject_Get is allowing Getter/Setter */

    err = jsFCellObject_GetRef(self, in_js, in_propname, &propref);
    if (err != jsFPropertyRef_E_FOUND)
        return jsFValue_PropRefErrorToValue(err);
    return jsFPropertyRef_Get(&propref, in_js);
}

static jsFValue
jsFCellObject_GetKGeneric(jsFCellObject *self, jsFState *in_js, jsFValue in_propname)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    SII_ASSERT(jsFValue_IsString(in_propname));

    /* NOTE: the only difference with jsFCellObject_GetK is allowing Getter/Setter */

    err = jsFCellObject_GetRefK(self, in_js, in_propname, &propref);
    if (err != jsFPropertyRef_E_FOUND)
        return jsFValue_PropRefErrorToValue(err);
    return jsFPropertyRef_Get(&propref, in_js);
}

/* -- jsFDenseArray -- */

#define jsFDenseArrayChunk_New(js) jsFState_AllocGlobalItem(js, sii_sizeof(jsFDenseArrayChunk))
#define jsFDenseArrayChunk_Delete(self, gs) jsFGlobalState_FreeItem(gs, self)
#define jsFDenseArrayChunkHolder_New(js, size) jsFState_AllocGlobalItem(js, sii_sizeof(jsFDenseArrayChunk *) * (size))
#define jsFDenseArrayChunkHolder_Delete(self, gs) jsFGlobalState_FreeItem(gs, self)
#define jsFDenseArrayChunkHolder_Resize(self, in_js, cur_size, new_size) jsFState_ReallocGlobalItem(in_js, self, sii_sizeof(jsFDenseArrayChunk *) * (cur_size), sii_sizeof(jsFDenseArrayChunk *) * (new_size))

#define jsFSparseArrayChunk_New(js) jsFState_AllocGlobalItem(js, sii_sizeof(jsFSparseArrayChunk))
#define jsFSparseArrayChunk_Delete(self, gs) jsFGlobalState_FreeItem(gs, self)

/* -- jsFDenseArrayChunk -- */

static sii_bool
jsFDenseArrayChunk_FindNextInChunk(jsFDenseArrayChunk *self, sii_word in_start, sii_word in_end, sii_word *out_item_idx)
{
    sii_word i;

    for (i = in_start; i < in_end; i++) {
        if (!jsFValue_IsVoid(self->fItem[i])) {
            *out_item_idx = i;
            return sii_true;
        }
    }
    return sii_false;
}

/* -- jsFDenseArray -- */

static void
jsFDenseArray_Initialize(jsFDenseArray *self)
{
    self->fAllocated = 0;
    self->fChunkHolderLength = 0;
    self->fChunkHolder = sii_nil;
}

static void
jsFDenseArray_Finalize(jsFDenseArray *self, jsFGlobalState *in_gs)
{
    sii_word i;

    for (i = 0; i < self->fAllocated; i++) {
        SII_ASSERT(self->fChunkHolder[i]);
        jsFDenseArrayChunk_Delete(self->fChunkHolder[i], in_gs);
    }
    self->fAllocated = 0;
    if (self->fChunkHolder)
        jsFDenseArrayChunkHolder_Delete(self->fChunkHolder, in_gs);
    self->fChunkHolder = sii_nil;
    self->fChunkHolderLength = 0;
}

static sii_bool
jsFDenseArray_Extend(jsFDenseArray *self, jsFState *in_js, sii_word in_n)
{
    jsFDenseArrayChunk **new_holder;
    sii_word new_holder_len;

    if (in_n <= self->fAllocated * jsFDenseArray_ITEM_PER_CHUNK)
        return sii_true;

    if (self->fChunkHolderLength == 0) {
        SII_ASSERT(!self->fChunkHolder && self->fAllocated == 0);
        new_holder_len = SII_MAX(jsFDenseArray_CHUNK_HOLDER_SIZE_MIN, (in_n + jsFDenseArray_ITEM_PER_CHUNK - 1) / jsFDenseArray_ITEM_PER_CHUNK);
        new_holder = jsFDenseArrayChunkHolder_New(in_js, new_holder_len);
        if (!new_holder) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fChunkHolder = new_holder;
        self->fChunkHolderLength = new_holder_len;
    } else {
        SII_ASSERT(self->fChunkHolder && self->fAllocated != 0);
        if (self->fChunkHolderLength * jsFDenseArray_ITEM_PER_CHUNK < in_n) {
            new_holder_len = self->fChunkHolderLength;
            do {
                new_holder_len *= 2;
            } while (new_holder_len * jsFDenseArray_ITEM_PER_CHUNK < in_n);
            new_holder = jsFDenseArrayChunkHolder_Resize(self->fChunkHolder, in_js, self->fAllocated, new_holder_len);
            if (!new_holder) {
                jsFState_SetLastError(in_js, jsFState_E_FATAL);
                return sii_false;
            }
            self->fChunkHolder = new_holder;
            self->fChunkHolderLength = new_holder_len;
        }
    }

    while (self->fAllocated * jsFDenseArray_ITEM_PER_CHUNK < in_n) {
        self->fChunkHolder[self->fAllocated] = jsFDenseArrayChunk_New(in_js);
        if (!self->fChunkHolder[self->fAllocated]) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fAllocated++;
    }

    return sii_true;
}

static void
jsFDenseArray_Shrink(jsFDenseArray *self, jsFState *in_js, sii_word in_n)
{
    while (self->fAllocated != 0 && (self->fAllocated - 1) * jsFDenseArray_ITEM_PER_CHUNK > in_n) {
        self->fAllocated--;
        jsFDenseArrayChunk_Delete(self->fChunkHolder[self->fAllocated], jsFState_GlobalState(in_js));
        self->fChunkHolder[self->fAllocated] = sii_nil;
    }
    /* NOTE: currently, fChunkHolderLength does not shrink */
}

#ifdef SII_CONFIG_DEBUG
static jsFValue
jsFDenseArray_GetByIndex(jsFDenseArray *self, sii_word in_index)
{
    sii_word idx, nth;

    nth = in_index / jsFDenseArray_ITEM_PER_CHUNK;
    SII_ASSERT(nth < self->fAllocated);
    idx = in_index % jsFDenseArray_ITEM_PER_CHUNK;
    return self->fChunkHolder[nth]->fItem[idx];
}

static void
jsFDenseArray_PutByIndex(jsFDenseArray *self, sii_word in_index, jsFValue in_value)
{
    sii_word idx, nth;

    nth = in_index / jsFDenseArray_ITEM_PER_CHUNK;
    SII_ASSERT(nth < self->fAllocated);
    idx = in_index % jsFDenseArray_ITEM_PER_CHUNK;
    self->fChunkHolder[nth]->fItem[idx] = in_value;
}
#else
#define jsFDenseArray_GetByIndex(self, in_index) ((self)->fChunkHolder[((in_index) / jsFDenseArray_ITEM_PER_CHUNK)]->fItem[(in_index) % jsFDenseArray_ITEM_PER_CHUNK])
#define jsFDenseArray_PutByIndex(self, in_index, in_value) (jsFDenseArray_GetByIndex(self, in_index) = (in_value))
#endif

static SII_INLINE void
jsFDenseArray_FillVoid(jsFDenseArray *self, sii_word in_start, sii_word in_end)
{
    jsFValue *v;
    jsFDenseArrayChunk **chunk;
    sii_word start_nth, end_nth, start_idx, n;

    SII_ASSERT(in_start <= in_end);
    start_nth = in_start / jsFDenseArray_ITEM_PER_CHUNK;
    SII_ASSERT(start_nth < self->fAllocated);
    end_nth = in_end / jsFDenseArray_ITEM_PER_CHUNK;
    SII_ASSERT(end_nth < self->fAllocated);

    chunk = &(self->fChunkHolder[start_nth]);
    start_idx = in_start % jsFDenseArray_ITEM_PER_CHUNK;

    while (start_nth < end_nth) {
        n = jsFDenseArray_ITEM_PER_CHUNK - start_idx;
        v = &((*chunk)->fItem[start_idx]);
        in_start += n;
        while (n--)
            *v++ = jsFValue_ValueOfVoid();
        chunk++;
        start_nth++;
        start_idx = 0;
    }

    SII_ASSERT(start_nth == end_nth);
    n = in_end - in_start + 1;
    v = &((*chunk)->fItem[start_idx]);
    while (n--)
        *v++ = jsFValue_ValueOfVoid();
}

static sii_bool
jsFDenseArray_FindNextArrayIndex(jsFDenseArray *self, sii_word in_chunk_start, sii_word in_item_start, sii_word in_length, jsFCellArrayObjectIter *out_iter)
{
    jsFDenseArrayChunk *chunk;
    sii_word item_start, item_idx, i;

    item_start = in_item_start;

    for (i = in_chunk_start; i < self->fAllocated - 1; i++) {
        chunk = self->fChunkHolder[i];
        SII_ASSERT(chunk);
        if (jsFDenseArrayChunk_FindNextInChunk(chunk, item_start, jsFDenseArray_ITEM_PER_CHUNK, &item_idx))
            goto found;
        item_start = 0;
    }
    SII_ASSERT(i == self->fAllocated - 1);
    chunk = self->fChunkHolder[i];
    if (!jsFDenseArrayChunk_FindNextInChunk(chunk, item_start, in_length - (self->fAllocated - 1) * jsFDenseArray_ITEM_PER_CHUNK, &item_idx))
        return sii_false;

found:
    out_iter->fIndex = i * jsFDenseArray_ITEM_PER_CHUNK + item_idx;
    SII_ASSERT(out_iter->fIndex < in_length);
    return sii_true;
}

sii_bool
jsFDenseArray_IterHead(jsFDenseArray *self, sii_word in_length, jsFCellArrayObjectIter *out_iter)
{
    out_iter->fIndex = 0;
    out_iter->fSparseOffset = 0;
    out_iter->fSparseChunk = sii_nil;

    if (in_length == 0)
        return sii_false;

    return jsFDenseArray_FindNextArrayIndex(self, 0, 0, in_length, out_iter);
}

sii_bool
jsFDenseArray_IterNext(jsFDenseArray *self, sii_word in_length, jsFCellArrayObjectIter *inout_iter)
{
    sii_word chunk_start, item_start;

    if (in_length <= inout_iter->fIndex + 1)
        return sii_false;
    chunk_start = (inout_iter->fIndex + 1) / jsFDenseArray_ITEM_PER_CHUNK;
    item_start = (inout_iter->fIndex + 1) % jsFDenseArray_ITEM_PER_CHUNK;

    return jsFDenseArray_FindNextArrayIndex(self, chunk_start, item_start, in_length, inout_iter);
}

/* -- jsFSparseArrayChunk -- */

static void
jsFSparseArrayChunk_Initialize(jsFSparseArrayChunk *self, sii_word in_key)
{
    sii_word i;

    self->fKey = in_key;
    self->fLeft = sii_nil;
    self->fRight = sii_nil;
    self->fNext = sii_nil;
    for (i = 0; i < jsFSparseArray_ITEM_PER_CHUNK; i++) {
        self->fItems[i] = jsFValue_ValueOfVoid();
    }
}

static sii_bool
jsFSparseArrayChunk_FindNextInChunk(jsFSparseArrayChunk *self, sii_word in_start, sii_word in_end, sii_word *out_item_idx)
{
    sii_word i;

    for (i = in_start; i < in_end; i++) {
        if (!jsFValue_IsVoid(self->fItems[i])) {
            *out_item_idx = i;
            return sii_true;
        }
    }
    return sii_false;
}

/* -- jsFSparseArray -- */

static void
jsFSparseArray_Initialize(jsFSparseArray *self)
{
    self->fTop = sii_nil;
}

static void
jsFSparseArray_Finalize(jsFSparseArray *self, jsFGlobalState *in_gs)
{
    jsFSparseArrayChunk *cur, *next;

    if (!self->fTop)
        return;

    cur = self->fTop;
    while (cur) {
        next = cur->fNext;
        jsFSparseArrayChunk_Delete(cur, in_gs);
        cur = next;
    }
    self->fTop = sii_nil;
}

static sii_int
jsFSparseArray_CountChildCells(jsFSparseArray *self)
{
    sii_int n;
    jsFSparseArrayChunk *cur;

    if (!self->fTop) {
        return 0;
    }

    n = 0;
    for (cur = self->fTop; cur; cur = cur->fNext)
        n += jsFSparseArray_ITEM_PER_CHUNK;
    return n;
}

static jsFCell **
jsFSparseArray_GetNthField(jsFSparseArray *self, sii_int in_n)
{
    jsFSparseArrayChunk *cur;

    SII_ASSERT(self->fTop);

    for (cur = self->fTop; cur; cur = cur->fNext) {
        if (in_n < jsFSparseArray_ITEM_PER_CHUNK)
            return jsFValue_PGetCellField(&cur->fItems[in_n]);
        in_n -= jsFSparseArray_ITEM_PER_CHUNK;
    }
    SII_ASSERT(sii_false);  /* never reaches here */
    return sii_nil;
}

/* find chunk whose key equals to in_key. */
static jsFSparseArrayChunk *
jsFSparseArray_Find(jsFSparseArray *self, sii_word in_key, jsFSparseArrayChunk **out_leaf)
{
    jsFSparseArrayChunk *cur;

    SII_ASSERT(self);
    SII_ASSERT(out_leaf);
    cur = self->fTop;
    SII_ASSERT(cur);
    for (;;) {
        if (in_key == cur->fKey) {
            return cur;
        } else if (in_key < cur->fKey) {
            if (!cur->fLeft) {
                *out_leaf = cur;
                return sii_nil;
            }
            cur = cur->fLeft;
        } else {
            if (!cur->fRight) {
                *out_leaf = cur;
                return sii_nil;
            }
            cur = cur->fRight;
        }
    }
}

/* find chunk whose key equals to or more than in_key. */
static jsFSparseArrayChunk *
jsFSparseArray_FindNextChunk(jsFSparseArray *self, sii_word in_key)
{
    jsFSparseArrayChunk *chunk, *leaf;

    chunk = jsFSparseArray_Find(self, in_key, &leaf);
    if (chunk)
        return chunk;
    SII_ASSERT(leaf != sii_nil);
    if (in_key < leaf->fKey)
        return leaf;
    return sii_nil;
}

static jsFValue
jsFSparseArray_GetByIndex(jsFSparseArray *self, sii_word in_index)
{
    jsFSparseArrayChunk *chunk, *dummy;

    if (!self->fTop)
        return jsFValue_ValueOfVoid();
    chunk = jsFSparseArray_Find(self, in_index / jsFSparseArray_ITEM_PER_CHUNK, &dummy);
    if (!chunk)
        return jsFValue_ValueOfVoid();
    return chunk->fItems[in_index % jsFSparseArray_ITEM_PER_CHUNK];
}

static jsFSparseArrayChunk *
jsFSparseArray_GetChunkByKey(jsFSparseArray *self, jsFState *in_js, sii_word in_key)
{
    jsFSparseArrayChunk *chunk, *leaf;

    chunk = jsFSparseArray_Find(self, in_key, &leaf);
    if (!chunk) {
        chunk = jsFSparseArrayChunk_New(in_js);
        if (!chunk) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        jsFSparseArrayChunk_Initialize(chunk, in_key);
        SII_ASSERT(leaf != sii_nil);
        if (in_key < leaf->fKey) {
            SII_ASSERT(leaf->fLeft == sii_nil);
            leaf->fLeft = chunk;
        } else {
            SII_ASSERT(leaf->fRight == sii_nil);
            leaf->fRight = chunk;
        }
        chunk->fNext = self->fTop->fNext;
        self->fTop->fNext = chunk;
    }

    return chunk;
}

static sii_bool
jsFSparseArray_PutByIndex(jsFSparseArray *self, jsFState *in_js, sii_word in_index, jsFValue in_value)
{
    jsFSparseArrayChunk *chunk;
    sii_word key;

    key = in_index / jsFSparseArray_ITEM_PER_CHUNK;
    if (!self->fTop) {
        chunk = jsFSparseArrayChunk_New(in_js);
        if (!chunk) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        jsFSparseArrayChunk_Initialize(chunk, key);
        chunk->fItems[in_index % jsFSparseArray_ITEM_PER_CHUNK] = in_value;
        self->fTop = chunk;
        return sii_true;
    }
    chunk = jsFSparseArray_GetChunkByKey(self, in_js, key);
    if (!chunk) {
        return sii_false;
    }
    chunk->fItems[in_index % jsFSparseArray_ITEM_PER_CHUNK] = in_value;
    return sii_true;
}

static sii_bool
jsFSparseArray_FindNextArrayIndex(jsFSparseArray *self, jsFSparseArrayChunk *in_chunk_start, sii_word in_offset_start, sii_word in_length, jsFCellArrayObjectIter *out_iter)
{
    jsFSparseArrayChunk *chunk;
    sii_word offset_start, offset, key_max, key;

    chunk = in_chunk_start;
    offset_start = in_offset_start;
    SII_ASSERT(0 < in_length);
    key_max = (in_length - 1) / jsFSparseArray_ITEM_PER_CHUNK;
    for (key = in_chunk_start->fKey; key < key_max;) {
        if (jsFSparseArrayChunk_FindNextInChunk(chunk, offset_start, jsFSparseArray_ITEM_PER_CHUNK, &offset))
            goto found;
        chunk = jsFSparseArray_FindNextChunk(self, chunk->fKey + 1);
        if (!chunk)
            return sii_false;
        key = chunk->fKey;
        offset_start = 0;
    }
    SII_ASSERT(key == key_max);
    if (!jsFSparseArrayChunk_FindNextInChunk(chunk, offset_start, in_length - key_max * jsFSparseArray_ITEM_PER_CHUNK, &offset))
        return sii_false;

found:
    out_iter->fIndex = key * jsFSparseArray_ITEM_PER_CHUNK + offset;
    SII_ASSERT(out_iter->fIndex < in_length);
    out_iter->fSparseOffset = offset;
    out_iter->fSparseChunk = chunk;
    return sii_true;
}

sii_bool
jsFSparseArray_IterHead(jsFSparseArray *self, sii_word in_length, jsFCellArrayObjectIter *out_iter)
{
    jsFSparseArrayChunk *chunk_start;

    out_iter->fIndex = 0;
    out_iter->fSparseOffset = 0;
    out_iter->fSparseChunk = sii_nil;

    if (in_length == 0)
        return sii_false;
    chunk_start = self->fTop;
    if (!chunk_start)
        return sii_false;

    while (chunk_start->fLeft)
        chunk_start = chunk_start->fLeft;
    /* now, chunk is a chunk which has the smallest key. */

    return jsFSparseArray_FindNextArrayIndex(self, chunk_start, 0, in_length, out_iter);
}

sii_bool
jsFSparseArray_IterNext(jsFSparseArray *self, sii_word in_length, jsFCellArrayObjectIter *inout_iter)
{
    jsFSparseArrayChunk *chunk_start;
    sii_word offset_start;

    if (in_length == 0)
        return sii_false;
    if (inout_iter->fSparseChunk == sii_nil) { /* array mode has changed from Dense to Sparse during iteration. */
        chunk_start = jsFSparseArray_FindNextChunk(self, (inout_iter->fIndex + 1) / jsFSparseArray_ITEM_PER_CHUNK);
        if (!chunk_start)
            return sii_false;
        offset_start = (inout_iter->fIndex + 1) % jsFSparseArray_ITEM_PER_CHUNK;
    } else {
        offset_start = inout_iter->fSparseOffset + 1;
        if (offset_start == jsFSparseArray_ITEM_PER_CHUNK) {
            chunk_start = jsFSparseArray_FindNextChunk(self, inout_iter->fSparseChunk->fKey + 1);
            if (!chunk_start)
                return sii_false;
            offset_start = 0;
        } else {
            chunk_start = inout_iter->fSparseChunk;
        }
    }

    return jsFSparseArray_FindNextArrayIndex(self, chunk_start, offset_start, in_length, inout_iter);
}

/* -- jsFCellArrayObject util -- */

#ifdef SII_CONFIG_DEBUG
sii_bool
jsFCellArrayObject_IterHead(jsFCellArrayObject *self, jsFCellArrayObjectIter *out_iter)
{
    return jsFCellArrayObject_IterHead_(self, out_iter);
}

sii_bool
jsFCellArrayObject_IterNext(jsFCellArrayObject *self, jsFCellArrayObjectIter *inout_iter)
{
    return jsFCellArrayObject_IterNext_(self, inout_iter);
}
#endif

sii_word
jsFCellArrayObject_IterPeek(jsFCellArrayObject *self, jsFCellArrayObjectIter *in_iter, jsFValue *out_value)
{
    if (jsFCellArrayObject_IsSparse(self)) {
        *out_value = in_iter->fSparseChunk->fItems[in_iter->fSparseOffset];
        return in_iter->fIndex;
    } else {
        *out_value = jsFDenseArray_GetByIndex(&self->u.DenseArray, in_iter->fIndex);
        return in_iter->fIndex;
    }
}

static sii_bool
jsFCellArrayObject_Extend(jsFCellArrayObject *self, jsFState *in_js, sii_word in_length)
{
    sii_word i;
    jsFSparseArray array;
    jsFValue v;

    SII_ASSERT(self->fLength < in_length);

    if (jsFCellArrayObject_IsSparse(self)) {
        /* jsFSparseArray need not be extended. */
    } else if (in_length > jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD) {
        /* if array fit sparse mode, dense array convert sparse array,
           internally. */
        jsFSparseArray_Initialize(&array);
         /* new sparse array is created for making workset. and, copy
           all value in original dense array. but, dormant value not
           store in sparse array for compact memory sparse. */
        for (i = 0; i < self->fLength; i++) {
            v = jsFDenseArray_GetByIndex(&self->u.DenseArray, i);
            if (!jsFValue_IsVoid(v)) {
                jsFSparseArray_PutByIndex(&array, in_js, i, v);
            }
        }
        /* last step, tidy used densy array. and copy working set to
           self. (use structure copy) and, set sparse mode in flag. */
        jsFDenseArray_Finalize(&self->u.DenseArray, jsFState_GlobalState(in_js));
        sii_memcpy(&self->u.SparseArray, &array, sii_sizeof(jsFSparseArray));
        self->fFlag |= jsFCellArrayObject_FLAG_SPARSE;
    } else {
        SII_ASSERT(in_length > 0);
        if (!jsFDenseArray_Extend(&self->u.DenseArray, in_js, in_length))
            return sii_false;
        jsFDenseArray_FillVoid(&self->u.DenseArray, self->fLength, in_length - 1);
    }
    self->fLength = in_length;
    return sii_true;
}

sii_bool
jsFCellArrayObject_Shrink(jsFCellArrayObject *self, jsFState *in_js, sii_word in_length)
{
    SII_ASSERT(self->fLength > in_length);

    if (!jsFCellArrayObject_IsSparse(self))
        jsFDenseArray_Shrink(&self->u.DenseArray, in_js, in_length);
    /* currently, jsFSparseArray does not shrink. */
    self->fLength = in_length;
    return sii_true;
}

static SII_INLINE jsFValue
jsFCellArrayObject_GetByIndexX(jsFCellObject *self, jsFState *in_js, sii_word in_index)
{
    jsFCellArrayObject *array;

    SII_ASSERT(jsFCellObject_BelongsToArrayClass(self));

    array = sii_down_cast(jsFCellArrayObject *, self);
    if (in_index < array->fLength) {
        if (jsFCellArrayObject_IsSparse(array))
            return jsFSparseArray_GetByIndex(&array->u.SparseArray, in_index);
        return jsFDenseArray_GetByIndex(&array->u.DenseArray, in_index);
    }
    return jsFValue_ValueOfVoid();
}

static jsFValue
jsFCellArrayObject_GetByIndexSpecific(jsFCellObject *self, jsFState *in_js, sii_word in_index)
{
    jsFCellArrayObject *array;
    jsFValue propname, v;

    SII_ASSERT(jsFCellObject_BelongsToArrayClass(self));

    array = sii_down_cast(jsFCellArrayObject *, self);
    if (in_index < array->fLength) {
        if (jsFCellArrayObject_IsSparse(array))
            v = jsFSparseArray_GetByIndex(&array->u.SparseArray, in_index);
        else
            v = jsFDenseArray_GetByIndex(&array->u.DenseArray, in_index);
        if (!jsFValue_IsVoid(v))
            return v;
    }
    propname = jsFValue_NumberUInt32ToValue(in_index, in_js);
    if (jsFValue_Failed(propname))
        return jsFValue_ValueOfVoid();    /* Ugh!: should be fail */
    return jsFCellObject_Get(self, in_js, propname);
}

static jsFValue
jsFCellArrayObject_GetByIndexGeneric(jsFCellObject *self, jsFState *in_js, sii_word in_index)
{
    jsFCellArrayObject *array;
    jsFValue propname, v;

    if (jsFCellObject_BelongsToArrayClass(self)) {
        array = sii_down_cast(jsFCellArrayObject *, self);
        if (in_index < array->fLength) {
            if (jsFCellArrayObject_IsSparse(array))
                v = jsFSparseArray_GetByIndex(&array->u.SparseArray, in_index);
            else
                v = jsFDenseArray_GetByIndex(&array->u.DenseArray, in_index);
            if (!jsFValue_IsVoid(v))
                return v;
        }
    }
    propname = jsFValue_NumberUInt32ToValue(in_index, in_js);
    if (jsFValue_Failed(propname))
        return jsFValue_ValueOfVoid();    /* Ugh!: should be fail */
    return jsFCellObject_Get(self, in_js, propname);
}

jsFValue
jsFCellArrayObject_GetByIndex(jsFCellObject *self, jsFState *in_js, sii_word in_index)
{
    return jsFCellArrayObject_GetByIndexX(self, in_js, in_index);
}

static SII_INLINE sii_bool
jsFCellArrayObject_PutByIndexSpecific(jsFCellObject *self, jsFState *in_js, sii_word in_index, jsFValue in_value)
{
    jsFValue propname;
    jsFCellArrayObject *array;
    jsFCellObject *err_obj;

    SII_ASSERT(jsFCellObject_BelongsToArrayClass(self));

    jsFValue_ContextGCMark(in_value);

    if (in_index != SII_WORD_MAX) {
        array = sii_down_cast(jsFCellArrayObject *, self);
        if (array->fLength < in_index + 1) {
            if (!jsFCellArrayObject_Extend(array, in_js, in_index + 1)) {
                return sii_false;
            }
        }
        if (jsFCellArrayObject_IsSparse(array))
            return jsFSparseArray_PutByIndex(&array->u.SparseArray, in_js, in_index, in_value);
        jsFDenseArray_PutByIndex(&array->u.DenseArray, in_index, in_value);
        return sii_true;
    }
    /* NOTE: putting a[SII_WORD_MAX] will success but cause RangeError for length */
    propname = jsFValue_NumberUInt32ToValue(in_index, in_js);
    if (jsFValue_Failed(propname))
        return sii_false;
    if (!jsFCellObject_Put(self, in_js, propname, in_value))
        return sii_false;
    err_obj = jsFState_NewCellRangeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE);
    if (!err_obj)
        return sii_false;
    jsFState_PushObject(in_js, err_obj);
    return sii_false;
}

static sii_bool
jsFCellArrayObject_PutByIndexGeneric(jsFCellObject *self, jsFState *in_js, sii_word in_index, jsFValue in_value)
{
    jsFValue propname;

    jsFValue_ContextGCMark(in_value);

    if (jsFCellObject_BelongsToArrayClass(self)) {
        return jsFCellArrayObject_PutByIndexSpecific(self, in_js, in_index, in_value);
    }
    propname = jsFValue_NumberUInt32ToValue(in_index, in_js);
    if (jsFValue_Failed(propname))
        return sii_false;
    return jsFCellObject_Put(self, in_js, propname, in_value);
}

sii_bool
jsFCellArrayObject_PutByIndex(jsFCellObject *self, jsFState *in_js, sii_word in_index, jsFValue in_value)
{
    return jsFCellArrayObject_PutByIndexSpecific(self, in_js, in_index, in_value);
}

#define jsFCellArrayObject__ValueVTable jsFCellObject__ValueVTable

static void
jsFCellArrayObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellArrayObject *array;

    array = sii_down_cast(jsFCellArrayObject *, self);
    if (jsFCellArrayObject_IsSparse(array))
        jsFSparseArray_Finalize(&array->u.SparseArray, in_gs);
    else
        jsFDenseArray_Finalize(&array->u.DenseArray, in_gs);
    jsFCellObject__Tidy(self, in_gs);
}

static jsFValue
jsFOwnPropertyRef__ArrayGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_ASSERT(jsFValue_IsValidJSValue(self->uHolder.Value));
    return self->uHolder.Value;
}

jsFValue
jsFOwnPropertyRef__ArrayGetUndefined(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_JS_INFO(("Array index '%d' is not available.", self->uKey.Integer));
    return jsFValue_ValueOfUndefined();
}

static sii_bool
jsFOwnPropertyRef__ArrayPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    return jsFCellArrayObject_PutByIndexSpecific(self->fPropertyOwner, in_js, self->uKey.Integer, in_value);
}

static sii_bool
jsFOwnPropertyRef__ArrayAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    return jsFCellArrayObject_PutByIndexSpecific(self->fPropertyOwner, in_js, self->uKey.Integer, in_value);
}

static sii_bool
jsFOwnPropertyRef__ArrayDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFCellArrayObject *array;

    array = sii_down_cast(jsFCellArrayObject *, self->fPropertyOwner);
    if (self->uKey.Integer < array->fLength)
        return jsFCellArrayObject_PutByIndexSpecific(self->fPropertyOwner, in_js, self->uKey.Integer, jsFValue_ValueOfVoid());
    return sii_true;
}

static jsFValue
jsFOwnPropertyRef__ArrayLengthGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    sii_word n;

    n = sii_down_cast(jsFCellArrayObject *, self->fPropertyOwner)->fLength;
    return jsFValue_NumberUInt32ToValue(n, in_js);
}

static sii_bool
jsFOwnPropertyRef__ArrayLengthPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    jsFCellArrayObject *array;
    sii_word n;
    jsFCellObject *error;

    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    if (jsFValue_PrimitiveToArrayLengthX(in_value, in_js, &n)) {
        array = sii_down_cast(jsFCellArrayObject *, self->fPropertyOwner);
        if (array->fLength < n) {
            if (!jsFCellArrayObject_Extend(array, in_js, n))
                return sii_false;
        } else if (array->fLength > n) {
            if (!jsFCellArrayObject_Shrink(array, in_js, n))
                return sii_false;
        }
    } else {
        error = jsFState_NewCellRangeErrorObject(in_js, SII_VCID_JSERRMSGID_RangeError_InvalidArrayLength);
        if (!error)
            return sii_false;
        jsFState_SwitchToStackModeForException(in_js);
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArray_gPropRefVTable_Found = {
    jsFOwnPropertyRef__ArrayGet,
    jsFOwnPropertyRef__ArrayPut,
    jsFOwnPropertyRef__ArrayDelete,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArray_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__ArrayGetUndefined,
    jsFOwnPropertyRef__ArrayAdd,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArray_gPropRefVTable_Length = {
    jsFOwnPropertyRef__ArrayLengthGet,
    jsFOwnPropertyRef__ArrayLengthPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellArrayObject__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_length)) {
        out_ownpropref->fPropertyOwner = self;
        out_ownpropref->uKey.String = in_propname;
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_ARRAYLENGTH;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        out_ownpropref->v = &jsFCellArray_gPropRefVTable_Length;
        return jsFPropertyRef_E_FOUND;
    }
    return jsFPropertyRef_E_NOTFOUND;
}

static jsFPropertyRef_EError
jsFCellArrayObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    sii_word n;
    jsFValue v;
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsPrimitive(in_propname));

    if (jsFValue_PrimitiveToArrayIndex(in_propname, &n)) {
        out_ownpropref->fPropertyOwner = self;
        out_ownpropref->uKey.Integer = n;
        out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        v = jsFCellArrayObject_GetByIndexX(self, in_js, n);
        if (jsFValue_IsVoid(v)) {
            out_ownpropref->v = &jsFCellArray_gPropRefVTable_NotFound;
            return jsFPropertyRef_E_NOTFOUND;
        }
        out_ownpropref->uHolder.Value = v;
        out_ownpropref->v = &jsFCellArray_gPropRefVTable_Found;
        return jsFPropertyRef_E_FOUND;
    } else if (jsFValue_IsString(in_propname)) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname) {
                return jsFPropertyRef_E_FATAL;
            }
        }
        if (jsFCellArrayObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellArrayObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    if (jsFCellArrayObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
        return jsFPropertyRef_E_FOUND;
    }
    return jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
}

static sii_int
jsFCellArrayObject__CountChildCells(jsFCell *self)
{
    jsFCellArrayObject *o;

    o = sii_down_cast(jsFCellArrayObject *, self);
    if (jsFCellArrayObject_IsSparse(o)) {
        return jsFCellObject__CountChildCells(self) + jsFSparseArray_CountChildCells(&o->u.SparseArray);
    } else {
        SII_ASSERT(o->fLength < SII_INT_MAX);
        return jsFCellObject__CountChildCells(self) + sii_numeric_cast(sii_int, o->fLength);
    }
}

static jsFCell **
jsFCellArrayObject__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellArrayObject *o;
    sii_int ncells;
    jsFValue v;

    if (in_n < (ncells = jsFCellObject__CountChildCells(self)))
        return jsFCellObject__GetNthField(self, in_n);
    in_n -= ncells;
    o = sii_down_cast(jsFCellArrayObject *, self);
    if (jsFCellArrayObject_IsSparse(o)) {
        return jsFSparseArray_GetNthField(&o->u.SparseArray, in_n);
    } else {
        v = jsFDenseArray_GetByIndex(&o->u.DenseArray, in_n);
        if (!jsFValue_IsCell(v))
            return sii_nil;
        /* Ugh!: should define macro or function */
        return sii_reint_cast(jsFCell **, &o->u.DenseArray.fChunkHolder[in_n / jsFDenseArray_ITEM_PER_CHUNK]->fItem[SII_POSITIVE_MOD_P2(in_n, jsFDenseArray_ITEM_PER_CHUNK)]);
    }
}

#define jsFCellArrayObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellArrayObject__Construct jsFCellObject__Construct

#define jsFCellArrayObject__Call jsFCellObject__Call

#define jsFCellArrayObject__ExecProgress jsFCellObject__ExecProgress

#define jsFCellArrayObject__HasInstance jsFCellObject__HasInstance

#define jsFCellArrayObject__GetEqValue jsFCellObject__GetEqValue

static jsFCellObject *
jsFCellArrayObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fArrayProto);
    return jsFState_HostStock(in_js)->fArrayProto;
}

static sii_bool
jsFCellArrayObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype)
{
    jsFCellArrayObjectIter array_iter;
    jsFCellArrayObject *array;
    jsFValue dummy_v;
    sii_bool valid;
    sii_word n;

    if (in_keys_prototype)
        return sii_true;

    /* Note; jsFStringSet_AppendIndex() does not check repetition for performance unlike
    jsFStringSet_Append(). Therefore we must handle index of Array or String firstly. */

    array = sii_down_cast(jsFCellArrayObject *, self);
    valid = jsFCellArrayObject_IterHead(array, &array_iter);
    while (valid) {
        n = jsFCellArrayObject_IterPeek(array, &array_iter, &dummy_v);
        if (!jsFStringSet_AppendIndex(inout_property_nameset, in_js, n))
            return sii_false;
        valid = jsFCellArrayObject_IterNext(array, &array_iter);
    }
    jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
    return jsFCellObject__EnumeratePropertyName(self, in_js, inout_property_nameset, sii_false);
}

SII_ROM jsFObjectClass jsFCellArrayObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Array,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellArrayObject_gVTable = {
    { jsFCellArrayObject__ValueVTable, jsFCellArrayObject__Tidy, jsFCellArrayObject__CountChildCells, jsFCellArrayObject__GetNthField, sii_nil, },
    jsFCellArrayObject__GetOwnRef,
    jsFCellArrayObject__GetOwnRefK,
    jsFCellArrayObject__DefaultValue,
    jsFCellArrayObject__Construct,
    jsFCellArrayObject__Call,
    jsFCellArrayObject__ExecProgress,
    jsFCellArrayObject__InitialPrototype,
    jsFCellArrayObject__EnumeratePropertyName,
    jsFCellArrayObject__HasInstance,
    jsFCellArrayObject__GetEqValue,
    &jsFCellArrayObject_gClass,
};

static sii_bool
jsFCellArrayObject_Initialize(jsFCellArrayObject *self, jsFState *in_js, sii_word in_length, jsFLayoutInfo *in_layoutinfo)
{
    /* inertize */ /** @todo [TBD] strange... the code owner should change this */
    self->fFlag = SII_FLAG_NONE;
    self->u.DenseArray.fAllocated = 0;
    self->u.DenseArray.fChunkHolder = sii_nil;

    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fLength = in_length;
    self->fFlag = 0;
    if (in_length <= jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD) {
        jsFDenseArray_Initialize(&self->u.DenseArray);
        if (0 < in_length) {
            if (!jsFDenseArray_Extend(&self->u.DenseArray, in_js, in_length)) {
                /* inertize */
                self->u.DenseArray.fAllocated = 0;
                self->u.DenseArray.fChunkHolder = sii_nil;
                return sii_false;
            }
            jsFDenseArray_FillVoid(&self->u.DenseArray, 0, in_length - 1);
        }
    } else {
        self->fFlag = jsFCellArrayObject_FLAG_SPARSE;
        jsFSparseArray_Initialize(&self->u.SparseArray);
        /* jsFSparseArray need not be extended. */
    }
    if (in_layoutinfo) {
        SII_ASSERT(!self->b.fLayoutInfo);
        self->b.fLayoutInfo = in_layoutinfo;
        jsFLayoutInfo_IncRefCount(in_layoutinfo);
    }
    return sii_true;
}

jsFCellObject *
jsFState_NewCellArrayObject(jsFState *self, sii_word in_length, jsFLayoutInfo *in_layoutinfo)
{
    jsFCellArrayObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellArrayObject_gVTable.b);
    if (!jsFCellArrayObject_Initialize(o, self, in_length, in_layoutinfo))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellArrayObject++;
#endif
    return &o->b;
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFCellArrayObject_IsSparse(jsFCellArrayObject *self)
{
    return jsFCellArrayObject_IsSparse_(self);
}

#endif


/*                  */
/* jsFCellArrayFunc */
/*                  */

#define jsFCellArrayFunc__ValueVTable jsFCellFunctionNative__ValueVTable

#define jsFCellArrayFunc__Tidy jsFCellFunctionNative__Tidy

#define jsFCellArrayFunc__CountChildCells jsFCellFunctionNative__CountChildCells

#define jsFCellArrayFunc__GetNthField jsFCellFunctionNative__GetNthField

#define jsFCellArrayFunc__GetOwnRef jsFCellFunctionNative__GetOwnRef

#define jsFCellArrayFunc__GetOwnRefK jsFCellFunctionNative__GetOwnRefK

#define jsFCellArrayFunc__DefaultValue jsFCellFunctionNative__DefaultValue

#define jsFCellArrayFunc__Construct jsFCellFunctionNative__Construct

#define jsFCellArrayFunc__Call jsFCellFunctionNative__Call

#define jsFCellArrayFunc__ExecProgress jsFCellFunctionNative__ExecProgress

static jsFCellObject *
jsFCellArrayFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellArrayFunc__EnumeratePropertyName jsFCellFunctionNative__EnumeratePropertyName

#define jsFCellArrayFunc__HasInstance jsFCellFunctionNative__HasInstance

#define jsFCellArrayFunc__GetEqValue jsFCellFunctionNative__GetEqValue

static jsFCellObject *
jsFCellArrayFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fArrayProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fArrayProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellArrayFunc_gClass = {
    &jsFCellFunctionNative_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellArrayFunc_gVTable = {
    { { jsFCellArrayFunc__ValueVTable, jsFCellArrayFunc__Tidy, jsFCellArrayFunc__CountChildCells, jsFCellArrayFunc__GetNthField, sii_nil, },
        jsFCellArrayFunc__GetOwnRef,
        jsFCellArrayFunc__GetOwnRefK,
        jsFCellArrayFunc__DefaultValue,
        jsFCellArrayFunc__Construct,
        jsFCellArrayFunc__Call,
        jsFCellArrayFunc__ExecProgress,
        jsFCellArrayFunc__InitialPrototype,
        jsFCellArrayFunc__EnumeratePropertyName,
        jsFCellArrayFunc__HasInstance,
        jsFCellArrayFunc__GetEqValue,
        &jsFCellArrayFunc_gClass, },
    jsFCellArrayFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellArrayFunc_ConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj, *func, *err_obj;
    jsFValue v;
    sii_word length, i;

    func = jsFState_CurrentContext(in_js)->fFunction; /* Ugh!: 'self' is not available! */
    SII_ASSERT(jsFCellObject_BelongsToFunctionClass(func) && sii_down_cast(jsFCellFunction *, func)->fRootLayoutInfo);
    if (in_nargs == 1) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsNumber(v)) {
            if (!jsFValue_NumberToArrayLength(v, &length)) {
                err_obj = jsFState_NewCellRangeErrorObject(in_js, SII_VCID_JSERRMSGID_RangeError_InvalidArrayLength);
                if (!err_obj)
                    return sii_false;
                jsFState_PushObject(in_js, err_obj);
                return sii_false;
            }
            obj = jsFState_NewCellArrayObject(in_js, length, sii_down_cast(jsFCellFunction *, func)->fRootLayoutInfo);
            if (!obj)
                return sii_false;
            return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
        }
    }

    length = sii_numeric_cast(sii_word, in_nargs);
    obj = jsFState_NewCellArrayObject(in_js, length, sii_down_cast(jsFCellFunction *, func)->fRootLayoutInfo);
    if (!obj)
        return sii_false;
    for (i = 0; i < length; i++) {
        v = jsFState_GetArgument(in_js, i);
        if (!jsFCellArrayObject_PutByIndexSpecific(obj, in_js, i, v)) {
            return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
}

static sii_bool
jsFCellArrayFunc_CallImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayFunc_ConstructImpl(in_js, in_this, in_nargs);
}

static sii_bool
jsFCellArrayFunc_Initialize(jsFCellArrayFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionNative_Initialize(&self->b, in_js, jsFCellArrayFunc_CallImpl, jsFCellArrayFunc_ConstructImpl, SII_VCID_JSID_Array, 1))
        return sii_false;
    SII_ASSERT(!self->b.b.fRootLayoutInfo);
    self->b.b.fRootLayoutInfo = jsFLayoutInfo_NewRoot(in_js); /* PIC */
    return sii_true;
}

jsFCellObject *
jsFState_NewCellArrayFunc(jsFState *self)
{
    jsFCellArrayFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellArrayFunc_gVTable.b.b);
    if (!jsFCellArrayFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellArrayFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                   */
/* jsFCellArrayProto */
/*                   */

#define jsFCellArrayProto__ValueVTable jsFCellArrayObject__ValueVTable

#define jsFCellArrayProto__Tidy jsFCellArrayObject__Tidy

#define jsFCellArrayProto__CountChildCells jsFCellArrayObject__CountChildCells

#define jsFCellArrayProto__GetNthField jsFCellArrayObject__GetNthField

#define jsFCellArrayProto__GetOwnRef jsFCellArrayObject__GetOwnRef

#define jsFCellArrayProto__GetOwnRefK jsFCellArrayObject__GetOwnRefK

#define jsFCellArrayProto__DefaultValue jsFCellArrayObject__DefaultValue

#define jsFCellArrayProto__Construct jsFCellArrayObject__Construct

#define jsFCellArrayProto__Call jsFCellArrayObject__Call

#define jsFCellArrayProto__ExecProgress jsFCellArrayObject__ExecProgress

static jsFCellObject *
jsFCellArrayProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellArrayProto__EnumeratePropertyName jsFCellArrayObject__EnumeratePropertyName

#define jsFCellArrayProto__HasInstance jsFCellArrayObject__HasInstance

#define jsFCellArrayProto__GetEqValue jsFCellArrayObject__GetEqValue

#define jsFCellArrayProto_gClass jsFCellArrayObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellArrayProto_gVTable = {
    { jsFCellArrayProto__ValueVTable, jsFCellArrayProto__Tidy, jsFCellArrayProto__CountChildCells, jsFCellArrayProto__GetNthField, sii_nil, },
    jsFCellArrayProto__GetOwnRef,
    jsFCellArrayProto__GetOwnRefK,
    jsFCellArrayProto__DefaultValue,
    jsFCellArrayProto__Construct,
    jsFCellArrayProto__Call,
    jsFCellArrayProto__ExecProgress,
    jsFCellArrayProto__InitialPrototype,
    jsFCellArrayProto__EnumeratePropertyName,
    jsFCellArrayProto__HasInstance,
    jsFCellArrayProto__GetEqValue,
    &jsFCellArrayProto_gClass,
};

static sii_bool
jsFCellArrayProto_Initialize(jsFCellArrayProto *self, jsFState *in_js)
{
    if (!jsFCellArrayObject_Initialize(&self->b, in_js, 0, sii_nil)) /* Ugh!: should be same as 'new Array()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellArrayProto(jsFState *self)
{
    jsFCellArrayProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellArrayProto_gVTable.b);
    if (!jsFCellArrayProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

/* -- array prototype method common util -- */

static sii_bool
jsFCellArrayObject_GetLength(jsFCellObject *self, jsFState *in_js, jsFValue *out_value)
{
    jsFValue v;
    sii_word length;

    if (jsFCellObject_BelongsToArrayClass(self)) {
        length = sii_down_cast(jsFCellArrayObject *, self)->fLength;
    } else {
        v = jsFCellObject_GetK(self, in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));
        if (jsFValue_Failed(v))
            return sii_false;
        if (jsFValue_IsObject(v)) {
            *out_value = v;
            return sii_true;
        }
        if (!jsFValue_IsNumber(v)) {
            if (jsFValue_IsVoid(v)) {
                /* consider as if it has length that is 0 */
                *out_value = jsFValue_NumberUInt32ToValue(0, in_js);
                if (jsFValue_Failed(*out_value))
                    return sii_false;
                return sii_true;
            } else {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
        }
        length = jsFValue_NumberToUInt32(v);
    }
    *out_value = jsFValue_NumberUInt32ToValue(length, in_js);
    if (jsFValue_Failed(*out_value))
        return sii_false;
    return sii_true;
}

static sii_bool
jsFCellArrayObject_GetLengthSpecific(jsFCellObject *self, jsFState *in_js, jsFValue *out_value)
{
    sii_word length;

    SII_ASSERT(jsFCellObject_BelongsToArrayClass(self));
    length = sii_down_cast(jsFCellArrayObject *, self)->fLength;
    *out_value = jsFValue_NumberUInt32ToValue(length, in_js);
    if (jsFValue_Failed(*out_value))
        return sii_false;
    return sii_true;
}

#define jsFCellArrayObject_PutLength(self, in_js, in_value) (jsFCellObject_Put((self), (in_js), jsFValue_ValueOfCell(jsFState_StockIdent((in_js), SII_VCID_JSID_length)), (in_value)))

#define jsFCellArrayObject_PutLengthSpecific(self, in_js, in_value) (jsFCellObject_Put((self), (in_js), jsFValue_ValueOfCell(jsFState_StockIdent((in_js), SII_VCID_JSID_length)), (in_value)))

#ifdef SII_CONFIG_JS_USE_GENERIC_ARRAY_METHOD_ONLY
#define jsFCellArrayProto_Method_JumpIfGeneric(offset) (jsFState_DoJumpRel(in_js, (offset)))
#else
#define jsFCellArrayProto_Method_JumpIfGeneric(offset) ((jsFValue_BelongsToArrayClass(*in_this))? sii_true: (jsFState_DoJumpRel(in_js, (offset))))
#endif

static sii_bool
jsFCellArrayProto_Method_common_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    if (!jsFCellArrayObject_GetLengthSpecific(jsFValue_GetObject(*in_this), in_js, &v)) {
        return sii_false;
    }
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }

    SII_ASSERT(jsFValue_IsArrayLength(v));
    jsFState_PushValue(in_js, v);
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_common_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_word length;

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_PrimitiveToArrayLengthGeneric(v, in_js, &length)) {
        return sii_false;
    }
    v = jsFValue_NumberUInt32ToValue(length, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_common_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellGetterSetter *cgs;

    v = jsFCellObject_GetKGeneric(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));

    if (jsFValue_IsVoid(v)) {
        /* consider as if it has length that is 0 */
        jsFState_PushValue(in_js, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 3);
    } else if (jsFValue_IsGetterSetter(v)) {
        cgs = jsFValue_GetGetterSetter(v);
        if (cgs->fGetter) {
            jsFState_PushObject(in_js, &cgs->fGetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            return sii_false;
        }
    } else if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(in_js, v);
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_common_generic_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* length : Stack(-1) */

    v = jsFState_StackPop(in_js);
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_common_generic_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_word length;

    /* length : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_PrimitiveToArrayLengthGeneric(v, in_js, &length)) {
        return sii_false;
    }
    v = jsFValue_NumberUInt32ToValue(length, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_getlength_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, obj_v;
    jsFCellGetterSetter *cgs;

    /* obj : Stack(-1) */

    obj_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsObject(obj_v));
    v = jsFCellObject_GetKGeneric(jsFValue_GetObject(obj_v), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));

    if (jsFValue_IsVoid(v)) {
        /* consider as if it has length that is 0 */
        jsFState_PushValue(in_js, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 3);
    } else if (jsFValue_IsGetterSetter(v)) {
        cgs = jsFValue_GetGetterSetter(v);
        if (cgs->fGetter) {
            jsFState_PushObject(in_js, &cgs->fGetter->b); /* func */
            jsFState_PushValue(in_js, obj_v); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            return sii_false;
        }
    } else if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(in_js, v);
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_getlength_generic_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* length : Stack(-1) */

    v = jsFState_StackPop(in_js);
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_getlength_generic_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_word length;

    /* length : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_PrimitiveToArrayLengthGeneric(v, in_js, &length)) {
        return sii_false;
    }
    v = jsFValue_NumberUInt32ToValue(length, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_putlength_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, length_v;
    jsFCellGetterSetter *cgs;

    /* length : (-1) */

    length_v = jsFState_StackPop(in_js);

    v = jsFCellObject_GetKGeneric(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));
    if (jsFValue_Failed(v))
        return sii_false;

    if (jsFValue_IsGetterSetter(v)) {
        cgs = jsFValue_GetGetterSetter(v);
        if (cgs->fSetter) {
            jsFState_PushObject(in_js, &cgs->fSetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            jsFState_PushValue(in_js, length_v);
            return jsFState_DoCall(in_js, 1);
        } else {
            return sii_false;
        }
    }
    if(!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, length_v))
        return sii_false;
    jsFState_PushUndefined(in_js);            /* dummy */
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_get_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, idx_v, obj_v;
    jsFCellGetterSetter *cgs;

    /* obj  : Stack(-2) */
    /* index: Stack(-1) */

    idx_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    obj_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsObject(obj_v));
    v = jsFCellObject_GetGeneric(jsFValue_GetObject(obj_v), in_js, idx_v);
    if (jsFValue_Failed(v))
        return sii_false;

    /* Getter */
    if (jsFValue_IsGetterSetter(v)) {
        cgs = jsFValue_GetGetterSetter(v);
        if (cgs->fGetter) {
            jsFState_PushObject(in_js, &cgs->fGetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        }
        jsFState_PushUndefined(in_js);
        return sii_true;
    }

    v = jsFCellObject_Get(jsFValue_GetObject(obj_v), in_js, idx_v);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_put_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, value_v, idx_v;
    jsFCellGetterSetter *cgs;

    /* index: Stack(-2) */
    /* value: Stack(-1) */

    value_v = jsFState_StackPop(in_js);
    idx_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v) || jsFValue_IsNumberDouble(idx_v));
    v = jsFCellObject_GetGeneric(jsFValue_GetObject(*in_this), in_js, idx_v);
    if (jsFValue_Failed(v))
        return sii_false;

    /* Setter */
    if (jsFValue_IsGetterSetter(v)) {
        cgs = jsFValue_GetGetterSetter(v);
        if (cgs->fSetter) {
            jsFState_PushObject(in_js, &cgs->fSetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            jsFState_PushValue(in_js, value_v);
            return jsFState_DoCall(in_js, 1);
        }
    }
    if (!jsFCellObject_Put(jsFValue_GetObject(*in_this), in_js, idx_v, value_v))
        return sii_false;
    jsFState_PushUndefined(in_js);            /* dummy */
    return sii_true;
}

/* -- Array.prototype.concat() -- */

static sii_bool
jsFCellArrayProto_Method_concat_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(9);
}

static sii_bool
jsFCellArrayProto_Method_concat_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    obj = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    jsFState_PushNumberInteger(in_js, 0);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_concat_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, v;
    sii_word array_length;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* current argument : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);

    if (!jsFValue_BelongsToArrayClass(*in_this)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, *in_this))
            return sii_false;
        array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
        if (jsFValue_Failed(array_length_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, array_length_v);
        return jsFState_DoJumpRel(in_js, 3);
    }

    jsFState_PushValue(in_js, *in_this);
    if (!jsFCellArrayObject_GetLength(jsFValue_GetObject(*in_this), in_js, &v)) {
        return sii_false;
    }
    SII_ASSERT(!jsFValue_IsObject(v));
    SII_ASSERT(jsFValue_IsArrayLength(v));
    jsFState_PushValue(in_js, v);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_concat_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_array_v, current_length_v, current_index_v, v;
    sii_word current_length, current_index;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* current argument : Stack(-4) */
    /* current array    : Stack(-3) */
    /* current length   : Stack(-2) */
    /* current index    : Stack(-1) */

    current_array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(current_array_v));
    current_length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(current_length_v));
    current_length = jsFValue_GetUInt32(current_length_v);
    current_index_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_index_v));
    current_index = jsFValue_GetUInt32(current_index_v);

    SII_ASSERT(current_index <= current_length);
    if (current_index == current_length) {
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 2);
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(current_array_v), in_js, current_index);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_concat_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, current_index_v, current_value_v;
    sii_word array_length, current_index;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* current argument : Stack(-5) */
    /* current array    : Stack(-4) */
    /* current length   : Stack(-3) */
    /* current index    : Stack(-2) */
    /* current value    : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -7);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    current_index_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_index_v));
    current_index = jsFValue_GetUInt32(current_index_v);
    current_value_v = jsFState_StackGetAt(in_js, -1);

    if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, current_value_v)) {
        return sii_false;
    }

    array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
    if (jsFValue_Failed(array_length_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -6, array_length_v);
    current_index_v = jsFValue_NumberUInt32ToValue(current_index + 1, in_js);
    if (jsFValue_Failed(current_index_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, current_index_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_concat_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, current_argument_v, v, arg_v;
    sii_word array_length, current_argument;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* current argument : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    current_argument_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_argument_v));
    current_argument = jsFValue_GetUInt32(current_argument_v);

    SII_ASSERT(current_argument <= sii_numeric_cast(sii_word, in_nargs));
    if (current_argument == sii_numeric_cast(sii_word, in_nargs)) {
        return jsFState_DoReturn(in_js, array_v);
    }

    arg_v = jsFState_GetArgument(in_js, sii_numeric_cast(sii_int, current_argument));
    if (!jsFValue_BelongsToArrayClass(arg_v)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, arg_v)) {
            return sii_false;
        }
        array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
        if (jsFValue_Failed(array_length_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, array_length_v);
        current_argument_v = jsFValue_NumberUInt32ToValue(current_argument + 1, in_js);
        if (jsFValue_Failed(current_argument_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, current_argument_v);
        return jsFState_DoJumpRel(in_js, 0);
    }

    jsFState_PushValue(in_js, arg_v);
    if (!jsFCellArrayObject_GetLength(jsFValue_GetObject(arg_v), in_js, &v)) {
        return sii_false;
    }
    SII_ASSERT(!jsFValue_IsObject(v));
    SII_ASSERT(jsFValue_IsArrayLength(v));
    jsFState_PushValue(in_js, v);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

#define jsFCellArrayProto_Method_concat_05 jsFCellArrayProto_Method_concat_02
#define jsFCellArrayProto_Method_concat_06 jsFCellArrayProto_Method_concat_03

static sii_bool
jsFCellArrayProto_Method_concat_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_argument_v;
    sii_word current_argument;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* current argument : Stack(-1) */

    current_argument_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_argument_v));
    current_argument = jsFValue_GetUInt32(current_argument_v);

    current_argument_v = jsFValue_NumberUInt32ToValue(current_argument + 1, in_js);
    if (jsFValue_Failed(current_argument_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, current_argument_v);
    return jsFState_DoJumpRel(in_js, -3);
}

static sii_bool
jsFCellArrayProto_Method_concat_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    obj = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    jsFState_PushNumberInteger(in_js, 0);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_concat_generic_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v;
    sii_word array_length;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* current argument : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);

    if (!jsFValue_BelongsToArrayClass(*in_this)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, *in_this))
            return sii_false;
        array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
        if (jsFValue_Failed(array_length_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, array_length_v);
        return jsFState_DoJumpRel(in_js, 8);
    }

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushValue(in_js, *in_this);
    return sii_true;
}

#define jsFCellArrayProto_Method_concat_generic_02 jsFCellArrayProto_Method_getlength_generic_00
#define jsFCellArrayProto_Method_concat_generic_03 jsFCellArrayProto_Method_getlength_generic_01
#define jsFCellArrayProto_Method_concat_generic_04 jsFCellArrayProto_Method_getlength_generic_02

static sii_bool
jsFCellArrayProto_Method_concat_generic_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* current argument : Stack(-3) */
    /* current array    : Stack(-2) */
    /* current length   : Stack(-1) */

    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_concat_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_array_v, current_length_v, current_index_v;
    sii_word current_length, current_index;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* current argument : Stack(-4) */
    /* current array    : Stack(-3) */
    /* current length   : Stack(-2) */
    /* current index    : Stack(-1) */

    current_array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(current_array_v));
    current_length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(current_length_v));
    current_length = jsFValue_GetUInt32(current_length_v);
    current_index_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_index_v));
    current_index = jsFValue_GetUInt32(current_index_v);

    SII_ASSERT(current_index <= current_length);
    if (current_index == current_length) {
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 3);
    }

    jsFState_PushValue(in_js, current_array_v);
    jsFState_PushValue(in_js, current_index_v);

    return sii_true;
}

#define jsFCellArrayProto_Method_concat_generic_07 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_concat_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, current_index_v, current_value_v;
    sii_word array_length, current_index;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* current argument : Stack(-5) */
    /* current array    : Stack(-4) */
    /* current length   : Stack(-3) */
    /* current index    : Stack(-2) */
    /* current value    : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -7);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    current_index_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_index_v));
    current_index = jsFValue_GetUInt32(current_index_v);
    current_value_v = jsFState_StackGetAt(in_js, -1);

    if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, current_value_v)) {
        return sii_false;
    }

    array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
    if (jsFValue_Failed(array_length_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -6, array_length_v);
    current_index_v = jsFValue_NumberUInt32ToValue(current_index + 1, in_js);
    if (jsFValue_Failed(current_index_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, current_index_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -2);
}

static sii_bool
jsFCellArrayProto_Method_concat_generic_09(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, current_argument_v, arg_v;
    sii_word array_length, current_argument;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* current argument : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    current_argument_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_argument_v));
    current_argument = jsFValue_GetUInt32(current_argument_v);

    SII_ASSERT(current_argument <= sii_numeric_cast(sii_word, in_nargs));
    if (current_argument == sii_numeric_cast(sii_word, in_nargs)) {
        return jsFState_DoReturn(in_js, array_v);
    }

    arg_v = jsFState_GetArgument(in_js, sii_numeric_cast(sii_int, current_argument));
    if (!jsFValue_BelongsToArrayClass(arg_v)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, arg_v)) {
            return sii_false;
        }
        array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
        if (jsFValue_Failed(array_length_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, array_length_v);
        current_argument_v = jsFValue_NumberUInt32ToValue(current_argument + 1, in_js);
        if (jsFValue_Failed(current_argument_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, current_argument_v);
        return jsFState_DoJumpRel(in_js, 0);
    }

    jsFState_PushValue(in_js, arg_v);
    jsFState_PushValue(in_js, arg_v);

    return sii_true;
}

#define jsFCellArrayProto_Method_concat_generic_10 jsFCellArrayProto_Method_concat_generic_02
#define jsFCellArrayProto_Method_concat_generic_11 jsFCellArrayProto_Method_concat_generic_03
#define jsFCellArrayProto_Method_concat_generic_12 jsFCellArrayProto_Method_concat_generic_04
#define jsFCellArrayProto_Method_concat_generic_13 jsFCellArrayProto_Method_concat_generic_05
#define jsFCellArrayProto_Method_concat_generic_14 jsFCellArrayProto_Method_concat_generic_06
#define jsFCellArrayProto_Method_concat_generic_15 jsFCellArrayProto_Method_concat_generic_07
#define jsFCellArrayProto_Method_concat_generic_16 jsFCellArrayProto_Method_concat_generic_08

static sii_bool
jsFCellArrayProto_Method_concat_generic_17(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_argument_v;
    sii_word current_argument;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* current argument : Stack(-1) */

    current_argument_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_argument_v));
    current_argument = jsFValue_GetUInt32(current_argument_v);

    current_argument_v = jsFValue_NumberUInt32ToValue(current_argument + 1, in_js);
    if (jsFValue_Failed(current_argument_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, current_argument_v);
    return jsFState_DoJumpRel(in_js, -8);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_concat[] = {
    jsFCellArrayProto_Method_concat_start,
    jsFCellArrayProto_Method_concat_00,
    jsFCellArrayProto_Method_concat_01,
    jsFCellArrayProto_Method_concat_02,
    jsFCellArrayProto_Method_concat_03,
    jsFCellArrayProto_Method_concat_04,
    jsFCellArrayProto_Method_concat_05,
    jsFCellArrayProto_Method_concat_06,
    jsFCellArrayProto_Method_concat_07,
    jsFCellArrayProto_Method_concat_generic_00,
    jsFCellArrayProto_Method_concat_generic_01,
    jsFCellArrayProto_Method_concat_generic_02,
    jsFCellArrayProto_Method_concat_generic_03,
    jsFCellArrayProto_Method_concat_generic_04,
    jsFCellArrayProto_Method_concat_generic_05,
    jsFCellArrayProto_Method_concat_generic_06,
    jsFCellArrayProto_Method_concat_generic_07,
    jsFCellArrayProto_Method_concat_generic_08,
    jsFCellArrayProto_Method_concat_generic_09,
    jsFCellArrayProto_Method_concat_generic_10,
    jsFCellArrayProto_Method_concat_generic_11,
    jsFCellArrayProto_Method_concat_generic_12,
    jsFCellArrayProto_Method_concat_generic_13,
    jsFCellArrayProto_Method_concat_generic_14,
    jsFCellArrayProto_Method_concat_generic_15,
    jsFCellArrayProto_Method_concat_generic_16,
    jsFCellArrayProto_Method_concat_generic_17,
};

/* -- Array.prototype.join() -- */

static sii_bool
jsFCellArrayProto_Method_join_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(8);
}

#define jsFCellArrayProto_Method_join_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_join_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_join_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* length : Stack(-1) */

    if (in_nargs == 0) {
        jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_default_separator_string));
    } else {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsUndefined(v)) {
            jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_default_separator_string));
        } else if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        } else {
            if (!jsFValue_IsString(v)) {
                v = jsFValue_PrimitiveToString(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
            jsFState_PushValue(in_js, v);
        }
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj;
    sii_word length;

    /* length    : Stack(-2) */
    /* separator : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    /* make substring array and push it to stack */
    obj = jsFState_NewCellArrayObject(in_js, length, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    /* push initial value of tostring index to stack */
    jsFState_PushNumberInteger(in_js, 0);
    /* push initial value of total chars of substring to stack */
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *substr_array;
    jsFCellObject *obj;
    jsFValue v, value, vv;
    sii_word length, i, total_chars;

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(v));
    i = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);
    obj = jsFValue_GetObject(*in_this);

    value = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
    for ( ; i < length; i++) {
        vv = jsFCellArrayObject_GetByIndexGeneric(obj, in_js, i);
        if (jsFValue_Failed(vv))
            return sii_false;
        if (jsFValue_IsVoid(vv) || jsFValue_IsUndefined(vv) || jsFValue_IsNull(vv)) {
            value = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
        } else {
            value = vv;
            if (jsFValue_IsObject(vv)) {
                break;
            } else {
                if (!jsFValue_IsString(vv)) {
                    value = jsFValue_PrimitiveToString(value, in_js);
                    if (jsFValue_Failed(value))
                        return sii_false;
                }
            }
        }
        SII_VERIFY(jsFCellArrayObject_PutByIndexGeneric(&substr_array->b, in_js, i, value));
        total_chars += sii_numeric_cast(sii_word, jsFCellString_Length(jsFValue_GetString(value)));
    }
    v = jsFValue_NumberUInt32ToValue(i, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    v = jsFValue_NumberUInt32ToValue(total_chars, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    if (i == length) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, value);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellArrayProto_Method_join_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *substr_array;
    jsFValue v, v_substring;
    sii_word length, i, total_chars;

    v_substring = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_substring));

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(v));
    i = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);

    SII_VERIFY(jsFCellArrayObject_PutByIndexGeneric(&substr_array->b, in_js, i, v_substring));
    total_chars += sii_numeric_cast(sii_word, jsFCellString_Length(jsFValue_GetString(v_substring)));
    v = jsFValue_NumberUInt32ToValue(total_chars, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    if (++i < length) {
        v = jsFValue_NumberUInt32ToValue(i, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, v);
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellArrayObject *substr_array;
    jsFCellString *string;
    sii_word length, i, total_chars, separator_chars;
    sii_wchar *separator;

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    if (length <= 0) {
        return jsFState_DoReturn(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string));
    }
    v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsString(v));
    separator = jsFCellString_GetBuffer(jsFValue_GetString(v));
    separator_chars = jsFCellString_Length(jsFValue_GetString(v));
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);

    total_chars += (length - 1) * separator_chars;
    string = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
    if (!string)
        return sii_false;
    v = jsFCellArrayObject_GetByIndexGeneric(&substr_array->b, in_js, 0); SII_ASSERT(jsFValue_IsString(v));
    SII_VERIFY(jsFCellString_AppendFCS(string, in_js, jsFValue_GetString(v)));
    for (i = 1; i < length; i++) {
        SII_VERIFY(jsFCellString_AppendSS(string, in_js, separator, separator_chars));
        v = jsFCellArrayObject_GetByIndexGeneric(&substr_array->b, in_js, i); SII_ASSERT(jsFValue_IsString(v));
        SII_VERIFY(jsFCellString_AppendFCS(string, in_js, jsFValue_GetString(v)));
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(string));
}

#define jsFCellArrayProto_Method_join_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_join_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_join_generic_02 jsFCellArrayProto_Method_common_generic_02

static sii_bool
jsFCellArrayProto_Method_join_generic_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* length : Stack(-1) */

    if (in_nargs == 0) {
        jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_default_separator_string));
    } else {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsUndefined(v)) {
            jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_default_separator_string));
        } else if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        } else {
            if (!jsFValue_IsString(v)) {
                v = jsFValue_PrimitiveToString(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
            jsFState_PushValue(in_js, v);
        }
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj;
    sii_word length;

    /* length    : Stack(-2) */
    /* separator : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    /* make substring array and push it to stack */
    obj = jsFState_NewCellArrayObject(in_js, length, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    /* push initial value of tostring index to stack */
    jsFState_PushNumberInteger(in_js, 0);
    /* push initial value of total chars of substring to stack */
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_generic_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *substr_array;
    jsFCellObject *obj;
    jsFValue v, value, vv, propname;
    sii_word length, i, total_chars;
    jsFCellGetterSetter *cgs;

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(v));
    i = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);
    obj = jsFValue_GetObject(*in_this);

    value = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
    for ( ; i < length; i++) {
        propname = jsFValue_NumberUInt32ToValue(i, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        vv = jsFCellObject_Get(obj, in_js, propname);
        if (jsFValue_Failed(vv))
            return sii_false;
        if (jsFValue_IsVoid(vv) || jsFValue_IsUndefined(vv) || jsFValue_IsNull(vv)) {
            value = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
        } else {
            value = vv;
            if (jsFValue_IsObject(vv) || jsFValue_IsGetterSetter(vv)) {
                break;
            } else {
                if (!jsFValue_IsString(vv)) {
                    value = jsFValue_PrimitiveToString(value, in_js);
                    if (jsFValue_Failed(value))
                        return sii_false;
                }
            }
        }
        SII_VERIFY(jsFCellArrayObject_PutByIndexGeneric(&substr_array->b, in_js, i, value));
        total_chars += sii_numeric_cast(sii_word, jsFCellString_Length(jsFValue_GetString(value)));
    }
    v = jsFValue_NumberUInt32ToValue(i, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    v = jsFValue_NumberUInt32ToValue(total_chars, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    if (i == length) {
        return jsFState_DoJumpRel(in_js, 3);
    }
    if (jsFValue_IsObject(value)) {
        jsFState_PushValue(in_js, value);
        return sii_true;
    } else {
        SII_ASSERT(jsFValue_IsGetterSetter(value));
        SII_ASSERT(0);
        cgs = jsFValue_GetGetterSetter(value);
        if (cgs->fGetter) {
            jsFState_PushObject(in_js, &cgs->fGetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        }
        jsFState_PushUndefined(in_js);
        return sii_true;
    }
}

static sii_bool
jsFCellArrayProto_Method_join_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js);

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    if (jsFValue_IsVoid(v) || jsFValue_IsUndefined(v) || jsFValue_IsNull(v)) {
        v = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
    } else if (!jsFValue_IsString(v)) {
        v = jsFValue_PrimitiveToString(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *substr_array;
    jsFValue v, v_substring;
    sii_word length, i, total_chars;

    v_substring = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_substring));

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(v));
    i = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);

    SII_VERIFY(jsFCellArrayObject_PutByIndexGeneric(&substr_array->b, in_js, i, v_substring));
    total_chars += sii_numeric_cast(sii_word, jsFCellString_Length(jsFValue_GetString(v_substring)));
    v = jsFValue_NumberUInt32ToValue(total_chars, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    if (++i < length) {
        v = jsFValue_NumberUInt32ToValue(i, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, v);
        return jsFState_DoJumpRel(in_js, -2);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_join_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellArrayObject *substr_array;
    jsFCellString *string;
    sii_word length, i, total_chars, separator_chars;
    sii_wchar *separator;

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    if (length <= 0) {
        return jsFState_DoReturn(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string));
    }
    v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsString(v));
    separator = jsFCellString_GetBuffer(jsFValue_GetString(v));
    separator_chars = jsFCellString_Length(jsFValue_GetString(v));
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);

    total_chars += (length - 1) * separator_chars;
    string = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
    if (!string)
        return sii_false;
    v = jsFCellArrayObject_GetByIndexGeneric(&substr_array->b, in_js, 0); SII_ASSERT(jsFValue_IsString(v));
    SII_VERIFY(jsFCellString_AppendFCS(string, in_js, jsFValue_GetString(v)));
    for (i = 1; i < length; i++) {
        SII_VERIFY(jsFCellString_AppendSS(string, in_js, separator, separator_chars));
        v = jsFCellArrayObject_GetByIndexGeneric(&substr_array->b, in_js, i); SII_ASSERT(jsFValue_IsString(v));
        SII_VERIFY(jsFCellString_AppendFCS(string, in_js, jsFValue_GetString(v)));
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(string));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_join[] = {
    jsFCellArrayProto_Method_join_start,
    jsFCellArrayProto_Method_join_00,
    jsFCellArrayProto_Method_join_01,
    jsFCellArrayProto_Method_join_02,
    jsFCellArrayProto_Method_join_03,
    jsFCellArrayProto_Method_join_04,
    jsFCellArrayProto_Method_join_05,
    jsFCellArrayProto_Method_join_06,
    jsFCellArrayProto_Method_join_generic_00,
    jsFCellArrayProto_Method_join_generic_01,
    jsFCellArrayProto_Method_join_generic_02,
    jsFCellArrayProto_Method_join_generic_03,
    jsFCellArrayProto_Method_join_generic_04,
    jsFCellArrayProto_Method_join_generic_05,
    jsFCellArrayProto_Method_join_generic_06,
    jsFCellArrayProto_Method_join_generic_07,
    jsFCellArrayProto_Method_join_generic_08,
};

/* -- Array.prototype.toString() -- */

#define jsFCellArrayProto_Method_toString_01 jsFCellArrayProto_Method_common_01
#define jsFCellArrayProto_Method_toString_02 jsFCellArrayProto_Method_join_02
#define jsFCellArrayProto_Method_toString_03 jsFCellArrayProto_Method_join_03
#define jsFCellArrayProto_Method_toString_04 jsFCellArrayProto_Method_join_04
#define jsFCellArrayProto_Method_toString_05 jsFCellArrayProto_Method_join_05

static sii_bool
jsFCellArrayProto_Method_toString_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *this_array;
    jsFCellObject *error;

    if (!jsFValue_BelongsToArrayClass(*in_this)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Array));
        if (!error) {
            return sii_false;
        }
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

    /* check and set doing tostring flag */
    this_array = jsFValue_GetArrayObject(*in_this);
    if (this_array->fFlag & jsFCellArrayObject_FLAG_DOING_TOSTRING) {
        /* The spec says nothing about the case of circular reference. */
        /* Implementation below follows other implementations */
        return jsFState_DoReturn(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string));
    }
    this_array->fFlag |= jsFCellArrayObject_FLAG_DOING_TOSTRING;

    if (in_nargs > 0) {
        jsFState_SetArgument(in_js, 0, jsFValue_ValueOfUndefined());
    }
    return jsFCellArrayProto_Method_common_00(in_js, in_this, in_nargs);
}


static sii_bool
jsFCellArrayProto_Method_toString_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *this_array;

    /* reset doing tostring flag */
    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));
    this_array = jsFValue_GetArrayObject(*in_this);
    this_array->fFlag &= ~jsFCellArrayObject_FLAG_DOING_TOSTRING;

    return jsFCellArrayProto_Method_join_06(in_js, in_this, in_nargs);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_toString[] = {
    jsFCellArrayProto_Method_toString_00,
    jsFCellArrayProto_Method_toString_01,
    jsFCellArrayProto_Method_toString_02,
    jsFCellArrayProto_Method_toString_03,
    jsFCellArrayProto_Method_toString_04,
    jsFCellArrayProto_Method_toString_05,
    jsFCellArrayProto_Method_toString_06,
};

/* -- Array.prototype.toLocaleString() -- */

#define jsFCellArrayProto_Method_toLocaleString_00 jsFCellArrayProto_Method_toString_00
#define jsFCellArrayProto_Method_toLocaleString_01 jsFCellArrayProto_Method_common_01
#define jsFCellArrayProto_Method_toLocaleString_02 jsFCellArrayProto_Method_toString_02
#define jsFCellArrayProto_Method_toLocaleString_03 jsFCellArrayProto_Method_toString_03

static sii_bool
jsFCellArrayProto_Method_toLocaleString_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *substr_array;
    jsFCellObject *obj, *error;
    jsFValue v, value, vv, callback_v;
    sii_word length, i, total_chars;

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(v));
    i = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);
    obj = jsFValue_GetObject(*in_this);

    vv = jsFValue_ValueOfVoid();
    SII_ASSERT(i <= length);
    for ( ; i < length; i++) {
        vv = jsFCellArrayObject_GetByIndexGeneric(obj, in_js, i);
        if (jsFValue_IsVoid(vv) || jsFValue_IsUndefined(vv) || jsFValue_IsNull(vv)) {
            value = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
        } else {
            value = vv;
            if (!jsFValue_IsObject(vv)) {
                vv = jsFValue_ToObject(vv, in_js);
                if (jsFValue_Failed(vv))
                    return sii_false;
            }
            break;
        }
        SII_VERIFY(jsFCellArrayObject_PutByIndexGeneric(&substr_array->b, in_js, i, value));
        total_chars += sii_numeric_cast(sii_word, jsFCellString_Length(jsFValue_GetString(value)));
    }
    v = jsFValue_NumberUInt32ToValue(i, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    v = jsFValue_NumberUInt32ToValue(total_chars, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    if (i == length) {
        return jsFState_DoJumpRel(in_js, 3);
    }
    /* vv must be initialized. */
    SII_ASSERT(jsFValue_IsObject(vv));
    callback_v = jsFCellObject_Get(jsFValue_GetObject(vv), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toLocaleString));
    if (jsFValue_Failed(vv))
        return sii_false;
    if (jsFValue_IsObject(callback_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(callback_v))) {
        jsFState_PushValue(in_js, callback_v);
        jsFState_PushValue(in_js, vv);
        return jsFState_DoCall(in_js, 0);
    } else {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Array));
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
}

static sii_bool
jsFCellArrayProto_Method_toLocaleString_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_substring;

    v_substring = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsString(v_substring)) {
        return sii_true;
    } else if (jsFValue_IsObject(v_substring)) {
        jsFState_StackDrop(in_js);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v_substring);
        return jsFState_DoCall(in_js, 0);
    } else {
        v_substring = jsFValue_PrimitiveToString(v_substring, in_js);
        if (jsFValue_Failed(v_substring))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, v_substring);
        return sii_true;
    }
}

static sii_bool
jsFCellArrayProto_Method_toLocaleString_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellArrayObject *substr_array;
    jsFValue v, v_substring;
    sii_word length, i, total_chars;

    v_substring = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_substring));

    /* length                   : Stack(-5) */
    /* separator                : Stack(-4) */
    /* substring array          : Stack(-3) */
    /* tostring index           : Stack(-2) */
    /* total chars of substring : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(v));
    substr_array = jsFValue_GetArrayObject(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(v));
    i = jsFValue_GetUInt32(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(v));
    total_chars = jsFValue_GetUInt32(v);

    SII_VERIFY(jsFCellArrayObject_PutByIndexGeneric(&substr_array->b, in_js, i, v_substring));
    total_chars += sii_numeric_cast(sii_word, jsFCellString_Length(jsFValue_GetString(v_substring)));
    v = jsFValue_NumberUInt32ToValue(total_chars, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    if (++i < length) {
        v = jsFValue_NumberUInt32ToValue(i, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_StackSetAt(in_js, -2, v);
        return jsFState_DoJumpRel(in_js, -2);
    }
    return sii_true;
}

#define jsFCellArrayProto_Method_toLocaleString_07 jsFCellArrayProto_Method_toString_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_toLocaleString[] = {
    jsFCellArrayProto_Method_toLocaleString_00,
    jsFCellArrayProto_Method_toLocaleString_01,
    jsFCellArrayProto_Method_toLocaleString_02,
    jsFCellArrayProto_Method_toLocaleString_03,
    jsFCellArrayProto_Method_toLocaleString_04,
    jsFCellArrayProto_Method_toLocaleString_05,
    jsFCellArrayProto_Method_toLocaleString_06,
    jsFCellArrayProto_Method_toLocaleString_07,
};

/* -- Array.prototype.pop() -- */

static sii_bool
jsFCellArrayProto_Method_pop_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(6);
}

#define jsFCellArrayProto_Method_pop_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_pop_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_pop_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, vv;
    sii_word length;

    /* length : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    if (length == 0) {
        if (!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, jsFValue_ValueOfNumberInteger(0))) {
            return sii_false;
        }
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    } else {
        vv = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, length - 1);
        if (jsFValue_Failed(vv))
            return sii_false;
        if (jsFValue_IsVoid(vv))
            jsFState_PushUndefined(in_js);
        else
            jsFState_PushValue(in_js, vv);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_pop_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, propname;
    sii_word length;
    sii_bool delres;

    /* length    : Stack(-2) */
    /* poped val : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    propname = jsFValue_NumberUInt32ToValue(length - 1, in_js);
    if (jsFValue_Failed(propname))
        return sii_false;
    if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
        return sii_false;
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_pop_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_word length;

    /* length    : Stack(-2) */
    /* poped val : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    v = jsFValue_NumberUInt32ToValue(length - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, v)) {
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

#define jsFCellArrayProto_Method_pop_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_pop_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_pop_generic_02 jsFCellArrayProto_Method_common_generic_02

static sii_bool
jsFCellArrayProto_Method_pop_generic_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_word length;

    /* length : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    if (length == 0) {
        jsFState_PushUndefined(in_js);
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 3);
    }

    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, length - 1))
        return sii_false;

    return sii_true;
}

#define jsFCellArrayProto_Method_pop_generic_04 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_pop_generic_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, propname;
    sii_word length;
    sii_bool delres;

    /* length    : Stack(-2) */
    /* poped val : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsVoid(v))
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfUndefined());

    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(v));
    length = jsFValue_GetUInt32(v);

    propname = jsFValue_NumberUInt32ToValue(length - 1, in_js);
    if (jsFValue_Failed(propname))
        return sii_false;
    if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
        return sii_false;
    }

    jsFState_PushValue(in_js, propname);
    return sii_true;
}

#define jsFCellArrayProto_Method_pop_generic_06 jsFCellArrayProto_Method_putlength_generic_00

static sii_bool
jsFCellArrayProto_Method_pop_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length    : Stack(-2) */
    /* poped val : Stack(-1) */

    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_pop[] = {
    jsFCellArrayProto_Method_pop_start,
    jsFCellArrayProto_Method_pop_00,
    jsFCellArrayProto_Method_pop_01,
    jsFCellArrayProto_Method_pop_02,
    jsFCellArrayProto_Method_pop_03,
    jsFCellArrayProto_Method_pop_04,
    jsFCellArrayProto_Method_pop_generic_00,
    jsFCellArrayProto_Method_pop_generic_01,
    jsFCellArrayProto_Method_pop_generic_02,
    jsFCellArrayProto_Method_pop_generic_03,
    jsFCellArrayProto_Method_pop_generic_04,
    jsFCellArrayProto_Method_pop_generic_05,
    jsFCellArrayProto_Method_pop_generic_06,
    jsFCellArrayProto_Method_pop_generic_07,
};

/* -- Array.prototype.push() -- */

#define jsFCellArrayProto_Method_push_start jsFCellArrayProto_Method_pop_start
#define jsFCellArrayProto_Method_push_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_push_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_push_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length       : Stack(-1) */

    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_push_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, arg_v;
    sii_word length, current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    SII_ASSERT(current <= sii_numeric_cast(sii_word, in_nargs));
    if (current < sii_numeric_cast(sii_word, in_nargs)) {
        arg_v = jsFState_GetArgument(in_js, sii_numeric_cast(sii_int, current));
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, length + current, arg_v)) {
            return sii_false;
        }
        current++;
    }
    if (current < sii_numeric_cast(sii_word, in_nargs)) {
        current_v = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, current_v);
        return jsFState_DoJumpRel(in_js, 0);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_push_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, v;
    sii_word length;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    v = jsFValue_NumberUInt32ToValue(length + sii_numeric_cast(sii_word, in_nargs), in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, v)) {
        return sii_false;
    }
    return jsFState_DoReturn(in_js, v);
}

#define jsFCellArrayProto_Method_push_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_push_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_push_generic_02 jsFCellArrayProto_Method_common_generic_02

static sii_bool
jsFCellArrayProto_Method_push_generic_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length       : Stack(-1) */

    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_push_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, idx_v;
    sii_word current, length;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    SII_ASSERT(current <= sii_numeric_cast(sii_word, in_nargs));
    if (current < sii_numeric_cast(sii_word, in_nargs)) {
        idx_v = jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, length) + sii_numeric_cast(sii_double, current), in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;
        jsFState_PushValue(in_js, idx_v);
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, sii_numeric_cast(sii_int, current)));
        current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -3, current_v);
        return sii_true;
    }
    return jsFState_DoJumpRel(in_js, 3);
}

#define jsFCellArrayProto_Method_push_generic_05 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_push_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    return jsFState_DoJumpRel(in_js, -2);
}

static sii_bool
jsFCellArrayProto_Method_push_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, v;
    sii_word length;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    v = jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, length) + sii_numeric_cast(sii_double, in_nargs), in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);
    return sii_true;
}

#define jsFCellArrayProto_Method_push_generic_08 jsFCellArrayProto_Method_putlength_generic_00

static sii_bool
jsFCellArrayProto_Method_push_generic_09(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, v;
    sii_word length;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    v = jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, length) + sii_numeric_cast(sii_double, in_nargs), in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_push[] = {
    jsFCellArrayProto_Method_push_start,
    jsFCellArrayProto_Method_push_00,
    jsFCellArrayProto_Method_push_01,
    jsFCellArrayProto_Method_push_02,
    jsFCellArrayProto_Method_push_03,
    jsFCellArrayProto_Method_push_04,
    jsFCellArrayProto_Method_push_generic_00,
    jsFCellArrayProto_Method_push_generic_01,
    jsFCellArrayProto_Method_push_generic_02,
    jsFCellArrayProto_Method_push_generic_03,
    jsFCellArrayProto_Method_push_generic_04,
    jsFCellArrayProto_Method_push_generic_05,
    jsFCellArrayProto_Method_push_generic_06,
    jsFCellArrayProto_Method_push_generic_07,
    jsFCellArrayProto_Method_push_generic_08,
    jsFCellArrayProto_Method_push_generic_09,
};

/* -- Array.prototype.reverse() -- */

#define jsFCellArrayProto_Method_reverse_start jsFCellArrayProto_Method_join_start
#define jsFCellArrayProto_Method_reverse_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_reverse_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_reverse_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length       : Stack(-1) */
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_reverse_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, v;
    sii_word length, current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (current == (length / 2)) {
        return jsFState_DoReturn(in_js, *in_this);
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_reverse_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, v;
    sii_word length, current, opponent;

    /* length        : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    opponent = length - current - 1;
    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, opponent);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_reverse_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, opponent_value_v, propname;
    sii_word current;
    sii_bool delres;

    /* length         : Stack(-4) */
    /* current index  : Stack(-3) */
    /* current value  : Stack(-2) */
    /* opponent value : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    current_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    opponent_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(opponent_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current, opponent_value_v)) {
            return sii_false;
        }
    }

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_reverse_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, current_value_v, propname;
    sii_word length, current, opponent;
    sii_bool delres;

    /* length         : Stack(-4) */
    /* current index  : Stack(-3) */
    /* current value  : Stack(-2) */
    /* opponent value : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    current_value_v = jsFState_StackGetAt(in_js, -2);

    opponent = length - current - 1;
    if (jsFValue_IsVoid(current_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(opponent, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, opponent, current_value_v)) {
            return sii_false;
        }
    }

    current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -3, current_v);
    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -3);
}

#define jsFCellArrayProto_Method_reverse_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_reverse_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_reverse_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_reverse_generic_03 jsFCellArrayProto_Method_reverse_02

static sii_bool
jsFCellArrayProto_Method_reverse_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v;
    sii_word length, current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (current == (length / 2)) {
        return jsFState_DoReturn(in_js, *in_this);
    }

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushValue(in_js, current_v);
    return sii_true;
}

#define jsFCellArrayProto_Method_reverse_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_reverse_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v;
    sii_word length, current, opponent;

    /* length        : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    opponent = length - current - 1;
    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, opponent))
        return sii_false;
    return sii_true;
}

#define jsFCellArrayProto_Method_reverse_generic_07 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_reverse_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, opponent_value_v, propname;
    sii_word current;
    sii_bool delres;

    /* length         : Stack(-4) */
    /* current index  : Stack(-3) */
    /* current value  : Stack(-2) */
    /* opponent value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    opponent_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(opponent_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
        jsFState_PushUndefined(in_js);        /* dummy */
        return jsFState_DoJumpRel(in_js, 2);
    } else {
        jsFState_PushValue(in_js, current_v);
        jsFState_PushValue(in_js, opponent_value_v);
        return sii_true;
    }
}

#define jsFCellArrayProto_Method_reverse_generic_09 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_reverse_generic_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, current_value_v, propname;
    sii_word length, current, opponent;
    sii_bool delres;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length         : Stack(-4) */
    /* current index  : Stack(-3) */
    /* current value  : Stack(-2) */
    /* opponent value : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    current_value_v = jsFState_StackGetAt(in_js, -2);

    opponent = length - current - 1;
    if (jsFValue_IsVoid(current_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(opponent, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
        jsFState_PushUndefined(in_js);        /* dummy */
        return jsFState_DoJumpRel(in_js, 2);
    } else {
        if (!jsFState_TryPushUInt32(in_js, opponent))
            return sii_false;
        jsFState_PushValue(in_js, current_value_v);
        return sii_true;
    }
}

#define jsFCellArrayProto_Method_reverse_generic_11 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_reverse_generic_12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v;
    sii_word current;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length         : Stack(-4) */
    /* current index  : Stack(-3) */
    /* current value  : Stack(-2) */
    /* opponent value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -3, current_v);
    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -8);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_reverse[] = {
    jsFCellArrayProto_Method_reverse_start,
    jsFCellArrayProto_Method_reverse_00,
    jsFCellArrayProto_Method_reverse_01,
    jsFCellArrayProto_Method_reverse_02,
    jsFCellArrayProto_Method_reverse_03,
    jsFCellArrayProto_Method_reverse_04,
    jsFCellArrayProto_Method_reverse_05,
    jsFCellArrayProto_Method_reverse_06,
    jsFCellArrayProto_Method_reverse_generic_00,
    jsFCellArrayProto_Method_reverse_generic_01,
    jsFCellArrayProto_Method_reverse_generic_02,
    jsFCellArrayProto_Method_reverse_generic_03,
    jsFCellArrayProto_Method_reverse_generic_04,
    jsFCellArrayProto_Method_reverse_generic_05,
    jsFCellArrayProto_Method_reverse_generic_06,
    jsFCellArrayProto_Method_reverse_generic_07,
    jsFCellArrayProto_Method_reverse_generic_08,
    jsFCellArrayProto_Method_reverse_generic_09,
    jsFCellArrayProto_Method_reverse_generic_10,
    jsFCellArrayProto_Method_reverse_generic_11,
    jsFCellArrayProto_Method_reverse_generic_12,
};

/* -- Array.prototype.shift() -- */

static sii_bool
jsFCellArrayProto_Method_shift_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(7);
}

#define jsFCellArrayProto_Method_shift_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_shift_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_shift_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, v;
    sii_word length;

    /* length       : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (length == 0) {
        if (!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, jsFValue_ValueOfNumberInteger(0))) {
            return sii_false;
        }
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, 0);
    if (jsFValue_Failed(v))
        return sii_false;
    if (jsFValue_IsVoid(v))
        jsFState_PushUndefined(in_js);
    else
        jsFState_PushValue(in_js, v);

    jsFState_PushNumberInteger(in_js, 1);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_shift_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, v, propname;
    sii_word length, current;
    sii_bool delres;

    /* length        : Stack(-3) */
    /* head value    : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (current == length) {
        propname = jsFValue_NumberUInt32ToValue(length - 1, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
        return jsFState_DoJumpRel(in_js, 2);
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_shift_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, current_value_v, propname;
    sii_word current;
    sii_bool delres;

    /* length        : Stack(-4) */
    /* head value    : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    current_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(current_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(current - 1, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current - 1, current_value_v)) {
            return sii_false;
        }
    }

    current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, current_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_shift_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, v;
    sii_word length;

    /* length        : Stack(-3) */
    /* head value    : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    v = jsFValue_NumberUInt32ToValue(length - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, v)) {
        return sii_false;
    }

    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -2));
}

#define jsFCellArrayProto_Method_shift_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_shift_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_shift_generic_02 jsFCellArrayProto_Method_common_generic_02

static sii_bool
jsFCellArrayProto_Method_shift_generic_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v;
    sii_word length;

    /* length       : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (length == 0) {
        jsFState_PushUndefined(in_js);
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 8);
    }

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

#define jsFCellArrayProto_Method_shift_generic_04 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_shift_generic_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* length        : Stack(-3) */
    /* head value    : Stack(-2) */

    v = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsVoid(v))
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfUndefined());

    jsFState_PushNumberInteger(in_js, 1);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_shift_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, length_v, propname;
    sii_word length, current;
    sii_bool delres;

    /* length        : Stack(-3) */
    /* head value    : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (current == length) {
        propname = jsFValue_NumberUInt32ToValue(length - 1, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }

        jsFState_StackDrop(in_js);

        if (!jsFState_TryPushUInt32(in_js, length - 1))
            return sii_false;
        return jsFState_DoJumpRel(in_js, 5);
    }

    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, current))
        return sii_false;

    return sii_true;
}

#define jsFCellArrayProto_Method_shift_generic_07 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_shift_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, current_value_v, propname;
    sii_word current;
    sii_bool delres;

    /* length        : Stack(-4) */
    /* head value    : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    current_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(current_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(current - 1, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
        jsFState_PushUndefined(in_js);        /* dummy */
        return jsFState_DoJumpRel(in_js, 2);
    }

    if (!jsFState_TryPushUInt32(in_js, current - 1))
        return sii_false;
    jsFState_PushValue(in_js, current_value_v);

    return sii_true;
}

#define jsFCellArrayProto_Method_shift_generic_09 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_shift_generic_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v;
    sii_word current;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length        : Stack(-4) */
    /* head value    : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, current_v);
    jsFState_StackDrop(in_js);

    return jsFState_DoJumpRel(in_js, -4);
}

#define jsFCellArrayProto_Method_shift_generic_11 jsFCellArrayProto_Method_putlength_generic_00

static sii_bool
jsFCellArrayProto_Method_shift_generic_12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length        : Stack(-2) */
    /* head value    : Stack(-1) */

    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_shift[] = {
    jsFCellArrayProto_Method_shift_start,
    jsFCellArrayProto_Method_shift_00,
    jsFCellArrayProto_Method_shift_01,
    jsFCellArrayProto_Method_shift_02,
    jsFCellArrayProto_Method_shift_03,
    jsFCellArrayProto_Method_shift_04,
    jsFCellArrayProto_Method_shift_05,
    jsFCellArrayProto_Method_shift_generic_00,
    jsFCellArrayProto_Method_shift_generic_01,
    jsFCellArrayProto_Method_shift_generic_02,
    jsFCellArrayProto_Method_shift_generic_03,
    jsFCellArrayProto_Method_shift_generic_04,
    jsFCellArrayProto_Method_shift_generic_05,
    jsFCellArrayProto_Method_shift_generic_06,
    jsFCellArrayProto_Method_shift_generic_07,
    jsFCellArrayProto_Method_shift_generic_08,
    jsFCellArrayProto_Method_shift_generic_09,
    jsFCellArrayProto_Method_shift_generic_10,
    jsFCellArrayProto_Method_shift_generic_11,
    jsFCellArrayProto_Method_shift_generic_12,
};

/* -- Array.prototype.unshift() -- */

#define jsFCellArrayProto_Method_unshift_start jsFCellArrayProto_Method_join_start
#define jsFCellArrayProto_Method_unshift_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_unshift_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_unshift_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v;
    sii_word length;

    /* length        : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (!jsFState_TryPushUInt32(in_js, length))
        return sii_false;
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_unshift_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, v;
    sii_word current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (current == 0 || in_nargs == 0) {
        return jsFState_DoJumpRel(in_js, 2);
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current - 1);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_unshift_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, current_value_v, propname;
    sii_word current;
    sii_bool delres;

    /* length        : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    current_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(current_value_v)) {
        propname = jsFValue_NumberUInt32ToValue(current - 1 + sii_numeric_cast(sii_word, in_nargs), in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current - 1 + sii_numeric_cast(sii_word, in_nargs), current_value_v)) {
            return sii_false;
        }
    }

    current_v = jsFValue_NumberUInt32ToValue(current - 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, current_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_unshift_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, arg_v;
    sii_word current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    SII_ASSERT(in_nargs == 0 || current <= sii_numeric_cast(sii_word, in_nargs));
    if (current < sii_numeric_cast(sii_word, in_nargs)) {
        arg_v = jsFState_GetArgument(in_js, sii_numeric_cast(sii_int, current));
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current, arg_v)) {
            return sii_false;
        }
        current++;
    }
    if (current < sii_numeric_cast(sii_word, in_nargs)) {
        current_v = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, current_v);
        return jsFState_DoJumpRel(in_js, 0);
    }
    return sii_true;
}

#define jsFCellArrayProto_Method_unshift_06 jsFCellArrayProto_Method_push_04

#define jsFCellArrayProto_Method_unshift_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_unshift_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_unshift_generic_02 jsFCellArrayProto_Method_common_generic_02

static sii_bool
jsFCellArrayProto_Method_unshift_generic_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v;
    sii_word length;

    /* length        : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (!jsFState_TryPushUInt32(in_js, length))
        return sii_false;
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_unshift_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v;
    sii_word current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (current == 0 || in_nargs == 0) {
        return jsFState_DoJumpRel(in_js, 5);
    }

    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, current - 1))
        return sii_false;

    return sii_true;
}

#define jsFCellArrayProto_Method_unshift_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_unshift_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, current_value_v, idx_v;
    sii_word current;
    sii_bool delres;

    /* length        : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    current_value_v = jsFState_StackGetAt(in_js, -1);

    idx_v = jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, current) - 1 + sii_numeric_cast(sii_double, in_nargs), in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    if (jsFValue_IsVoid(current_value_v)) {
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, idx_v, &delres)) {
            return sii_false;
        }
        jsFState_PushUndefined(in_js);        /* dummy */
        return jsFState_DoJumpRel(in_js, 2);
    }

    jsFState_PushValue(in_js, idx_v);
    jsFState_PushValue(in_js, current_value_v);
    return sii_true;
}

#define jsFCellArrayProto_Method_unshift_generic_07 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_unshift_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v;
    sii_word current;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length        : Stack(-3) */
    /* current index : Stack(-2) */
    /* current value : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    current_v = jsFValue_NumberUInt32ToValue(current - 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, current_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -4);
}

static sii_bool
jsFCellArrayProto_Method_unshift_generic_09(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v;
    sii_word current;

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    SII_ASSERT(in_nargs == 0 || current <= sii_numeric_cast(sii_word, in_nargs));
    if (current < sii_numeric_cast(sii_word, in_nargs)) {
        if (!jsFState_TryPushUInt32(in_js, current))
            return sii_false;
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, sii_numeric_cast(sii_int, current)));
        current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -3, current_v);
        return sii_true;
    }
    return jsFState_DoJumpRel(in_js, 3);
}

#define jsFCellArrayProto_Method_unshift_generic_10 jsFCellArrayProto_Method_push_generic_05
#define jsFCellArrayProto_Method_unshift_generic_11 jsFCellArrayProto_Method_push_generic_06
#define jsFCellArrayProto_Method_unshift_generic_12 jsFCellArrayProto_Method_push_generic_07
#define jsFCellArrayProto_Method_unshift_generic_13 jsFCellArrayProto_Method_push_generic_08
#define jsFCellArrayProto_Method_unshift_generic_14 jsFCellArrayProto_Method_push_generic_09

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_unshift[] = {
    jsFCellArrayProto_Method_unshift_start,
    jsFCellArrayProto_Method_unshift_00,
    jsFCellArrayProto_Method_unshift_01,
    jsFCellArrayProto_Method_unshift_02,
    jsFCellArrayProto_Method_unshift_03,
    jsFCellArrayProto_Method_unshift_04,
    jsFCellArrayProto_Method_unshift_05,
    jsFCellArrayProto_Method_unshift_06,
    jsFCellArrayProto_Method_unshift_generic_00,
    jsFCellArrayProto_Method_unshift_generic_01,
    jsFCellArrayProto_Method_unshift_generic_02,
    jsFCellArrayProto_Method_unshift_generic_03,
    jsFCellArrayProto_Method_unshift_generic_04,
    jsFCellArrayProto_Method_unshift_generic_05,
    jsFCellArrayProto_Method_unshift_generic_06,
    jsFCellArrayProto_Method_unshift_generic_07,
    jsFCellArrayProto_Method_unshift_generic_08,
    jsFCellArrayProto_Method_unshift_generic_09,
    jsFCellArrayProto_Method_unshift_generic_10,
    jsFCellArrayProto_Method_unshift_generic_11,
    jsFCellArrayProto_Method_unshift_generic_12,
    jsFCellArrayProto_Method_unshift_generic_13,
    jsFCellArrayProto_Method_unshift_generic_14,
};

/* -- Array.prototype.slice() -- */

static sii_bool
jsFCellArrayProto_Method_slice_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(10);
}

#define jsFCellArrayProto_Method_slice_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_slice_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    obj = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    jsFState_PushNumberInteger(in_js, 0);

    if (!jsFCellArrayObject_GetLength(jsFValue_GetObject(*in_this), in_js, &v)) {
        return sii_false;
    }
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    SII_ASSERT(jsFValue_IsArrayLength(v));
    jsFState_PushValue(in_js, v);
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_slice_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, int_v;

    /* new array        : Stack(-3) */
    /* new array length : Stack(-2) */
    /* length           : Stack(-1) */

    if (in_nargs == 0) {
        jsFState_PushNumberInteger(in_js, 0);
    } else {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_PrimitiveToArrayArgument(v, in_js, &int_v)) {
            return sii_false;
        }
        jsFState_PushValue(in_js, int_v);
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_slice_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, int_v;

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_PrimitiveToArrayArgument(v, in_js, &int_v)) {
        return sii_false;
    }
    jsFState_StackSetAt(in_js, -1, int_v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_slice_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, start_v, v, int_v;
    sii_word length, start_uint32;
    sii_double start;

    /* new array        : Stack(-4) */
    /* new array length : Stack(-3) */
    /* length           : Stack(-2) */
    /* start            : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    start_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(start_v));

    if (jsFValue_IsNumberInteger(start_v)) {
        start = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(start_v));
    } else if (jsFValue_IsNumberDouble(start_v)) {
        start = sii_numeric_cast(sii_double, jsFValue_GetNumberDouble(start_v));
    } else {
        SII_ASSERT(sii_false);
        start = 0;  /* Dummy assignment to avoid a compiler warning. */
    }

    if (start < 0) {
        start *= -1;
        if (sii_numeric_cast(sii_double, length) > start) {
            start_uint32 = length - sii_numeric_cast(sii_word, start);
        } else {
            start_uint32 = 0;
        }
    } else {
        if (start > sii_numeric_cast(sii_double, length)) {
            start_uint32 = length;
        } else {
            start_uint32 = sii_numeric_cast(sii_word, start);
        }
    }
    v = jsFValue_NumberUInt32ToValue(start_uint32, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);

    if (in_nargs < 2 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 1))) {
        jsFState_PushUndefined(in_js);
        return sii_true;
    } else {
        v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_PrimitiveToArrayArgument(v, in_js, &int_v)) {
            return sii_false;
        }
        jsFState_PushValue(in_js, int_v);
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_slice_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, int_v, length_v;

    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* length           : Stack(-3) */
    /* start            : Stack(-2) */
    /* end              : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (jsFValue_IsUndefined(v)) {
        jsFState_StackSetAt(in_js, -1, length_v);
        return sii_true;
    }
    if (!jsFValue_PrimitiveToArrayArgument(v, in_js, &int_v)) {
        return sii_false;
    }
    jsFState_StackSetAt(in_js, -1, int_v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_slice_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, end_v, v;
    sii_word length, end_uint32;
    sii_double end;

    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* length           : Stack(-3) */
    /* start            : Stack(-2) */
    /* end              : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    end_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(end_v));

    if (jsFValue_IsNumberInteger(end_v)) {
        end = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(end_v));
    } else if (jsFValue_IsNumberDouble(end_v)) {
        end = sii_numeric_cast(sii_double, jsFValue_GetNumberDouble(end_v));
    } else {
        SII_ASSERT(sii_false);
        end = 0;  /* Dummy assignment to avoid a compiler warning. */
    }

    if (end < 0) {
        end *= -1;
        if (sii_numeric_cast(sii_double, length) > end) {
            end_uint32 = length - sii_numeric_cast(sii_word, end);
        } else {
            end_uint32 = 0;
        }
    } else {
        if (end > sii_numeric_cast(sii_double, length)) {
            end_uint32 = length;
        } else {
            end_uint32 = sii_numeric_cast(sii_word, end);
        }
    }
    v = jsFValue_NumberUInt32ToValue(end_uint32, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_slice_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, end_v, v;
    sii_word idx, end;

    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* length           : Stack(-3) */
    /* index            : Stack(-2) */
    /* end              : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(idx_v)); /* idx is index but it may be SII_WORD_MAX-1 */
    idx = jsFValue_GetUInt32(idx_v);
    end_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(end_v)); /* end is index but it may be SII_WORD_MAX-1 */
    end = jsFValue_GetUInt32(end_v);

    if (idx >= end) {
        return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -5));
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, sii_numeric_cast(sii_word, idx));
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_slice_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, idx_v, value_v;
    sii_word array_length, idx;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* index            : Stack(-3) */
    /* end              : Stack(-2) */
    /* value            : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -6);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    idx_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(idx_v)); /* idx is index but it may be SII_WORD_MAX-1 */
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    if (!jsFValue_IsVoid(value_v)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, value_v)) {
            return sii_false;
        }
    }

    array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
    if (jsFValue_Failed(array_length_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -5, array_length_v);
    idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -3, idx_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_slice_generic_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellGetterSetter *cgs;
    jsFCellObject *obj;

    obj = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    jsFState_PushNumberInteger(in_js, 0);

    v = jsFCellObject_GetKGeneric(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));

    if (jsFValue_IsGetterSetter(v)) {
        cgs = jsFValue_GetGetterSetter(v);
        if (cgs->fGetter) {
            jsFState_PushObject(in_js, &cgs->fGetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            return sii_false;
        }
    } else if (jsFValue_IsVoid(v)) {
        /* consider as if it has length that is 0 */
        jsFState_PushValue(in_js, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 3);
    } else if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(in_js, v);
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

#define jsFCellArrayProto_Method_slice_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_slice_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_slice_generic_03 jsFCellArrayProto_Method_slice_02
#define jsFCellArrayProto_Method_slice_generic_04 jsFCellArrayProto_Method_slice_03
#define jsFCellArrayProto_Method_slice_generic_05 jsFCellArrayProto_Method_slice_04
#define jsFCellArrayProto_Method_slice_generic_06 jsFCellArrayProto_Method_slice_05
#define jsFCellArrayProto_Method_slice_generic_07 jsFCellArrayProto_Method_slice_06

static sii_bool
jsFCellArrayProto_Method_slice_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, end_v;
    sii_word idx, end;

    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* length           : Stack(-3) */
    /* index            : Stack(-2) */
    /* end              : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(idx_v)); /* idx is index but it may be SII_WORD_MAX-1 */
    idx = jsFValue_GetUInt32(idx_v);
    end_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(end_v)); /* end is index but it may be SII_WORD_MAX-1 */
    end = jsFValue_GetUInt32(end_v);

    if (idx >= end) {
        return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -5));
    }

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushValue(in_js, idx_v);
    return sii_true;
}

#define jsFCellArrayProto_Method_slice_generic_09 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_slice_generic_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, idx_v, value_v;
    sii_word array_length, idx;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* index            : Stack(-3) */
    /* end              : Stack(-2) */
    /* value            : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -6);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    idx_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(idx_v)); /* idx is index but it may be SII_WORD_MAX-1 */
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    if (!jsFValue_IsVoid(value_v)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, value_v)) {
            return sii_false;
        }
    }

    array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
    if (jsFValue_Failed(array_length_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -5, array_length_v);
    idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -3, idx_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -2);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_slice[] = {
    jsFCellArrayProto_Method_slice_start,
    jsFCellArrayProto_Method_slice_00,
    jsFCellArrayProto_Method_slice_01,
    jsFCellArrayProto_Method_slice_02,
    jsFCellArrayProto_Method_slice_03,
    jsFCellArrayProto_Method_slice_04,
    jsFCellArrayProto_Method_slice_05,
    jsFCellArrayProto_Method_slice_06,
    jsFCellArrayProto_Method_slice_07,
    jsFCellArrayProto_Method_slice_08,
    jsFCellArrayProto_Method_slice_generic_00,
    jsFCellArrayProto_Method_slice_generic_01,
    jsFCellArrayProto_Method_slice_generic_02,
    jsFCellArrayProto_Method_slice_generic_03,
    jsFCellArrayProto_Method_slice_generic_04,
    jsFCellArrayProto_Method_slice_generic_05,
    jsFCellArrayProto_Method_slice_generic_06,
    jsFCellArrayProto_Method_slice_generic_07,
    jsFCellArrayProto_Method_slice_generic_08,
    jsFCellArrayProto_Method_slice_generic_09,
    jsFCellArrayProto_Method_slice_generic_10,
};

/* -- Array.prototype.splice() -- */

static sii_bool
jsFCellArrayProto_Method_splice_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(16);
}

#define jsFCellArrayProto_Method_splice_00 jsFCellArrayProto_Method_slice_00
#define jsFCellArrayProto_Method_splice_01 jsFCellArrayProto_Method_slice_01
#define jsFCellArrayProto_Method_splice_02 jsFCellArrayProto_Method_slice_02
#define jsFCellArrayProto_Method_splice_03 jsFCellArrayProto_Method_slice_03
#define jsFCellArrayProto_Method_splice_04 jsFCellArrayProto_Method_slice_04

static sii_bool
jsFCellArrayProto_Method_splice_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, int_v, length_v;

    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* length           : Stack(-3) */
    /* start            : Stack(-2) */
    /* end              : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (in_nargs == 1) {                      /* Mozilla Extension */
        jsFState_StackSetAt(in_js, -1, length_v);
        return sii_true;
    } else if (jsFValue_IsUndefined(v)) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(0));
        return sii_true;
    }
    if (!jsFValue_PrimitiveToArrayArgument(v, in_js, &int_v)) {
        return sii_false;
    }
    jsFState_StackSetAt(in_js, -1, int_v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_splice_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, start_v, delcount_v, v;
    sii_word length, start, delcount_uint32, diff;
    sii_double delcount;

    /* new array        : Stack(-5) */
    /* new array length : Stack(-4) */
    /* length           : Stack(-3) */
    /* start            : Stack(-2) */
    /* delcount         : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    start_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(delcount_v));

    if (jsFValue_IsNumberInteger(delcount_v)) {
        delcount = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(delcount_v));
    } else if (jsFValue_IsNumberDouble(delcount_v)) {
        delcount = sii_numeric_cast(sii_double, jsFValue_GetNumberDouble(delcount_v));
    } else {
        SII_ASSERT(sii_false);
        delcount = 0;  /* Dummy assignment to avoid a compiler warning. */
    }

    if (delcount < 0) {
        delcount = 0;
    }
    delcount_uint32 = sii_numeric_cast(sii_word, delcount);
    SII_ASSERT(length >= start);
    diff = length - start;
    if (delcount_uint32 > diff) {
        delcount_uint32 = diff;
    }
    v = jsFValue_NumberUInt32ToValue(delcount_uint32, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);

    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_splice_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, start_v, delcount_v, delindex_v, v;
    sii_word length, start, delcount, delindex, addcount;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* delindex         : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    start_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    delindex_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(delindex_v));
    delindex = jsFValue_GetUInt32(delindex_v);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (delindex == delcount) {
        jsFState_StackDrop(in_js);
        if (delcount < addcount) {
            /* expand */
            SII_ASSERT(length >= delcount);
            if (!jsFState_TryPushUInt32(in_js, length - delcount))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 5);
        } else if (delcount > addcount) {
            /* shrink */
            if (!jsFState_TryPushUInt32(in_js, start))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 2);
        } else {
            /* just size */
            jsFState_PushNumberInteger(in_js, 0);
            return jsFState_DoJumpRel(in_js, 7);
        }
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, start + delindex);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_splice_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, delindex_v, value_v, v;
    sii_word array_length, delindex;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* delindex         : Stack(-2) */
    /* value            : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    array_v = jsFState_StackGetAt(in_js, -7);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    delindex_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(delindex_v));
    delindex = jsFValue_GetUInt32(delindex_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    if (!jsFValue_IsVoid(value_v)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, value_v)) {
            return sii_false;
        }
    }

    array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
    if (jsFValue_Failed(array_length_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -6, array_length_v);
    v = jsFValue_NumberUInt32ToValue(delindex + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_splice_09(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, delcount_v, idx_v, v;
    sii_word length, delcount, idx;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    SII_ASSERT(length >= delcount);
    if (idx == length - delcount) {
        v = jsFValue_NumberUInt32ToValue(length, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, v);
        return jsFState_DoJumpRel(in_js, 2);
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, idx + delcount);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_splice_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, value_v, propname, v;
    sii_word idx, addcount;
    sii_bool delres;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* index            : Stack(-2) */
    /* value            : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (jsFValue_IsVoid(value_v)) {
        propname = jsFValue_NumberUInt32ToValue(idx + addcount, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, idx + addcount, value_v)) {
            return sii_false;
        }
    }

    v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_splice_11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, delcount_v, idx_v, propname, v;
    sii_word length, delcount, idx, addcount;
    sii_bool delres;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    SII_ASSERT(length + addcount >= delcount);
    if (idx == (length + addcount) - delcount) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 3);
    }

    SII_ASSERT(idx >= 1);
    propname = jsFValue_NumberUInt32ToValue(idx - 1, in_js);
    if (jsFValue_Failed(propname))
        return sii_false;
    if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
        return sii_false;
    }

    v = jsFValue_NumberUInt32ToValue(idx - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return jsFState_DoJumpRel(in_js, 0);
}

static sii_bool
jsFCellArrayProto_Method_splice_12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue start_v, delcount_v, idx_v, v;
    sii_word start, delcount, idx;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    start_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (idx == start) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 2);
    }

    SII_ASSERT(idx + delcount >= 1);
    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, (idx + delcount) - 1);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_splice_13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, value_v, propname, v;
    sii_word idx, addcount;
    sii_bool delres;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* index            : Stack(-2) */
    /* value            : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (jsFValue_IsVoid(value_v)) {
        SII_ASSERT(idx + addcount >= 1);
        propname = jsFValue_NumberUInt32ToValue((idx + addcount) - 1, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        SII_ASSERT(idx + addcount >= 1);
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, (idx + addcount) - 1, value_v)) {
            return sii_false;
        }
    }

    SII_ASSERT(idx >= 1);
    v = jsFValue_NumberUInt32ToValue(idx - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_splice_14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, start_v, delcount_v, idx_v, arg_v, v;
    sii_word length, start, delcount, idx, addcount;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    start_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (idx == addcount) {
        SII_ASSERT(length + addcount >= delcount);
        v = jsFValue_NumberUInt32ToValue((length + addcount) - delcount, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        if (!jsFCellArrayObject_PutLength(jsFValue_GetObject(*in_this), in_js, v)) {
            return sii_false;
        }
        return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -6));
    }

    arg_v = jsFState_GetArgument(in_js, idx + 2);
    if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, start + idx, arg_v)) {
        return sii_false;
    }

    v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return jsFState_DoJumpRel(in_js, 0);
}

#define jsFCellArrayProto_Method_splice_generic_00 jsFCellArrayProto_Method_slice_generic_00
#define jsFCellArrayProto_Method_splice_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_splice_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_splice_generic_03 jsFCellArrayProto_Method_splice_02
#define jsFCellArrayProto_Method_splice_generic_04 jsFCellArrayProto_Method_splice_03
#define jsFCellArrayProto_Method_splice_generic_05 jsFCellArrayProto_Method_splice_04
#define jsFCellArrayProto_Method_splice_generic_06 jsFCellArrayProto_Method_splice_05
#define jsFCellArrayProto_Method_splice_generic_07 jsFCellArrayProto_Method_splice_06

static sii_bool
jsFCellArrayProto_Method_splice_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, start_v, delcount_v, delindex_v;
    sii_word length, start, delcount, delindex, addcount;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* delindex         : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    start_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    delindex_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(delindex_v));
    delindex = jsFValue_GetUInt32(delindex_v);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (delindex == delcount) {
        jsFState_StackDrop(in_js);
        if (delcount < addcount) {
            /* expand */
            SII_ASSERT(length >= delcount);
            if (!jsFState_TryPushUInt32(in_js, length - delcount))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 9);
        } else if (delcount > addcount) {
            /* shrink */
            if (!jsFState_TryPushUInt32(in_js, start))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 3);
        } else {
            /* just size */
            jsFState_PushNumberInteger(in_js, 0);
            return jsFState_DoJumpRel(in_js, 14);
        }
    }

    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, start + delindex))
        return sii_false;
    return sii_true;
}

#define jsFCellArrayProto_Method_splice_generic_09 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, array_length_v, delindex_v, value_v, v;
    sii_word array_length, delindex;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* delindex         : Stack(-2) */
    /* value            : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -7);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    array_length_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsArrayLength(array_length_v));
    array_length = jsFValue_GetUInt32(array_length_v);
    delindex_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(delindex_v));
    delindex = jsFValue_GetUInt32(delindex_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    if (!jsFValue_IsVoid(value_v)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, array_length, value_v)) {
            return sii_false;
        }
    }

    array_length_v = jsFValue_NumberUInt32ToValue(array_length + 1, in_js);
    if (jsFValue_Failed(array_length_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -6, array_length_v);
    v = jsFValue_NumberUInt32ToValue(delindex + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -2);
}

static sii_bool
jsFCellArrayProto_Method_splice_generic_11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, delcount_v, idx_v, v;
    sii_word length, delcount, idx;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    SII_ASSERT(length >= delcount);
    if (idx == length - delcount) {
        v = jsFValue_NumberUInt32ToValue(length, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, v);
        return jsFState_DoJumpRel(in_js, 5);
    }

    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, idx + delcount))
        return sii_false;
    return sii_true;
}

#define jsFCellArrayProto_Method_splice_generic_12 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, value_v, propname;
    sii_word idx, addcount;
    sii_bool delres;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* index            : Stack(-2) */
    /* value            : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (jsFValue_IsVoid(value_v)) {
        propname = jsFValue_NumberUInt32ToValue(idx + addcount, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        if (!jsFState_TryPushUInt32(in_js, idx + addcount))
            return sii_false;
        jsFState_PushValue(in_js, value_v);
        return sii_true;
    }
    jsFState_PushUndefined(in_js);            /* dummy */
    return jsFState_DoJumpRel(in_js, 2);
}

#define jsFCellArrayProto_Method_splice_generic_14 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_15(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, v;
    sii_word idx;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* index            : Stack(-2) */
    /* value            : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -4);
}

static sii_bool
jsFCellArrayProto_Method_splice_generic_16(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, delcount_v, idx_v, propname, v;
    sii_word length, delcount, idx, addcount;
    sii_bool delres;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    SII_ASSERT(length + addcount >= delcount);
    if (idx == (length + addcount) - delcount) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 6);
    }

    SII_ASSERT(idx >= 1);
    propname = jsFValue_NumberUInt32ToValue(idx - 1, in_js);
    if (jsFValue_Failed(propname))
        return sii_false;
    if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
        return sii_false;
    }

    v = jsFValue_NumberUInt32ToValue(idx - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return jsFState_DoJumpRel(in_js, 0);
}

static sii_bool
jsFCellArrayProto_Method_splice_generic_17(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue start_v, delcount_v, idx_v;
    sii_word start, delcount, idx;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    start_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (idx == start) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(0));
        return jsFState_DoJumpRel(in_js, 5);
    }

    SII_ASSERT(idx + delcount >= 1);

    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, (idx + delcount) - 1))
        return sii_false;
    return sii_true;
}

#define jsFCellArrayProto_Method_splice_generic_18 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_19(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, value_v, propname;
    sii_word idx, addcount;
    sii_bool delres;

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* index            : Stack(-2) */
    /* value            : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (jsFValue_IsVoid(value_v)) {
        SII_ASSERT(idx + addcount >= 1);
        propname = jsFValue_NumberUInt32ToValue((idx + addcount) - 1, in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        SII_ASSERT(idx + addcount >= 1);
        if (!jsFState_TryPushUInt32(in_js, (idx + addcount) - 1))
            return sii_false;
        jsFState_PushValue(in_js, value_v);
        return sii_true;
    }
    jsFState_PushUndefined(in_js);            /* dummy */
    return jsFState_DoJumpRel(in_js, 2);
}

#define jsFCellArrayProto_Method_splice_generic_20 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_21(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, v;
    sii_word idx;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* new array        : Stack(-7) */
    /* new array length : Stack(-6) */
    /* length           : Stack(-5) */
    /* start            : Stack(-4) */
    /* delcount         : Stack(-3) */
    /* index            : Stack(-2) */
    /* value            : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    SII_ASSERT(idx >= 1);
    v = jsFValue_NumberUInt32ToValue(idx - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -4);
}

static sii_bool
jsFCellArrayProto_Method_splice_generic_22(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, start_v, delcount_v, idx_v, arg_v;
    sii_word length, start, delcount, idx, addcount;

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    start_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayIndex(start_v));
    start = jsFValue_GetUInt32(start_v);
    delcount_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(delcount_v));
    delcount = jsFValue_GetUInt32(delcount_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    addcount = in_nargs < 2 ? 0: sii_numeric_cast(sii_word, in_nargs - 2);

    if (idx == addcount) {
        /* set length and return */
        SII_ASSERT(length + addcount >= delcount);
        if (!jsFState_TryPushUInt32(in_js, (length + addcount) - delcount))
            return sii_false;
        return jsFState_DoJumpRel(in_js, 3);
    }

    arg_v = jsFState_GetArgument(in_js, idx + 2);
    if (!jsFState_TryPushUInt32(in_js, start + idx))
        return sii_false;
    jsFState_PushValue(in_js, arg_v);
    return sii_true;
}

#define jsFCellArrayProto_Method_splice_generic_23 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_24(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, v;
    sii_word idx;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, v);
    return jsFState_DoJumpRel(in_js, -2);
}

#define jsFCellArrayProto_Method_splice_generic_25 jsFCellArrayProto_Method_putlength_generic_00

static sii_bool
jsFCellArrayProto_Method_splice_generic_26(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* new array        : Stack(-6) */
    /* new array length : Stack(-5) */
    /* length           : Stack(-4) */
    /* start            : Stack(-3) */
    /* delcount         : Stack(-2) */
    /* index            : Stack(-1) */

    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -6));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_splice[] = {
    jsFCellArrayProto_Method_splice_start,
    jsFCellArrayProto_Method_splice_00,
    jsFCellArrayProto_Method_splice_01,
    jsFCellArrayProto_Method_splice_02,
    jsFCellArrayProto_Method_splice_03,
    jsFCellArrayProto_Method_splice_04,
    jsFCellArrayProto_Method_splice_05,
    jsFCellArrayProto_Method_splice_06,
    jsFCellArrayProto_Method_splice_07,
    jsFCellArrayProto_Method_splice_08,
    jsFCellArrayProto_Method_splice_09,
    jsFCellArrayProto_Method_splice_10,
    jsFCellArrayProto_Method_splice_11,
    jsFCellArrayProto_Method_splice_12,
    jsFCellArrayProto_Method_splice_13,
    jsFCellArrayProto_Method_splice_14,
    jsFCellArrayProto_Method_splice_generic_00,
    jsFCellArrayProto_Method_splice_generic_01,
    jsFCellArrayProto_Method_splice_generic_02,
    jsFCellArrayProto_Method_splice_generic_03,
    jsFCellArrayProto_Method_splice_generic_04,
    jsFCellArrayProto_Method_splice_generic_05,
    jsFCellArrayProto_Method_splice_generic_06,
    jsFCellArrayProto_Method_splice_generic_07,
    jsFCellArrayProto_Method_splice_generic_08,
    jsFCellArrayProto_Method_splice_generic_09,
    jsFCellArrayProto_Method_splice_generic_10,
    jsFCellArrayProto_Method_splice_generic_11,
    jsFCellArrayProto_Method_splice_generic_12,
    jsFCellArrayProto_Method_splice_generic_13,
    jsFCellArrayProto_Method_splice_generic_14,
    jsFCellArrayProto_Method_splice_generic_15,
    jsFCellArrayProto_Method_splice_generic_16,
    jsFCellArrayProto_Method_splice_generic_17,
    jsFCellArrayProto_Method_splice_generic_18,
    jsFCellArrayProto_Method_splice_generic_19,
    jsFCellArrayProto_Method_splice_generic_20,
    jsFCellArrayProto_Method_splice_generic_21,
    jsFCellArrayProto_Method_splice_generic_22,
    jsFCellArrayProto_Method_splice_generic_23,
    jsFCellArrayProto_Method_splice_generic_24,
    jsFCellArrayProto_Method_splice_generic_25,
    jsFCellArrayProto_Method_splice_generic_26,
};

/* -- Array.prototype.sort() -- */

/* NOTE: sort index is -1.0 to 0xffffff-1+1, which is prefer to be interger */

#define jsFValue_SortIndexToValue(n, js) (n <= SII_JS_INT_MAX ? jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, n)) : jsFValue_NumberDoubleToValue(sii_numeric_cast(sii_double, n), js))

#define jsFValue_GetSortIndex(self) (jsFValue_IsNumberInteger((self))? sii_numeric_cast(sii_double, jsFValue_GetNumberInteger((self))): jsFValue_GetNumberDouble((self)))

#ifdef SII_CONFIG_DEBUG
sii_bool
jsFValue_IsSortIndex(jsFValue self)
{
    /* NOTE: This is not suitable for generic use of Array.prototype methods */
    return (jsFValue_IsNumberInteger(self) || jsFValue_IsNumberDouble(self));
}
#endif

static sii_bool
jsFCellArrayObject_SortContext_Initialize(jsFCellArrayObject *self, jsFState *in_js, sii_word in_length)
{
    jsFValue v;

    v = jsFValue_NumberUInt32ToValue(1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, 0, v)) {
        return sii_false;
    }
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, 1, jsFValue_ValueOfNumberInteger(0))) {
        return sii_false;
    }
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, 2, jsFValue_ValueOfNumberInteger(in_length - 1))) {
        return sii_false;
    }
    return sii_true;
}

static sii_bool
jsFCellArrayObject_SortContext_IsDone(jsFCellArrayObject *self, jsFState *in_js)
{
    jsFValue v;
    sii_word nest;

    v = jsFCellArrayObject_GetByIndexSpecific(&self->b, in_js, 0);
    SII_ASSERT(!jsFValue_IsVoid(v));
    nest = jsFValue_GetUInt32(v);
    return (nest == 0);
}

static sii_bool
jsFCellArrayObject_SortContext_Push(jsFCellArrayObject *self, jsFState *in_js, sii_double in_start, sii_double in_end)
{
    jsFValue v;
    sii_word nest;

    v = jsFCellArrayObject_GetByIndexSpecific(&self->b, in_js, 0);
    SII_ASSERT(!jsFValue_IsVoid(v));
    nest = jsFValue_GetUInt32(v);

    v = jsFValue_NumberUInt32ToValue(nest + 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, 0, v)) {
        return sii_false;
    }
    v = jsFValue_SortIndexToValue(in_start, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, nest * 2 + 1, v)) {
        return sii_false;
    }
    v = jsFValue_SortIndexToValue(in_end, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, nest * 2 + 2, v)) {
        return sii_false;
    }
    return sii_true;
}

static sii_bool
jsFCellArrayObject_SortContext_Pop(jsFCellArrayObject *self, jsFState *in_js, sii_double *out_start, sii_double *out_end)
{
    jsFValue v;
    sii_word nest;

    v = jsFCellArrayObject_GetByIndexSpecific(&self->b, in_js, 0);
    SII_ASSERT(!jsFValue_IsVoid(v));
    nest = jsFValue_GetUInt32(v);

    v = jsFValue_NumberUInt32ToValue(nest - 1, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    if (!jsFCellArrayObject_PutByIndexSpecific(&self->b, in_js, 0, v)) {
        SII_ASSERT(sii_false);
    }
    nest--;
    v = jsFCellArrayObject_GetByIndexSpecific(&self->b, in_js, nest * 2 + 1);
    SII_ASSERT(!jsFValue_IsVoid(v));
    *out_start = jsFValue_GetSortIndex(v);
    v = jsFCellArrayObject_GetByIndexSpecific(&self->b, in_js, nest * 2 + 2);
    SII_ASSERT(!jsFValue_IsVoid(v));
    *out_end = jsFValue_GetSortIndex(v);
    return sii_true;
}

/*
  -- preprocess --
  1. [[Get]] length of this
  2. make an array which holds quicksort nesting context
     push context (start) = 0, (end) = length - 1
  3. comparefn is undefined, make an array whose items are all ToString'ed
  -- start quick sort --
  4. if (start) >= (end) then goto 15
  --- partition
  5. find pivot and [[Get]] (pivot value)
  6. find (left) whose [[Get]] value is greater or equal than pivot value
  7. find (right) whose [[Get]] value is less than pivot value
  8. if (left) > (right) then goto 12
  9. swap (left) value and (right) value
  10. (left)++, (right)--
  11. if (left) > (right) then goto 12 else goto 6
  --- nest
  12. nest left side, push context (start) = (start), (end) = (left) - 1
  13. nest right side, push context (start) = (left), (end) = (end)
  14. goto 4
  --- check end
  15. if (nest) == 0 then done
  16. (nest)--, goto 4
*/

static sii_bool
jsFCellArrayProto_Method_sort_start(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellArrayProto_Method_JumpIfGeneric(19);
}

#define jsFCellArrayProto_Method_sort_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_sort_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_sort_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFCellArrayObject *array;
    jsFValue length_v, v;
    sii_word length;

    /* length       : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (length < 2) {
        return jsFState_DoReturn(in_js, *in_this);
    }

    obj = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    array = sii_down_cast(jsFCellArrayObject *, obj);
    if (!jsFCellArrayObject_SortContext_Initialize(array, in_js, length)) {
        return sii_false;
    }

    if (in_nargs > 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            jsFState_PushObject(in_js, obj);      /* push again for dummy */
            return jsFState_DoJumpRel(in_js, 4);
        }
    }

    obj = jsFState_NewCellArrayObject(in_js, length, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, idx_v, v;
    sii_word length, idx;

    /* length       : Stack(-4) */
    /* sort context : Stack(-3) */
    /* string array : Stack(-2) */
    /* index        : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (idx == length) {
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 3);
    }

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, idx);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, value_v, array_v, value;
    sii_word idx;

    /* length       : Stack(-5) */
    /* sort context : Stack(-4) */
    /* string array : Stack(-3) */
    /* index        : Stack(-2) */
    /* value        : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    value = value_v;
    if (jsFValue_IsVoid(value) || jsFValue_IsUndefined(value)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, idx, value)) {
            return sii_false;
        }
    } else if (jsFValue_IsObject(value)) {
        jsFState_StackDrop(in_js);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, value_v);
        return jsFState_DoCall(in_js, 0);
    } else {
        if (!jsFValue_IsString(value)) {
            value = jsFValue_PrimitiveToString(value, in_js);
            if (jsFValue_Failed(value))
                return sii_false;
        }
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, idx, value)) {
            return sii_false;
        }
    }

    idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, idx_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
jsFCellArrayProto_Method_sort_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, array_v, value_v;
    sii_word idx;

    /* length       : Stack(-5) */
    /* sort context : Stack(-4) */
    /* string array : Stack(-3) */
    /* index        : Stack(-2) */
    /* value        : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    SII_ASSERT(jsFValue_IsString(value_v));
    if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, idx, value_v)) {
        return sii_false;
    }

    idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, idx_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -2);
}


static sii_bool
jsFCellArrayProto_Method_sort_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ctx_v, array_v, start_v, end_v, pivot_v, v;
    sii_double start, end, pivot;

    /* length       : Stack(-3) */
    /* sort context : Stack(-2) */
    /* string array : Stack(-1) */

    ctx_v = jsFState_StackGetAt(in_js, -2);  SII_ASSERT(jsFValue_BelongsToArrayClass(ctx_v));
    array_v = jsFState_StackGetAt(in_js, -1);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));

    if (jsFCellArrayObject_SortContext_IsDone(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js)) {
        return jsFState_DoReturn(in_js, *in_this);
    }

    if (!jsFCellArrayObject_SortContext_Pop(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js, &start, &end))
        return sii_false;
    if (start >= end) {
        if (jsFCellArrayObject_SortContext_IsDone(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js)) {
            return jsFState_DoReturn(in_js, *in_this);
        } else {
            return jsFState_DoJumpRel(in_js, 0);
        }
    }

    start_v = jsFValue_SortIndexToValue(start, in_js);
    if (jsFValue_Failed(start_v))
        return sii_false;
    end_v = jsFValue_SortIndexToValue(end, in_js);
    if (jsFValue_Failed(end_v))
        return sii_false;

    jsFState_PushValue(in_js, start_v);
    jsFState_PushValue(in_js, end_v);
    jsFState_PushValue(in_js, start_v);        /* left */
    jsFState_PushValue(in_js, end_v);          /* right */

    pivot = start + (jsutil_random(&jsFState_HostState(in_js)->fRandomState)) % sii_numeric_cast(sii_word, (end - start + 1));
    SII_ASSERT(start <= pivot && pivot <= end);
    pivot_v = jsFValue_SortIndexToValue(pivot, in_js);
    if (jsFValue_Failed(pivot_v))
        return sii_false;
    jsFState_PushValue(in_js, pivot_v);

    SII_ASSERT(pivot >= 0);
    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, sii_numeric_cast(sii_word, pivot));
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */
    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, pivot));
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue left_v, v;
    sii_double left;

    /* length       : Stack(-10) */
    /* sort context : Stack(-9) */
    /* string array : Stack(-8) */
    /* start        : Stack(-7) */
    /* end          : Stack(-6) */
    /* left         : Stack(-5) */
    /* right        : Stack(-4) */
    /* pivot        : Stack(-3) */
    /* pivot value  : Stack(-2) */
    /* pivot string : Stack(-1) */

    left_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);

    SII_ASSERT(left >= 0);
    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, sii_numeric_cast(sii_word, left));
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, left_v, pivot_v, pivot_value_v, pivot_string_v, left_value_v, v;
    sii_double left;

    /* length       : Stack(-11) */
    /* sort context : Stack(-10) */
    /* string array : Stack(-9) */
    /* start        : Stack(-8) */
    /* end          : Stack(-7) */
    /* left         : Stack(-6) */
    /* right        : Stack(-5) */
    /* pivot        : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* pivot string : Stack(-2) */
    /* left value   : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -9);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    left_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    pivot_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsSortIndex(pivot_v));
    pivot_value_v = jsFState_StackGetAt(in_js, -3);
    pivot_string_v = jsFState_StackGetAt(in_js, -2);
    left_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(pivot_value_v) && jsFValue_IsVoid(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v) && jsFValue_IsUndefined(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }

    if (in_nargs > 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            jsFState_PushValue(in_js, v);
            jsFState_PushNull(in_js);
            jsFState_PushValue(in_js, left_value_v);
            jsFState_PushValue(in_js, pivot_value_v);
            return jsFState_DoCall(in_js, 2);
        }
    }

    SII_ASSERT(left >= 0);
    left_value_v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, left));

    SII_ASSERT(jsFValue_IsString(pivot_string_v));
    SII_ASSERT(jsFValue_IsString(left_value_v));
    jsFState_PushNumberInteger(in_js, jsFCellString_LocaleCompare(jsFValue_GetString(left_value_v), jsFValue_GetString(pivot_string_v)));
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_sort_09(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue compare_v, zero_v;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* left value   : Stack(-2) */
    /* compare      : Stack(-1) */

    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(compare_v));

    if (jsFValue_IsNumberInteger(compare_v)) {
        /* Pass through. No need to any conversion. */
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    zero_v = jsFValue_ValueOfNumberInteger(0);
    if (jsFValue_EqualNumber(compare_v, zero_v)) {
        jsFState_PushNumberInteger(in_js, 0);
    } else if (jsFValue_IsNumberNegative(compare_v)) {
        jsFState_PushNumberInteger(in_js, -1);
    } else {
        jsFState_PushNumberInteger(in_js, 1);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue end_v, left_v, compare_v;
    sii_double end, left;
    sii_int compare;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* left value   : Stack(-2) */
    /* compare      : Stack(-1) */

    end_v = jsFState_StackGetAt(in_js, -8); SII_ASSERT(jsFValue_IsSortIndex(end_v));
    end = jsFValue_GetSortIndex(end_v);
    left_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(compare_v));
    compare = jsFValue_GetNumberInteger(compare_v);

    if (compare >= 0) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    left++;
    left_v = jsFValue_SortIndexToValue(left, in_js);
    if (jsFValue_Failed(left_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -7, left_v);
    if (left > end) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -3);
}

static sii_bool
jsFCellArrayProto_Method_sort_11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue right_v, v;
    sii_double right;

    /* length       : Stack(-11) */
    /* sort context : Stack(-10) */
    /* string array : Stack(-9) */
    /* start        : Stack(-8) */
    /* end          : Stack(-7) */
    /* left         : Stack(-6) */
    /* right        : Stack(-5) */
    /* pivot        : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* pivot string : Stack(-2) */
    /* left value   : Stack(-1) */

    right_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);

    SII_ASSERT(right >= 0);
    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, sii_numeric_cast(sii_word, right));
    if (jsFValue_Failed(v))
        return sii_false;
    jsFState_PushValue(in_js, v);  /* note: when no property is found, void is pushed */
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, right_v, pivot_v, pivot_value_v, pivot_string_v, right_value_v, v;
    sii_double right;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -10);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    pivot_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsSortIndex(pivot_v));
    pivot_value_v = jsFState_StackGetAt(in_js, -4);
    pivot_string_v = jsFState_StackGetAt(in_js, -3);
    right_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(pivot_value_v) && jsFValue_IsVoid(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v) && jsFValue_IsUndefined(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }

    if (in_nargs > 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            jsFState_PushValue(in_js, v);
            jsFState_PushNull(in_js);
            jsFState_PushValue(in_js, right_value_v);
            jsFState_PushValue(in_js, pivot_value_v);
            return jsFState_DoCall(in_js, 2);
        }
    }

    SII_ASSERT(right >= 0);
    right_value_v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, right));

    SII_ASSERT(jsFValue_IsString(pivot_string_v));
    SII_ASSERT(jsFValue_IsString(right_value_v));
    jsFState_PushNumberInteger(in_js, jsFCellString_LocaleCompare(jsFValue_GetString(right_value_v), jsFValue_GetString(pivot_string_v)));
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_sort_13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue compare_v, zero_v;

    /* length       : Stack(-13) */
    /* sort context : Stack(-12) */
    /* string array : Stack(-11) */
    /* start        : Stack(-10) */
    /* end          : Stack(-9) */
    /* left         : Stack(-8) */
    /* right        : Stack(-7) */
    /* pivot        : Stack(-6) */
    /* pivot value  : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* left value   : Stack(-3) */
    /* right value  : Stack(-2) */
    /* compare      : Stack(-1) */

    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(compare_v));

    if (jsFValue_IsNumberInteger(compare_v)) {
        /* Pass through. No need to any conversion. */
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    zero_v = jsFValue_ValueOfNumberInteger(0);
    if (jsFValue_EqualNumber(compare_v, zero_v)) {
        jsFState_PushNumberInteger(in_js, 0);
    } else if (jsFValue_IsNumberNegative(compare_v)) {
        jsFState_PushNumberInteger(in_js, -1);
    } else {
        jsFState_PushNumberInteger(in_js, 1);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue start_v, right_v, compare_v;
    sii_double start, right;
    sii_int compare;

    /* length       : Stack(-13) */
    /* sort context : Stack(-12) */
    /* string array : Stack(-11) */
    /* start        : Stack(-10) */
    /* end          : Stack(-9) */
    /* left         : Stack(-8) */
    /* right        : Stack(-7) */
    /* pivot        : Stack(-6) */
    /* pivot value  : Stack(-5) */
    /* pivot srting : Stack(-4) */
    /* left value   : Stack(-3) */
    /* right value  : Stack(-2) */
    /* compare      : Stack(-1) */

    start_v = jsFState_StackGetAt(in_js, -10); SII_ASSERT(jsFValue_IsSortIndex(start_v));
    start = jsFValue_GetSortIndex(start_v);
    right_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(compare_v));
    compare = jsFValue_GetNumberInteger(compare_v);

    if (compare <= 0) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    right--;
    right_v = jsFValue_SortIndexToValue(right, in_js);
    if (jsFValue_Failed(right_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -7, right_v);
    if (right < start) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -3);
}

static sii_bool
jsFCellArrayProto_Method_sort_15(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, left_v, right_v, right_value_v, propname, left_value, right_value, v;
    sii_double left, right;
    sii_bool delres;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -10);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    left_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    right_value_v = jsFState_StackGetAt(in_js, -1);

    if (left > right) {
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (left == right) {
        left++;
        left_v = jsFValue_SortIndexToValue(left, in_js);
        if (jsFValue_Failed(left_v))
            return sii_false;
        right--;
        right_v = jsFValue_SortIndexToValue(right, in_js);
        if (jsFValue_Failed(right_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -7, left_v);
        jsFState_StackSetAt(in_js, -6, right_v);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 2);
    }

    if (in_nargs == 0 || !(jsFValue_IsObject(jsFState_GetArgument(in_js, 0)) && jsFCellObject_ImplementsCall(jsFValue_GetObject(jsFState_GetArgument(in_js, 0))))) {
        SII_ASSERT(left >= 0);
        v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, left));
        left_value = v;
        SII_ASSERT(right >= 0);
        v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, right));
        right_value = v;
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, left), right_value)) {
            return sii_false;
        }
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, right), left_value)) {
            return sii_false;
        }
    }

    if (jsFValue_IsVoid(right_value_v)) {
        SII_ASSERT(left >= 0);
        propname = jsFValue_NumberUInt32ToValue(sii_numeric_cast(sii_word, left), in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        SII_ASSERT(left >= 0);
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, sii_numeric_cast(sii_word, left), right_value_v)) {
            return sii_false;
        }
    }

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_16(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue left_v, right_v, left_value_v, propname;
    sii_double left, right;
    sii_bool delres;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    left_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    left_value_v = jsFState_StackGetAt(in_js, -2);

    if (jsFValue_IsVoid(left_value_v)) {
        SII_ASSERT(right >= 0);
        propname = jsFValue_NumberUInt32ToValue(sii_numeric_cast(sii_word, right), in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
    } else {
        SII_ASSERT(right >= 0);
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(*in_this), in_js, sii_numeric_cast(sii_word, right), left_value_v)) {
            return sii_false;
        }
    }

    left++;
    left_v = jsFValue_SortIndexToValue(left, in_js);
    if (jsFValue_Failed(left_v))
        return sii_false;
    right--;
    right_v = jsFValue_SortIndexToValue(right, in_js);
    if (jsFValue_Failed(right_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -7, left_v);
    jsFState_StackSetAt(in_js, -6, right_v);

    if (left > right) {
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -9);
}

static sii_bool
jsFCellArrayProto_Method_sort_17(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ctx_v, start_v, end_v, left_v, right_v;
    sii_double start, end, left, right;

    /* length       : Stack(-7) */
    /* sort context : Stack(-6) */
    /* string array : Stack(-5) */
    /* start        : Stack(-4) */
    /* end          : Stack(-3) */
    /* left         : Stack(-2) */
    /* right        : Stack(-1) */

    ctx_v = jsFState_StackGetAt(in_js, -6);  SII_ASSERT(jsFValue_BelongsToArrayClass(ctx_v));
    start_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsSortIndex(start_v));
    start = jsFValue_GetSortIndex(start_v);
    end_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsSortIndex(end_v));
    end = jsFValue_GetSortIndex(end_v);
    left_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    right_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);

    if (start < right && right < end) {
        jsFCellArrayObject_SortContext_Push(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js, start, right);
    }
    if (start < left && left < end) {
        jsFCellArrayObject_SortContext_Push(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js, left, end);
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -11);
}

#define jsFCellArrayProto_Method_sort_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_sort_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_sort_generic_02 jsFCellArrayProto_Method_common_generic_02

static sii_bool
jsFCellArrayProto_Method_sort_generic_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFCellArrayObject *array;
    jsFValue length_v, v;
    sii_word length;

    /* length       : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (length < 2) {
        return jsFState_DoReturn(in_js, *in_this);
    }

    obj = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    array = sii_down_cast(jsFCellArrayObject *, obj);
    if (!jsFCellArrayObject_SortContext_Initialize(array, in_js, length)) {
        return sii_false;
    }

    if (in_nargs > 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            jsFState_PushObject(in_js, obj);      /* push again for dummy */
            return jsFState_DoJumpRel(in_js, 5);
        }
    }

    obj = jsFState_NewCellArrayObject(in_js, length, sii_nil);
    if (!obj) {
        return sii_false;
    }
    jsFState_PushObject(in_js, obj);
    jsFState_PushNumberInteger(in_js, 0);

    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, idx_v;
    sii_word length, idx;

    /* length       : Stack(-4) */
    /* sort context : Stack(-3) */
    /* string array : Stack(-2) */
    /* index        : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (idx == length) {
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 4);
    }

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushValue(in_js, idx_v);

    return sii_true;
}

#define jsFCellArrayProto_Method_sort_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_sort_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, value_v, array_v, value;
    sii_word idx;

    /* length       : Stack(-5) */
    /* sort context : Stack(-4) */
    /* string array : Stack(-3) */
    /* index        : Stack(-2) */
    /* value        : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    value = value_v;
    if (jsFValue_IsVoid(value) || jsFValue_IsUndefined(value)) {
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, idx, value)) {
            return sii_false;
        }
    } else if (jsFValue_IsObject(value)) {
        jsFState_StackDrop(in_js);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, value_v);
        return jsFState_DoCall(in_js, 0);
    } else {
        if (!jsFValue_IsString(value)) {
            value = jsFValue_PrimitiveToString(value, in_js);
            if (jsFValue_Failed(value))
                return sii_false;
        }
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, idx, value)) {
            return sii_false;
        }
    }

    idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, idx_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -2);
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, array_v, value_v;
    sii_word idx;

    /* length       : Stack(-5) */
    /* sort context : Stack(-4) */
    /* string array : Stack(-3) */
    /* index        : Stack(-2) */
    /* value        : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -3);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    idx_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    value_v = jsFState_StackGetAt(in_js, -1);

    SII_ASSERT(jsFValue_IsString(value_v));
    if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, idx, value_v)) {
        return sii_false;
    }

    idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
    if (jsFValue_Failed(idx_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -2, idx_v);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -3);
}

/* ---------------------- start sorting -------------------------- */
static sii_bool
jsFCellArrayProto_Method_sort_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ctx_v, array_v, start_v, end_v, pivot_v, v;
    sii_double start, end, pivot;

    /* length       : Stack(-3) */
    /* sort context : Stack(-2) */
    /* string array : Stack(-1) */

    ctx_v = jsFState_StackGetAt(in_js, -2);  SII_ASSERT(jsFValue_BelongsToArrayClass(ctx_v));
    array_v = jsFState_StackGetAt(in_js, -1);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));

    if (jsFCellArrayObject_SortContext_IsDone(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js)) {
        return jsFState_DoReturn(in_js, *in_this);
    }

    if (!jsFCellArrayObject_SortContext_Pop(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js, &start, &end))
        return sii_false;
    if (start >= end) {
        if (jsFCellArrayObject_SortContext_IsDone(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js)) {
            return jsFState_DoReturn(in_js, *in_this);
        } else {
            return jsFState_DoJumpRel(in_js, 0);
        }
    }

    start_v = jsFValue_SortIndexToValue(start, in_js);
    if (jsFValue_Failed(start_v))
        return sii_false;
    end_v = jsFValue_SortIndexToValue(end, in_js);
    if (jsFValue_Failed(end_v))
        return sii_false;

    jsFState_PushValue(in_js, start_v);
    jsFState_PushValue(in_js, end_v);
    jsFState_PushValue(in_js, start_v);        /* left */
    jsFState_PushValue(in_js, end_v);          /* right */

    pivot = start + (jsutil_random(&jsFState_HostState(in_js)->fRandomState)) % sii_numeric_cast(sii_word, (end - start + 1));
    SII_ASSERT(start <= pivot && pivot <= end);
    pivot_v = jsFValue_SortIndexToValue(pivot, in_js);
    if (jsFValue_Failed(pivot_v))
        return sii_false;
    jsFState_PushValue(in_js, pivot_v);

    v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, pivot));
    jsFState_PushValue(in_js, v);

    SII_ASSERT(pivot >= 0);
    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, sii_numeric_cast(sii_word, pivot)))
        return sii_false;

    return sii_true;
}

#define jsFCellArrayProto_Method_sort_generic_09 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_sort_generic_10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue left_v;
    sii_double left;

    /* length       : Stack(-10) */
    /* sort context : Stack(-9) */
    /* string array : Stack(-8) */
    /* start        : Stack(-7) */
    /* end          : Stack(-6) */
    /* left         : Stack(-5) */
    /* right        : Stack(-4) */
    /* pivot        : Stack(-3) */
    /* pivot string : Stack(-2) */
    /* pivot value  : Stack(-1) */

    left_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);

    SII_ASSERT(left >= 0);
    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, sii_numeric_cast(sii_word, left)))
        return sii_false;

    return sii_true;
}

#define jsFCellArrayProto_Method_sort_generic_11 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_sort_generic_12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, left_v, pivot_v, pivot_value_v, pivot_string_v, left_value_v, v;
    sii_double left;

    /* length       : Stack(-11) */
    /* sort context : Stack(-10) */
    /* string array : Stack(-9) */
    /* start        : Stack(-8) */
    /* end          : Stack(-7) */
    /* left         : Stack(-6) */
    /* right        : Stack(-5) */
    /* pivot        : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* pivot value  : Stack(-2) */
    /* left value   : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -9);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    left_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    pivot_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsSortIndex(pivot_v));
    pivot_string_v = jsFState_StackGetAt(in_js, -3);
    pivot_value_v = jsFState_StackGetAt(in_js, -2);
    left_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(pivot_value_v) && jsFValue_IsVoid(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v) && jsFValue_IsUndefined(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(left_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }

    if (in_nargs > 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            jsFState_PushValue(in_js, v);
            jsFState_PushNull(in_js);
            jsFState_PushValue(in_js, left_value_v);
            jsFState_PushValue(in_js, pivot_value_v);
            return jsFState_DoCall(in_js, 2);
        }
    }

    SII_ASSERT(left >= 0);
    left_value_v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, left));

    SII_ASSERT(jsFValue_IsString(pivot_string_v));
    SII_ASSERT(jsFValue_IsString(left_value_v));
    jsFState_PushNumberInteger(in_js, jsFCellString_LocaleCompare(jsFValue_GetString(left_value_v), jsFValue_GetString(pivot_string_v)));
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue compare_v, zero_v;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* left value   : Stack(-2) */
    /* compare      : Stack(-1) */

    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(compare_v));

    if (jsFValue_IsNumberInteger(compare_v)) {
        /* Pass through. No need to any conversion. */
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    zero_v = jsFValue_ValueOfNumberInteger(0);
    if (jsFValue_EqualNumber(compare_v, zero_v)) {
        jsFState_PushNumberInteger(in_js, 0);
    } else if (jsFValue_IsNumberNegative(compare_v)) {
        jsFState_PushNumberInteger(in_js, -1);
    } else {
        jsFState_PushNumberInteger(in_js, 1);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue end_v, left_v, compare_v;
    sii_double end, left;
    sii_int compare;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* left value   : Stack(-2) */
    /* compare      : Stack(-1) */

    end_v = jsFState_StackGetAt(in_js, -8); SII_ASSERT(jsFValue_IsSortIndex(end_v));
    end = jsFValue_GetSortIndex(end_v);
    left_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(compare_v));
    compare = jsFValue_GetNumberInteger(compare_v);

    if (compare >= 0) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    left++;
    left_v = jsFValue_SortIndexToValue(left, in_js);
    if (jsFValue_Failed(left_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -7, left_v);
    if (left > end) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -4);
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_15(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue right_v;
    sii_double right;

    /* length       : Stack(-11) */
    /* sort context : Stack(-10) */
    /* string array : Stack(-9) */
    /* start        : Stack(-8) */
    /* end          : Stack(-7) */
    /* left         : Stack(-6) */
    /* right        : Stack(-5) */
    /* pivot        : Stack(-4) */
    /* pivot string : Stack(-3) */
    /* pivot value  : Stack(-2) */
    /* left value   : Stack(-1) */

    right_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);

    SII_ASSERT(right >= 0);
    jsFState_PushValue(in_js, *in_this);
    if (!jsFState_TryPushUInt32(in_js, sii_numeric_cast(sii_word, right)))
        return sii_false;

    return sii_true;
}

#define jsFCellArrayProto_Method_sort_generic_16 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_sort_generic_17(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, right_v, pivot_v, pivot_value_v, pivot_string_v, right_value_v, v;
    sii_double right;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -10);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    pivot_v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsSortIndex(pivot_v));
    pivot_string_v = jsFState_StackGetAt(in_js, -4);
    pivot_value_v = jsFState_StackGetAt(in_js, -3);
    right_value_v = jsFState_StackGetAt(in_js, -1);

    if (jsFValue_IsVoid(pivot_value_v) && jsFValue_IsVoid(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsVoid(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v) && jsFValue_IsUndefined(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(right_value_v)) {
        jsFState_PushNumberInteger(in_js, 1);
        return jsFState_DoJumpRel(in_js, 2);
    }
    if (jsFValue_IsUndefined(pivot_value_v)) {
        jsFState_PushNumberInteger(in_js, -1);
        return jsFState_DoJumpRel(in_js, 2);
    }

    if (in_nargs > 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            jsFState_PushValue(in_js, v);
            jsFState_PushNull(in_js);
            jsFState_PushValue(in_js, right_value_v);
            jsFState_PushValue(in_js, pivot_value_v);
            return jsFState_DoCall(in_js, 2);
        }
    }

    SII_ASSERT(right >= 0);
    right_value_v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, right));

    SII_ASSERT(jsFValue_IsString(pivot_string_v));
    SII_ASSERT(jsFValue_IsString(right_value_v));
    jsFState_PushNumberInteger(in_js, jsFCellString_LocaleCompare(jsFValue_GetString(right_value_v), jsFValue_GetString(pivot_string_v)));
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_18(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue compare_v, zero_v;

    /* length       : Stack(-13) */
    /* sort context : Stack(-12) */
    /* string array : Stack(-11) */
    /* start        : Stack(-10) */
    /* end          : Stack(-9) */
    /* left         : Stack(-8) */
    /* right        : Stack(-7) */
    /* pivot        : Stack(-6) */
    /* pivot string : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* left value   : Stack(-3) */
    /* right value  : Stack(-2) */
    /* compare      : Stack(-1) */

    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(compare_v));

    if (jsFValue_IsNumberInteger(compare_v)) {
        /* Pass through. No need to any conversion. */
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    zero_v = jsFValue_ValueOfNumberInteger(0);
    if (jsFValue_EqualNumber(compare_v, zero_v)) {
        jsFState_PushNumberInteger(in_js, 0);
    } else if (jsFValue_IsNumberNegative(compare_v)) {
        jsFState_PushNumberInteger(in_js, -1);
    } else {
        jsFState_PushNumberInteger(in_js, 1);
    }
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_19(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue start_v, right_v, compare_v;
    sii_double start, right;
    sii_int compare;

    /* length       : Stack(-13) */
    /* sort context : Stack(-12) */
    /* string array : Stack(-11) */
    /* start        : Stack(-10) */
    /* end          : Stack(-9) */
    /* left         : Stack(-8) */
    /* right        : Stack(-7) */
    /* pivot        : Stack(-6) */
    /* pivot srting : Stack(-5) */
    /* pivot value  : Stack(-4) */
    /* left value   : Stack(-3) */
    /* right value  : Stack(-2) */
    /* compare      : Stack(-1) */

    start_v = jsFState_StackGetAt(in_js, -10); SII_ASSERT(jsFValue_IsSortIndex(start_v));
    start = jsFValue_GetSortIndex(start_v);
    right_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    compare_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(compare_v));
    compare = jsFValue_GetNumberInteger(compare_v);

    if (compare <= 0) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    right--;
    right_v = jsFValue_SortIndexToValue(right, in_js);
    if (jsFValue_Failed(right_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -7, right_v);
    if (right < start) {
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -4);
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_20(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue array_v, left_v, right_v, right_value_v, propname, left_value, right_value, v;
    sii_double left, right;
    sii_bool delres;

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    array_v = jsFState_StackGetAt(in_js, -10);  SII_ASSERT(jsFValue_BelongsToArrayClass(array_v));
    left_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    right_value_v = jsFState_StackGetAt(in_js, -1);

    if (left > right) {
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 5);
    }
    if (left == right) {
        left++;
        left_v = jsFValue_SortIndexToValue(left, in_js);
        if (jsFValue_Failed(left_v))
            return sii_false;
        right--;
        right_v = jsFValue_SortIndexToValue(right, in_js);
        if (jsFValue_Failed(right_v))
            return sii_false;
        jsFState_StackSetAt(in_js, -7, left_v);
        jsFState_StackSetAt(in_js, -6, right_v);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 5);
    }

    if (in_nargs == 0 || !(jsFValue_IsObject(jsFState_GetArgument(in_js, 0)) && jsFCellObject_ImplementsCall(jsFValue_GetObject(jsFState_GetArgument(in_js, 0))))) {
        SII_ASSERT(left >= 0);
        v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, left));
        left_value = v;
        SII_ASSERT(right >= 0);
        v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, right));
        right_value = v;
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, left), right_value)) {
            return sii_false;
        }
        if (!jsFCellArrayObject_PutByIndexSpecific(jsFValue_GetObject(array_v), in_js, sii_numeric_cast(sii_word, right), left_value)) {
            return sii_false;
        }
    }

    if (jsFValue_IsVoid(right_value_v)) {
        SII_ASSERT(left >= 0);
        propname = jsFValue_NumberUInt32ToValue(sii_numeric_cast(sii_word, left), in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
        jsFState_PushUndefined(in_js);        /* dummy */
        return jsFState_DoJumpRel(in_js, 2);
    }

    SII_ASSERT(left >= 0);
    if (!jsFState_TryPushUInt32(in_js, sii_numeric_cast(sii_word, left)))
        return sii_false;
    jsFState_PushValue(in_js, right_value_v);

    return sii_true;
}

#define jsFCellArrayProto_Method_sort_generic_21 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_sort_generic_22(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue right_v, left_value_v, propname;
    sii_double right;
    sii_bool delres;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);
    left_value_v = jsFState_StackGetAt(in_js, -2);

    if (jsFValue_IsVoid(left_value_v)) {
        SII_ASSERT(right >= 0);
        propname = jsFValue_NumberUInt32ToValue(sii_numeric_cast(sii_word, right), in_js);
        if (jsFValue_Failed(propname))
            return sii_false;
        if (!jsFCellObject_Delete(jsFValue_GetObject(*in_this), in_js, propname, &delres)) {
            return sii_false;
        }
        jsFState_PushUndefined(in_js);        /* dummy */
        return jsFState_DoJumpRel(in_js, 2);
    }

    SII_ASSERT(right >= 0);
    if (!jsFState_TryPushUInt32(in_js, sii_numeric_cast(sii_word, right)))
        return sii_false;
    jsFState_PushValue(in_js, left_value_v);

    return sii_true;
}

#define jsFCellArrayProto_Method_sort_generic_23 jsFCellArrayProto_Method_put_generic_00

static sii_bool
jsFCellArrayProto_Method_sort_generic_24(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue left_v, right_v;
    sii_double left, right;

    jsFState_StackDrop(in_js);                /* drop setter's retval */

    /* length       : Stack(-12) */
    /* sort context : Stack(-11) */
    /* string array : Stack(-10) */
    /* start        : Stack(-9) */
    /* end          : Stack(-8) */
    /* left         : Stack(-7) */
    /* right        : Stack(-6) */
    /* pivot        : Stack(-5) */
    /* pivot string : Stack(-4) */
    /* pivot value  : Stack(-3) */
    /* left value   : Stack(-2) */
    /* right value  : Stack(-1) */

    left_v = jsFState_StackGetAt(in_js, -7); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    right_v = jsFState_StackGetAt(in_js, -6); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);

    left++;
    left_v = jsFValue_SortIndexToValue(left, in_js);
    if (jsFValue_Failed(left_v))
        return sii_false;
    right--;
    right_v = jsFValue_SortIndexToValue(right, in_js);
    if (jsFValue_Failed(right_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -7, left_v);
    jsFState_StackSetAt(in_js, -6, right_v);

    if (left > right) {
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        jsFState_StackDrop(in_js);
        return sii_true;
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -14);
}

static sii_bool
jsFCellArrayProto_Method_sort_generic_25(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ctx_v, start_v, end_v, left_v, right_v;
    sii_double start, end, left, right;

    /* length       : Stack(-7) */
    /* sort context : Stack(-6) */
    /* string array : Stack(-5) */
    /* start        : Stack(-4) */
    /* end          : Stack(-3) */
    /* left         : Stack(-2) */
    /* right        : Stack(-1) */

    ctx_v = jsFState_StackGetAt(in_js, -6);  SII_ASSERT(jsFValue_BelongsToArrayClass(ctx_v));
    start_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsSortIndex(start_v));
    start = jsFValue_GetSortIndex(start_v);
    end_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsSortIndex(end_v));
    end = jsFValue_GetSortIndex(end_v);
    left_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsSortIndex(left_v));
    left = jsFValue_GetSortIndex(left_v);
    right_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsSortIndex(right_v));
    right = jsFValue_GetSortIndex(right_v);

    if (start < right && right < end) {
        jsFCellArrayObject_SortContext_Push(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js, start, right);
    }
    if (start < left && left < end) {
        jsFCellArrayObject_SortContext_Push(sii_down_cast(jsFCellArrayObject *, jsFValue_GetObject(ctx_v)), in_js, left, end);
    }

    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    jsFState_StackDrop(in_js);
    return jsFState_DoJumpRel(in_js, -17);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_sort[] = {
    jsFCellArrayProto_Method_sort_start,
    jsFCellArrayProto_Method_sort_00,
    jsFCellArrayProto_Method_sort_01,
    jsFCellArrayProto_Method_sort_02,
    jsFCellArrayProto_Method_sort_03,
    jsFCellArrayProto_Method_sort_04,
    jsFCellArrayProto_Method_sort_05,
    jsFCellArrayProto_Method_sort_06,
    jsFCellArrayProto_Method_sort_07,
    jsFCellArrayProto_Method_sort_08,
    jsFCellArrayProto_Method_sort_09,
    jsFCellArrayProto_Method_sort_10,
    jsFCellArrayProto_Method_sort_11,
    jsFCellArrayProto_Method_sort_12,
    jsFCellArrayProto_Method_sort_13,
    jsFCellArrayProto_Method_sort_14,
    jsFCellArrayProto_Method_sort_15,
    jsFCellArrayProto_Method_sort_16,
    jsFCellArrayProto_Method_sort_17,
    jsFCellArrayProto_Method_sort_generic_00,
    jsFCellArrayProto_Method_sort_generic_01,
    jsFCellArrayProto_Method_sort_generic_02,
    jsFCellArrayProto_Method_sort_generic_03,
    jsFCellArrayProto_Method_sort_generic_04,
    jsFCellArrayProto_Method_sort_generic_05,
    jsFCellArrayProto_Method_sort_generic_06,
    jsFCellArrayProto_Method_sort_generic_07,
    jsFCellArrayProto_Method_sort_generic_08,
    jsFCellArrayProto_Method_sort_generic_09,
    jsFCellArrayProto_Method_sort_generic_10,
    jsFCellArrayProto_Method_sort_generic_11,
    jsFCellArrayProto_Method_sort_generic_12,
    jsFCellArrayProto_Method_sort_generic_13,
    jsFCellArrayProto_Method_sort_generic_14,
    jsFCellArrayProto_Method_sort_generic_15,
    jsFCellArrayProto_Method_sort_generic_16,
    jsFCellArrayProto_Method_sort_generic_17,
    jsFCellArrayProto_Method_sort_generic_18,
    jsFCellArrayProto_Method_sort_generic_19,
    jsFCellArrayProto_Method_sort_generic_20,
    jsFCellArrayProto_Method_sort_generic_21,
    jsFCellArrayProto_Method_sort_generic_22,
    jsFCellArrayProto_Method_sort_generic_23,
    jsFCellArrayProto_Method_sort_generic_24,
    jsFCellArrayProto_Method_sort_generic_25,
};

/* -- Array.prototype.indexOf() -- */

#define jsFCellArrayProto_Method_indexOf_start jsFCellArrayProto_Method_shift_start
#define jsFCellArrayProto_Method_indexOf_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_indexOf_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_indexOf_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, length_v;
    sii_word length;

    /* length       : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    if (in_nargs <= 0 || length == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
    } else if (in_nargs == 1) {
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    } else {
        v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        SII_ASSERT(jsFValue_IsNumber(v));
        jsFState_PushValue(in_js, v);
        return jsFState_DoJumpRel(in_js, 2);
    }
}

static sii_bool
jsFCellArrayProto_Method_indexOf_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue num;

    /* length               : Stack(-2) */
    /* idx(primitive value) : Stack(-1) */

    num = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(num));
    if (!jsFValue_IsNumber(num)) {
        num = jsFValue_PrimitiveToNumber(num, in_js);
        if (jsFValue_Failed(num))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(num));
    jsFState_PushValue(in_js, num);
    return sii_true;
}

static sii_bool
jsFCellArrayProto_Method_indexOf_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue from_v, length_v;
    sii_double from_d;
    sii_word from_idx, from_idx_abs, length;
    sii_int from_i;

    /* length            : Stack(-2) */
    /* index(from_idx)   : Stack(-1) */

    from_v = jsFState_StackPop(in_js);
    SII_ASSERT(jsFValue_IsNumber(from_v));
    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (jsFValue_IsNumberInteger(from_v)) {
        from_i = jsFValue_GetNumberInteger(from_v);
        if (0 <= from_i) {
            from_idx = sii_numeric_cast(sii_word, from_i);
            if (length <= from_idx)
                goto not_found;
        } else {
            from_idx_abs = sii_numeric_cast(sii_word, -from_i);
            if (length < from_idx_abs)
                from_idx = 0;
            else
                from_idx = length - from_idx_abs;
        }
    } else if (jsFValue_IsNumberDouble(from_v)) {
        from_d = jsFValue_GetNumberDouble(from_v);
        from_d = (from_d < 0) ? jsFMath_ceil(from_d) : jsFMath_floor(from_d);
        if (0 <= from_d) {
            if (sii_numeric_cast(sii_double, length) <= from_d)
                goto not_found;
            SII_ASSERT(0 <= from_d && from_d < SII_WORD_MAX);
            from_idx = sii_numeric_cast(sii_word, from_d);
        } else {
            if (sii_numeric_cast(sii_double, length) <= -from_d) {
                from_idx = 0;
            } else {
                SII_ASSERT(0 < -from_d && -from_d < SII_WORD_MAX);
                from_idx = length - sii_numeric_cast(sii_word, -from_d);
            }
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberSpecial(from_v));
        if (jsFValue_IsNumberPositiveInfinity(from_v))
            goto not_found;
        SII_ASSERT(jsFValue_IsNumberNaN(from_v) || jsFValue_IsNumberNegativeZero(from_v) || jsFValue_IsNumberNegativeInfinity(from_v));
        from_idx = 0;
    }

    if (!jsFState_TryPushUInt32(in_js, from_idx))
        return sii_false;
    return sii_true;

not_found:
    return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
}

static sii_bool
jsFCellArrayProto_Method_indexOf_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    jsFValue current_v, length_v, elem_v1, elem_v2;
    sii_word current, length;

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (current >= length) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
    }

    elem_v1 = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current);
    elem_v2 = jsFState_GetArgument(in_js, 0);
    if (jsFState_StrictEqualValue(in_js, elem_v1, elem_v2)) {
        current_v = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        return jsFState_DoReturn(in_js, current_v);
    }
    current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, current_v);
    return jsFState_DoJumpRel(in_js, 0);
}

#define jsFCellArrayProto_Method_indexOf_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_indexOf_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_indexOf_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_indexOf_generic_03 jsFCellArrayProto_Method_indexOf_02
#define jsFCellArrayProto_Method_indexOf_generic_04 jsFCellArrayProto_Method_indexOf_03
#define jsFCellArrayProto_Method_indexOf_generic_05 jsFCellArrayProto_Method_indexOf_04

static sii_bool
jsFCellArrayProto_Method_indexOf_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    jsFValue current_v, length_v;
    sii_word current, length;

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);
    length_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (current >= length) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
    }

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushValue(in_js, current_v);
    return sii_true;
}

#define jsFCellArrayProto_Method_indexOf_generic_07 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_indexOf_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{

    jsFValue current_v, elem_v1, elem_v2;
    sii_word current;

    elem_v1 = jsFState_StackPop(in_js);
    elem_v2 = jsFState_GetArgument(in_js, 0);

    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (jsFState_StrictEqualValue(in_js, elem_v1, elem_v2)) {
        current_v = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        return jsFState_DoReturn(in_js, current_v);
    }
    current_v = jsFValue_NumberUInt32ToValue(current + 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, current_v);
    return jsFState_DoJumpRel(in_js, -2);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_indexOf[] = {
    jsFCellArrayProto_Method_indexOf_start,
    jsFCellArrayProto_Method_indexOf_00,
    jsFCellArrayProto_Method_indexOf_01,
    jsFCellArrayProto_Method_indexOf_02,
    jsFCellArrayProto_Method_indexOf_03,
    jsFCellArrayProto_Method_indexOf_04,
    jsFCellArrayProto_Method_indexOf_05,
    jsFCellArrayProto_Method_indexOf_generic_00,
    jsFCellArrayProto_Method_indexOf_generic_01,
    jsFCellArrayProto_Method_indexOf_generic_02,
    jsFCellArrayProto_Method_indexOf_generic_03,
    jsFCellArrayProto_Method_indexOf_generic_04,
    jsFCellArrayProto_Method_indexOf_generic_05,
    jsFCellArrayProto_Method_indexOf_generic_06,
    jsFCellArrayProto_Method_indexOf_generic_07,
    jsFCellArrayProto_Method_indexOf_generic_08,
};

/* -- Array.prototype.lastIndexOf() -- */

#define jsFCellArrayProto_Method_lastIndexOf_start jsFCellArrayProto_Method_indexOf_start
#define jsFCellArrayProto_Method_lastIndexOf_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_lastIndexOf_01 jsFCellArrayProto_Method_common_01
#define jsFCellArrayProto_Method_lastIndexOf_03 jsFCellArrayProto_Method_indexOf_03

static sii_bool
jsFCellArrayProto_Method_lastIndexOf_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, length_v;
    sii_word length;

    /* length       : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    if (in_nargs <= 0 || length == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
    } else if (in_nargs == 1) {
        v = jsFValue_NumberDoubleToValue(sii_numeric_cast(sii_double, length - 1), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_PushValue(in_js, v);
        return jsFState_DoJumpRel(in_js, 2);
    } else {
        v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        SII_ASSERT(jsFValue_IsNumber(v));
        jsFState_PushValue(in_js, v);
        return jsFState_DoJumpRel(in_js, 2);
    }
}

static sii_bool
jsFCellArrayProto_Method_lastIndexOf_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue from_v, length_v;
    sii_double from_d;
    sii_word from_idx, from_idx_abs, length;
    sii_int from_i;

    /* length            : Stack(-2) */
    /* index(from_idx)   : Stack(-1) */

    from_v = jsFState_StackPop(in_js);
    SII_ASSERT(jsFValue_IsNumber(from_v));
    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(length_v));
    if (!jsFValue_PrimitiveToArrayLengthGeneric(length_v, in_js, &length)) {
        return sii_false;
    }

    SII_ASSERT(0 < length);
    if (jsFValue_IsNumberInteger(from_v)) {
        from_i = jsFValue_GetNumberInteger(from_v);
        if (0 <= from_i) {
            from_idx = sii_numeric_cast(sii_word, from_i);
            if (length <= from_idx)
                from_idx = length - 1;
        } else {
            from_idx_abs = sii_numeric_cast(sii_word, -from_i);
            if (length < from_idx_abs)
                goto not_found;
            else
                from_idx = length - from_idx_abs;
        }
    } else if (jsFValue_IsNumberDouble(from_v)) {
        from_d = jsFValue_GetNumberDouble(from_v);
        from_d = (from_d < 0) ? jsFMath_ceil(from_d) : jsFMath_floor(from_d);
        if (0 <= from_d) {
            if (sii_numeric_cast(sii_double, length) <= from_d) {
                from_idx = length - 1;
            } else {
                SII_ASSERT(0 <= from_d && from_d < SII_WORD_MAX);
                from_idx = sii_numeric_cast(sii_word, from_d);
            }
        } else {
            if (sii_numeric_cast(sii_double, length) < -from_d) {
                goto not_found;
            } else {
                SII_ASSERT(0 < -from_d && -from_d < SII_WORD_MAX);
                from_idx = length - sii_numeric_cast(sii_word, -from_d);
            }
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberSpecial(from_v));
        if (jsFValue_IsNumberNaN(from_v) || jsFValue_IsNumberPositiveInfinity(from_v)) {
            from_idx = length - 1;
        } else if (jsFValue_IsNumberNegativeZero(from_v)) {
            from_idx = 0;
        } else {
            SII_ASSERT(jsFValue_IsNumberNegativeInfinity(from_v));
            goto not_found;
        }
    }

    if (!jsFState_TryPushUInt32(in_js, from_idx))
        return sii_false;
    return sii_true;

not_found:
    return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
}

static sii_bool
jsFCellArrayProto_Method_lastIndexOf_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    jsFValue current_v, elem_v1, elem_v2;
    sii_word current;

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    elem_v1 = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, current);
    elem_v2 = jsFState_GetArgument(in_js, 0);
    if (jsFState_StrictEqualValue(in_js, elem_v1, elem_v2)) {
        current_v = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        return jsFState_DoReturn(in_js, current_v);
    }

    if (current == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
    }

    current_v = jsFValue_NumberUInt32ToValue(current - 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, current_v);
    return jsFState_DoJumpRel(in_js, 0);
}

#define jsFCellArrayProto_Method_lastIndexOf_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_lastIndexOf_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_lastIndexOf_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_lastIndexOf_generic_03 jsFCellArrayProto_Method_lastIndexOf_02
#define jsFCellArrayProto_Method_lastIndexOf_generic_04 jsFCellArrayProto_Method_lastIndexOf_03
#define jsFCellArrayProto_Method_lastIndexOf_generic_05 jsFCellArrayProto_Method_lastIndexOf_04

static sii_bool
jsFCellArrayProto_Method_lastIndexOf_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* length        : Stack(-2) */
    /* current index : Stack(-1) */

    jsFValue current_v;

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));

    jsFState_PushValue(in_js, *in_this);
    jsFState_PushValue(in_js, current_v);
    return sii_true;
}

#define jsFCellArrayProto_Method_lastIndexOf_generic_07 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_lastIndexOf_generic_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue current_v, elem_v1, elem_v2;
    sii_word current;

    elem_v1 = jsFState_StackPop(in_js);
    elem_v2 = jsFState_GetArgument(in_js, 0);

    current_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(current_v));
    current = jsFValue_GetUInt32(current_v);

    if (jsFState_StrictEqualValue(in_js, elem_v1, elem_v2)) {
        current_v = jsFValue_NumberUInt32ToValue(current, in_js);
        if (jsFValue_Failed(current_v))
            return sii_false;
        return jsFState_DoReturn(in_js, current_v);
    }

    if (current == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(-1));
    }

    current_v = jsFValue_NumberUInt32ToValue(current - 1, in_js);
    if (jsFValue_Failed(current_v))
        return sii_false;
    jsFState_StackSetAt(in_js, -1, current_v);
    return jsFState_DoJumpRel(in_js, -2);
}


SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_lastIndexOf[] = {
    jsFCellArrayProto_Method_lastIndexOf_start,
    jsFCellArrayProto_Method_lastIndexOf_00,
    jsFCellArrayProto_Method_lastIndexOf_01,
    jsFCellArrayProto_Method_lastIndexOf_02,
    jsFCellArrayProto_Method_lastIndexOf_03,
    jsFCellArrayProto_Method_lastIndexOf_04,
    jsFCellArrayProto_Method_lastIndexOf_05,
    jsFCellArrayProto_Method_lastIndexOf_generic_00,
    jsFCellArrayProto_Method_lastIndexOf_generic_01,
    jsFCellArrayProto_Method_lastIndexOf_generic_02,
    jsFCellArrayProto_Method_lastIndexOf_generic_03,
    jsFCellArrayProto_Method_lastIndexOf_generic_04,
    jsFCellArrayProto_Method_lastIndexOf_generic_05,
    jsFCellArrayProto_Method_lastIndexOf_generic_06,
    jsFCellArrayProto_Method_lastIndexOf_generic_07,
    jsFCellArrayProto_Method_lastIndexOf_generic_08,
};

/* -- Array.prototype.forEach -- */

/*
 * This code needs 4 stack space.
 *
 * 00,01: Push this.length to the stack.
 *    02: Validate arguments.
 *        Push thisObject (arguments[1]) and the loop counter to the stack.
 *    03: The main loop
 *    04: Drop the result of the function call in the main loop.
 *        Then go back to 03.
 */

#define jsFCellArrayProto_Method_forEach_start jsFCellArrayProto_Method_pop_start
#define jsFCellArrayProto_Method_forEach_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_forEach_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_forEach_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue function_v, this_object_v;
    jsFCellObject *error;

    /* length : Stack(-1) */

    if (in_nargs < 1)
        goto error_exit;

    function_v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsObject(function_v) || !jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)))
        goto error_exit;

    if (in_nargs == 1) {
        jsFState_PushNull(in_js);
    } else {
        this_object_v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsNull(this_object_v) || jsFValue_IsUndefined(this_object_v)){
            this_object_v = jsFValue_ValueOfNull();
        } else if (jsFValue_IsPrimitive(this_object_v)) {
            this_object_v = jsFValue_ToObject(this_object_v, in_js);
            if (jsFValue_Failed(this_object_v))
                return sii_false;
        }
        jsFState_PushValue(in_js, this_object_v);
    }

    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;

error_exit:
    error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellArrayProto_Method_forEach_03(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue function_v, this_object_v, current_v;
    jsFValue idx_v, length_v;
    sii_word idx, length;

    /* length       : Stack(-3) */
    /* thisObject   : Stack(-2) */
    /* current idx  : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    function_v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsObject(function_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)));
    this_object_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObject(this_object_v) || jsFValue_IsNull(this_object_v));
    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (idx < length) {
        current_v = jsFCellArrayObject_GetByIndexSpecific(&jsFValue_GetArrayObject(*in_this)->b, in_js, idx);
        if (!jsFValue_IsVoid(current_v)) {
            jsFState_PushValue(in_js, function_v);
            jsFState_PushValue(in_js, this_object_v);
            jsFState_PushValue(in_js, current_v);
            if (!jsFState_TryPushUInt32(in_js, idx))
                return sii_false;
            jsFState_PushValue(in_js, *in_this);
            return jsFState_DoCall(in_js, 3);
        } else {
            jsFState_StackDrop(in_js);
            if (!jsFState_TryPushUInt32(in_js, idx + 1))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 0);
        }
    } else {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    }
}

static sii_bool
jsFCellArrayProto_Method_forEach_04(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue idx_v;

    /* length           : Stack(-4) */
    /* thisObject       : Stack(-3) */
    /* current idx      : Stack(-2) */
    /* last test result : Stack(-1) */

    jsFState_StackDrop(in_js);  /* Just ignore */

    idx_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    if (!jsFState_TryPushUInt32(in_js, jsFValue_GetUInt32(idx_v) + 1))
        return sii_false;
    return jsFState_DoJumpRel(in_js, -1);
}

#define jsFCellArrayProto_Method_forEach_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_forEach_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_forEach_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_forEach_generic_03 jsFCellArrayProto_Method_forEach_02

static sii_bool
jsFCellArrayProto_Method_forEach_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue idx_v, length_v;
    sii_word idx, length;

    /* length       : Stack(-3) */
    /* thisObject   : Stack(-2) */
    /* current idx  : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (idx < length) {
        jsFState_PushValue(in_js, *in_this);
        jsFState_PushValue(in_js, idx_v);
        return sii_true;
    } else {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    }
}

#define jsFCellArrayProto_Method_forEach_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_forEach_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue function_v, this_object_v, current_v;
    jsFValue idx_v;
    sii_word idx;

    current_v = jsFState_StackPop(in_js);

    /* length       : Stack(-3) */
    /* thisObject   : Stack(-2) */
    /* current idx  : Stack(-1) */

    function_v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsObject(function_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)));
    this_object_v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsObject(this_object_v) || jsFValue_IsNull(this_object_v));
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (!jsFValue_IsVoid(current_v)) {
        jsFState_PushValue(in_js, function_v);
        jsFState_PushValue(in_js, this_object_v);
        jsFState_PushValue(in_js, current_v);
        if (!jsFState_TryPushUInt32(in_js, idx))
            return sii_false;
        jsFState_PushValue(in_js, *in_this);
        return jsFState_DoCall(in_js, 3);
    } else {
        jsFState_StackDrop(in_js);
        if (!jsFState_TryPushUInt32(in_js, idx + 1))
            return sii_false;
        return jsFState_DoJumpRel(in_js, -2);
    }
}

static sii_bool
jsFCellArrayProto_Method_forEach_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue idx_v;

    /* length           : Stack(-4) */
    /* thisObject       : Stack(-3) */
    /* current idx      : Stack(-2) */
    /* last test result : Stack(-1) */

    jsFState_StackDrop(in_js);  /* Just ignore */

    idx_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    if (!jsFState_TryPushUInt32(in_js, jsFValue_GetUInt32(idx_v) + 1))
        return sii_false;
    return jsFState_DoJumpRel(in_js, -3);
}


SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_forEach[] = {
    jsFCellArrayProto_Method_forEach_start,
    jsFCellArrayProto_Method_forEach_00,
    jsFCellArrayProto_Method_forEach_01,
    jsFCellArrayProto_Method_forEach_02,
    jsFCellArrayProto_Method_forEach_03,
    jsFCellArrayProto_Method_forEach_04,
    jsFCellArrayProto_Method_forEach_generic_00,
    jsFCellArrayProto_Method_forEach_generic_01,
    jsFCellArrayProto_Method_forEach_generic_02,
    jsFCellArrayProto_Method_forEach_generic_03,
    jsFCellArrayProto_Method_forEach_generic_04,
    jsFCellArrayProto_Method_forEach_generic_05,
    jsFCellArrayProto_Method_forEach_generic_06,
    jsFCellArrayProto_Method_forEach_generic_07,
};

/* -- Array.prototype.filter -- */

/*
 * This code needs 6 stack space.
 *
 * 00,01: Push this.length to the stack.
 *    02: Validate arguments.
 *        Push thisObject (arguments[1]), the result array and the loop counter to the stack.
 *    03: The main loop
 *    04: Push the current value to the result array
 *          if the result of the function call in the main loop is true.
 *        Then go back to 03.
 */

#define jsFCellArrayProto_Method_filter_start jsFCellArrayProto_Method_pop_start
#define jsFCellArrayProto_Method_filter_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_filter_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_filter_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue function_v;
    jsFCellObject *error, *res;
    jsFValue this_object_v;

    /* length : Stack(-1) */

    if (in_nargs < 1)
        goto error_exit;

    function_v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsObject(function_v) || !jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)))
        goto error_exit;

    if (in_nargs == 1) {
        jsFState_PushNull(in_js);
    } else {
        this_object_v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsNull(this_object_v) || jsFValue_IsUndefined(this_object_v)){
            this_object_v = jsFValue_ValueOfNull();
        } else if (jsFValue_IsPrimitive(this_object_v)) {
            this_object_v = jsFValue_ToObject(this_object_v, in_js);
            if (jsFValue_Failed(this_object_v))
                return sii_false;
        }
        jsFState_PushValue(in_js, this_object_v);
    }

    res = jsFState_NewCellArrayObject(in_js, 0, sii_nil);
    if (!res)
        return sii_false;
    jsFState_PushObject(in_js, res);
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;

error_exit:
    error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellArrayProto_Method_filter_03(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue function_v;
    jsFValue this_object_v;
    jsFValue idx_v, length_v;
    jsFValue current_v;
    sii_word idx, length;

    /* length        : Stack(-4) */
    /* thisObject    : Stack(-3) */
    /* result array  : Stack(-2) */
    /* current index : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    function_v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsObject(function_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)));
    this_object_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(this_object_v) || jsFValue_IsNull(this_object_v));
    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if  (idx < length) {
        current_v = jsFCellArrayObject_GetByIndexSpecific(&jsFValue_GetArrayObject(*in_this)->b, in_js, idx);
        if (!jsFValue_IsVoid(current_v)) {
            jsFState_PushValue(in_js, current_v);
            jsFState_PushValue(in_js, function_v);
            jsFState_PushValue(in_js, this_object_v);
            jsFState_PushValue(in_js, current_v);
            if (!jsFState_TryPushUInt32(in_js, idx))
                return sii_false;
            jsFState_PushValue(in_js, *in_this);
            return jsFState_DoCall(in_js, 3);
        } else {
            jsFState_StackDrop(in_js);
            if (!jsFState_TryPushUInt32(in_js, idx + 1))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 0);
        }
    } else {
        return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -2));
    }
}

static sii_bool
jsFCellArrayProto_Method_filter_04(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue test_result_v, current_v, idx_v, result_array_v;
    jsFCellArrayObject *result_array;
    sii_bool test_result;

    /* length           : Stack(-6) */
    /* thisObject       : Stack(-5) */
    /* result array     : Stack(-4) */
    /* current index    : Stack(-3) */
    /* current value    : Stack(-2) */
    /* last test result : Stack(-1) */

    result_array_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_BelongsToArrayClass(result_array_v));

    test_result_v = jsFState_StackPop(in_js);
    if (jsFValue_IsBoolean(test_result_v)) {
        test_result = jsFValue_IsBooleanTrue(test_result_v);
    } else {
        test_result = jsFValue_BooleanValueOf(test_result_v);
    }
    current_v = jsFState_StackPop(in_js);

    if (test_result) {
        result_array = jsFValue_GetArrayObject(result_array_v);
        if (!jsFCellArrayObject_PutByIndexSpecific(&result_array->b, in_js, result_array->fLength, current_v))
            return sii_false;
    }

    idx_v  = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    if (!jsFState_TryPushUInt32(in_js, jsFValue_GetUInt32(idx_v) + 1))
        return sii_false;
    return jsFState_DoJumpRel(in_js, -1);
}

#define jsFCellArrayProto_Method_filter_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_filter_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_filter_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_filter_generic_03 jsFCellArrayProto_Method_filter_02

static sii_bool
jsFCellArrayProto_Method_filter_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue idx_v, length_v;
    sii_word idx, length;

    /* length        : Stack(-4) */
    /* thisObject    : Stack(-3) */
    /* result array  : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if  (idx < length) {
        jsFState_PushValue(in_js, *in_this);
        jsFState_PushValue(in_js, idx_v);
        return sii_true;
    } else {
        return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -2));
    }
}

#define jsFCellArrayProto_Method_filter_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_filter_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue function_v;
    jsFValue this_object_v;
    jsFValue idx_v;
    jsFValue current_v;
    sii_word idx;

    current_v = jsFState_StackPop(in_js);

    /* length        : Stack(-4) */
    /* thisObject    : Stack(-3) */
    /* result array  : Stack(-2) */
    /* current index : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    function_v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsObject(function_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)));
    this_object_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(this_object_v) || jsFValue_IsNull(this_object_v));

    if (!jsFValue_IsVoid(current_v)) {
        jsFState_PushValue(in_js, current_v); /* this */
        jsFState_PushValue(in_js, function_v); /* function */
        jsFState_PushValue(in_js, this_object_v);
        jsFState_PushValue(in_js, current_v);
        if (!jsFState_TryPushUInt32(in_js, idx))
            return sii_false;
        jsFState_PushValue(in_js, *in_this);
        return jsFState_DoCall(in_js, 3);
    } else {
        jsFState_StackDrop(in_js);
        if (!jsFState_TryPushUInt32(in_js, idx + 1))
            return sii_false;
        return jsFState_DoJumpRel(in_js, -2);
    }
}

static sii_bool
jsFCellArrayProto_Method_filter_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue test_result_v, current_v, idx_v, result_array_v;
    jsFCellArrayObject *result_array;
    sii_bool test_result;

    /* length           : Stack(-6) */
    /* thisObject       : Stack(-5) */
    /* result array     : Stack(-4) */
    /* current index    : Stack(-3) */
    /* current value    : Stack(-2) */
    /* last test result : Stack(-1) */

    result_array_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_BelongsToArrayClass(result_array_v));

    test_result_v = jsFState_StackPop(in_js);
    if (jsFValue_IsBoolean(test_result_v)) {
        test_result = jsFValue_IsBooleanTrue(test_result_v);
    } else {
        test_result = jsFValue_BooleanValueOf(test_result_v);
    }
    current_v = jsFState_StackPop(in_js);

    if (test_result) {
        result_array = jsFValue_GetArrayObject(result_array_v);
        if (!jsFCellArrayObject_PutByIndexSpecific(&result_array->b, in_js, result_array->fLength, current_v))
            return sii_false;
    }

    idx_v  = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    if (!jsFState_TryPushUInt32(in_js, jsFValue_GetUInt32(idx_v) + 1))
        return sii_false;
    return jsFState_DoJumpRel(in_js, -3);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_filter[] = {
    jsFCellArrayProto_Method_filter_start,
    jsFCellArrayProto_Method_filter_00,
    jsFCellArrayProto_Method_filter_01,
    jsFCellArrayProto_Method_filter_02,
    jsFCellArrayProto_Method_filter_03,
    jsFCellArrayProto_Method_filter_04,
    jsFCellArrayProto_Method_filter_generic_00,
    jsFCellArrayProto_Method_filter_generic_01,
    jsFCellArrayProto_Method_filter_generic_02,
    jsFCellArrayProto_Method_filter_generic_03,
    jsFCellArrayProto_Method_filter_generic_04,
    jsFCellArrayProto_Method_filter_generic_05,
    jsFCellArrayProto_Method_filter_generic_06,
    jsFCellArrayProto_Method_filter_generic_07,
};

/* -- Array.prototype.map -- */

/*
 * This code needs 5 stack space.
 *
 * 00,01: Push this.length to the stack.
 *    02: Validate arguments.
 *        Push thisObject (arguments[1]), the result array and the loop counter to the stack.
 *    03: The main loop
 *    04: Push the result of the function call to the result array
 *        Then go back to 03.
 */

#define jsFCellArrayProto_Method_map_start jsFCellArrayProto_Method_pop_start
#define jsFCellArrayProto_Method_map_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_map_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_map_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue function_v;
    jsFCellObject *error, *res;
    jsFValue this_object_v;
    jsFValue length_v;
    sii_word length;

    /* length : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);

    if (in_nargs < 1)
        goto error_exit;

    function_v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsObject(function_v) || !jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)))
        goto error_exit;

    if (in_nargs == 1) {
        jsFState_PushNull(in_js);
    } else {
        this_object_v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsNull(this_object_v) || jsFValue_IsUndefined(this_object_v)){
            this_object_v = jsFValue_ValueOfNull();
        } else if (jsFValue_IsPrimitive(this_object_v)) {
            this_object_v = jsFValue_ToObject(this_object_v, in_js);
            if (jsFValue_Failed(this_object_v))
                return sii_false;
        }
        jsFState_PushValue(in_js, this_object_v);
    }

    res = jsFState_NewCellArrayObject(in_js, length, sii_nil);
    if (!res)
        return sii_false;
    jsFState_PushObject(in_js, res);
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;

error_exit:
    error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellArrayProto_Method_map_03(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue function_v;
    jsFValue this_object_v;
    jsFValue idx_v, length_v;
    jsFValue current_v;
    sii_word idx, length;

    /* length        : Stack(-4) */
    /* thisObject    : Stack(-3) */
    /* result array  : Stack(-2) */
    /* current index : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    function_v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsObject(function_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)));
    this_object_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(this_object_v) || jsFValue_IsNull(this_object_v));
    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if  (idx < length) {
        current_v = jsFCellArrayObject_GetByIndexSpecific(&jsFValue_GetArrayObject(*in_this)->b, in_js, idx);
        if (!jsFValue_IsVoid(current_v)) {
            jsFState_PushValue(in_js, function_v);
            jsFState_PushValue(in_js, this_object_v);
            jsFState_PushValue(in_js, current_v);
            if (!jsFState_TryPushUInt32(in_js, idx))
                return sii_false;
            jsFState_PushValue(in_js, *in_this);
            return jsFState_DoCall(in_js, 3);
        } else {
            jsFState_StackDrop(in_js);
            if (!jsFState_TryPushUInt32(in_js, idx + 1))
                return sii_false;
            return jsFState_DoJumpRel(in_js, 0);
        }
    } else {
        return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -2));
    }
}

static sii_bool
jsFCellArrayProto_Method_map_04(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue result_v, idx_v, result_array_v;
    jsFCellArrayObject *result_array;
    sii_word idx;

    /* length        : Stack(-5) */
    /* thisObject    : Stack(-4) */
    /* result array  : Stack(-3) */
    /* current index : Stack(-2) */
    /* last result   : Stack(-1) */

    result_array_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(result_array_v));
    result_array = jsFValue_GetArrayObject(result_array_v);
    result_v = jsFState_StackPop(in_js);
    idx_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (!jsFCellArrayObject_PutByIndexSpecific(&result_array->b, in_js, idx, result_v))
        return sii_false;

    if (!jsFState_TryPushUInt32(in_js, idx + 1))
        return sii_false;
    return jsFState_DoJumpRel(in_js, -1);
}

#define jsFCellArrayProto_Method_map_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_map_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_map_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_map_generic_03 jsFCellArrayProto_Method_map_02

static sii_bool
jsFCellArrayProto_Method_map_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue idx_v, length_v;
    sii_word idx, length;

    /* length        : Stack(-4) */
    /* thisObject    : Stack(-3) */
    /* result array  : Stack(-2) */
    /* current index : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if  (idx < length) {
        jsFState_PushValue(in_js, *in_this);
        jsFState_PushValue(in_js, idx_v);
        return sii_true;
    }
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -2));
}

#define jsFCellArrayProto_Method_map_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_map_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue idx_v, function_v, this_object_v, current_v;
    sii_word idx;

    current_v = jsFState_StackPop(in_js);

    /* length        : Stack(-4) */
    /* thisObject    : Stack(-3) */
    /* result array  : Stack(-2) */
    /* current index : Stack(-1) */

    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    function_v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsObject(function_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(function_v)));
    this_object_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(this_object_v) || jsFValue_IsNull(this_object_v));

    if (!jsFValue_IsVoid(current_v)) {
        jsFState_PushValue(in_js, function_v);
        jsFState_PushValue(in_js, this_object_v);
        jsFState_PushValue(in_js, current_v);
        if (!jsFState_TryPushUInt32(in_js, idx))
            return sii_false;
        jsFState_PushValue(in_js, *in_this);
        return jsFState_DoCall(in_js, 3);
    } else {
        jsFState_StackDrop(in_js);
        if (!jsFState_TryPushUInt32(in_js, idx + 1))
            return sii_false;
        return jsFState_DoJumpRel(in_js, -2);
    }
}

static sii_bool
jsFCellArrayProto_Method_map_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_args)
{
    jsFValue result_v, idx_v, result_array_v;
    jsFCellArrayObject *result_array;
    sii_word idx;

    /* length        : Stack(-5) */
    /* thisObject    : Stack(-4) */
    /* result array  : Stack(-3) */
    /* current index : Stack(-2) */
    /* last result   : Stack(-1) */

    result_array_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_BelongsToArrayClass(result_array_v));
    result_array = jsFValue_GetArrayObject(result_array_v);
    result_v = jsFState_StackPop(in_js);
    idx_v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);

    if (!jsFCellArrayObject_PutByIndexSpecific(&result_array->b, in_js, idx, result_v))
        return sii_false;

    if (!jsFState_TryPushUInt32(in_js, idx + 1))
        return sii_false;
    return jsFState_DoJumpRel(in_js, -3);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_map[] = {
    jsFCellArrayProto_Method_map_start,
    jsFCellArrayProto_Method_map_00,
    jsFCellArrayProto_Method_map_01,
    jsFCellArrayProto_Method_map_02,
    jsFCellArrayProto_Method_map_03,
    jsFCellArrayProto_Method_map_04,
    jsFCellArrayProto_Method_map_generic_00,
    jsFCellArrayProto_Method_map_generic_01,
    jsFCellArrayProto_Method_map_generic_02,
    jsFCellArrayProto_Method_map_generic_03,
    jsFCellArrayProto_Method_map_generic_04,
    jsFCellArrayProto_Method_map_generic_05,
    jsFCellArrayProto_Method_map_generic_06,
    jsFCellArrayProto_Method_map_generic_07,
};

/* -- Array.prototype.every() -- */

/*
  -- Initialize Part --
  _00,01 1. [[Get]] length of this
  _02    2. if args[0] is NOT function, throw TypeError
         3. PUSH (callback = args[0]);
         4. thisp = (nargs >= 2 then) ? args[1] : thisp = null.
         5. PUSH thisp;
         6. PUSH (idx = 0)
  -- Loop Start --
  _03    7. idx < length goto .
         8. idx ++.
         9. Return true and exit.
        10. (v = this[idx]) == void then goto 12.
        11. ret = callback.call(thisp, v, idx, this)
  _04   12. if ret == false, then return false and exit.
        13. idx ++.
        14. Goto 7.
  -- Loop End --
 */


#define jsFCellArrayProto_Method_every_start jsFCellArrayProto_Method_pop_start
#define jsFCellArrayProto_Method_every_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_every_01 jsFCellArrayProto_Method_common_01

static sii_bool
jsFCellArrayProto_Method_every_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue callback_v, thisp_v;
    jsFCellObject *error;

    /* length : Stack (-1) */

    if (in_nargs <= 0)
        goto throw_typeerror;

    callback_v = jsFState_GetArgument(in_js, 0);
    if (!(jsFValue_IsObject(callback_v) && jsFCellObject_ImplementsCall(jsFValue_GetObject(callback_v))))
        goto throw_typeerror;

    jsFState_PushValue(in_js, callback_v);
    if (in_nargs == 1) {
        jsFState_PushNull(in_js);
    } else {
        thisp_v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsUndefined(thisp_v) || jsFValue_IsNull(thisp_v)) {
            jsFState_PushNull(in_js);
        } else {
            if (jsFValue_IsPrimitive(thisp_v))
                thisp_v = jsFValue_ToObject(thisp_v, in_js);

            SII_ASSERT(jsFValue_IsObject(thisp_v));
            jsFState_PushValue(in_js, thisp_v);
        }
    }

    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;

throw_typeerror:
    error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
    if (!error)
        return sii_false;

    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellArrayProto_Method_every_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, idx_v, elem_v, callback_v, thisp_v;
    sii_word length, idx;

    /* length   : Stack(-4) */
    /* callback : Stack(-3) */
    /* thisp    : Stack(-2) */
    /* idx      : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    if (idx < length) {
        elem_v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, idx);
        if (jsFValue_IsVoid(elem_v)) {
            idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
            if (jsFValue_Failed(idx_v))
                return sii_false;

            jsFState_StackSetAt(in_js, -1, idx_v);
            return jsFState_DoJumpRel(in_js, 0);
        }

        callback_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(callback_v));
        thisp_v = jsFState_StackGetAt(in_js, -2);
        jsFState_PushValue(in_js, callback_v);
        jsFState_PushValue(in_js, thisp_v);
        jsFState_PushValue(in_js, elem_v);
        jsFState_PushValue(in_js, idx_v);
        jsFState_PushValue(in_js, *in_this);
        return jsFState_DoCall(in_js, 3);
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanTrue());
}

static sii_bool
jsFCellArrayProto_Method_every_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ret_v, idx_v;
    sii_word idx;
    sii_bool ret;

    /* length   : Stack(-5) */
    /* callback : Stack(-4) */
    /* thisp    : Stack(-3) */
    /* idx      : Stack(-2) */
    /* ret      : Stack(-1) */

    ret_v = jsFState_StackPop(in_js);
    if (jsFValue_IsBoolean(ret_v)) {
        ret = jsFValue_IsBooleanTrue(ret_v);
    } else {
        ret = jsFValue_BooleanValueOf(ret_v);
    }
    if (ret) {
        idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
        idx = jsFValue_GetUInt32(idx_v);
        idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;

        jsFState_StackSetAt(in_js, -1, idx_v);
        return jsFState_DoJumpRel(in_js, -1);
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
}

#define jsFCellArrayProto_Method_every_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_every_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_every_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_every_generic_03 jsFCellArrayProto_Method_every_02

static sii_bool
jsFCellArrayProto_Method_every_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, idx_v;
    sii_word length, idx;

    /* length   : Stack(-4) */
    /* callback : Stack(-3) */
    /* thisp    : Stack(-2) */
    /* idx      : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    if (idx < length) {
        jsFState_PushValue(in_js, *in_this);
        jsFState_PushValue(in_js, idx_v);
        return sii_true;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanTrue());
}

#define jsFCellArrayProto_Method_every_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_every_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{

    jsFValue idx_v, elem_v, callback_v, thisp_v;
    sii_int idx;

    /* length   : Stack(-5) */
    /* callback : Stack(-4) */
    /* thisp    : Stack(-3) */
    /* idx      : Stack(-2) */
    /* element  : Stack(-1) */

    elem_v = jsFState_StackPop(in_js);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));

    /* length   : Stack(-4) */
    /* callback : Stack(-3) */
    /* thisp    : Stack(-2) */
    /* idx      : Stack(-1) */

    if (jsFValue_IsVoid(elem_v)) {
        idx = jsFValue_GetUInt32(idx_v);
        idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;

        jsFState_StackSetAt(in_js, -1, idx_v);
        return jsFState_DoJumpRel(in_js, -2);
    }

    callback_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(callback_v));
    thisp_v = jsFState_StackGetAt(in_js, -2);
    jsFState_PushValue(in_js, callback_v);
    jsFState_PushValue(in_js, thisp_v);
    jsFState_PushValue(in_js, elem_v);
    jsFState_PushValue(in_js, idx_v);
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 3);
}

static sii_bool
jsFCellArrayProto_Method_every_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ret_v, idx_v;
    sii_word idx;
    sii_bool ret;

    /* length   : Stack(-5) */
    /* callback : Stack(-4) */
    /* thisp    : Stack(-3) */
    /* idx      : Stack(-2) */
    /* ret      : Stack(-1) */

    ret_v = jsFState_StackPop(in_js);
    if (jsFValue_IsBoolean(ret_v)) {
        ret = jsFValue_IsBooleanTrue(ret_v);
    } else {
        ret = jsFValue_BooleanValueOf(ret_v);
    }
    if (ret) {
        idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
        idx = jsFValue_GetUInt32(idx_v);
        idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;

        jsFState_StackSetAt(in_js, -1, idx_v);
        return jsFState_DoJumpRel(in_js, -3);
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_every[] = {
    jsFCellArrayProto_Method_every_start,
    jsFCellArrayProto_Method_every_00,
    jsFCellArrayProto_Method_every_01,
    jsFCellArrayProto_Method_every_02,
    jsFCellArrayProto_Method_every_03,
    jsFCellArrayProto_Method_every_04,
    jsFCellArrayProto_Method_every_generic_00,
    jsFCellArrayProto_Method_every_generic_01,
    jsFCellArrayProto_Method_every_generic_02,
    jsFCellArrayProto_Method_every_generic_03,
    jsFCellArrayProto_Method_every_generic_04,
    jsFCellArrayProto_Method_every_generic_05,
    jsFCellArrayProto_Method_every_generic_06,
    jsFCellArrayProto_Method_every_generic_07,
};

/* -- Array.prototype.some() -- */

/*
  -- Initialize Part --
  _00,01 1. [[Get]] length of this
  _02    2. if args[0] is NOT function, throw TypeError
         3. PUSH (callback = args[0]);
         4. thisp = (nargs >= 2 then) ? args[1] : thisp = null.
         5. PUSH thisp;
         6. PUSH (idx = 0)
  -- Loop Start --
  _03    7. idx < length goto .9
         8. Return false and exit.
         9. (v = this[idx]) == void then goto 12.
        10. ret = callback.call(thisp, v, idx, this)
  _04   11. if ret == false, then return false and exit.
        12. idx ++.
        13. Goto 7.
  -- Loop End --
 */

#define jsFCellArrayProto_Method_some_start jsFCellArrayProto_Method_pop_start
#define jsFCellArrayProto_Method_some_00 jsFCellArrayProto_Method_common_00
#define jsFCellArrayProto_Method_some_01 jsFCellArrayProto_Method_common_01
#define jsFCellArrayProto_Method_some_02 jsFCellArrayProto_Method_every_02

static sii_bool
jsFCellArrayProto_Method_some_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, idx_v, elem_v, callback_v, thisp_v;
    sii_word length, idx;

    /* length   : Stack(-4) */
    /* callback : Stack(-3) */
    /* thisp    : Stack(-2) */
    /* idx      : Stack(-1) */

    SII_ASSERT(jsFValue_BelongsToArrayClass(*in_this));

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    if (idx < length) {
        elem_v = jsFCellArrayObject_GetByIndexSpecific(jsFValue_GetObject(*in_this), in_js, idx);
        if (jsFValue_IsVoid(elem_v)) {
            idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
            if (jsFValue_Failed(idx_v))
                return sii_false;

            jsFState_StackSetAt(in_js, -1, idx_v);
            return jsFState_DoJumpRel(in_js, 0);
        }

        callback_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(callback_v));
        thisp_v = jsFState_StackGetAt(in_js, -2);
        jsFState_PushValue(in_js, callback_v);
        jsFState_PushValue(in_js, thisp_v);
        jsFState_PushValue(in_js, elem_v);
        jsFState_PushValue(in_js, idx_v);
        jsFState_PushValue(in_js, *in_this);
        return jsFState_DoCall(in_js, 3);
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
}

static sii_bool
jsFCellArrayProto_Method_some_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ret_v, idx_v;
    sii_word idx;
    sii_bool ret;

    /* length   : Stack(-5) */
    /* callback : Stack(-4) */
    /* thisp    : Stack(-3) */
    /* idx      : Stack(-2) */
    /* ret      : Stack(-1) */

    ret_v = jsFState_StackPop(in_js);
    if (jsFValue_IsBoolean(ret_v)) {
        ret = jsFValue_IsBooleanTrue(ret_v);
    } else {
        ret = jsFValue_BooleanValueOf(ret_v);
    }
    if (!ret) {
        idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
        idx = jsFValue_GetUInt32(idx_v);
        idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;

        jsFState_StackSetAt(in_js, -1, idx_v);
        return jsFState_DoJumpRel(in_js, -1);
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanTrue());
}

#define jsFCellArrayProto_Method_some_generic_00 jsFCellArrayProto_Method_common_generic_00
#define jsFCellArrayProto_Method_some_generic_01 jsFCellArrayProto_Method_common_generic_01
#define jsFCellArrayProto_Method_some_generic_02 jsFCellArrayProto_Method_common_generic_02
#define jsFCellArrayProto_Method_some_generic_03 jsFCellArrayProto_Method_some_02

static sii_bool
jsFCellArrayProto_Method_some_generic_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue length_v, idx_v;
    sii_word length, idx;

    /* length   : Stack(-4) */
    /* callback : Stack(-3) */
    /* thisp    : Stack(-2) */
    /* idx      : Stack(-1) */

    length_v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsArrayLength(length_v));
    length = jsFValue_GetUInt32(length_v);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
    idx = jsFValue_GetUInt32(idx_v);
    if (idx < length) {
        jsFState_PushValue(in_js, *in_this);
        jsFState_PushValue(in_js, idx_v);
        return sii_true;
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
}

#define jsFCellArrayProto_Method_some_generic_05 jsFCellArrayProto_Method_get_generic_00

static sii_bool
jsFCellArrayProto_Method_some_generic_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue idx_v, elem_v, callback_v, thisp_v;
    sii_int idx;

    /* length   : Stack(-5) */
    /* callback : Stack(-4) */
    /* thisp    : Stack(-3) */
    /* idx      : Stack(-2) */
    /* element  : Stack(-1) */

    elem_v = jsFState_StackPop(in_js);
    idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));

    /* length   : Stack(-4) */
    /* callback : Stack(-3) */
    /* thisp    : Stack(-2) */
    /* idx      : Stack(-1) */

    if (jsFValue_IsVoid(elem_v)) {
        idx = jsFValue_GetUInt32(idx_v);
        idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;

        jsFState_StackSetAt(in_js, -1, idx_v);
        return jsFState_DoJumpRel(in_js, -2);
    }

    callback_v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsObject(callback_v));
    thisp_v = jsFState_StackGetAt(in_js, -2);
    jsFState_PushValue(in_js, callback_v);
    jsFState_PushValue(in_js, thisp_v);
    jsFState_PushValue(in_js, elem_v);
    jsFState_PushValue(in_js, idx_v);
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 3);
}

static sii_bool
jsFCellArrayProto_Method_some_generic_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue ret_v, idx_v;
    sii_word idx;
    sii_bool ret;

    /* length   : Stack(-5) */
    /* callback : Stack(-4) */
    /* thisp    : Stack(-3) */
    /* idx      : Stack(-2) */
    /* ret      : Stack(-1) */

    ret_v = jsFState_StackPop(in_js);
    if (jsFValue_IsBoolean(ret_v)) {
        ret = jsFValue_IsBooleanTrue(ret_v);
    } else {
        ret = jsFValue_BooleanValueOf(ret_v);
    }
    if (!ret) {
        idx_v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsArrayIndex(idx_v));
        idx = jsFValue_GetUInt32(idx_v);
        idx_v = jsFValue_NumberUInt32ToValue(idx + 1, in_js);
        if (jsFValue_Failed(idx_v))
            return sii_false;

        jsFState_StackSetAt(in_js, -1, idx_v);
        return jsFState_DoJumpRel(in_js, -3);
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanTrue());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellArrayProto_Method_some[] = {
    jsFCellArrayProto_Method_some_start,
    jsFCellArrayProto_Method_some_00,
    jsFCellArrayProto_Method_some_01,
    jsFCellArrayProto_Method_some_02,
    jsFCellArrayProto_Method_some_03,
    jsFCellArrayProto_Method_some_04,
    jsFCellArrayProto_Method_some_generic_00,
    jsFCellArrayProto_Method_some_generic_01,
    jsFCellArrayProto_Method_some_generic_02,
    jsFCellArrayProto_Method_some_generic_03,
    jsFCellArrayProto_Method_some_generic_04,
    jsFCellArrayProto_Method_some_generic_05,
    jsFCellArrayProto_Method_some_generic_06,
    jsFCellArrayProto_Method_some_generic_07,
};

sii_bool
jsFCellArrayProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fArrayFunc, Object);
    SII_JS_TRY_ADD_METHOD(self, in_js, toString, jsFCellArrayProto_Method_toString, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toLocaleString, jsFCellArrayProto_Method_toLocaleString, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, join, jsFCellArrayProto_Method_join, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, pop, jsFCellArrayProto_Method_pop, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, push, jsFCellArrayProto_Method_push, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, reverse, jsFCellArrayProto_Method_reverse, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, shift, jsFCellArrayProto_Method_shift, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, unshift, jsFCellArrayProto_Method_unshift, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, concat, jsFCellArrayProto_Method_concat, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, slice, jsFCellArrayProto_Method_slice, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, splice, jsFCellArrayProto_Method_splice, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, sort, jsFCellArrayProto_Method_sort, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, indexOf, jsFCellArrayProto_Method_indexOf, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, lastIndexOf, jsFCellArrayProto_Method_lastIndexOf, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, forEach, jsFCellArrayProto_Method_forEach, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, filter, jsFCellArrayProto_Method_filter, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, map, jsFCellArrayProto_Method_map, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, every, jsFCellArrayProto_Method_every, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, some, jsFCellArrayProto_Method_some, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}


