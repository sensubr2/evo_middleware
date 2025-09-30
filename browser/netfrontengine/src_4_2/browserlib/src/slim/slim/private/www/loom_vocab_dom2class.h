/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef LOOM_VOCAB_DOM2CLASS_H
#define LOOM_VOCAB_DOM2CLASS_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define LOOM_VCNAM_DOM2CLASS0 ((sii_wchar *)cLoom_VocabName_DOM2CLASS)
#define LOOM_VCNAM_DOM2CLASS_CSS2Properties (LOOM_VCNAM_DOM2CLASS0 + 0)
#define LOOM_VCLEN_DOM2CLASS_CSS2Properties 14
#define LOOM_VCNAM_DOM2CLASS_CurrentStyle (LOOM_VCNAM_DOM2CLASS0 + 15)
#define LOOM_VCLEN_DOM2CLASS_CurrentStyle 12
#define LOOM_VCNAM_DOM2CLASS_ComputedStyle (LOOM_VCNAM_DOM2CLASS0 + 28)
#define LOOM_VCLEN_DOM2CLASS_ComputedStyle 13
#define LOOM_VCNAM_DOM2CLASS_StyleSheetList (LOOM_VCNAM_DOM2CLASS0 + 42)
#define LOOM_VCLEN_DOM2CLASS_StyleSheetList 14
#define LOOM_VCNAM_DOM2CLASS_StyleSheet (LOOM_VCNAM_DOM2CLASS0 + 57)
#define LOOM_VCLEN_DOM2CLASS_StyleSheet 10
#define LOOM_VCNAM_DOM2CLASS_MediaList (LOOM_VCNAM_DOM2CLASS0 + 68)
#define LOOM_VCLEN_DOM2CLASS_MediaList 9
#define LOOM_VCNAM_DOM2CLASS_CSSStyleDeclaration (LOOM_VCNAM_DOM2CLASS0 + 78)
#define LOOM_VCLEN_DOM2CLASS_CSSStyleDeclaration 19
#define LOOM_VCOFF_DOM2CLASS 98
extern SII_ROM sii_wchar cLoom_VocabName_DOM2CLASS[LOOM_VCOFF_DOM2CLASS];

enum {
    LOOM_VCID_DOM2CLASS_CSS2Properties = 0, LOOM_VCID_DOM2CLASS_CurrentStyle, LOOM_VCID_DOM2CLASS_ComputedStyle,
    LOOM_VCID_DOM2CLASS_StyleSheetList, LOOM_VCID_DOM2CLASS_StyleSheet, LOOM_VCID_DOM2CLASS_MediaList,
    LOOM_VCID_DOM2CLASS_CSSStyleDeclaration, LOOM_VCID_DOM2CLASS_ENUMS
};

extern SII_ROM FVocabOffLen cLoom_VocabOffLen_DOM2CLASS[LOOM_VCOFF_DOM2CLASS];
#define LOOM_DOMGLUE_ID_NAME(in_id) (LOOM_VCNAM_DOM2CLASS0 + cLoom_VocabOffLen_DOM2CLASS[(in_id)].off)
#define LOOM_DOMGLUE_ID_NAME_LEN(in_id) (cLoom_VocabOffLen_DOM2CLASS[(in_id)].len)


SII_END_C_LINKAGE

#endif
