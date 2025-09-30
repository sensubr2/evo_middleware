/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/source_string.h>

/*
 * + SourceString is expected to:
 *   + support stream-like read interface (getc, ungetc).
 *   + support string fragments (non-contiguous strings).
 *   + support inclusions.
 *   + support line numbers.
 */

sii_bool
FSourceString_Initialize(FSourceString *in_obj, FVarBag *in_varbag)
{
    if (!FList_Initialize(&in_obj->fFragmentList, in_varbag))
        return sii_false;
    in_obj->fFirstFragment = sii_nil;
    in_obj->fLength = 0;
    in_obj->fOffset = 0;
    in_obj->fUngottenCharLength = 0;
    return sii_true;
}

void
FSourceString_Finalize(FSourceString *self)
{
    FSourceStringFragment *fragment;

    for (;;) {
        fragment = FList_First(&self->fFragmentList);
        if (!fragment) {
            break;
        }
        FString_Delete(fragment->fString);
        FList_DeleteItem(&self->fFragmentList, fragment);
    }
    FList_Finalize(&self->fFragmentList);
}

/* DD: Should FSourceString_Append() adopt in_s or make a copy of it? */
sii_bool
FSourceString_Append(FSourceString *self, FString *in_s)
{
    FSourceStringFragment *fragment;

    fragment = FList_NewItem(&self->fFragmentList, sii_sizeof(*fragment));
    if (!fragment) {
        return sii_false;
    }
    fragment->fString = in_s;
    if (!self->fFirstFragment) {
        SII_ASSERT(FList_IsEmpty(&self->fFragmentList));
        self->fFirstFragment = fragment;
    }
    FList_Append(&self->fFragmentList, fragment);
    self->fLength += FString_Length(in_s);
    return sii_true;
}

sii_int
FSourceString_PeekChar(FSourceString *self)
{
    FSourceStringFragment *fragment;

    if (self->fUngottenCharLength > 0) {
        return self->fUngottenChar[self->fUngottenCharLength - 1];
    }
    fragment = self->fFirstFragment;
    SII_ASSERT(fragment && !FList_IsEmpty(&self->fFragmentList));
    return FString_CharAt(fragment->fString, self->fOffset);
}

sii_int
FSourceString_Consume(FSourceString *self)
{
    FSourceStringFragment *fragment;
    sii_int len;
    sii_wchar c;

    self->fLength--;
    if (self->fUngottenCharLength > 0) {
        self->fUngottenCharLength--;
        return self->fUngottenChar[self->fUngottenCharLength] == 10 ? 1 : 0;
    }
    fragment = self->fFirstFragment;
    SII_ASSERT(fragment && !FList_IsEmpty(&self->fFragmentList));
    len = FString_Length(fragment->fString);
    c = FString_CharAt(fragment->fString, self->fOffset);
    self->fOffset++;
    if (self->fOffset == len) {
        FString_Delete(fragment->fString);
        FList_Unchain(&self->fFragmentList, fragment);
        FList_DeleteItem(&self->fFragmentList, fragment);
        self->fFirstFragment = FList_First(&self->fFragmentList);
        self->fOffset = 0;
    }
    return c == 10 ? 1 : 0;
}

sii_int
FSourceString_GetChar(FSourceString *self)
{
    FSourceStringFragment *fragment;
    sii_int len;
    sii_wchar c;

    self->fLength--;
    if (self->fUngottenCharLength > 0) {
        self->fUngottenCharLength--;
        return self->fUngottenChar[self->fUngottenCharLength];
    }
    fragment = self->fFirstFragment;
    SII_ASSERT(fragment && !FList_IsEmpty(&self->fFragmentList));
    len = FString_Length(fragment->fString);
    c = FString_CharAt(fragment->fString, self->fOffset);
    self->fOffset++;
    if (self->fOffset == len) {
        FString_Delete(fragment->fString);
        FList_Unchain(&self->fFragmentList, fragment);
        FList_DeleteItem(&self->fFragmentList, fragment);
        self->fFirstFragment = FList_First(&self->fFragmentList);
        self->fOffset = 0;
    }
    return c;
}

void
FSourceString_UngetChar(FSourceString *self, sii_wchar in_c)
{
    self->fLength++;
    SII_ASSERT(self->fUngottenCharLength < SII_ARRAYSIZE(self->fUngottenChar));
    self->fUngottenChar[self->fUngottenCharLength++] = in_c;
}

#ifdef SII_CONFIG_DEBUG

sii_int
FSourceString_Length(FSourceString *self)
{
    return FSourceString_Length_(self);
}

sii_bool
FSourceString_HasContent(FSourceString *self)
{
    return FSourceString_HasContent_(self);
}

sii_bool
FSourceString_HasUngottenChar(FSourceString *self)
{
    return FSourceString_HasUngottenChar_(self);
}

#endif
