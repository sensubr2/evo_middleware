/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef LOOM_VOCAB_BINDIOBJID_H
#define LOOM_VOCAB_BINDIOBJID_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define LOOM_VCNAM_BINDIOBJID0 ((sii_wchar *)cLoom_VocabName_BINDIOBJID)
#define LOOM_VCNAM_BINDIOBJID_GenericError (LOOM_VCNAM_BINDIOBJID0 + 0)
#define LOOM_VCLEN_BINDIOBJID_GenericError 12
#define LOOM_VCNAM_BINDIOBJID_DeviceAPIError (LOOM_VCNAM_BINDIOBJID0 + 13)
#define LOOM_VCLEN_BINDIOBJID_DeviceAPIError 14
#define LOOM_VCNAM_BINDIOBJID_SecurityError (LOOM_VCNAM_BINDIOBJID0 + 28)
#define LOOM_VCLEN_BINDIOBJID_SecurityError 13
#define LOOM_VCNAM_BINDIOBJID_GalleryError (LOOM_VCNAM_BINDIOBJID0 + 42)
#define LOOM_VCLEN_BINDIOBJID_GalleryError 12
#define LOOM_VCNAM_BINDIOBJID_PositionError (LOOM_VCNAM_BINDIOBJID0 + 55)
#define LOOM_VCLEN_BINDIOBJID_PositionError 13
#define LOOM_VCOFF_BINDIOBJID 69
extern SII_ROM sii_wchar cLoom_VocabName_BINDIOBJID[LOOM_VCOFF_BINDIOBJID];

enum {
    LOOM_VCID_BINDIOBJID_GenericError = 0, LOOM_VCID_BINDIOBJID_DeviceAPIError,
    LOOM_VCID_BINDIOBJID_SecurityError, LOOM_VCID_BINDIOBJID_GalleryError, LOOM_VCID_BINDIOBJID_PositionError,
    LOOM_VCID_BINDIOBJID_ENUMS
};

extern SII_ROM FVocabOffLen cLoom_VocabOffLen_BINDIOBJID[LOOM_VCOFF_BINDIOBJID];
#define LOOM_DOMGLUE_ID_NAME(in_id) (LOOM_VCNAM_BINDIOBJID0 + cLoom_VocabOffLen_BINDIOBJID[(in_id)].off)
#define LOOM_DOMGLUE_ID_NAME_LEN(in_id) (cLoom_VocabOffLen_BINDIOBJID[(in_id)].len)


SII_END_C_LINKAGE

#endif
