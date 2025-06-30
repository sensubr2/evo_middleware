/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * xsetupCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for XSETUP API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef XSETUP_API_MOCK_HEADER
#define XSETUP_API_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "x37_setup.h"
#include "xtvtypes.h"
#include "x37_common.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class xsetupCommonMock : public EvoModuleMock
{
public:
    virtual ~xsetupCommonMock(){}

    /* Mock APIs for XSETUP functions */
    MOCK_METHOD(XSTATUS, XSETUP_SetFavoriteAudioLanguage, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetFavoriteAudioLanguage, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetFavoriteSubtitleLanguage, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetFavoriteSubtitleLanguage, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetClosedCaptions, (XBOOL on), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetClosedCaptions, (XBOOL *pOn), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetShowRedundantSubtitle, (XBOOL show), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetShowRedundantSubtitle, (XBOOL *pShow), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetSingleTuner, (XBOOL singleTuner), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetSingleTuner, (XBOOL *singleTuner), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetTimeBeforeReminder, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetTimeBeforeReminder, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetDiskSizeLimit, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetDiskSizeLimit, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetDefaultAverageBitrate, (XULONG bitrate), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetTimeBeforeRecord, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetDefaultAverageBitrate, (XULONG *pBitrate), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetAllowedLatency, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetAllowedLatency, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetDeletionMode, (XDEL_MODE mode), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetDeletionMode, (XDEL_MODE *pMode), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetLedMode, (XLED_MODE mode), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetLedMode, (XLED_MODE *pMode), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetLastPlayedProg, (XPROGRAM_ID *pProgId), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetEndRecordGuardTime, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetEndRecordGuardTime, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetStartRecordGuardTime, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetStartRecordGuardTime, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetGracePeriod, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetGracePeriod, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetReviewBufferDuration, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetReviewBufferDuration, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetNumAvailableTuners, (XULONG num_tuners), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetNumAvailableTuners, (XULONG *pNum_tuners), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetMWConfig, (XDATA *pMWConfigData), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetMWConfig, (XDATA *pMWConfigData), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetFavoriteEPGLanguage, (XUSHORT lang_index), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetFavoriteEPGLanguage, (XUSHORT *lang_index), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetMaxSR, (XULONG max_sr), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetMaxSR, (XULONG *max_sr), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetMaxSRforFrontEnd, (XFRONTEND_TYPE type, XULONG frontend_max_sr), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetMaxSRforFrontEnd, (XFRONTEND_TYPE type, XULONG *frontend_max_sr), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetPDLDurartionConversionDone, (), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetPDLConversionRequired, (XBOOL *result), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetXferThreshold, (XULONG xfer_threshold), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetXferThreshold, (XULONG *pxferThreshold), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetEntitlement, (XSETUP_FEATURE feature, XBOOL isEntitled), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetEntitlement, (XSETUP_FEATURE feature, XBOOL *isEntitled), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetConflictIntervalTime, (XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetConflictIntervalTime, (XDURATION *duration), ());
    MOCK_METHOD(XSTATUS, XSETUP_GetTunerReservedForLive, (XBOOL *is_tuner_reserved), ());
    MOCK_METHOD(XSTATUS, XSETUP_SetTunerReservedForLive, (XBOOL is_tuner_reserved), ());
};

#endif /* XSETUP_API_MOCK_HEADER */