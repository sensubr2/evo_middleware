/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef LOOM_VOCAB_JILOBJID_H
#define LOOM_VOCAB_JILOBJID_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define LOOM_VCNAM_JILOBJID0 ((sii_wchar *)cLoom_VocabName_JILOBJID)
#define LOOM_VCNAM_JILOBJID_openURL (LOOM_VCNAM_JILOBJID0 + 0)
#define LOOM_VCLEN_JILOBJID_openURL 7
#define LOOM_VCNAM_JILOBJID_preferenceForKey (LOOM_VCNAM_JILOBJID0 + 8)
#define LOOM_VCLEN_JILOBJID_preferenceForKey 16
#define LOOM_VCNAM_JILOBJID_setPreferenceForKey (LOOM_VCNAM_JILOBJID0 + 25)
#define LOOM_VCLEN_JILOBJID_setPreferenceForKey 19
#define LOOM_VCNAM_JILOBJID_Exception (LOOM_VCNAM_JILOBJID0 + 45)
#define LOOM_VCLEN_JILOBJID_Exception 9
#define LOOM_VCOFF_JILOBJID 55
extern SII_ROM sii_wchar cLoom_VocabName_JILOBJID[LOOM_VCOFF_JILOBJID];

enum {
    LOOM_VCID_JILOBJID_openURL = 0, LOOM_VCID_JILOBJID_preferenceForKey, LOOM_VCID_JILOBJID_setPreferenceForKey,
    LOOM_VCID_JILOBJID_Exception, LOOM_VCID_JILOBJID_ENUMS
};

extern SII_ROM FVocabOffLen cLoom_VocabOffLen_JILOBJID[LOOM_VCOFF_JILOBJID];
#define LOOM_WIDGETOBJ_ID_NAME(in_id) (LOOM_VCNAM_JILOBJID0 + cLoom_VocabOffLen_JILOBJID[(in_id)].off)
#define LOOM_WIDGETOBJ_ID_NAME_LEN(in_id) (cLoom_VocabOffLen_JILOBJID[(in_id)].len)


SII_END_C_LINKAGE

#endif
