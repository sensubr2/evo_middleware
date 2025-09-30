/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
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

    SII_ASSERT(FString_Length(in_s) > 0);

    fragment = FList_NewItem(&self->fFragmentList, sii_sizeof(*fragment));
    if (!fragment) {
        return sii_false;
    }
    fragment->fString = in_s;
    fragment->fFragmentLength = FString_Length(in_s);
    if (!self->fFirstFragment) {
        SII_ASSERT(FList_IsEmpty(&self->fFragmentList));
        self->fFirstFragment = fragment;
    }
    FList_Append(&self->fFragmentList, fragment);
    self->fLength += fragment->fFragmentLength;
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
    len = fragment->fFragmentLength;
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
    len = fragment->fFragmentLength;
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

/* It is not supported to use GetPrevChar together with GetChar */
sii_bool
FSourceString_GetPrevChar(FSourceString *self, sii_wchar *out_wchar)
{
    FSourceStringFragment *fragment;
    sii_wchar c;

    if ((self->fFirstFragment == sii_nil) && (self->fUngottenCharLength == 0))
        return sii_false;
    if (self->fUngottenCharLength > 0) {
        self->fUngottenCharLength--;
        *out_wchar = self->fUngottenChar[self->fUngottenCharLength];
        return sii_true;
    }
    fragment = self->fFirstFragment;
    SII_ASSERT(fragment && !FList_IsEmpty(&self->fFragmentList));
    c = FString_CharAt(fragment->fString, self->fOffset);
    self->fOffset--;
    if (self->fOffset < 0) {
        self->fFirstFragment = FList_Prev(&self->fFragmentList, fragment);
        if (self->fFirstFragment != sii_nil) {
            self->fOffset = self->fFirstFragment->fFragmentLength - 1;
            SII_ASSERT(self->fOffset >= 0);
        }
    }
    *out_wchar = c;
    return sii_true;
}

void
FSourceString_UngetPrevChar(FSourceString *self, sii_wchar in_c)
{
    SII_ASSERT(self->fUngottenCharLength < SII_ARRAYSIZE(self->fUngottenChar));
    self->fUngottenChar[self->fUngottenCharLength++] = in_c;
}

sii_bool
FSourceString_Seek(FSourceString *self, sii_int in_offset)
{
    FSourceStringFragment *fragment;
    sii_int offset;
    sii_int fragment_length;

    if (in_offset >= 0) {
        SII_ASSERT_MSG(in_offset == 0, "It is not supported to use seek(in_offset > 0) with GetChar");
        fragment = FList_First(&self->fFragmentList);
        offset = in_offset;
    } else {
        fragment = FList_Last(&self->fFragmentList);
        if (fragment == sii_nil)
            return sii_false;
        offset = fragment->fFragmentLength + in_offset;
    }
    if (offset >= 0) {
        while (fragment != sii_nil) {
            fragment_length = fragment->fFragmentLength;
            if (offset < fragment_length)
                break;
            offset -= fragment_length;
            fragment = FList_Next(&self->fFragmentList, fragment);
        }
    } else {
        while (fragment != sii_nil) {
            fragment_length = fragment->fFragmentLength;
            if (offset >= 0 && offset < fragment_length)
                break;
            offset += fragment_length;
            fragment = FList_Prev(&self->fFragmentList, fragment);
        }
    }
    if (fragment == sii_nil)
        return sii_false;
    self->fFirstFragment = fragment;
    self->fOffset = offset;
    self->fUngottenCharLength = 0;  /* discard ungotten chars */
    return sii_true;
}

void
FSourceString_ConsumeLastChars(FSourceString *self, sii_int in_length)
{
    FSourceStringFragment *fragment;
    sii_int fragment_length;

    while (in_length > 0) {
        fragment = FList_Last(&self->fFragmentList);
        if (fragment == sii_nil)
            break;
        fragment_length = fragment->fFragmentLength;
        if (in_length >= fragment_length) {
            in_length -= fragment_length;
            self->fLength -= fragment_length;
            FString_Delete(fragment->fString);
            FList_Unchain(&self->fFragmentList, fragment);
            FList_DeleteItem(&self->fFragmentList, fragment);
        } else {
            fragment->fFragmentLength = fragment_length - in_length;
            self->fLength -= in_length;
            break;
        }
    }
    self->fFirstFragment = sii_nil;
    self->fUngottenCharLength = 0;  /* discard ungotten chars */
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
