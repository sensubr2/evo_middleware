/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SII_VOCAB_SCHEME_INFO_H
#define SII_VOCAB_SCHEME_INFO_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define SII_VCNAM_SCHEME_INFO0 sii_const_cast(sii_wchar *, cSii_VocabName_SCHEME_INFO)
#define SII_VCNAM_SCHEME_INFO_JAVASCRIPT (SII_VCNAM_SCHEME_INFO0 + 0)
#define SII_VCLEN_SCHEME_INFO_JAVASCRIPT 10
#define SII_VCNAM_SCHEME_INFO_DATA (SII_VCNAM_SCHEME_INFO0 + 11)
#define SII_VCLEN_SCHEME_INFO_DATA 4
#define SII_VCNAM_SCHEME_INFO_FILE (SII_VCNAM_SCHEME_INFO0 + 16)
#define SII_VCLEN_SCHEME_INFO_FILE 4
#define SII_VCNAM_SCHEME_INFO_HTTP (SII_VCNAM_SCHEME_INFO0 + 21)
#define SII_VCLEN_SCHEME_INFO_HTTP 4
#define SII_VCNAM_SCHEME_INFO_HTTPS (SII_VCNAM_SCHEME_INFO0 + 26)
#define SII_VCLEN_SCHEME_INFO_HTTPS 5
#define SII_VCOFF_SCHEME_INFO 32
extern SII_ROM sii_wchar cSii_VocabName_SCHEME_INFO[SII_VCOFF_SCHEME_INFO];

sii_enum(SII_EVCID_SCHEME_INFO) {
    SII_VCID_SCHEME_INFO_JAVASCRIPT = 0, SII_VCID_SCHEME_INFO_DATA, SII_VCID_SCHEME_INFO_FILE,
    SII_VCID_SCHEME_INFO_HTTP, SII_VCID_SCHEME_INFO_HTTPS, SII_VCID_SCHEME_INFO_ENUMS
};

extern SII_ROM FVocabOffLen cSii_VocabOffLen_SCHEME_INFO[SII_VCID_SCHEME_INFO_ENUMS];
#define FSchemeInfo_Name(id) (SII_VCNAM_SCHEME_INFO0 + cSii_VocabOffLen_SCHEME_INFO[(id)].off)
#define FSchemeInfo_NameLen(id) cSii_VocabOffLen_SCHEME_INFO[(id)].len

#ifndef SII_URI_H
#include <sii/uri.h>
#endif
struct FSchemeInfo_ {
    FVocabEntry fBase;
    FURIStringSchemeInfo_SCHEME_ID fType;
};
typedef struct FSchemeInfo_ FSchemeInfo;

extern SII_ROM FVocabulary cSii_Vocabulary_SCHEME_INFO;
#define FSchemeInfo_FindSS(s, slen) sii_down_cast(FSchemeInfo *, FVocabularyW_FindSS(&cSii_Vocabulary_SCHEME_INFO, (s), (slen)))
#define FSchemeInfo_CaseFindSS(s, slen) sii_down_cast(FSchemeInfo *, FVocabularyW_FindSS_CaseX(&cSii_Vocabulary_SCHEME_INFO, (s), (slen)))
extern SII_ROM FSchemeInfo cSii_VocabEntry_SCHEME_INFO[SII_VCID_SCHEME_INFO_ENUMS];
#define FSchemeInfo_Info(id) sii_const_cast(FSchemeInfo *, &cSii_VocabEntry_SCHEME_INFO[(id)])
#define FSchemeInfo_ID(ve) ((ve) - cSii_VocabEntry_SCHEME_INFO)

SII_END_C_LINKAGE

#endif
