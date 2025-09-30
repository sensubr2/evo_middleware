/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_VOCAB_H
#define SII_VOCAB_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

/* This struct is a sii_short version of sii_offlen to reduce code size. */
struct FVocabOffLen_ {
    sii_short off;
    sii_short len;
};
typedef struct FVocabOffLen_ FVocabOffLen;

struct FVocabEntry_ {
    sii_int fHashCode;
    sii_int fHashNext; /* Ugh!: sii_short or sii_int ? */
};
typedef struct FVocabEntry_ FVocabEntry;

struct FVocabulary_ {
    sii_int fTableSize;
    sii_int fItemSize;
    SII_ROM void *fNameStore; /* sii_char or sii_wchar */
    SII_ROM FVocabOffLen *fOffLenTable;
    SII_ROM void *fEntryTable;
    SII_ROM sii_short *fHashTable;
};
typedef struct FVocabulary_ FVocabulary;

FVocabEntry *FVocabulary_FindSS(SII_ROM FVocabulary *self, sii_char *in_s, sii_int in_slen);
FVocabEntry *FVocabulary_FindSS_CaseX(SII_ROM FVocabulary *self, sii_char *in_s, sii_int in_slen);
FVocabEntry *FVocabulary_CaseFindSS(SII_ROM FVocabulary *self, sii_char *in_s, sii_int in_slen);

FVocabEntry *FVocabularyW_FindSS(SII_ROM FVocabulary *self, sii_wchar *in_s, sii_int in_slen);
FVocabEntry *FVocabularyW_FindSS_CaseX(SII_ROM FVocabulary *self, sii_wchar *in_s, sii_int in_slen);
FVocabEntry *FVocabularyW_CaseFindSS(SII_ROM FVocabulary *self, sii_wchar *in_s, sii_int in_slen);

SII_END_C_LINKAGE

#endif
