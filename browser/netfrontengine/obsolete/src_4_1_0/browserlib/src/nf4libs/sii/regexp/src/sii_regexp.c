/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/regexp.h>

#ifdef SII_CONFIG_REGEXP_USE_SFRE

FRegExp *
FRegExp_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset)
{
    FRegExp *regexp;

    regexp = FSFRE_New(in_bag, in_pattern, in_chars, in_options, out_errorcode, out_erroroffset);
    if (regexp) {
        return regexp;
    }
    return FPCRE_New(in_bag, in_pattern, in_chars, in_options, out_errorcode, out_erroroffset);
}

#endif


#ifdef SII_CONFIG_DEBUG

#ifndef SII_CONFIG_REGEXP_USE_SFRE

FRegExp *
FRegExp_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset)
{
    return FRegExp_New_(in_bag, in_pattern, in_chars, in_options, out_errorcode, out_erroroffset);
}

#endif

void
FRegExp_Delete(FRegExp *self)
{
    FRegExp_Delete_(self);
}

sii_int
FRegExp_Exec(FRegExp *self, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options)
{
    return FRegExp_Exec_(self, in_subject, in_chars, in_start_offset, in_options);
}

sii_int
FRegExp_MaxOffsets(FRegExp *self)
{
    sii_int i;

    i = FRegExp_MaxOffsets_(self);
    SII_ASSERT(i > 0);
    return i;
}

sii_bool
FRegExp_MatchedOffset(FRegExp *self, sii_int in_index, sii_int *out_start, sii_int *out_end)
{
    sii_bool b;

    b = FRegExp_MatchedOffset_(self, in_index, out_start, out_end);
    SII_ASSERT(SII_IF_THEN(b, *out_start >= 0 && *out_end >= *out_start));
    return b;
}

#endif
