/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_STRING_H
#define SII_STRING_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_MEMORY_H
#include <sii/memory.h>
#endif
#ifndef SII_UNICODE_H
#include <sii/clib.h>
#endif
#ifndef SII_UNICODE_H
#include <sii/unicode.h>
#endif

SII_BEGIN_C_LINKAGE

/* FString */

/* Note;
    In fact FString * is equivalent to sii_wchar. But the external modules must not assume it.
    There is FStringEntity for internal implementation. So the external modules must not use FStringEntity and FStringEntity_xxx().
    However, they are defined for efficiency in here.
*/

struct FString_ {
    sii_wchar fString[128];    /* This is for debuggers */
};
typedef struct FString_ FString;

struct FStringEntity_ {
    sii_int fLength;
    FString fString; /* Must be tail because it's variable length */
};
typedef struct FStringEntity_ FStringEntity;

#define FStringEntity_ToFString_(self) (&((self)->fString))
#define FStringEntity_Length_(self) ((self)->fLength)
#define FStringEntity_SetLength_(self, len) ((self)->fLength = (len))
#define FStringEntity_GetBuffer_(self) sii_reint_cast(sii_wchar *, &((self)->fString))
#define FString_ToFStringEntity_(self) sii_reint_cast(FStringEntity *, sii_reint_cast(sii_byte *, (self)) - SII_OFFSETOF(FStringEntity, fString))

#ifdef SII_CONFIG_DEBUG
FString *FStringEntity_ToFString(FStringEntity *self);
sii_int FStringEntity_Length(FStringEntity *self);
void FStringEntity_SetLength(FStringEntity *self, sii_int in_len);
sii_wchar *FStringEntity_GetBuffer(FStringEntity *self);
FStringEntity *FString_ToFStringEntity(FString *self);
#else
#define FStringEntity_ToFString(self) FStringEntity_ToFString_(self)
#define FStringEntity_Length(self) FStringEntity_Length_(self)
#define FStringEntity_SetLength(self, len) FStringEntity_SetLength_(self, len)
#define FStringEntity_GetBuffer(self) FStringEntity_GetBuffer_(self)
#define FString_ToFStringEntity(self) FString_ToFStringEntity_(self)
#endif

FString *FString_NewSS(sii_wchar *in_s, sii_int in_len);
FString *FString_NewSSA(sii_char *in_s, sii_int in_len);
#define FString_Delete_(self) sii_memory_free(FString_ToFStringEntity(self))
#define FString_Length(self) FStringEntity_Length(FString_ToFStringEntity(self))
#define FString_GetBuffer_(self) sii_reint_cast(sii_wchar *, (self))
#define FString_NewCS(s) FString_NewSS((s), sii_uc_strlen((s)))
#define FString_NewCSA(s) FString_NewSSA((s), sii_ac_strlen((s)))
#define FString_NewFS(s) FString_NewSS(FString_GetBuffer(s), FString_Length(s))
#define FString_CharAt(self, in_offset) (*(FString_GetBuffer(self) + (in_offset)))
#define FString_EqualSS(self, s, nchars) sii_uc_ss_streq_ss(FString_GetBuffer(self), FString_Length(self), (s), (nchars))
#define FString_EqualCS(self, s) FString_EqualSS((self), (s), sii_uc_strlen((s)))
#define FString_EqualFS(self, s) sii_uc_ss_streq_ss(FString_GetBuffer(self), FString_Length(self), FString_GetBuffer(s), FString_Length(s))
FString *FString_MakeSubstring(FString *self, sii_int in_head, sii_int in_tail);
sii_int FString_IndexOfFS(FString *self, FString *in_s, sii_int in_pos);
sii_int FString_LastIndexOfFS(FString *self, FString *in_s, sii_int in_pos);
sii_int FString_LocaleCompareFS(FString *self, FString *in_s);
FString *FString_MakeLowerCase_Simple(FString *self);
FString *FString_MakeUpperCase_Simple(FString *self);
FString *FString_MakeLowerCase_Full(FString *self);
FString *FString_MakeUpperCase_Full(FString *self);

#ifdef SII_CONFIG_DEBUG
void FString_Delete(FString *self);
sii_wchar *FString_GetBuffer(FString *self);
#else
#define FString_Delete(self) FString_Delete_(self)
#define FString_GetBuffer(self) FString_GetBuffer_(self)
#endif


/* FStringBuilder */

struct FStringBuilder_ {
    FStringEntity *fStringEntity;
    sii_int fBufferSize;
};
typedef struct FStringBuilder_ FStringBuilder;

sii_bool FStringBuilder_Initialize(FStringBuilder *self);
void FStringBuilder_Finalize(FStringBuilder *self);
sii_bool FStringBuilder_EnsureCapacity(FStringBuilder *self, sii_int in_new_capacity);
#define FStringBuilder_Length(self) ((self)->fStringEntity ? FStringEntity_Length((self)->fStringEntity) : 0)
sii_bool FStringBuilder_AppendChar(FStringBuilder *self, sii_int in_c);
sii_bool FStringBuilder_AppendSS(FStringBuilder *self, sii_wchar *in_s, sii_int in_len);
sii_bool FStringBuilder_AppendSSA(FStringBuilder *self, sii_char *in_s, sii_int in_len);
#define FStringBuilder_AppendCS(self, in_s) FStringBuilder_AppendSS((self), in_s, sii_uc_strlen(in_s))
#define FStringBuilder_AppendCSA(self, in_s) FStringBuilder_AppendSSA((self), in_s, sii_ac_strlen(in_s))
#define FStringBuilder_AppendFS(self, in_s) FStringBuilder_AppendSS((self), FString_GetBuffer(in_s), FString_Length(in_s))
sii_bool FStringBuilder_AppendInt(FStringBuilder *self, sii_int in_n);
FString *FStringBuilder_ExportString(FStringBuilder *self);
FString *FStringBuilder_ToString(FStringBuilder *self);

SII_END_C_LINKAGE

#endif
