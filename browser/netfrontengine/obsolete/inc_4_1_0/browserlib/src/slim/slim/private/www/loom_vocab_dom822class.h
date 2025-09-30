/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef LOOM_VOCAB_DOM822CLASS_H
#define LOOM_VOCAB_DOM822CLASS_H

#ifndef SII_VOCAB_H
#include <sii/vocab.h>
#endif

SII_BEGIN_C_LINKAGE

#define LOOM_VCNAM_DOM822CLASS0 ((sii_wchar *)cLoom_VocabName_DOM822CLASS)
#define LOOM_VCNAM_DOM822CLASS_Programme (LOOM_VCNAM_DOM822CLASS0 + 0)
#define LOOM_VCLEN_DOM822CLASS_Programme 9
#define LOOM_VCNAM_DOM822CLASS_ProgrammeCollection (LOOM_VCNAM_DOM822CLASS0 + 10)
#define LOOM_VCLEN_DOM822CLASS_ProgrammeCollection 19
#define LOOM_VCNAM_DOM822CLASS_Channel (LOOM_VCNAM_DOM822CLASS0 + 30)
#define LOOM_VCLEN_DOM822CLASS_Channel 7
#define LOOM_VCNAM_DOM822CLASS_ChannelList (LOOM_VCNAM_DOM822CLASS0 + 38)
#define LOOM_VCLEN_DOM822CLASS_ChannelList 11
#define LOOM_VCNAM_DOM822CLASS_ChannelConfig (LOOM_VCNAM_DOM822CLASS0 + 50)
#define LOOM_VCLEN_DOM822CLASS_ChannelConfig 13
#define LOOM_VCNAM_DOM822CLASS_ParentalRating (LOOM_VCNAM_DOM822CLASS0 + 64)
#define LOOM_VCLEN_DOM822CLASS_ParentalRating 14
#define LOOM_VCNAM_DOM822CLASS_ParentalRatingCollection (LOOM_VCNAM_DOM822CLASS0 + 79)
#define LOOM_VCLEN_DOM822CLASS_ParentalRatingCollection 24
#define LOOM_VCNAM_DOM822CLASS_ParentalRatingScheme (LOOM_VCNAM_DOM822CLASS0 + 104)
#define LOOM_VCLEN_DOM822CLASS_ParentalRatingScheme 20
#define LOOM_VCNAM_DOM822CLASS_ParentalRatingSchemeCollection (LOOM_VCNAM_DOM822CLASS0 + 125)
#define LOOM_VCLEN_DOM822CLASS_ParentalRatingSchemeCollection 30
#define LOOM_VCNAM_DOM822CLASS_Download (LOOM_VCNAM_DOM822CLASS0 + 156)
#define LOOM_VCLEN_DOM822CLASS_Download 8
#define LOOM_VCNAM_DOM822CLASS_DownloadCollection (LOOM_VCNAM_DOM822CLASS0 + 165)
#define LOOM_VCLEN_DOM822CLASS_DownloadCollection 18
#define LOOM_VCNAM_DOM822CLASS_Application (LOOM_VCNAM_DOM822CLASS0 + 184)
#define LOOM_VCLEN_DOM822CLASS_Application 11
#define LOOM_VCNAM_DOM822CLASS_ApplicationPrivateData (LOOM_VCNAM_DOM822CLASS0 + 196)
#define LOOM_VCLEN_DOM822CLASS_ApplicationPrivateData 22
#define LOOM_VCNAM_DOM822CLASS_KeySet (LOOM_VCNAM_DOM822CLASS0 + 219)
#define LOOM_VCLEN_DOM822CLASS_KeySet 6
#define LOOM_VCNAM_DOM822CLASS_Keyset (LOOM_VCNAM_DOM822CLASS0 + 226)
#define LOOM_VCLEN_DOM822CLASS_Keyset 6
#define LOOM_VCNAM_DOM822CLASS_Configuration (LOOM_VCNAM_DOM822CLASS0 + 233)
#define LOOM_VCLEN_DOM822CLASS_Configuration 13
#define LOOM_VCNAM_DOM822CLASS_DiscInfo (LOOM_VCNAM_DOM822CLASS0 + 247)
#define LOOM_VCLEN_DOM822CLASS_DiscInfo 8
#define LOOM_VCNAM_DOM822CLASS_DRMControlInformation (LOOM_VCNAM_DOM822CLASS0 + 256)
#define LOOM_VCLEN_DOM822CLASS_DRMControlInformation 21
#define LOOM_VCNAM_DOM822CLASS_DRMControlInformationCollection (LOOM_VCNAM_DOM822CLASS0 + 278)
#define LOOM_VCLEN_DOM822CLASS_DRMControlInformationCollection 31
#define LOOM_VCNAM_DOM822CLASS_AVComponent (LOOM_VCNAM_DOM822CLASS0 + 310)
#define LOOM_VCLEN_DOM822CLASS_AVComponent 11
#define LOOM_VCNAM_DOM822CLASS_OipfObjectFactory (LOOM_VCNAM_DOM822CLASS0 + 322)
#define LOOM_VCLEN_DOM822CLASS_OipfObjectFactory 17
#define LOOM_VCNAM_DOM822CLASS_KeyEvent (LOOM_VCNAM_DOM822CLASS0 + 340)
#define LOOM_VCLEN_DOM822CLASS_KeyEvent 8
#define LOOM_VCOFF_DOM822CLASS 349
extern SII_ROM sii_wchar cLoom_VocabName_DOM822CLASS[LOOM_VCOFF_DOM822CLASS];

enum {
    LOOM_VCID_DOM822CLASS_Programme = 0, LOOM_VCID_DOM822CLASS_ProgrammeCollection,
    LOOM_VCID_DOM822CLASS_Channel, LOOM_VCID_DOM822CLASS_ChannelList, LOOM_VCID_DOM822CLASS_ChannelConfig,
    LOOM_VCID_DOM822CLASS_ParentalRating, LOOM_VCID_DOM822CLASS_ParentalRatingCollection,
    LOOM_VCID_DOM822CLASS_ParentalRatingScheme, LOOM_VCID_DOM822CLASS_ParentalRatingSchemeCollection,
    LOOM_VCID_DOM822CLASS_Download, LOOM_VCID_DOM822CLASS_DownloadCollection, LOOM_VCID_DOM822CLASS_Application,
    LOOM_VCID_DOM822CLASS_ApplicationPrivateData, LOOM_VCID_DOM822CLASS_KeySet, LOOM_VCID_DOM822CLASS_Keyset,
    LOOM_VCID_DOM822CLASS_Configuration, LOOM_VCID_DOM822CLASS_DiscInfo,
    LOOM_VCID_DOM822CLASS_DRMControlInformation, LOOM_VCID_DOM822CLASS_DRMControlInformationCollection,
    LOOM_VCID_DOM822CLASS_AVComponent, LOOM_VCID_DOM822CLASS_OipfObjectFactory, LOOM_VCID_DOM822CLASS_KeyEvent,
    LOOM_VCID_DOM822CLASS_ENUMS
};

extern SII_ROM FVocabOffLen cLoom_VocabOffLen_DOM822CLASS[LOOM_VCOFF_DOM822CLASS];
#define LOOM_DOMGLUE_ID_NAME(in_id) (LOOM_VCNAM_DOM822CLASS0 + cLoom_VocabOffLen_DOM822CLASS[(in_id)].off)
#define LOOM_DOMGLUE_ID_NAME_LEN(in_id) (cLoom_VocabOffLen_DOM822CLASS[(in_id)].len)


SII_END_C_LINKAGE

#endif
