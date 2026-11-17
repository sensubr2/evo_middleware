/*
 * Copyright (c) Synamedia Limited 2026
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
 * cscampaignMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for cscampaign.c file. It uses a Unique class object to handle C to CPP call
    transition. Only the external dependencies of cscampaign.c that are not
    already provided by other linked AppEngine mocks are declared here.
 */

#ifndef CSCAMPAIGN_MOCK_HEADER
#define CSCAMPAIGN_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"
#include "csutilMockMatchers.h"

/* C headers used by cscampaign.c which are pure C headers */
#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "csutil.h"
#include "appenglog.h"

void CSCAMPAIGN_ResetForTest(void);
STATUS CSCAMPAIGN_LoadCampaignDataForTest(const UBYTE *data, ULONG size,
    CS_CAMPAIGN_UPDATE_RESULT *result);
STATUS CSCAMPAIGN_ParseAcquiredDataForTest(const UBYTE *data, ULONG size,
    CS_CAMPAIGN_UPDATE_RESULT *result);
STATUS CSCAMPAIGN_RequireBytesLoopForTest(ULONG size, ULONG offset, ULONG need,
    ULONG *reached, ULONG *evaluations);
STATUS CSCAMPAIGN_RequireBytesSwitchForTest(ULONG size, ULONG offset, ULONG need,
    ULONG *reached, ULONG *evaluations);
STATUS CSCAMPAIGN_RequireBytesReturnForTest(ULONG size, ULONG offset, ULONG need,
    ULONG *reached, ULONG *evaluations);

/* Read-only accessors for cscampaign module state, used by L1 tests to assert
   on the cached campaign data (e.g. after a malloc-failure path). */
USHORT CSCAMPAIGN_GetNumCampaignsForTest(void);
const void *CSCAMPAIGN_GetServiceCampaignDataForTest(void);

/* Seed a single active campaign in the module cache so tests can exercise the
   positive CSCAMPAIGN_GetSwitchedServiceCampaign path without driving the full
   binary parser. */
void CSCAMPAIGN_SeedSingleCampaignForTest(USHORT service_id, USHORT switched_service_id,
    UBYTE profile_id, ULONG start_time, ULONG end_time, ULONG expiration_date);

#ifdef __cplusplus
}
#endif


class AppEngine_cscampaignMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_cscampaignMock(){}

    /* Mock APIs - only the dependencies of cscampaign.c that are not
       already defined by other AppEngine mocks linked in the same test
       executable (e.g. APPBASE_Malloc/APPBASE_Free/APPBASE_GetShortFromByteArray
       are provided by the csprofile mock, and the SafeC helpers by the
       ciscosafec mock). */
    MOCK_METHOD(STATUS, CSUTIL_GetFileData, (const UBYTE *path, UBYTE **binary_data, ULONG *ffs_data_size), ());
    MOCK_METHOD(STATUS, CSUTIL_GetCampaignFileHeader, (UBYTE *header, ULONG header_capacity, ULONG *file_data_size), ());
    MOCK_METHOD(void, APPBASE_GetLongFromByteArray, (UBYTE *array, ULONG *value), ());
    MOCK_METHOD(void, CSACQUISITION_AcquisitionStart, (), ());
	MOCK_METHOD(STATUS, STORAGE_API_GetGeneralSettings, (NVRAM_GENERAL_SETTINGS *general_settings), ());
};

#endif /* CSCAMPAIGN_MOCK_HEADER */
