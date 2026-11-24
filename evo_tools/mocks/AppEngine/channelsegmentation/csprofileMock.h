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
 * csprofileMock.h
 * ============================
 *
 * @Author - Basavantakumar
 * @Created date - 26-07-2024
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for csprofile.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef CSPROFILE_MOCK_HEADER
#define CSPROFILE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"
#include "csutilMockMatchers.h"

/* To add the Header included in the original csprofile.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "stdbool.h"

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidld.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "context.h"
#include "client_cfg.h"

/* Appengine specific headers */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#include "csacquisition.h"
#include "csutil.h"
#include "mhcclient.h"
#include "appenglog.h"
#include "states.h"

void CSPROFILE_ResetForTest(void);
STATUS CSPROFILE_StoreProfileInfoForTest(void);
ULONG CSPROFILE_GetPromoCallsForTest(void);
ULONG CSPROFILE_GetCompletionCallsForTest(void);
BOOLEAN CSPROFILE_GetReevaluationPendingForTest(void);
BOOLEAN CSPROFILE_Test_AcquisitionPending(void);
STATUS CSPROFILE_Test_AcquisitionComplete(void);
STATUS CSPROFILE_InitializeEvaluationForTest(void);
STATUS CSPROFILE_CompareProfileForTest(BOOLEAN *completed);
STATUS CSPROFILE_FinalizeEvaluationForTest(void);
STATUS CSPROFILE_GetSubscriptionStateForTest(UBYTE *subscription_state);
STATUS CSPROFILE_RequireBytesBreakForTest(ULONG size, ULONG offset, ULONG need, BOOLEAN *continued);
STATUS CSPROFILE_RequireBytesReturnForTest(ULONG size, ULONG offset, ULONG need, BOOLEAN *continued);
BOOLEAN CSPROFILE_MatchZipCodeForTest(const UBYTE *str, const UBYTE *pattern);
BOOLEAN CSPROFILE_CompareAttributesForTest(CS_PROFILE_ATTRIBUTE_DATA *attribute, CS_STB_ATTRIBUTE_INFO *stb_attributes);
const CS_PROFILE_DATA *CSPROFILE_GetProfilesForTest(void);
STATUS CSPROFILE_PrepareParsingForTest(void);
STATUS CSPROFILE_ReleaseParsingForTest(void);
STATUS CSPROFILE_ParseHeaderForTest(BOOLEAN *unchanged);
STATUS CSPROFILE_ParseNodeForTest(BOOLEAN *completed);
STATUS CSPROFILE_FinishParsingForTest(void);
ULONG CSPROFILE_GetParsingOffsetForTest(void);
USHORT CSPROFILE_GetParsedCountForTest(void);
const CS_PROFILE_DATA *CSPROFILE_GetCandidateForTest(void);
BOOLEAN CSPROFILE_HasInitialStateForTest(void);
TIMEUTIL_TIMER *CSPROFILE_GetAttributeTimerForTest(void);
ULONG CSPROFILE_GetStateTimerForTest(void);
STATUS CSPROFILE_GetProcessingStatusForTest(void);
STATUS CSPROFILE_Test_StartTimer(ULONG *timer_id, ULONG delay, TIMER_CALLBACK callback, TAG user_data);
STATUS CSPROFILE_Test_StopTimer(ULONG timer_id);

/* Read-only accessors for csprofile module state, used by L1 tests to assert on
   the parse outcome. CSPROFILE_GetUpdateStatusForTest() returns the
   CS_PROFILE_UPDATE_STATUS enum value (CS_PROFILE_STATUS_PARSING_FAILED == 2)
   and CSPROFILE_GetDataStatusForTest() returns the CS_PROFILE_DATA_STATUS enum
   value (CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0). The enums are private to
   csprofile.c, hence the int-based accessors. */
USHORT CSPROFILE_GetNumProfilesForTest(void);
int CSPROFILE_GetDataStatusForTest(void);
int CSPROFILE_GetUpdateStatusForTest(void);

/* Write accessor for private update state, including STB-unavailable == 4.
   Card-ready recovery schedules cached evaluation, not file generation. */
void CSPROFILE_SetUpdateStatusForTest(int update_status);
/* Private parser outcomes: rejected=0, unchanged=1, updated=2. */
int CSPROFILE_ParseForTest(const UBYTE *data, ULONG size);
STATUS CSPROFILE_GetParseStatusForTest(void);
USHORT CSPROFILE_GetMasterVersionForTest(void);
USHORT CSPROFILE_GetCompletedVersionForTest(void);
void CSPROFILE_SetPendingForTest(UBYTE profile_counter, UBYTE applicable_counter, BOOLEAN refresh);
UBYTE CSPROFILE_GetProfileCounterForTest(void);
BOOLEAN CSPROFILE_GetRefreshForTest(void);

#ifdef __cplusplus
}
#endif

#define TEST_PROFILEVERSION_1  0x01
#define TEST_PROFILEVERSION_2  0x02
#define TEST_PROFILEVERSION_3  0x03
#define TEST_PROFILEVERSION_4  0x04
#define TEST_PROFILEVERSION_5  0x05
#define TEST_PROFILEVERSION_6  0x06
#define TEST_PROFILEVERSION_7  0x07
#define TEST_PROFILEVERSION_8  0x08
/* Versions 9-14 reserved for parsing-focused test cases */
#define TEST_PROFILEVERSION_9  0x09
#define TEST_PROFILEVERSION_10 0x0A
#define TEST_PROFILEVERSION_11 0x0B
#define TEST_PROFILEVERSION_12 0x0C
#define TEST_PROFILEVERSION_13 0x0D
#define TEST_PROFILEVERSION_14 0x0E

using namespace ::testing;

class AppEngine_csprofileMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_csprofileMock(){}

    /* Mock APIs */
    MOCK_METHOD(void, CSPROFILE_HandleCardStatus, (UBYTE card_status), ());
    MOCK_METHOD(STATUS, CSACQUISITION_ProfileProcessingComplete, (), ());
    MOCK_METHOD(BOOLEAN, CSACQUISITION_ProfileUpdatePending, (), ());
    MOCK_METHOD(STATUS, TIMERUTIL_StartTimer, (ULONG *timer_id, ULONG delay, TIMER_CALLBACK callback, TAG user_data), ());
    MOCK_METHOD(STATUS, TIMERUTIL_StopTimer, (ULONG timer_id), ());
    MOCK_METHOD(STATUS, CSUTIL_GetFileData, (const UBYTE *path, UBYTE **profile_binary_data, ULONG *ffs_data_size), ());
    MOCK_METHOD(STATUS, APPBASE_Malloc, (ULONG size, void **ptr), ());
    MOCK_METHOD(STATUS, APPBASE_Free, (void **ptr), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetChannelSegmentationInfo, (STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCardStatus, (UBYTE *card_status), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetBouquetID, (USHORT *bouquet_id), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetZipCode, (UBYTE *zip_code), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutChannelSegmentationInfo, (STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info), ());
    MOCK_METHOD(void, APPBASE_GetShortFromByteArray, (UBYTE *array, USHORT *value), ());
    MOCK_METHOD(BOOLEAN, CASERVICEMAPPING_IsCAServiceIdAutorized, (USHORT ca_service_id), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetOPPVTable, (USHORT slot, UBYTE *output_data, ULONG *output_data_size), ());
    MOCK_METHOD(STATUS, APPBASE_Itoa, (ULONG value, UBYTE *str, UBYTE base), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_GetLowBalanceType, (LOWBALNCE_THRESHOLD_TYPE *threshold_type), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_GetCardAuthorisationStatus, (UBYTE *card_authorised), ());
    MOCK_METHOD(STATUS, ENGAPIContextGetPrimaryContextID, (CONTEXT_ID *context_id), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCAStatus, (CONTEXT_ID context_id, VIDEOGUARD_CA_STATUS *ca_status), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_GetCARegionData, (UBYTE region_block_index, UBYTE **region_data_block), ());
    MOCK_METHOD(BOOLEAN, TIMEUTIL_IsTimerRunning, (TIMEUTIL_TIMER *timer), ());
    MOCK_METHOD(STATUS, APIEnquireSTBIdentityEx, (STB_IDENTITY_EX *identity_ex), ());

    /* Add other necessary mock methods here */
};

#endif /* CSPROFILE_MOCK_HEADER */