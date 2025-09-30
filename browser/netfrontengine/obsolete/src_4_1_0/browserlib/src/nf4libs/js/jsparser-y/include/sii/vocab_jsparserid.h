/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SII_VOCAB_JSPARSERID_H
#define SII_VOCAB_JSPARSERID_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define SII_VCNAM_JSPARSERID0 sii_const_cast(sii_wchar *, cSii_VocabName_JSPARSERID)
#define SII_VCNAM_JSPARSERID_get (SII_VCNAM_JSPARSERID0 + 0)
#define SII_VCLEN_JSPARSERID_get 3
#define SII_VCNAM_JSPARSERID_set (SII_VCNAM_JSPARSERID0 + 4)
#define SII_VCLEN_JSPARSERID_set 3
#define SII_VCOFF_JSPARSERID 8
extern SII_ROM sii_wchar cSii_VocabName_JSPARSERID[SII_VCOFF_JSPARSERID];

sii_enum(SII_EVCID_JSPARSERID) {
    SII_VCID_JSPARSERID_get = 0, SII_VCID_JSPARSERID_set, SII_VCID_JSPARSERID_ENUMS
};

extern SII_ROM FVocabOffLen cSii_VocabOffLen_JSPARSERID[SII_VCID_JSPARSERID_ENUMS];
#define jsFParserIdent_Name(id) (SII_VCNAM_JSPARSERID0 + cSii_VocabOffLen_JSPARSERID[(id)].off)
#define jsFParserIdent_NameLen(id) cSii_VocabOffLen_JSPARSERID[(id)].len


SII_END_C_LINKAGE

#endif
