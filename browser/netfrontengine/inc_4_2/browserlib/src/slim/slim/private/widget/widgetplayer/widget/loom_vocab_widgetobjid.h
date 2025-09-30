/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef LOOM_VOCAB_WIDGETOBJID_H
#define LOOM_VOCAB_WIDGETOBJID_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define LOOM_VCNAM_WIDGETOBJID0 ((sii_wchar *)cLoom_VocabName_WIDGETOBJID)
#define LOOM_VCNAM_WIDGETOBJID_openURL (LOOM_VCNAM_WIDGETOBJID0 + 0)
#define LOOM_VCLEN_WIDGETOBJID_openURL 7
#define LOOM_VCNAM_WIDGETOBJID_preferenceForKey (LOOM_VCNAM_WIDGETOBJID0 + 8)
#define LOOM_VCLEN_WIDGETOBJID_preferenceForKey 16
#define LOOM_VCNAM_WIDGETOBJID_setPreferenceForKey (LOOM_VCNAM_WIDGETOBJID0 + 25)
#define LOOM_VCLEN_WIDGETOBJID_setPreferenceForKey 19
#define LOOM_VCNAM_WIDGETOBJID_savePreferences (LOOM_VCNAM_WIDGETOBJID0 + 45)
#define LOOM_VCLEN_WIDGETOBJID_savePreferences 15
#define LOOM_VCNAM_WIDGETOBJID_maximize (LOOM_VCNAM_WIDGETOBJID0 + 61)
#define LOOM_VCLEN_WIDGETOBJID_maximize 8
#define LOOM_VCNAM_WIDGETOBJID_restore (LOOM_VCNAM_WIDGETOBJID0 + 70)
#define LOOM_VCLEN_WIDGETOBJID_restore 7
#define LOOM_VCNAM_WIDGETOBJID_dock (LOOM_VCNAM_WIDGETOBJID0 + 78)
#define LOOM_VCLEN_WIDGETOBJID_dock 4
#define LOOM_VCOFF_WIDGETOBJID 83
extern SII_ROM sii_wchar cLoom_VocabName_WIDGETOBJID[LOOM_VCOFF_WIDGETOBJID];

enum {
    LOOM_VCID_WIDGETOBJID_openURL = 0, LOOM_VCID_WIDGETOBJID_preferenceForKey,
    LOOM_VCID_WIDGETOBJID_setPreferenceForKey, LOOM_VCID_WIDGETOBJID_savePreferences,
    LOOM_VCID_WIDGETOBJID_maximize, LOOM_VCID_WIDGETOBJID_restore, LOOM_VCID_WIDGETOBJID_dock,
    LOOM_VCID_WIDGETOBJID_ENUMS
};

extern SII_ROM FVocabOffLen cLoom_VocabOffLen_WIDGETOBJID[LOOM_VCOFF_WIDGETOBJID];
#define LOOM_WIDGETOBJ_ID_NAME(in_id) (LOOM_VCNAM_WIDGETOBJID0 + cLoom_VocabOffLen_WIDGETOBJID[(in_id)].off)
#define LOOM_WIDGETOBJ_ID_NAME_LEN(in_id) (cLoom_VocabOffLen_WIDGETOBJID[(in_id)].len)


SII_END_C_LINKAGE

#endif
