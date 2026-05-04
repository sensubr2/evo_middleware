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
 * xpschedCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for XPSCHED API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef XPSCHED_API_MOCK_HEADER
#define XPSCHED_API_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "x37_psched.h"
#include "xtvtypes.h"
#include "x37_common.h"
#include "x37_xdevman.h"
#include "x37_ctlg.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class xpschedCommonMock : public EvoModuleMock
{
public:
    virtual ~xpschedCommonMock(){}

    /* Mock APIs for XQUOTA functions */
    MOCK_METHOD(XSTATUS, XQUOTA_GetMaxSizeInKB, (XQUOTA_PART_HANDLE id, XULONG* pSize), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetFreeSizeInKB, (XQUOTA_PART_HANDLE id, XULONG* pSize), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetUsedSizeInKB, (XQUOTA_PART_HANDLE id, XULONG* pSize), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetMaxSizeInSeconds, (XQUOTA_PART_HANDLE id, XDURATION* pDuration), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetFreeSizeInSeconds, (XQUOTA_PART_HANDLE id, XDURATION* pDuration), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetUsedSizeInSeconds, (XQUOTA_PART_HANDLE id, XDURATION* pDuration), ());
    MOCK_METHOD(XSTATUS, XQUOTA_IsPresent, (XQUOTA_PART_HANDLE part, XBOOL* pIs_present), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetPartHandle, (XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, XQUOTA_ID id, XQUOTA_PART_HANDLE *part), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetPartQuotaID, (XQUOTA_PART_HANDLE part, XQUOTA_ID *id), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetPartDeviceHandle, (XQUOTA_PART_HANDLE part, XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetNumOfParts, (XQUOTA_ID id, XUSHORT *numParts), ());
    MOCK_METHOD(XSTATUS, XQUOTA_GetPartHandleFromIndex, (XQUOTA_ID id, XUSHORT idx, XQUOTA_PART_HANDLE *part), ());
    MOCK_METHOD(XSTATUS, XQUOTA_UTILS_ConvertKBToSeconds, (XQUOTA_PART_HANDLE part, XULONG size, XDURATION* pDuration), ());
    MOCK_METHOD(XSTATUS, XQUOTA_UTILS_ConvertSecondsToKB, (XQUOTA_PART_HANDLE part, XDURATION duration, XULONG *pSize), ());

    /* Mock APIs for XSCHED functions */
    MOCK_METHOD(XSTATUS, XSCHED_GetNextRecordingInfo, (XCATHANDLE hCatalog, XPROGRAM_ID *pNextProgID, XTIME *pNextTriggerTime), ());

#ifdef XTVSER_FEATURE_SIMULATE_DISK_CONFLICT
    MOCK_METHOD(XSTATUS, XQUOTA_SetNetworkQuotaSize_PerDevice, (XDEVMAN_LOGICAL_DEVICE_HANDLE logical_device_handle, XULONG network_quota_size, XQUOTA_PART_HANDLE network_part_handle), ());
#endif
};

#endif /* XPSCHED_API_MOCK_HEADER */