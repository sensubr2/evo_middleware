/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*
 * Implementation note:
 *
 *  + There are four types.
 *    FIXED  : The buffer of string is included jsFCellString.
 *    NORMAL : The buffer of string is allocated separately from jsFCellString.
 *    SMALL  : The buffer of string is included jsFCellString.
 *    SHARED : The buffer of string is allocated by jsFSharedStringBuffer and is shared by some jsFCellString.
 *
 *  + Conversion of type
 *    FIXED  : Never
 *    NORMAL : May be converted into SHARED
 *    SMALL  : May be converted into NORMAL
 *    SHARED : Never
 *
 *  + Adaptation of ContextGC
 *    FIXED  : Not available
 *    NORMAL : Available
 *    SMALL  : Available
 *    SHARED : Available
 *
 */


/* This macro is for peephole optimization. Note that value of t, s and len may change. */

#define jsFCellString_WCAHR_COPY(t, s, len)                  \
{                                                            \
    if ((len) > 8) { /* Ugh!: should use symbol */           \
        sii_memcpy((t), (s), (len) * sii_sizeof(sii_wchar)); \
    } else {                                                 \
        while ((len)-- > 0) {                                \
            *((t)++) = *((s)++);                             \
        }                                                    \
    }                                                        \
}


/* Those functions are instead of sii_ac_format_int() and sii_ac_format_word() for performance. */

static sii_char *
jsFCellString_IntToSSA(sii_char *in_s_tail, sii_int in_n)
{
    /* Note; assume that in_s_tail is &s[SII_SIGNED_INT_DIG] */

    sii_word un;

    un = sii_numeric_cast(sii_word, in_n < 0 ? -in_n : in_n);
    do {
        *--in_s_tail = sii_reint_cast(sii_char, un % 10 + '0');
    } while ((un /= 10) != 0);
    if (in_n < 0) {
        *--in_s_tail = '-';
    }
    return in_s_tail;
}

static sii_char *
jsFCellString_UIntToSSA(sii_char *in_s_tail, sii_word in_un)
{
    /* Note; assume that in_s_tail is &s[SII_UNSIGNED_INT_DIG] */

    do {
        *--in_s_tail = sii_reint_cast(sii_char, in_un % 10 + '0');
    } while ((in_un /= 10) != 0);
    return in_s_tail;
}


/*              */
/* StringBuffer */
/*              */

#define jsFStringBuffer_MAX_SIZE (SII_INT_MAX / sii_sizeof(sii_wchar))

#define jsFStringBuffer_New_(in_js, len) ((len) <= jsFStringBuffer_MAX_SIZE ? jsFState_AllocGlobalItem(in_js, (len) * sii_sizeof(sii_wchar)) : sii_nil)
#define jsFStringBuffer_Delete_(self, gs) jsFGlobalState_FreeItem(gs, self)
#define jsFStringBuffer_Realloc_(self, js, cur_len, new_len) (((new_len) <= jsFStringBuffer_MAX_SIZE) ? jsFState_ReallocGlobalItem(js, self, (cur_len) * sii_sizeof(sii_wchar), (new_len) * sii_sizeof(sii_wchar)) : sii_nil)
#define jsFStringBuffer_GetBufferSize_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), self))
#define jsFStringBuffer_SetBufferSize_(self, js, sz) FBag_SetItemUserData(jsFState_GlobalBag(js), self, sii_reint_cast(sii_opaque, sz))

#ifdef SII_CONFIG_DEBUG

static jsFStringBuffer *
jsFStringBuffer_New(jsFState *in_js, sii_int in_len)
{
    return jsFStringBuffer_New_(in_js, in_len);
}

static void
jsFStringBuffer_Delete(jsFStringBuffer *self, jsFGlobalState *in_gs)
{
    jsFStringBuffer_Delete_(self, in_gs);
}

static jsFStringBuffer *
jsFStringBuffer_Realloc(jsFStringBuffer *self, jsFState *in_js, sii_int in_cur_len, sii_int in_new_len)
{
    return jsFStringBuffer_Realloc_(self, in_js, in_cur_len, in_new_len);
}

static sii_int
jsFStringBuffer_GetBufferSize(jsFStringBuffer *self, jsFState *in_js)
{
    return jsFStringBuffer_GetBufferSize_(self, in_js);
}

static void
jsFStringBuffer_SetBufferSize(jsFStringBuffer *self, jsFState *in_js, sii_int in_sz)
{
    jsFStringBuffer_SetBufferSize_(self, in_js, in_sz);
}

#else

#define jsFStringBuffer_New(js, len) jsFStringBuffer_New_(js, len)
#define jsFStringBuffer_Delete(self, gs) jsFStringBuffer_Delete_(self, gs)
#define jsFStringBuffer_Realloc(self, js, cur_len, new_len) jsFStringBuffer_Realloc_(self, js, cur_len, new_len)
#define jsFStringBuffer_GetBufferSize(self, js) jsFStringBuffer_GetBufferSize_(self, js)
#define jsFStringBuffer_SetBufferSize(self, js, sz) jsFStringBuffer_SetBufferSize_(self, js, sz)

#endif


/*                       */
/* jsFSharedStringBuffer */
/*                       */

#define jsFSharedStringBuffer_New_(js) jsFState_AllocGlobalItem(js, sii_sizeof(jsFSharedStringBuffer))
#define jsFSharedStringBuffer_Delete_(self, gs) jsFGlobalState_FreeItem(gs, self)
#define jsFSharedStringBuffer_IncRefCount_(self) ((void)((self)->fRefCount++))
#define jsFSharedStringBuffer_IsEnoughCapacity_(self, js, new_len) (jsFStringBuffer_GetBufferSize((self)->fBuffer, js) >= (new_len))
#define jsFSharedStringBuffer_GetLength_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), self))
#define jsFSharedStringBuffer_SetLength_(self, js, len) FBag_SetItemUserData(jsFState_GlobalBag(js), self, sii_reint_cast(sii_opaque, len))

#ifdef SII_CONFIG_DEBUG

static jsFSharedStringBuffer *
jsFSharedStringBuffer_New(jsFState *in_js)
{
    return jsFSharedStringBuffer_New_(in_js);
}

static void
jsFSharedStringBuffer_Delete(jsFSharedStringBuffer *self, jsFGlobalState *in_gs)
{
    jsFSharedStringBuffer_Delete_(self, in_gs);
}

static void
jsFSharedStringBuffer_IncRefCount(jsFSharedStringBuffer *self)
{
    jsFSharedStringBuffer_IncRefCount_(self);
}

static sii_bool
jsFSharedStringBuffer_IsEnoughCapacity(jsFSharedStringBuffer *self, jsFState *in_js, sii_int in_new_len)
{
    return jsFSharedStringBuffer_IsEnoughCapacity_(self, in_js, in_new_len);
}

static sii_int
jsFSharedStringBuffer_GetLength(jsFSharedStringBuffer *self, jsFState *in_js)
{
    return jsFSharedStringBuffer_GetLength_(self, in_js);
}

static void
jsFSharedStringBuffer_SetLength(jsFSharedStringBuffer *self, jsFState *in_js, sii_int in_len)
{
    jsFSharedStringBuffer_SetLength_(self, in_js, in_len);
}

#else

#define jsFSharedStringBuffer_New(js) jsFSharedStringBuffer_New_(js)
#define jsFSharedStringBuffer_Delete(self, gs) jsFSharedStringBuffer_Delete_(self, gs)
#define jsFSharedStringBuffer_IncRefCount(self) jsFSharedStringBuffer_IncRefCount_(self)
#define jsFSharedStringBuffer_IsEnoughCapacity(self, js, new_len) jsFSharedStringBuffer_IsEnoughCapacity_(self, js, new_len)
#define jsFSharedStringBuffer_GetLength(self, js) jsFSharedStringBuffer_GetLength_(self, js)
#define jsFSharedStringBuffer_SetLength(self, js, len) jsFSharedStringBuffer_SetLength_(self, js, len)

#endif

static void
jsFSharedStringBuffer_DecRefCount(jsFSharedStringBuffer *self, jsFGlobalState *in_gs)
{
    SII_ASSERT(self->fRefCount > 0);

    if (--self->fRefCount == 0) {
        jsFStringBuffer_Delete(self->fBuffer, in_gs);
        jsFSharedStringBuffer_Delete(self, in_gs);
    }
}

static sii_bool
jsFSharedStringBuffer_ReserveCapacity(jsFSharedStringBuffer *self, jsFState *in_js, sii_int in_new_capacity)
{
    jsFStringBuffer *buf;

    SII_ASSERT(jsFStringBuffer_GetBufferSize(self->fBuffer, in_js) < in_new_capacity);

    buf = jsFStringBuffer_Realloc(self->fBuffer, in_js, jsFSharedStringBuffer_GetLength(self, in_js), in_new_capacity);
    if (!buf) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    jsFStringBuffer_SetBufferSize(buf, in_js, in_new_capacity);
    self->fBuffer = buf;
    return sii_true;
}


/*               */
/* jsFCellString */
/*               */

static sii_bool
jsFValueString__BooleanValueOf(jsFValue self)
{
    return jsFCellString_Length(jsFValue_GetString(self)) != 0;
}

static jsFValue
jsFValueString__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    jsFCellString *fcs;
    sii_bool neg;
    sii_double d, dd;
    sii_int len, n;
    sii_wchar *s;

    /* 9.3.1 ToNumber Applied to the String Type */

    fcs = jsFValue_GetString(self);
    s = jsFCellString_GetBuffer(fcs);
    len = jsFCellString_Length(fcs);

    /* peephole optimization : one character */
    if (len == 1) {
        n = *s - '0';
        if (0 <= n && n <= 9) {
            return jsFValue_ValueOfNumberInteger(n);
        }
    }

    if (jsutil_parseNumber(s, len, &neg, &d) == 0) {
        if (neg) {
            d = -d;
        }
        if (jsFMath_modf(d, &dd) == 0.0 && SII_JS_INT_MIN <= dd && dd <= SII_JS_INT_MAX) {
            n = sii_numeric_cast(sii_int, dd);
            if (neg && n == 0) {
                return jsFValue_ValueOfNumberNegativeZero();
            } else {
                return jsFValue_ValueOfNumberInteger(n);
            }
        } else {
            return jsFValue_NumberDoubleToValue(d, in_js);
        }
    }
    return jsFValue_ValueOfNumberNaN();
}

static jsFValue
jsFValueString__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    SII_ASSERT_MSG(sii_false, "Do not call this function for speed efficiency.");
    return jsFValue_ValueOfError();
}

static jsFValue
jsFValueString__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellStringObject(in_js, jsFValue_GetString(self));
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

#define jsFCellString__ValueVTable { jsFValue_TYPE_STRING, jsFValueString__BooleanValueOf, jsFValueString__PrimitiveToNumber, jsFValueString__PrimitiveToString, jsFValueString__ToObject, }

static sii_int
jsFCellString__CountChildCells(jsFCell *self)
{
    return 0;
}

static jsFCell **
jsFCellString__GetNthField(jsFCell *self, sii_int in_n)
{
    SII_ASSERT_MSG(sii_false, "Never called since jsFCell__CountChildCells() always returns 0.");
    return sii_nil;
}

/* FixedString */

#define jsFCellFixedStringTree_RootIndex(hash) (sii_reint_cast(sii_word, (hash)) % jsFCellFixedStringTree_ROOT_SIZE)

static void
jsFCellFixedStringTree_Chain(jsFCellFixedStringTree *self, jsFCellFixedString *in_s, jsFCellFixedString *in_parent)
{
    sii_int s_hash, parent_hash;

    in_s->fParent = in_parent;
    in_s->fLeft = sii_nil;
    in_s->fRight = sii_nil;

    s_hash = in_s->fFullHash;
    if (!in_parent) {
        SII_ASSERT(!self->fRoot[jsFCellFixedStringTree_RootIndex(s_hash)]);
        self->fRoot[jsFCellFixedStringTree_RootIndex(s_hash)] = in_s;
    } else {
        parent_hash = in_parent->fFullHash;
        if (parent_hash > s_hash) {
            SII_ASSERT(!in_parent->fLeft);
            in_parent->fLeft = in_s;
        } else if (parent_hash < s_hash) {
            SII_ASSERT(!in_parent->fRight);
            in_parent->fRight = in_s;
        } else {
            if (in_parent->fRight) {
                in_s->fRight = in_parent->fRight;
                in_s->fRight->fParent = in_s;
            }
            in_parent->fRight = in_s;
        }
    }
}

static void
jsFCellFixedStringTree_Unchain(jsFCellFixedStringTree *self, jsFCellFixedString *in_s)
{
    jsFCellFixedString *parent, *subst;

    parent = in_s->fParent;
    if (!in_s->fLeft) {
        if (in_s->fRight) {
            in_s->fRight->fParent = parent;
        }
        subst = in_s->fRight;
    } else if (!in_s->fRight) {
        in_s->fLeft->fParent = parent;
        subst = in_s->fLeft;
    } else {
        subst = in_s->fRight;
        if (subst->fLeft) {
            subst = subst->fLeft;
            while (subst->fLeft) {
                subst = subst->fLeft;
            }
            if (subst->fRight) {
                subst->fRight->fParent = subst->fParent;
            }
            subst->fParent->fLeft = subst->fRight;
            subst->fRight = in_s->fRight;
            in_s->fRight->fParent = subst;
        }
        subst->fParent = parent;
        subst->fLeft = in_s->fLeft;
        in_s->fLeft->fParent = subst;
    }
    if (!parent) {
        self->fRoot[jsFCellFixedStringTree_RootIndex(in_s->fFullHash)] = subst;
    } else {
        if (parent->fLeft == in_s) {
            parent->fLeft = subst;
        } else {
            SII_ASSERT(parent->fRight == in_s);
            parent->fRight = subst;
        }
    }
}

static jsFCellFixedString *
jsFCellFixedStringTree_FindSS(jsFCellFixedStringTree *self, sii_wchar *in_s, sii_int in_len, sii_int in_hash, jsFCellFixedString **out_if_not_found_chain_to_this)
{
    jsFCellFixedString *obj, *parent;
    sii_int obj_hash, obj_len;
    sii_wchar *s, *t;

    obj = self->fRoot[jsFCellFixedStringTree_RootIndex(in_hash)];
    parent = sii_nil;
    while (obj) {
        parent = obj;
        obj_hash = obj->fFullHash;
        if (obj_hash > in_hash) {
            obj = obj->fLeft;
        } else if (obj_hash < in_hash) {
            obj = obj->fRight;
        } else {
            obj_len = obj->fLength;
            if (in_len == obj_len) {
                s = in_s;
                t = obj->fBuffer;
                while (obj_len-- > 0) {
                    if (*s++ != *t++) {
                        goto next;
                    }
                }
                return obj;
            }
next:
            obj = obj->fRight;
        }
    }
    *out_if_not_found_chain_to_this = parent;
    return sii_nil;
}


static jsFCellFixedString *
jsFCellFixedStringTree_FindSSA(jsFCellFixedStringTree *self, sii_char *in_s, sii_int in_len, sii_int in_hash, jsFCellFixedString **out_if_not_found_chain_to_this)
{
    jsFCellFixedString *obj, *parent;
    sii_int obj_hash, obj_len;
    sii_char *s;
    sii_wchar *t;

    obj = self->fRoot[jsFCellFixedStringTree_RootIndex(in_hash)];
    parent = sii_nil;
    while (obj) {
        parent = obj;
        obj_hash = obj->fFullHash;
        if (obj_hash > in_hash) {
            obj = obj->fLeft;
        } else if (obj_hash < in_hash) {
            obj = obj->fRight;
        } else {
            obj_len = obj->fLength;
            if (in_len == obj_len) {
                s = in_s;
                t = obj->fBuffer;
                while (obj_len-- > 0) {
                    if (*s++ != *t++) {
                        goto next;
                    }
                }
                return obj;
            }
next:
            obj = obj->fRight;
        }
    }
    *out_if_not_found_chain_to_this = parent;
    return sii_nil;
}

static void
jsFCellFixedString__Tidy(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellFixedStringTree_Unchain(&in_gs->fCellFixedStringTree, sii_reint_cast(jsFCellFixedString *, self_));
}

static sii_wchar *
jsFCellFixedString__GetBuffer(jsFCellString *self)
{
    return sii_reint_cast(jsFCellFixedString *, self)->fBuffer;
}

SII_ROM jsFCellString_vtbl jsFCellFixedString_gVTable = {
    { jsFCellString__ValueVTable, jsFCellFixedString__Tidy, jsFCellString__CountChildCells, jsFCellString__GetNthField, sii_nil, },
    jsFCellFixedString__GetBuffer,
};

jsFCellString *
jsFState_NewCellFixedStringSS(jsFState *self, sii_wchar *in_s, sii_int in_len)
{
    jsFCellFixedStringTree *tree;
    jsFCellFixedString *obj, *parent;
    sii_int hash, n;
    sii_wchar *t;

    SII_ASSERT(in_len >= 0);

    hash = sii_uc_ss_hash(in_s, in_len);
    tree = &jsFState_GlobalState(self)->fCellFixedStringTree;
    obj = jsFCellFixedStringTree_FindSS(tree, in_s, in_len, hash, &parent);
    if (obj) {
        return sii_reint_cast(jsFCellString *, obj);
    }
    /* Note that FixedString never be converted to other types and not be adapted for ContextGC. */
    n = SII_OFFSETOF(jsFCellFixedString, fBuffer) + in_len * sii_sizeof(sii_wchar);
    obj = jsFState_NewCell(self, n);
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellFixedString_gVTable.b);
    obj->fLength = in_len;
    obj->fFullHash = hash;
    jsFCellFixedStringTree_Chain(tree, obj, parent);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellString++;
#endif

    t = obj->fBuffer;
    jsFCellString_WCAHR_COPY(t, in_s, in_len);
    return sii_reint_cast(jsFCellString *, obj);
}


jsFCellString *
jsFState_NewCellFixedStringSSA(jsFState *self, sii_char *in_s, sii_int in_len)
{
    /* Note that the substring must contain only ASCII(0x00--0x7F). */

    jsFCellFixedStringTree *tree;
    jsFCellFixedString *obj, *parent;
    sii_int hash, n;
    sii_wchar *t;

    SII_ASSERT(in_len >= 0);

    hash = sii_ac_ss_hash(in_s, in_len);
    tree = &jsFState_GlobalState(self)->fCellFixedStringTree;
    obj = jsFCellFixedStringTree_FindSSA(tree, in_s, in_len, hash, &parent);
    if (obj) {
        return sii_reint_cast(jsFCellString *, obj);
    }
    /* Note that FixedString never be converted to other types and not be adapted for ContextGC. */
    n = SII_OFFSETOF(jsFCellFixedString, fBuffer) + in_len * sii_sizeof(sii_wchar);
    obj = jsFState_NewCell(self, n);
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellFixedString_gVTable.b);
    obj->fLength = in_len;
    obj->fFullHash = hash;
    jsFCellFixedStringTree_Chain(tree, obj, parent);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellString++;
#endif

    t = obj->fBuffer;
    while (in_len-- > 0) {
        SII_ASSERT((*in_s & ~0x7F) == 0);
        *t++ = *in_s++;
    }
    return sii_reint_cast(jsFCellString *, obj);
}

jsFCellString *
jsFState_NewCellFixedStringChar(jsFState *self, sii_int in_c)
{
    sii_wchar s[1];

    SII_ASSERT((in_c & ~0xffff) == 0);
    s[0] = sii_reint_cast(sii_wchar, in_c);
    return jsFState_NewCellFixedStringSS(self, s, 1);
}

jsFCellString *
jsFState_NewCellFixedStringN(jsFState *self, sii_int in_n)
{
    sii_char *s, *tail, buf[SII_SIGNED_INT_DIG];

    tail = &buf[SII_SIGNED_INT_DIG];
    s = jsFCellString_IntToSSA(tail, in_n);
    return jsFState_NewCellFixedStringSSA(self, s, tail - s);
}

jsFCellString *
jsFState_NewCellFixedStringUN(jsFState *self, sii_word in_un)
{
    sii_char *s, *tail, buf[SII_UNSIGNED_INT_DIG];

    tail = &buf[SII_UNSIGNED_INT_DIG];
    s = jsFCellString_UIntToSSA(tail, in_un);
    return jsFState_NewCellFixedStringSSA(self, s, tail - s);
}


/* NormalString and SmallString */

static void
jsFCellNormalString__Tidy(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellString *self = sii_down_cast(jsFCellString *, self_);

    jsFStringBuffer_Delete(self->u.NormalString.fBuffer, in_gs);
#ifdef SII_CONFIG_DEBUG
    self->u.NormalString.fBuffer = sii_nil;
#endif
}

static void
jsFCellNormalString__ContextGCTidy(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFContextGCFreeList *free_list;

    free_list = &in_gs->fContextGCFreeList;
    jsFCell_SetNextCell(self_, in_gs, free_list->fCellNormalStringList);
    free_list->fCellNormalStringList = self_;
}

static sii_wchar *
jsFCellNormalString__GetBuffer(jsFCellString *self)
{
    return self->u.NormalString.fBuffer->fBuffer;
}

SII_ROM jsFCellString_vtbl jsFCellNormalString_gVTable = {
    { jsFCellString__ValueVTable, jsFCellNormalString__Tidy, jsFCellString__CountChildCells, jsFCellString__GetNthField, jsFCellNormalString__ContextGCTidy, },
    jsFCellNormalString__GetBuffer,
};

static void
jsFCellSmallString__Tidy(jsFCell *self_, jsFGlobalState *in_gs)
{
}

static void
jsFCellSmallString__ContextGCTidy(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFContextGCFreeList *free_list;

    free_list = &in_gs->fContextGCFreeList;
    jsFCell_SetNextCell(self_, in_gs, free_list->fCellSmallStringList);
    free_list->fCellSmallStringList = self_;
}

static sii_wchar *
jsFCellSmallString__GetBuffer(jsFCellString *self)
{
    return self->u.SmallString.fBuffer;
}

SII_ROM jsFCellString_vtbl jsFCellSmallString_gVTable = {
    { jsFCellString__ValueVTable, jsFCellSmallString__Tidy, jsFCellString__CountChildCells, jsFCellString__GetNthField, jsFCellSmallString__ContextGCTidy, },
    jsFCellSmallString__GetBuffer,
};

#define jsFCellString_IsEnoughCapacity_(self, js, len) (jsFCellString_IsNormalString(self) ? (len) <= jsFStringBuffer_GetBufferSize((self)->u.NormalString.fBuffer, js) : (len) <= jsFSmallString_BUFFER_SIZE)
#ifdef SII_CONFIG_DEBUG
static sii_bool
jsFCellString_IsEnoughCapacity(jsFCellString *self, jsFState *in_js, sii_int in_len)
{
    return jsFCellString_IsEnoughCapacity_(self, in_js, in_len);
}
#else
#define jsFCellString_IsEnoughCapacity(self, js, len) jsFCellString_IsEnoughCapacity_(self, js, len)
#endif

static sii_bool
jsFCellString_ReserveCapacity(jsFCellString *self, jsFState *in_js, sii_int in_new_capacity)
{
    jsFStringBuffer *buf;
    sii_wchar *s, *t;
    sii_int len;

    if (jsFCellString_IsNormalString(self)) {
        SII_ASSERT(jsFStringBuffer_GetBufferSize(self->u.NormalString.fBuffer, in_js) < in_new_capacity);
        buf = jsFStringBuffer_Realloc(self->u.NormalString.fBuffer, in_js, self->fLength, in_new_capacity);
        if (!buf) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        jsFStringBuffer_SetBufferSize(buf, in_js, in_new_capacity);
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(self) && jsFSmallString_BUFFER_SIZE < in_new_capacity);
        buf = jsFStringBuffer_New(in_js, in_new_capacity);
        if (!buf) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        jsFStringBuffer_SetBufferSize(buf, in_js, in_new_capacity);
        s = self->u.SmallString.fBuffer;
        t = buf->fBuffer;
        len = jsFSmallString_BUFFER_SIZE;
        while (len-- > 0) {
            *t++ = *s++;
        }
        jsFCell_SetVTable(&self->b, &jsFCellNormalString_gVTable.b);
    }
    self->u.NormalString.fBuffer = buf;
    return sii_true;
}

void
jsFCellString_TrimToLength(jsFCellString *self, jsFState *in_js)
{
    jsFStringBuffer *buf;
    sii_int self_len, buf_size;

    if (jsFCellString_IsNormalString(self)) {
        self_len = jsFCellString_Length(self);
        buf_size = jsFStringBuffer_GetBufferSize(self->u.NormalString.fBuffer, in_js);
        SII_ASSERT(buf_size >= self_len);
        if (buf_size > self_len) {
            buf = jsFStringBuffer_Realloc(self->u.NormalString.fBuffer, in_js, buf_size, self_len); SII_ASSERT(buf);
            self->u.NormalString.fBuffer = buf;
            jsFStringBuffer_SetBufferSize(self->u.NormalString.fBuffer, in_js, self_len);
        }
    }
}

static jsFCellString *
jsFState_NewNormalCellString(jsFState *self, sii_int in_capacity)
{
    jsFCellString *obj;
    jsFStringBuffer *buf;
    jsFGlobalState *gs;
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
    jsFContextGCFreeList *free_list;
    jsFCell *cell;

    gs = jsFState_GlobalState(self);
    free_list = &gs->fContextGCFreeList;
    cell = free_list->fCellNormalStringList;
    if (cell) {
        obj = sii_down_cast(jsFCellString *, cell); SII_ASSERT(jsFCellString_IsNormalString(obj));
        if (jsFStringBuffer_GetBufferSize(obj->u.NormalString.fBuffer, self) < in_capacity) {
            buf = jsFStringBuffer_New(self, in_capacity);
            if (!buf) {
                jsFState_SetLastError(self, jsFState_E_FATAL);
                return sii_nil;
            }
            jsFStringBuffer_SetBufferSize(buf, self, in_capacity);
            jsFStringBuffer_Delete(obj->u.NormalString.fBuffer, gs);
            obj->u.NormalString.fBuffer = buf;
        }
        free_list->fCellNormalStringList = jsFCell_GetNextCell(cell, gs);
        jsFState_ChainCellToGlobalHeap(self, cell);
    } else {
        buf = jsFStringBuffer_New(self, in_capacity);
        if (!buf) {
            jsFState_SetLastError(self, jsFState_E_FATAL);
            return sii_nil;
        }
        jsFStringBuffer_SetBufferSize(buf, self, in_capacity);
        obj = jsFState_NewContextGCAwareCell(self, sii_sizeof(*obj));
        if (!obj) {
            jsFStringBuffer_Delete(buf, gs);
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellNormalString_gVTable.b);
        obj->u.NormalString.fBuffer = buf;
#ifdef SII_CONFIG_JS_USE_STATISTICS
        gs->fStatistics.fNCellString++;
#endif
    }
#else /* SII_CONFIG_JS_USE_CONTEXTGC */
    gs = jsFState_GlobalState(self);
    buf = jsFStringBuffer_New(self, in_capacity);
    if (!buf) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
    jsFStringBuffer_SetBufferSize(buf, self, in_capacity);
    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        jsFStringBuffer_Delete(buf, gs);
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellNormalString_gVTable.b);
    obj->u.NormalString.fBuffer = buf;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    gs->fStatistics.fNCellString++;
#endif
#endif /* SII_CONFIG_JS_USE_CONTEXTGC */
    obj->fLength = 0;
    return obj;
}

static jsFCellString *
jsFState_NewSmallCellString(jsFState *self)
{
    jsFCellString *obj;
    jsFGlobalState *gs;
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
    jsFContextGCFreeList *free_list;
    jsFCell *cell;

    gs = jsFState_GlobalState(self);
    free_list = &gs->fContextGCFreeList;
    cell = free_list->fCellSmallStringList;
    if (cell) {
        obj = sii_down_cast(jsFCellString *, cell); SII_ASSERT(jsFCellString_IsSmallString(obj));
        free_list->fCellSmallStringList = jsFCell_GetNextCell(cell, gs);
        jsFState_ChainCellToGlobalHeap(self, cell);
    } else {
        obj = jsFState_NewContextGCAwareCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellSmallString_gVTable.b);
#ifdef SII_CONFIG_JS_USE_STATISTICS
        gs->fStatistics.fNCellString++;
#endif
    }
#else /* SII_CONFIG_JS_USE_CONTEXTGC */
    gs = jsFState_GlobalState(self);
    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellSmallString_gVTable.b);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    gs->fStatistics.fNCellString++;
#endif
#endif /* SII_CONFIG_JS_USE_CONTEXTGC */
    obj->fLength = 0;
    return obj;
}

jsFCellString *
jsFState_NewCellString(jsFState *self, sii_int in_capacity)
{
    if (in_capacity > jsFSmallString_BUFFER_SIZE) {
        return jsFState_NewNormalCellString(self, in_capacity);
    } else {
        return jsFState_NewSmallCellString(self);
    }
}

sii_bool
jsFCellString_AppendChar(jsFCellString *self, jsFState *in_js, sii_int in_c)
{
    sii_int self_len, append_len;

    SII_ASSERT((in_c & ~0xffff) == 0);

    self_len = jsFCellString_Length(self);
    append_len = self_len + 1;
    if (!jsFCellString_IsEnoughCapacity(self, in_js, append_len)) {
        if (!jsFCellString_ReserveCapacity(self, in_js, append_len)) {
            return sii_false;
        }
    }
    self->fLength = append_len;
    if (jsFCellString_IsNormalString(self)) {
        *(self->u.NormalString.fBuffer->fBuffer + self_len) = sii_reint_cast(sii_wchar, in_c);
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(self));
        *(self->u.SmallString.fBuffer + self_len) = sii_reint_cast(sii_wchar, in_c);
    }
    return sii_true;
}

sii_bool
jsFCellString_AppendSS(jsFCellString *self, jsFState *in_js, sii_wchar *in_s, sii_int in_len)
{
    sii_int self_len, append_len;
    sii_wchar *t;

    SII_ASSERT(in_len >= 0);
    self_len = jsFCellString_Length(self);
    append_len = self_len + in_len;
    if (!jsFCellString_IsEnoughCapacity(self, in_js, append_len)) {
        if (!jsFCellString_ReserveCapacity(self, in_js, append_len)) {
            return sii_false;
        }
    }
    self->fLength = append_len;
    if (jsFCellString_IsNormalString(self)) {
        t = self->u.NormalString.fBuffer->fBuffer + self_len;
        jsFCellString_WCAHR_COPY(t, in_s, in_len);
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(self));
        t = self->u.SmallString.fBuffer + self_len;
        while (in_len-- > 0) {
            *t++ = *in_s++;
        }
    }
    return sii_true;
}

sii_bool
jsFCellString_AppendSSA(jsFCellString *self, jsFState *in_js, sii_char *in_s, sii_int in_len)
{
    sii_int self_len, append_len;
    sii_wchar *t;

    /* Note that the substring must contain only ASCII(0x00--0x7F). */

    SII_ASSERT(in_len >= 0);
    self_len = jsFCellString_Length(self);
    append_len = self_len + in_len;
    if (!jsFCellString_IsEnoughCapacity(self, in_js, append_len)) {
        if (!jsFCellString_ReserveCapacity(self, in_js, append_len)) {
            return sii_false;
        }
    }
    self->fLength = append_len;
    if (jsFCellString_IsNormalString(self)) {
        t = self->u.NormalString.fBuffer->fBuffer + self_len;
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(self));
        t = self->u.SmallString.fBuffer + self_len;
    }
    while (in_len-- > 0) {
        SII_ASSERT((*in_s & ~0x7F) == 0);
        *t++ = *in_s++;
    }
    return sii_true;
}

sii_bool
jsFCellString_AppendN(jsFCellString *self, jsFState *in_js, sii_int in_n)
{
    sii_char *s, *tail, buf[SII_SIGNED_INT_DIG];

    tail = &buf[SII_SIGNED_INT_DIG];
    s = jsFCellString_IntToSSA(tail, in_n);
    return jsFCellString_AppendSSA(self, in_js, s, tail - s);
}

sii_bool
jsFCellString_AppendUN(jsFCellString *self, jsFState *in_js, sii_word in_un)
{
    sii_char *s, *tail, buf[SII_UNSIGNED_INT_DIG];

    tail = &buf[SII_UNSIGNED_INT_DIG];
    s = jsFCellString_UIntToSSA(tail, in_un);
    return jsFCellString_AppendSSA(self, in_js, s, tail - s);
}

jsFCellString *
jsFState_NewCellStringSS(jsFState *self, sii_wchar *in_s, sii_int in_len)
{
    jsFCellString *obj;

    obj = jsFState_NewCellString(self, in_len); /* just size, so not need TrimToLength */
    if (!obj) {
        return sii_nil;
    }
    SII_VERIFY(jsFCellString_AppendSS(obj, self, in_s, in_len));
    return obj;
}

jsFCellString *
jsFState_NewCellStringSSA(jsFState *self, sii_char *in_s, sii_int in_len)
{
    jsFCellString *obj;

    obj = jsFState_NewCellString(self, in_len); /* just size, so not need TrimToLength */
    if (!obj) {
        return sii_nil;
    }
    SII_VERIFY(jsFCellString_AppendSSA(obj, self, in_s, in_len));
    return obj;
}

jsFCellString *
jsFState_NewCellStringChar(jsFState *self, sii_int in_c)
{
    sii_wchar s[1];

    SII_ASSERT((in_c & ~0xffff) == 0);
    s[0] = sii_reint_cast(sii_wchar, in_c);
    return jsFState_NewCellStringSS(self, s, 1);
}

jsFCellString *
jsFState_NewCellStringN(jsFState *self, sii_int in_n)
{
    sii_char *s, *tail, buf[SII_SIGNED_INT_DIG];

    tail = &buf[SII_SIGNED_INT_DIG];
    s = jsFCellString_IntToSSA(tail, in_n);
    return jsFState_NewCellStringSSA(self, s, tail - s);
}

jsFCellString *
jsFState_NewCellStringUN(jsFState *self, sii_word in_un)
{
    sii_char *s, *tail, buf[SII_UNSIGNED_INT_DIG];

    tail = &buf[SII_UNSIGNED_INT_DIG];
    s = jsFCellString_UIntToSSA(tail, in_un);
    return jsFState_NewCellStringSSA(self, s, tail - s);
}


/* SharedString */

static void
jsFCellSharedString__Tidy(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellString *self = sii_down_cast(jsFCellString *, self_);

    SII_ASSERT(jsFCellString_IsSharedString(self));
    if (self->u.SharedString.fBuffer) {
        jsFSharedStringBuffer_DecRefCount(self->u.SharedString.fBuffer, in_gs);
    }
#ifdef SII_CONFIG_DEBUG
    self->u.SharedString.fBuffer = sii_nil;
#endif
}

static void
jsFCellSharedString__ContextGCTidy(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellString *self;
    jsFContextGCFreeList *free_list;

    free_list = &in_gs->fContextGCFreeList;
    jsFCell_SetNextCell(self_, in_gs, free_list->fCellSharedStringList);
    free_list->fCellSharedStringList = self_;

    self = sii_down_cast(jsFCellString *, self_);
    SII_ASSERT(jsFCellString_IsSharedString(self));
    jsFSharedStringBuffer_DecRefCount(self->u.SharedString.fBuffer, in_gs);
    self->u.SharedString.fBuffer = sii_nil;
}

static sii_wchar *
jsFCellSharedString__GetBuffer(jsFCellString *self)
{
    return self->u.SharedString.fBuffer->fBuffer->fBuffer + self->u.SharedString.fOffset;
}

SII_ROM jsFCellString_vtbl jsFCellSharedString_gVTable = {
    { jsFCellString__ValueVTable, jsFCellSharedString__Tidy, jsFCellString__CountChildCells, jsFCellString__GetNthField, jsFCellSharedString__ContextGCTidy, },
    jsFCellSharedString__GetBuffer,
};

static jsFCellString *
jsFState_NewSharedCellString(jsFState *self)
{
    jsFCellString *obj;
    jsFGlobalState *gs;
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
    jsFContextGCFreeList *free_list;
    jsFCell *cell;

    gs = jsFState_GlobalState(self);
    free_list = &gs->fContextGCFreeList;
    cell = free_list->fCellSharedStringList;
    if (cell) {
        obj = sii_down_cast(jsFCellString *, cell);
        SII_ASSERT(jsFCellString_IsSharedString(obj));
        free_list->fCellSharedStringList = jsFCell_GetNextCell(cell, gs);
        jsFState_ChainCellToGlobalHeap(self, cell);
    } else {
        obj = jsFState_NewContextGCAwareCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellSharedString_gVTable.b);
#ifdef SII_CONFIG_JS_USE_STATISTICS
        gs->fStatistics.fNCellString++;
#endif
    }
#else /* SII_CONFIG_JS_USE_CONTEXTGC */
    gs = jsFState_GlobalState(self);
    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellSharedString_gVTable.b);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    gs->fStatistics.fNCellString++;
#endif
#endif /* SII_CONFIG_JS_USE_CONTEXTGC */
    return obj;
}

static sii_bool
jsFCellString_ToShared(jsFCellString *self, jsFState *in_js, sii_int in_more_capacity)
{
    jsFSharedStringBuffer *new_ssb;
    jsFStringBuffer *buf;
    sii_int self_len, buf_size;

    SII_ASSERT(jsFCellString_IsNormalString(self) || jsFCellString_IsSmallString(self));
    self_len = jsFCellString_Length(self);
    buf_size = SII_MAX(self_len + in_more_capacity, jsFSmallString_BUFFER_SIZE + 1); /* trick to convert SMALL to NORMAL */
    if (!jsFCellString_IsEnoughCapacity(self, in_js, buf_size)) {
        if (!jsFCellString_ReserveCapacity(self, in_js, buf_size)) {
            return sii_false;
        }
    }
    SII_ASSERT(jsFCellString_IsNormalString(self));
    buf = self->u.NormalString.fBuffer;
    new_ssb = jsFSharedStringBuffer_New(in_js);
    if (!new_ssb) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    jsFCell_SetVTable(&self->b, &jsFCellSharedString_gVTable.b);
    self->u.SharedString.fBuffer = new_ssb;
    self->u.SharedString.fOffset = 0;
    new_ssb->fBuffer = buf;
    jsFSharedStringBuffer_SetLength(new_ssb, in_js, self_len);
    new_ssb->fRefCount = 1;
    return sii_true;
}

static sii_bool
jsFCellString_ToConcatenatableShared(jsFCellString *self, jsFState *in_js, sii_int in_more_capacity)
{
    jsFSharedStringBuffer *ssb, *new_ssb;
    jsFStringBuffer *buf;
    sii_wchar *s, *t;
    sii_int self_len, shared_len, buf_size, n;

    SII_ASSERT(jsFCellString_IsSharedString(self));

    self_len = jsFCellString_Length(self);
    ssb = self->u.SharedString.fBuffer;
    shared_len = jsFSharedStringBuffer_GetLength(ssb, in_js);
    if (self->u.SharedString.fOffset + self_len < shared_len) {
        buf_size = SII_MAX(self_len + in_more_capacity, 1);
        buf = jsFStringBuffer_New(in_js, buf_size);
        if (!buf) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        jsFStringBuffer_SetBufferSize(buf, in_js, buf_size);
        new_ssb = jsFSharedStringBuffer_New(in_js);
        if (!new_ssb) {
            jsFStringBuffer_Delete(buf, jsFState_GlobalState(in_js));
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        s = ssb->fBuffer->fBuffer + self->u.SharedString.fOffset;
        t = buf->fBuffer;
        n = self_len;
        jsFCellString_WCAHR_COPY(t, s, n);
        jsFSharedStringBuffer_DecRefCount(ssb, jsFState_GlobalState(in_js));
        self->u.SharedString.fBuffer = new_ssb;
        self->u.SharedString.fOffset = 0;
        new_ssb->fBuffer = buf;
        jsFSharedStringBuffer_SetLength(new_ssb, in_js, self_len);
        new_ssb->fRefCount = 1;
    }
    return sii_true;
}


/* String utilities */

jsFCellString *
jsFCellString_MakeSubstring(jsFCellString *self, jsFState *in_js, sii_int in_head, sii_int in_tail)
{
    jsFCellString *obj;
    jsFSharedStringBuffer *ssb;
    sii_int self_len, len, c;

    self_len = jsFCellString_Length(self);
    if (in_head < 0) {
        in_head = 0;
    } else if (in_head > self_len) {
        in_head = self_len;
    }
    if (in_tail < 0) {
        in_tail = 0;
    } else if (in_tail > self_len) {
        in_tail = self_len;
    }
    if (in_tail < in_head) {
        in_tail = in_head;
    }
    len = in_tail - in_head; SII_ASSERT(len >= 0);

    /* peephole optimization : zero or one character */
    if (len == 1) {
        c = *(jsFCellString_GetBuffer(self) + in_head);
        if (c < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
            return jsFState_StockOneCharString(in_js, c);
        } else {
            return jsFState_NewCellStringChar(in_js, c);
        }
    } else if (len == 0) {
        return jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string);
    }

    if (jsFCellString_IsFixedString(self)) {
        obj = jsFState_NewCellStringSS(in_js, sii_reint_cast(jsFCellFixedString *, self)->fBuffer + in_head, len);
        if (!obj) {
            return sii_nil;
        }
    } else {
        if (!jsFCellString_IsSharedString(self)) {
            if (!jsFCellString_ToShared(self, in_js, 0)) {
                return sii_nil;
            }
        }
        ssb = self->u.SharedString.fBuffer;
        obj = jsFState_NewSharedCellString(in_js);
        if (!obj) {
            return sii_nil;
        }
        obj->fLength = len;
        obj->u.SharedString.fBuffer = ssb;
        obj->u.SharedString.fOffset = self->u.SharedString.fOffset + in_head;
        jsFSharedStringBuffer_IncRefCount(ssb);
    }
    return obj;
}

jsFCellString *
jsFCellString_MakeConcatFCS(jsFCellString *self, jsFState *in_js, jsFCellString *in_right)
{
    jsFCellString *obj;
    jsFSharedStringBuffer *ssb;
    sii_wchar *s, *t;
    sii_int self_len, shared_len, right_len, n;

    self_len = jsFCellString_Length(self);
    right_len = jsFCellString_Length(in_right);
    if (jsFCellString_IsFixedString(self)) {
        obj = jsFState_NewCellString(in_js, self_len + right_len); /* just size, so not need TrimToLength */
        if (!obj) {
            return sii_nil;
        }
        SII_VERIFY(jsFCellString_AppendSS(obj, in_js, sii_reint_cast(jsFCellFixedString *, self)->fBuffer, self_len));
        SII_VERIFY(jsFCellString_AppendSS(obj, in_js, jsFCellString_GetBuffer(in_right), right_len));
    } else {
        if (!jsFCellString_IsSharedString(self)) {
            if (!jsFCellString_ToShared(self, in_js, right_len)) {
                return sii_nil;
            }
        } else {
            if (!jsFCellString_ToConcatenatableShared(self, in_js, right_len)) {
                return sii_nil;
            }
        }
        ssb = self->u.SharedString.fBuffer;
        shared_len = jsFSharedStringBuffer_GetLength(ssb, in_js);
        SII_ASSERT(self->u.SharedString.fOffset + jsFCellString_Length(self) == shared_len);
        n = shared_len + right_len;
        if (!jsFSharedStringBuffer_IsEnoughCapacity(ssb, in_js, n)) {
            /* Ugh!: should compute that thought about margin heuristically */
            if (!jsFSharedStringBuffer_ReserveCapacity(ssb, in_js, n * 2)) {
                return sii_nil;
            }
        }
        obj = jsFState_NewSharedCellString(in_js);
        if (!obj) {
            return sii_nil;
        }
        jsFSharedStringBuffer_SetLength(ssb, in_js, n);
        jsFSharedStringBuffer_IncRefCount(ssb);
        s = jsFCellString_GetBuffer(in_right);
        t = ssb->fBuffer->fBuffer + shared_len;
        n = right_len;
        jsFCellString_WCAHR_COPY(t, s, n);
        if (jsFCellString_IsNormalString(in_right)) {
            jsFStringBuffer_Delete(in_right->u.NormalString.fBuffer, jsFState_GlobalState(in_js));
            jsFCell_SetVTable(&in_right->b, &jsFCellSharedString_gVTable.b);
            in_right->u.SharedString.fBuffer = ssb;
            in_right->u.SharedString.fOffset = self->u.SharedString.fOffset + self_len;
            jsFSharedStringBuffer_IncRefCount(ssb);
        }
        obj->fLength = self_len + right_len;
        obj->u.SharedString.fBuffer = ssb;
        obj->u.SharedString.fOffset = self->u.SharedString.fOffset;
    }
    return obj;
}

jsFCellString *
jsFCellString_MakeXXXCase(jsFCellString *self, jsFState *in_js, sii_uc_toxxx_simple_proc in_proc)
{
    jsFCellString *obj;
    sii_wchar *s, *t;
    sii_int self_len;

    /* ECMA262 says using both the UnicodeData.txt and the SpecialCasings.txt in Unicode. */
    /* But other browsers (except Safari3) use only the UnicodeData.txt. */

    self_len = jsFCellString_Length(self);
    obj = jsFState_NewCellString(in_js, self_len); /* just size, so not need TrimToLength */
    if (!obj) {
        return sii_nil;
    }
    obj->fLength = self_len;
    s = jsFCellString_GetBuffer(self);
    if (jsFCellString_IsNormalString(obj)) {
        t = obj->u.NormalString.fBuffer->fBuffer;
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(obj));
        t = obj->u.SmallString.fBuffer;
    }
    while (self_len-- > 0) {
        *t++ = sii_reint_cast(sii_wchar, (*in_proc)(*s++));
    }
    return obj;
}

jsFCellString *
jsFCellString_MakeTrimmedXXX(jsFCellString *self, jsFState *in_js, jsutil_trim_xxx_proc in_proc)
{
    sii_wchar *s, *t;
    sii_int head, len;

    s = jsFCellString_GetBuffer(self);
    t = s;
    len = jsFCellString_Length(self);
    (*in_proc)(&t, &len);
    head = t - s;
    return jsFCellString_MakeSubstring(self, in_js, head, head + len);
}


SII_PRIVATE SII_ROM sii_byte jsFCellString_gUTF8Decode1stLookupTable[256] = {
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0
};

jsFCellString *
jsFCellString_MakeDecodeURI(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err)
{
    /* ECMA262 3rd 15.1.3.1 decodeURI (encodedURI) and 15.1.3.2 decodeURIComponent (encodedURIComponent)

        return : If it's sii_nil, the reason of error is stored in *out_err.
                    SII_E_GENERIC   : something was faild (maybe out-of-memory)
                    SII_E_EXCEPTION : invalid UTF-8 sequence was included in self
    */

    jsFCellString *obj;
    sii_wchar *s, *t, *head;
    sii_int self_len, c0, c1, c2, u0, u1, u2, u3;

    SII_ASSERT(in_set == jsutil_CTYPE_RESERVED_URI_SET || in_set == jsutil_CTYPE_RESERVED_URI_COMPONENT_SET);

    /* One character is converted into 1 character at the maximum. */
    self_len = jsFCellString_Length(self);
    obj = jsFState_NewCellString(in_js, self_len);
    if (!obj) {
        goto error_exit;
    }
    s = jsFCellString_GetBuffer(self);
    if (jsFCellString_IsNormalString(obj)) {
        head = obj->u.NormalString.fBuffer->fBuffer;
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(obj));
        head = obj->u.SmallString.fBuffer;
    }
    t = head;
    while (self_len-- > 0) {
        c0 = *s++;
        if (c0 == '%') {
            if (self_len < 2) {
                goto exception_exit;
            }
            c1 = *s++;
            c2 = *s++;
            self_len -= 2;
            if (c1 >= 128 || (u1 = sii_uc_ctoi(c1)) >= 16 || c2 >= 128 || (u2 = sii_uc_ctoi(c2)) >= 16) {
                goto exception_exit;
            }

            u0 = (u1 << 4) + u2;
            switch (jsFCellString_gUTF8Decode1stLookupTable[u0]) {
            case 1:
                SII_ASSERT(u0 < 128);
                if (jsutil_is_ctype(u0, in_set)) {
                    *t++ = sii_reint_cast(sii_wchar, c0);
                    *t++ = sii_reint_cast(sii_wchar, c1);
                    *t++ = sii_reint_cast(sii_wchar, c2);
                } else {
                    *t++ = sii_reint_cast(sii_wchar, u0);
                }
                break;
            case 2:
                if (self_len >= 3 && *s++ == '%') {
                    c1 = *s++;
                    c2 = *s++;
                    if (c1 < 128 && (c1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (c2 = sii_uc_ctoi(c2)) < 16) {
                        u1 = (c1 << 4) + c2;
                        if (0x80 <= u1 && u1 <= 0xbf) {
                            *t++ = sii_reint_cast(sii_wchar, ((u0 & 0x1f) << 6) | (u1 & 0x3f));
                            self_len -= 3;
                            break;
                        }
                    }
                }
                goto exception_exit;
            case 3:
                if (self_len >= 6 && *s++ == '%') {
                    c1 = *s++;
                    c2 = *s++;
                    if (c1 < 128 && (c1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (c2 = sii_uc_ctoi(c2)) < 16) {
                        u1 = (c1 << 4) + c2;
                        if (*s++ == '%') {
                            c1 = *s++;
                            c2 = *s++;
                            if (c1 < 128 && (c1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (c2 = sii_uc_ctoi(c2)) < 16) {
                                u2 = (c1 << 4) + c2;
                                if (0x80 <= u2 && u2 <= 0xbf &&
                                        ((u0 == 0xe0 && 0xa0 <= u1 && u1 <= 0xbf) ||
                                        (((0xe1 <= u0 && u0 <= 0xec) || 0xee <= u0) && 0x80 <= u1 && u1 <= 0xbf) ||
                                        (u0 == 0xed && 0x80 <= u1 && u1 <= 0x9f))) {
                                    *t++ = sii_reint_cast(sii_wchar, ((u0 & 0x0f) << 12) | ((u1 & 0x3f) << 6) | (u2 & 0x3f));
                                    self_len -= 6;
                                    break;
                                }
                            }
                        }
                    }
                }
                goto exception_exit;
            case 4:
                if (self_len >= 9 && *s++ == '%') {
                    c1 = *s++;
                    c2 = *s++;
                    if (c1 < 128 && (c1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (c2 = sii_uc_ctoi(c2)) < 16) {
                        u1 = (c1 << 4) + c2;
                        if (*s++ == '%') {
                            c1 = *s++;
                            c2 = *s++;
                            if (c1 < 128 && (c1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (c2 = sii_uc_ctoi(c2)) < 16) {
                                u2 = (c1 << 4) + c2;
                                if (*s++ == '%') {
                                    c1 = *s++;
                                    c2 = *s++;
                                    if (c1 < 128 && (c1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (c2 = sii_uc_ctoi(c2)) < 16) {
                                        u3 = (c1 << 4) + c2;
                                        if (0x80 <= u2 && u2 <= 0xbf && 0x80 <= u3 && u3 <= 0xbf &&
                                                ((u0 == 0xf0 && 0x90 <= u1 && u1 <= 0xbf) ||
                                                (0xf1 <= u0 && u0 <= 0xf3 && 0x80 <= u1 && u1 <= 0xbf) ||
                                                (u0 == 0xf4 && 0x80 <= u1 && u1 <= 0x8f))) {
                                            *t++ = sii_reint_cast(sii_wchar, (((u0 & 0x07) << 8) | ((u1 & 0x3f) << 2) | ((u2 & 0x30) >> 4)) + 0xd7c0);
                                            *t++ = sii_reint_cast(sii_wchar, (((u2 & 0x0f) << 6) | (u3 & 0x3f)) + 0xdc00);
                                            self_len -= 9;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                goto exception_exit;
            default:
                goto exception_exit;
            }
        } else {
            *t++ = sii_reint_cast(sii_wchar, c0);
        }
    }
    obj->fLength = t - head;
    jsFCellString_TrimToLength(obj, in_js);
    return obj;

error_exit:
    *out_err = SII_E_GENERIC;
    return sii_nil;
exception_exit:
    *out_err = SII_E_EXCEPTION;
    return sii_nil;
}

SII_PRIVATE SII_ROM sii_byte jsFCellString_gUTF8Encode1stLookupTable[256] = {
    1,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,4,4,4,4,0,0,0,0,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3
};

jsFCellString *
jsFCellString_MakeEncodeURI(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err)
{
    /* ECMA262 3rd 15.1.3.3 encodeURI (uri) and 15.1.3.4 encodeURIComponent (uriComponent)

        return : If it's sii_nil, the reason of error is stored in *out_err.
                    SII_E_GENERIC   : something was faild (maybe out-of-memory)
                    SII_E_EXCEPTION : invalid surrogate-pair was included in in_s
    */

    jsFCellString *obj;
    sii_wchar *s, *t, *head;
    sii_int self_len, c0, c1, u;

    SII_ASSERT(in_set == jsutil_CTYPE_UNESCAPED_URI_SET || in_set == jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET);

    /* One character is converted into 9 characters at the maximum. */
    self_len = jsFCellString_Length(self);
    obj = jsFState_NewCellString(in_js, self_len * 9);
    if (!obj) {
        goto error_exit;
    }
    s = jsFCellString_GetBuffer(self);
    if (jsFCellString_IsNormalString(obj)) {
        head = obj->u.NormalString.fBuffer->fBuffer;
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(obj));
        head = obj->u.SmallString.fBuffer;
    }
    t = head;
    while (self_len-- > 0) {
        c0 = *s++;
        if (c0 < 128 && jsutil_is_ctype(c0, in_set)) {
            *t++ = sii_reint_cast(sii_wchar, c0);
        } else {
            switch (jsFCellString_gUTF8Encode1stLookupTable[c0 >> 8]) {
            case 1:
                if (c0 < 128) {
                    *t++ = '%';
                    *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(c0 >> 4));
                    *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(c0 & 0x0f));
                    break;
                }
                /* fall through */
            case 2:
                u = (c0 >> 6) | 0xc0;
                *t++ = '%';
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                u = (c0 & 0x3f) | 0x80;
                *t++ = '%';
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                break;
            case 3:
                u = (c0 >> 12) | 0xe0;
                *t++ = '%';
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                u = ((c0 & 0x0fc0) >> 6) | 0x80;
                *t++ = '%';
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                u = (c0 & 0x3f) | 0x80;
                *t++ = '%';
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                break;
            case 4:
                if (self_len >= 1) {
                    c1 = *s++;
                    self_len--;
                    if (0xdc00 <= c1 && c1 <= 0xdfff) {
                        c0 = (c0 & 0x03ff) + 0x0040;
                        u = (c0 >> 8) | 0xf0;
                        *t++ = '%';
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                        u = ((c0 & 0x00fc) >> 2) | 0x80;
                        *t++ = '%';
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                        u = ((c0 & 0x0003) << 4) | ((c1 & 0x03c0) >> 6) | 0x80;
                        *t++ = '%';
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                        u = (c1 & 0x3f) | 0x80;
                        *t++ = '%';
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u >> 4));
                        *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(u & 0x0f));
                        break;
                    }
                }
                goto exception_exit;
            default:
                goto exception_exit;
            }
        }
    }
    obj->fLength = t - head;
    jsFCellString_TrimToLength(obj, in_js);
    return obj;

error_exit:
    *out_err = SII_E_GENERIC;
    return sii_nil;
exception_exit:
    *out_err = SII_E_EXCEPTION;
    return sii_nil;
}

jsFCellString *
jsFCellString_MakeEscape(jsFCellString *self, jsFState *in_js)
{
    /* ECMA262 3rd B.2.1 escape (string) */

    jsFCellString *obj;
    sii_wchar *s, *t, *head;
    sii_int self_len, c;

    /* One character is converted into 6 characters at the maximum. */
    self_len = jsFCellString_Length(self);
    obj = jsFState_NewCellString(in_js, self_len * 6);
    if (!obj) {
        return sii_nil;
    }
    s = jsFCellString_GetBuffer(self);
    if (jsFCellString_IsNormalString(obj)) {
        head = obj->u.NormalString.fBuffer->fBuffer;
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(obj));
        head = obj->u.NormalString.fBuffer->fBuffer;
    }
    t = head;
    while (self_len-- > 0) {
        c = *s++;
        /* Note; It's converted into %xy and %uwxyz in ECMA262 3rd. But It's converted into %XY and %uWXYZ
        in the other browsers(Firefox3, IE7, Safari3 and Opera9). */
        if (c < 128 && jsutil_is_ctype(c, jsutil_CTYPE_UNESCAPED_CHAR)) {
            *t++ = sii_reint_cast(sii_wchar, c);
        } else if (c < 256) {
            *t++ = '%';
            *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(c >> 4));
            *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(c & 0x0f));
        } else {
            *t++ = '%';
            *t++ = 'u';
            *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(c >> 12));
            *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper((c >> 8) & 0x0f));
            *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper((c >> 4) & 0x0f));
            *t++ = sii_reint_cast(sii_wchar, sii_uc_itoc_upper(c & 0x0f));
        }
    }
    obj->fLength = t - head;
    jsFCellString_TrimToLength(obj, in_js);
    return obj;
}

jsFCellString *
jsFCellString_MakeUnescape(jsFCellString *self, jsFState *in_js)
{
    /* ECMA262 3rd B.2.2 unescape (string) */

    jsFCellString *obj;
    sii_wchar *s, *t, *head;
    sii_int self_len, c0, c1, c2, c3, c4, c5, u1, u2, u3, u4;

    /* One character is converted into 1 character at the maximum. */
    self_len = jsFCellString_Length(self);
    obj = jsFState_NewCellString(in_js, self_len);
    if (!obj) {
        return sii_nil;
    }
    s = jsFCellString_GetBuffer(self);
    if (jsFCellString_IsNormalString(obj)) {
        head = obj->u.NormalString.fBuffer->fBuffer;
    } else {
        SII_ASSERT(jsFCellString_IsSmallString(obj));
        head = obj->u.SmallString.fBuffer;
    }
    t = head;
    while (self_len-- > 0) {
        c0 = *s++;
        if (c0 == '%' && self_len >= 2) {
            c1 = *s;
            c2 = *(s + 1);
            if (c1 < 128 && (u1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (u2 = sii_uc_ctoi(c2)) < 16) {
                *t++ = sii_reint_cast(sii_wchar, (u1 << 4) | u2);
                self_len -= 2;
                s += 2;
                continue;
            } else if (c1 == 'u' && self_len >= 5) {
                c3 = *(s + 2);
                c4 = *(s + 3);
                c5 = *(s + 4);
                if (c2 < 128 && (u1 = sii_uc_ctoi(c2)) < 16 && c3 < 128 && (u2 = sii_uc_ctoi(c3)) < 16 &&
                        c4 < 128 && (u3 = sii_uc_ctoi(c4)) < 16 && c5 < 128 && (u4 = sii_uc_ctoi(c5)) < 16) {
                    *t++ = sii_reint_cast(sii_wchar, (u1 << 12) | (u2 << 8) | (u3 << 4) | u4);
                    self_len -= 5;
                    s += 5;
                    continue;
                }
            }

        }
        *t++ = sii_reint_cast(sii_wchar, c0);
    }
    obj->fLength = t - head;
    jsFCellString_TrimToLength(obj, in_js);
    return obj;
}

/* We cannot use sii_uc_strncmp() because a primitive string can include '\0' in ECMA-262 3rd. */
static sii_int
jsFCellString_strncmp(sii_wchar *in_s, sii_wchar *in_t, sii_int in_n)
{
    sii_int c0, c1;

    SII_ASSERT(in_n >= 0);

    while (in_n-- > 0) {
        c0 = *in_s++;
        c1 = *in_t++;
        if (c0 != c1) {
            return (c0 - c1);
        }
    }
    return 0;
}

sii_int
jsFCellString_LocaleCompare(jsFCellString *self, jsFCellString *in_s)
{
    /* Ugh!: should take care of locale? */

    sii_int self_len, s_len, n;
    sii_wchar *s, *t;

    self_len = jsFCellString_Length(self);
    s_len = jsFCellString_Length(in_s);
    s = jsFCellString_GetBuffer(self);
    t = jsFCellString_GetBuffer(in_s);
    if (self_len > s_len) {
        n = jsFCellString_strncmp(s, t, s_len);
        if (n == 0) {
            n = *(s + s_len);
        }
    } else if (self_len < s_len) {
        n = jsFCellString_strncmp(s, t, self_len);
        if (n == 0) {
            n = -(*(t + self_len));
        }
    } else {
        n = jsFCellString_strncmp(s, t, self_len);
    }
    return n;
}

sii_bool
jsFCellString_EqualFCS(jsFCellString *self, jsFCellString *in_s)
{
    sii_wchar *s, *t;
    sii_int len;

    if (jsFCellString_IsFixedString(self) && jsFCellString_IsFixedString(in_s)) {
        return self == in_s;
    } else {
        /* peephole optimization, same as sii_uc_ss_streq_ss() */
        len = jsFCellString_Length(self);
        if (len != jsFCellString_Length(in_s)) {
            return sii_false;
        }
        s = jsFCellString_GetBuffer(self);
        t = jsFCellString_GetBuffer(in_s);
        while (len-- > 0) {
            if (*s++ != *t++) {
                return sii_false;
            }
        }
        return sii_true;
    }
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFCellString_IsFixedString(jsFCellString *self)
{
    return jsFCellString_IsFixedString_(self);
}

sii_bool
jsFCellString_IsNormalString(jsFCellString *self)
{
    return jsFCellString_IsNormalString_(self);
}

sii_bool
jsFCellString_IsSmallString(jsFCellString *self)
{
    return jsFCellString_IsSmallString_(self);
}

sii_bool
jsFCellString_IsSharedString(jsFCellString *self)
{
    return jsFCellString_IsSharedString_(self);
}

sii_int
jsFCellString_Length(jsFCellString *self)
{
    return jsFCellString_Length_(self);
}

sii_wchar *
jsFCellString_GetBuffer(jsFCellString *self)
{
    return jsFCellString_GetBuffer_(self);
}

sii_int
jsFCellString_FixedStringHash(jsFCellString *self)
{
    SII_ASSERT(jsFCellString_IsFixedString(self));
    return jsFCellString_FixedStringHash_(self);
}

sii_bool
jsFCellString_AppendCS(jsFCellString *self, jsFState *in_js, sii_wchar *in_s)
{
    return jsFCellString_AppendCS_(self, in_js, in_s);
}

sii_bool
jsFCellString_AppendCSA(jsFCellString *self, jsFState *in_js, sii_char *in_s)
{
    return jsFCellString_AppendCSA_(self, in_js, in_s);
}

sii_bool
jsFCellString_AppendFCS(jsFCellString *self, jsFState *in_js, jsFCellString *in_s)
{
    return jsFCellString_AppendFCS_(self, in_js, in_s);
}

jsFCellString *
jsFCellString_MakeLowerCase(jsFCellString *self, jsFState *in_js)
{
    return jsFCellString_MakeLowerCase_(self, in_js);
}

jsFCellString *
jsFCellString_MakeUpperCase(jsFCellString *self, jsFState *in_js)
{
    return jsFCellString_MakeUpperCase_(self, in_js);
}

jsFCellString *
jsFCellString_MakeTrimmed(jsFCellString *self, jsFState *in_js)
{
    return jsFCellString_MakeTrimmed_(self, in_js);
}

jsFCellString *
jsFCellString_MakeTrimmedLeft(jsFCellString *self, jsFState *in_js)
{
    return jsFCellString_MakeTrimmedLeft_(self, in_js);
}

jsFCellString *
jsFCellString_MakeTrimmedRight(jsFCellString *self, jsFState *in_js)
{
    return jsFCellString_MakeTrimmedRight_(self, in_js);
}

sii_bool
jsFCellString_EqualSS(jsFCellString *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_EqualSS_(self, in_s, in_len);
}

sii_bool
jsFCellString_EqualCS(jsFCellString *self, sii_wchar *in_s)
{
    return jsFCellString_EqualCS_(self, in_s);
}

jsFCellString *
jsFState_NewCellFixedStringCS(jsFState *self, sii_wchar *in_s)
{
    return jsFState_NewCellFixedStringCS_(self, in_s);
}

jsFCellString *
jsFState_NewCellFixedStringCSA(jsFState *self, sii_char *in_s)
{
    return jsFState_NewCellFixedStringCSA_(self, in_s);
}

jsFCellString *
jsFState_NewCellFixedStringFS(jsFState *self, FString *in_s)
{
    return jsFState_NewCellFixedStringFS_(self, in_s);
}

jsFCellString *
jsFState_NewCellFixedStringFCS(jsFState *self, jsFCellString *in_s)
{
    SII_ASSERT_MSG(!jsFCellString_IsFixedString(in_s), "Do not call this function for speed efficiency.");
    return jsFState_NewCellFixedStringFCS_(self, in_s);
}

jsFCellString *
jsFState_NewCellStringCS(jsFState *self, sii_wchar *in_s)
{
    return jsFState_NewCellStringCS_(self, in_s);
}

jsFCellString *
jsFState_NewCellStringCSA(jsFState *self, sii_char *in_s)
{
    return jsFState_NewCellStringCSA_(self, in_s);
}

#endif


/*                 */
/* jsFSubStringSet */
/*                 */

#define jsFSubStringSet_INIT_BUFSIZE 16

#define jsFSubStringSet_GetBufferSize_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), (self)->fBuffer))
#define jsFSubStringSet_SetBufferSize_(self, js, sz) FBag_SetItemUserData(jsFState_GlobalBag(js), (self)->fBuffer, sii_reint_cast(sii_opaque, sz))

#ifdef SII_CONFIG_DEBUG

static sii_int
jsFSubStringSet_GetBufferSize(jsFSubStringSet *self, jsFState *in_js)
{
    SII_ASSERT(self->fBuffer);
    return jsFSubStringSet_GetBufferSize_(self, in_js);
}

static void
jsFSubStringSet_SetBufferSize(jsFSubStringSet *self, jsFState *in_js, sii_int in_sz)
{
    SII_ASSERT(self->fBuffer);
    jsFSubStringSet_SetBufferSize_(self, in_js, in_sz);
}

#else
#define jsFSubStringSet_GetBufferSize(self, js) jsFSubStringSet_GetBufferSize_(self, js)
#define jsFSubStringSet_SetBufferSize(self, js, sz) jsFSubStringSet_SetBufferSize_(self, js, sz)
#endif

sii_bool
jsFSubStringSet_Initialize(jsFSubStringSet *self, jsFState *in_js)
{
    self->fBuffer = sii_nil;
    self->fCurrentLength = 0;
    self->fTotalChars = 0;
    return sii_true;
}

void
jsFSubStringSet_Finalize(jsFSubStringSet *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

sii_bool
jsFSubStringSet_Append(jsFSubStringSet *self, jsFState *in_js, jsFCellString *in_s, sii_int in_head, sii_int in_tail)
{
    void *p;
    sii_int sz;
    jsFSubStringItem *item;

    if (!self->fBuffer) {
        sz = jsFSubStringSet_INIT_BUFSIZE;
        p = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        jsFSubStringSet_SetBufferSize(self, in_js, sz);
    } else {
        sz = jsFSubStringSet_GetBufferSize(self, in_js);
        if (self->fCurrentLength == sz) {
            sz *= 2;   /* Ugh: should use symbol */
            p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
            if (!p) {
                jsFState_SetLastError(in_js, jsFState_E_FATAL);
                return sii_false;
            }
            self->fBuffer = p;
            jsFSubStringSet_SetBufferSize(self, in_js, sz);
        }
    }
    item = &self->fBuffer[self->fCurrentLength++];
    item->fString = in_s;
    item->fHead = in_head;
    item->fTail = in_tail;
    self->fTotalChars += in_tail - in_head;
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFSubStringSet_Inertize(jsFSubStringSet *self)
{
    jsFSubStringSet_Inertize_(self);
}

#endif

