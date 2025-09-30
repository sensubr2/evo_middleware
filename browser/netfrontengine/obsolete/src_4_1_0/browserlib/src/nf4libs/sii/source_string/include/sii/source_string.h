/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_SOURCE_STRING_H
#define SII_SOURCE_STRING_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_STRING_H
#include <sii/string.h>
#endif

SII_BEGIN_C_LINKAGE


struct FSourceStringFragment_ {
    FString *fString;
};
typedef struct FSourceStringFragment_ FSourceStringFragment;

struct FSourceString_ {
    FList fFragmentList;
    FSourceStringFragment *fFirstFragment;
    sii_int fLength;
    sii_int fOffset;
    sii_wchar fUngottenChar[2];
    sii_int fUngottenCharLength;
};
typedef struct FSourceString_ FSourceString;

#define FSourceString_Length_(self) ((self)->fLength)
#define FSourceString_HasContent_(self) (FSourceString_Length(self) != 0)
#define FSourceString_HasUngottenChar_(self) ((self)->fUngottenCharLength != 0)

sii_bool FSourceString_Initialize(FSourceString *in_obj, FVarBag *in_varbag);
void FSourceString_Finalize(FSourceString *self);
sii_bool FSourceString_Append(FSourceString *self, FString *in_s);
sii_int FSourceString_PeekChar(FSourceString *self);
sii_int FSourceString_GetChar(FSourceString *self);
void FSourceString_UngetChar(FSourceString *self, sii_wchar in_c);
sii_int FSourceString_Consume(FSourceString *self);

#ifdef SII_CONFIG_DEBUG
sii_int FSourceString_Length(FSourceString *self);
sii_bool FSourceString_HasContent(FSourceString *self);
sii_bool FSourceString_HasUngottenChar(FSourceString *self);
#else
#define FSourceString_Length(self) FSourceString_Length_(self)
#define FSourceString_HasContent(self) FSourceString_HasContent_(self)
#define FSourceString_HasUngottenChar(self) FSourceString_HasUngottenChar_(self)
#endif

SII_END_C_LINKAGE

#endif
