/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#include <sii/vocab.h>
#include <sii/vocab_scheme_info.h>

#include <sii/uri.h>

SII_ROM sii_wchar cSii_VocabName_SCHEME_INFO[SII_VCOFF_SCHEME_INFO] = {
    106, 97, 118, 97, 115, 99, 114, 105, 112, 116, 0, 97, 98, 111, 117, 116, 0, 100, 97, 116, 97, 0, 102, 105,
    108, 101, 0, 104, 116, 116, 112, 0, 104, 116, 116, 112, 115, 0
};

SII_ROM FVocabOffLen cSii_VocabOffLen_SCHEME_INFO[SII_VCID_SCHEME_INFO_ENUMS] = {
    {0, 10}, {11, 5}, {17, 4}, {22, 4}, {27, 4}, {32, 5}
};

SII_ROM FSchemeInfo cSii_VocabEntry_SCHEME_INFO[SII_VCID_SCHEME_INFO_ENUMS] = {
    { { 25183562, -1 }, FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT },
    { { 857969214, -1 }, FURIStringSchemeInfo_SCHEME_ID_ABOUT },
    { { 1483924133, -1 }, FURIStringSchemeInfo_SCHEME_ID_DATA },
    { { 720000835, -1 }, FURIStringSchemeInfo_SCHEME_ID_FILE },
    { { 1231308965, 3 }, FURIStringSchemeInfo_SCHEME_ID_HTTP },
    { { 1591650530, -1 }, FURIStringSchemeInfo_SCHEME_ID_HTTPS }
};

SII_PRIVATE SII_ROM sii_short cSii_VocabHashTable_SCHEME_INFO[10] = {
    5, -1, 0, 2, 1, 4, -1, -1, -1, -1
};

SII_ROM FVocabulary cSii_Vocabulary_SCHEME_INFO = {
    10, sii_sizeof(FSchemeInfo), cSii_VocabName_SCHEME_INFO, cSii_VocabOffLen_SCHEME_INFO,
    cSii_VocabEntry_SCHEME_INFO, cSii_VocabHashTable_SCHEME_INFO
};

