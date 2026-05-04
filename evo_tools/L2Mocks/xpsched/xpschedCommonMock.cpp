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
 * xpschedCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for XPSCHED API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "xpschedCommonMock.h"

extern "C" {

/* Mock Function Implementation */
XSTATUS XQUOTA_GetMaxSizeInKB(XQUOTA_PART_HANDLE id, XULONG* pSize)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetMaxSizeInKB(id, pSize));
}

XSTATUS XQUOTA_GetFreeSizeInKB(XQUOTA_PART_HANDLE id, XULONG* pSize)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetFreeSizeInKB(id, pSize));
}

XSTATUS XQUOTA_GetUsedSizeInKB(XQUOTA_PART_HANDLE id, XULONG* pSize)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetUsedSizeInKB(id, pSize));
}

XSTATUS XQUOTA_GetMaxSizeInSeconds(XQUOTA_PART_HANDLE id, XDURATION* pDuration)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetMaxSizeInSeconds(id, pDuration));
}

XSTATUS XQUOTA_GetFreeSizeInSeconds(XQUOTA_PART_HANDLE id, XDURATION* pDuration)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetFreeSizeInSeconds(id, pDuration));
}

XSTATUS XQUOTA_GetUsedSizeInSeconds(XQUOTA_PART_HANDLE id, XDURATION* pDuration)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetUsedSizeInSeconds(id, pDuration));
}

XSTATUS XQUOTA_IsPresent(XQUOTA_PART_HANDLE part, XBOOL* pIs_present)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_IsPresent(part, pIs_present));
}

XSTATUS XQUOTA_GetPartHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
                             XQUOTA_ID id,
                             XQUOTA_PART_HANDLE *part)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetPartHandle(devHandle, id, part));
}

XSTATUS XQUOTA_GetPartQuotaID(XQUOTA_PART_HANDLE part, XQUOTA_ID *id)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetPartQuotaID(part, id));
}

XSTATUS XQUOTA_GetPartDeviceHandle(XQUOTA_PART_HANDLE part,
                                   XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetPartDeviceHandle(part, devHandle));
}

XSTATUS XQUOTA_GetNumOfParts(XQUOTA_ID id, XUSHORT *numParts)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetNumOfParts(id, numParts));
}

XSTATUS XQUOTA_GetPartHandleFromIndex(XQUOTA_ID id,
                                      XUSHORT idx,
                                      XQUOTA_PART_HANDLE *part)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_GetPartHandleFromIndex(id, idx, part));
}

XSTATUS XQUOTA_UTILS_ConvertKBToSeconds(XQUOTA_PART_HANDLE part,
                                        XULONG size,
                                        XDURATION* pDuration)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_UTILS_ConvertKBToSeconds(part, size, pDuration));
}

XSTATUS XQUOTA_UTILS_ConvertSecondsToKB(XQUOTA_PART_HANDLE part,
                                        XDURATION duration,
                                        XULONG *pSize)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_UTILS_ConvertSecondsToKB(part, duration, pSize));
}

XSTATUS XSCHED_GetNextRecordingInfo(XCATHANDLE hCatalog,
                                    XPROGRAM_ID *pNextProgID,
                                    XTIME *pNextTriggerTime)
{
    return (GetInstance<xpschedCommonMock>().XSCHED_GetNextRecordingInfo(hCatalog, pNextProgID, pNextTriggerTime));
}

#ifdef XTVSER_FEATURE_SIMULATE_DISK_CONFLICT
XSTATUS XQUOTA_SetNetworkQuotaSize_PerDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE logical_device_handle,
                                             XULONG network_quota_size,
                                             XQUOTA_PART_HANDLE network_part_handle)
{
    return (GetInstance<xpschedCommonMock>().XQUOTA_SetNetworkQuotaSize_PerDevice(logical_device_handle, network_quota_size, network_part_handle));
}
#endif

} /* extern "C" */