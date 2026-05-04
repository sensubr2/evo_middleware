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
 * xsetupCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for XSETUP API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "xsetupCommonMock.h"

extern "C" {

/* Mock Function Implementation */
XSTATUS XSETUP_SetFavoriteAudioLanguage(XDATA *pLangs)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetFavoriteAudioLanguage(pLangs));
}

XSTATUS XSETUP_GetFavoriteAudioLanguage(XDATA *pLangs)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetFavoriteAudioLanguage(pLangs));
}

XSTATUS XSETUP_SetFavoriteSubtitleLanguage(XDATA *pLangs)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetFavoriteSubtitleLanguage(pLangs));
}

XSTATUS XSETUP_GetFavoriteSubtitleLanguage(XDATA *pLangs)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetFavoriteSubtitleLanguage(pLangs));
}

XSTATUS XSETUP_SetClosedCaptions(XBOOL on)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetClosedCaptions(on));
}

XSTATUS XSETUP_GetClosedCaptions(XBOOL *pOn)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetClosedCaptions(pOn));
}

XSTATUS XSETUP_SetShowRedundantSubtitle(XBOOL show)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetShowRedundantSubtitle(show));
}

XSTATUS XSETUP_GetShowRedundantSubtitle(XBOOL *pShow)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetShowRedundantSubtitle(pShow));
}

XSTATUS XSETUP_SetSingleTuner(XBOOL singleTuner)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetSingleTuner(singleTuner));
}

XSTATUS XSETUP_GetSingleTuner(XBOOL *singleTuner)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetSingleTuner(singleTuner));
}

XSTATUS XSETUP_SetTimeBeforeReminder(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetTimeBeforeReminder(duration));
}

XSTATUS XSETUP_GetTimeBeforeReminder(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetTimeBeforeReminder(pDuration));
}

XSTATUS XSETUP_SetDiskSizeLimit(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetDiskSizeLimit(duration));
}

XSTATUS XSETUP_GetDiskSizeLimit(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetDiskSizeLimit(pDuration));
}

XSTATUS XSETUP_SetDefaultAverageBitrate(XULONG bitrate)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetDefaultAverageBitrate(bitrate));
}

XSTATUS XSETUP_SetTimeBeforeRecord(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetTimeBeforeRecord(duration));
}

XSTATUS XSETUP_GetDefaultAverageBitrate(XULONG *pBitrate)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetDefaultAverageBitrate(pBitrate));
}

XSTATUS XSETUP_SetAllowedLatency(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetAllowedLatency(duration));
}

XSTATUS XSETUP_GetAllowedLatency(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetAllowedLatency(pDuration));
}

XSTATUS XSETUP_SetDeletionMode(XDEL_MODE mode)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetDeletionMode(mode));
}

XSTATUS XSETUP_GetDeletionMode(XDEL_MODE *pMode)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetDeletionMode(pMode));
}

XSTATUS XSETUP_SetLedMode(XLED_MODE mode)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetLedMode(mode));
}

XSTATUS XSETUP_GetLedMode(XLED_MODE *pMode)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetLedMode(pMode));
}

XSTATUS XSETUP_GetLastPlayedProg(XPROGRAM_ID *pProgId)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetLastPlayedProg(pProgId));
}

XSTATUS XSETUP_SetEndRecordGuardTime(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetEndRecordGuardTime(duration));
}

XSTATUS XSETUP_GetEndRecordGuardTime(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetEndRecordGuardTime(pDuration));
}

XSTATUS XSETUP_SetStartRecordGuardTime(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetStartRecordGuardTime(duration));
}

XSTATUS XSETUP_GetStartRecordGuardTime(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetStartRecordGuardTime(pDuration));
}

XSTATUS XSETUP_SetGracePeriod(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetGracePeriod(duration));
}

XSTATUS XSETUP_GetGracePeriod(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetGracePeriod(pDuration));
}

XSTATUS XSETUP_SetReviewBufferDuration(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetReviewBufferDuration(duration));
}

XSTATUS XSETUP_GetReviewBufferDuration(XDURATION *pDuration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetReviewBufferDuration(pDuration));
}

XSTATUS XSETUP_SetNumAvailableTuners(XULONG num_tuners)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetNumAvailableTuners(num_tuners));
}

XSTATUS XSETUP_GetNumAvailableTuners(XULONG *pNum_tuners)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetNumAvailableTuners(pNum_tuners));
}

XSTATUS XSETUP_SetMWConfig(XDATA *pMWConfigData)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetMWConfig(pMWConfigData));
}

XSTATUS XSETUP_GetMWConfig(XDATA *pMWConfigData)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetMWConfig(pMWConfigData));
}

XSTATUS XSETUP_SetFavoriteEPGLanguage(XUSHORT lang_index)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetFavoriteEPGLanguage(lang_index));
}

XSTATUS XSETUP_GetFavoriteEPGLanguage(XUSHORT *lang_index)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetFavoriteEPGLanguage(lang_index));
}

XSTATUS XSETUP_SetMaxSR(XULONG max_sr)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetMaxSR(max_sr));
}

XSTATUS XSETUP_GetMaxSR(XULONG *max_sr)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetMaxSR(max_sr));
}

XSTATUS XSETUP_SetMaxSRforFrontEnd(XFRONTEND_TYPE type, XULONG frontend_max_sr)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetMaxSRforFrontEnd(type, frontend_max_sr));
}

XSTATUS XSETUP_GetMaxSRforFrontEnd(XFRONTEND_TYPE type, XULONG *frontend_max_sr)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetMaxSRforFrontEnd(type, frontend_max_sr));
}

XSTATUS XSETUP_SetPDLDurartionConversionDone(void)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetPDLDurartionConversionDone());
}

XSTATUS XSETUP_GetPDLConversionRequired(XBOOL *result)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetPDLConversionRequired(result));
}

XSTATUS XSETUP_SetXferThreshold(XULONG xfer_threshold)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetXferThreshold(xfer_threshold));
}

XSTATUS XSETUP_GetXferThreshold(XULONG *pxferThreshold)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetXferThreshold(pxferThreshold));
}

XSTATUS XSETUP_SetEntitlement(XSETUP_FEATURE feature, XBOOL isEntitled)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetEntitlement(feature, isEntitled));
}

XSTATUS XSETUP_GetEntitlement(XSETUP_FEATURE feature, XBOOL *isEntitled)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetEntitlement(feature, isEntitled));
}

XSTATUS XSETUP_SetConflictIntervalTime(XDURATION duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetConflictIntervalTime(duration));
}

XSTATUS XSETUP_GetConflictIntervalTime(XDURATION *duration)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetConflictIntervalTime(duration));
}

XSTATUS XSETUP_GetTunerReservedForLive(XBOOL *is_tuner_reserved)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_GetTunerReservedForLive(is_tuner_reserved));
}

XSTATUS XSETUP_SetTunerReservedForLive(XBOOL is_tuner_reserved)
{
    return (GetInstance<xsetupCommonMock>().XSETUP_SetTunerReservedForLive(is_tuner_reserved));
}

} /* extern "C" */