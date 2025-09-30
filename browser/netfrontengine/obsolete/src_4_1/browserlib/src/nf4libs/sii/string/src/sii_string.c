/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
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


#ifdef SII_CONFIG_DEBUG
FString *
FStringEntity_ToFString(FStringEntity *self)
{
    return FStringEntity_ToFString_(self);
}

sii_int
FStringEntity_Length(FStringEntity *self)
{
    return FStringEntity_Length_(self);
}

void
FStringEntity_SetLength(FStringEntity *self, sii_int in_len)
{
    FStringEntity_SetLength_(self, in_len);
}

sii_wchar *
FStringEntity_GetBuffer(FStringEntity *self)
{
    return FStringEntity_GetBuffer_(self);
}

FStringEntity *
FString_ToFStringEntity(FString *self)
{
    return FString_ToFStringEntity_(self);
}
#endif


FString *
FString_NewSS(sii_wchar *in_s, sii_int in_len)
{
    FStringEntity *obj;
    FString *fs;
    sii_wchar *s;

    SII_ASSERT(in_len >= 0);
    obj = sii_memory_alloc(SII_OFFSETOF(FStringEntity, fString) + (in_len + 1) * sii_sizeof(sii_wchar));
    if (!obj) {
        return sii_nil;
    }
    FStringEntity_SetLength(obj, in_len);
    fs = FStringEntity_ToFString(obj);
    s = FString_GetBuffer(fs);
    sii_memcpy(s, in_s, in_len * sii_sizeof(sii_wchar));
    *(s + in_len) = '\0';
    return fs;
}

FString *
FString_NewSSA(sii_char *in_s, sii_int in_len)
{
    /* New FString from ascii substring (in_s, in_len). The substring must contain only 0x00--0x7F. */

    FStringEntity *obj;
    FString *fs;
    sii_wchar *s;

    SII_ASSERT(in_len >= 0);
    obj = sii_memory_alloc(SII_OFFSETOF(FStringEntity, fString) + (in_len + 1) * sii_sizeof(sii_wchar));
    if (!obj) {
        return sii_nil;
    }
    FStringEntity_SetLength(obj, in_len);
    fs = FStringEntity_ToFString(obj);
    s = FString_GetBuffer(fs);
    while (in_len-- > 0) {
        SII_ASSERT((*in_s & ~0x7F) == 0);
        *s++ = *in_s++;
    }
    *s = '\0';
    return fs;
}

FString *
FString_MakeSubstring(FString *self, sii_int in_head, sii_int in_tail)
{
    sii_int len;

    len = FString_Length(self);
    if (in_tail < in_head) {
        in_tail = in_head;
    } else {
        if (in_head < 0) {
            in_head = 0;
        } else if (in_head > len) {
            in_head = len;
        }
        if (in_tail < 0) {
            in_tail = 0;
        } else if (in_tail > len) {
            in_tail = len;
        }
    }
    SII_ASSERT(in_tail <= in_tail && SII_IF_THEN(in_tail < in_head, 0 <= in_head && in_head <= len && 0 <= in_tail && in_tail <= len));
    if (in_head == in_tail) {
        return FString_NewSS(sii_nil, 0);
    } else {
        return FString_NewSS(FString_GetBuffer(self) + in_head, in_tail - in_head);
    }
}

sii_int
FString_IndexOfFS(FString *self, FString *in_s, sii_int in_pos)
{
    sii_int len_self, len_s;
    sii_uc_split_ss ss[2];

    len_self = FString_Length(self);
    len_s = FString_Length(in_s);
    in_pos = SII_MIN(SII_MAX(in_pos, 0), len_self);
    if (len_s == 0) {
        return in_pos;
    }
    if (in_pos + len_s > len_self) {
        return -1;
    }

    SII_UC_SPLIT_SS_SET(ss[0], FString_GetBuffer(self) + in_pos, len_self - in_pos);
    if (sii_uc_splbefore_ss(ss, FString_GetBuffer(in_s), len_s)) {
        return ss[1].chars + in_pos;
    } else {
        return -1;
    }
}

sii_int
FString_LastIndexOfFS(FString *self, FString *in_s, sii_int in_pos)
{
    sii_int len_self, len_s;
    sii_wchar *s, *t;

    len_self = FString_Length(self);
    len_s = FString_Length(in_s);
    in_pos = SII_MIN(SII_MAX(in_pos, 0), len_self);
    if (len_s == 0) {
        return in_pos;
    }
    if (len_s > len_self) {
        return -1;
    }

    s = FString_GetBuffer(self);
    t = s + in_pos;
    if (t + len_s > s + len_self) {
        t = s + len_self - len_s;
    }
    while (t >= s) {
        if (sii_uc_ss_streq_ss(t, len_s, FString_GetBuffer(in_s), len_s)) {
            return t - s;
        }
        --t;
    }
    return -1;
}

sii_int
FString_LocaleCompareFS(FString *self, FString *in_s)
{
    /* Ugh!: should take care of locale? */
    return sii_uc_strcmp(FString_GetBuffer(self), FString_GetBuffer(in_s));
}

FString *
FString_MakeLowerCase_Simple(FString *self)
{
    FStringEntity *obj;
    FString *fs;
    sii_wchar *s, *t;
    sii_int len, c;

    len = FString_Length(self);
    obj = sii_memory_alloc(SII_OFFSETOF(FStringEntity, fString) + (len + 1) * sii_sizeof(sii_wchar));
    if (!obj) {
        return sii_nil;
    }
    FStringEntity_SetLength(obj, len);
    fs = FStringEntity_ToFString(obj);
    t = FString_GetBuffer(fs);
    s = FString_GetBuffer(self);
    while (len-- > 0) {
        c = *s++;
        if (c < 256) {
            /* sii_uc_tolower_simple() covers range of latin1, but to eliminate overhead of function call. */
            *t++ = sii_reint_cast(sii_wchar, sii_uc_tolower_latin1(c));
        } else {
            *t++ = sii_reint_cast(sii_wchar, sii_uc_tolower_simple(c));
        }
    }
    *t = '\0';
    return fs;
}

FString *
FString_MakeUpperCase_Simple(FString *self)
{
    FStringEntity *obj;
    FString *fs;
    sii_wchar *s, *t;
    sii_int len, c;

    len = FString_Length(self);
    obj = sii_memory_alloc(SII_OFFSETOF(FStringEntity, fString) + (len + 1) * sii_sizeof(sii_wchar));
    if (!obj) {
        return sii_nil;
    }
    FStringEntity_SetLength(obj, len);
    fs = FStringEntity_ToFString(obj);
    t = FString_GetBuffer(fs);
    s = FString_GetBuffer(self);
    while (len-- > 0) {
        c = *s++;
        if (c < 256) {
            /* sii_uc_toupper_simple() covers range of latin1, but to eliminate overhead of function call. */
            *t++ = sii_reint_cast(sii_wchar, sii_uc_toupper_latin1(c));
        } else {
            *t++ = sii_reint_cast(sii_wchar, sii_uc_toupper_simple(c));
        }
    }
    *t = '\0';
    return fs;
}

FString *
FString_MakeLowerCase_Full(FString *self)
{
    FStringEntity *obj;
    FString *fs;
    sii_wchar *s, *t;
    sii_int len, c;
    sii_wchar w[3];

    len = FString_Length(self);
    s = FString_GetBuffer(self);
    /* One character is expanded 3 characters at the maximum. */
    obj = sii_memory_alloc(SII_OFFSETOF(FStringEntity, fString) + (len * 3 + 1) * sii_sizeof(sii_wchar));
    if (!obj) {
        return sii_nil;
    }
    fs = FStringEntity_ToFString(obj);
    t = FString_GetBuffer(fs);
    if (len == 0) {
        FStringEntity_SetLength(obj, 0);
        *t = '\0';
        return fs; /* not need shrinking buffer */
    }
    c = *s++; len--;
    if (c < 128) {
        /* sii_uc_tolower_full() covers range of ASCII, but to eliminate overhead of function call. */
        *t++ = sii_reint_cast(sii_wchar, sii_uc_tolower_latin1(c));
    } else {
        w[0] = 0; w[1] = sii_reint_cast(sii_wchar, c); w[2] = *s; /* If len is 1, w[2] is 0. */
        /* Ugh!: should take care of locale? */
        t += sii_uc_tolower_full(w, 0, t);
    }
    while (len-- > 0) {
        c = *s++;
        if (c < 128) {
            /* sii_uc_tolower_full() covers range of ASCII, but to eliminate overhead of function call. */
            *t++ = sii_reint_cast(sii_wchar, sii_uc_tolower_latin1(c));
        } else {
            /* Ugh!: should take care of locale? */
            t += sii_uc_tolower_full(s - 2, 0, t); /* When s[-1] is tail character, s[0] is 0. */
        }
    }
    *t = '\0';
    len = t - FString_GetBuffer(fs);
    FStringEntity_SetLength(obj, len);
    obj = sii_memory_realloc(obj, SII_OFFSETOF(FStringEntity, fString) + (len + 1) * sii_sizeof(sii_wchar));
    SII_ASSERT(obj); /* We assume that the shrinkage never fail. */
    return FStringEntity_ToFString(obj);
}

FString *
FString_MakeUpperCase_Full(FString *self)
{
    FStringEntity *obj;
    FString *fs;
    sii_wchar *s, *t;
    sii_int len, c;
    sii_wchar w[3];

    len = FString_Length(self);
    s = FString_GetBuffer(self);
    /* One character is expanded 3 characters at the maximum. */
    obj = sii_memory_alloc(SII_OFFSETOF(FStringEntity, fString) + (len * 3 + 1) * sii_sizeof(sii_wchar));
    if (!obj) {
        return sii_nil;
    }
    fs = FStringEntity_ToFString(obj);
    t = FString_GetBuffer(fs);
    if (len == 0) {
        FStringEntity_SetLength(obj, 0);
        *t = '\0';
        return fs; /* not need shrinking buffer */
    }
    c = *s++; len--;
    if (c < 128) {
        /* sii_uc_toupper_full() covers range of ASCII, but to eliminate overhead of function call. */
        *t++ = sii_reint_cast(sii_wchar, sii_uc_toupper_latin1(c));
    } else {
        w[0] = 0; w[1] = sii_reint_cast(sii_wchar, c); w[2] = *s; /* If len is 1, w[2] is 0. */
        /* Ugh!: should take care of locale? */
        t += sii_uc_toupper_full(w, 0, t);
    }
    while (len-- > 0) {
        c = *s++;
        if (c < 128) {
            /* sii_uc_toupper_full() covers range of ASCII, but to eliminate overhead of function call. */
            *t++ = sii_reint_cast(sii_wchar, sii_uc_toupper_latin1(c));
        } else {
            /* Ugh!: should take care of locale? */
            t += sii_uc_toupper_full(s - 2, 0, t); /* When s[-1] is tail character, s[0] is 0. */
        }
    }
    *t = '\0';
    len = t - FString_GetBuffer(fs);
    FStringEntity_SetLength(obj, len);
    obj = sii_memory_realloc(obj, SII_OFFSETOF(FStringEntity, fString) + (len + 1) * sii_sizeof(sii_wchar));
    SII_ASSERT(obj); /* We assume that the shrinkage never fail. */
    return FStringEntity_ToFString(obj);
}

#ifdef SII_CONFIG_DEBUG
void
FString_Delete(FString *self)
{
    FString_Delete_(self);
}

sii_wchar *
FString_GetBuffer(FString *self)
{
    return FString_GetBuffer_(self);
}
#endif
