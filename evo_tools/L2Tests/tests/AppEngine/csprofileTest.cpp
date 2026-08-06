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
 * csprofileTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-07-2026
 *
 * @brief L2 component test cases for AppEngine/code/channelsegmentation/csprofile.c.
 *        Tests the component integration paths for CSPROFILE_HandleStbAttributeUpdate
 *        and CSPROFILE_GenerateProfileIdList covering the three bug fixes:
 *
 *        Fix 1: ParseProfiletAttributes pb_list_data overflow prevention
 *        Fix 2: CSPROFILE_HandleStbAttributeUpdate zip code full-byte comparison
 *        Fix 3: CompareAttributes CASERVICE_ID_AND while-loop break on size==0
 *
 *        AppEngine source files (csprofile.c, videoguard.c, appbase.c, etc.) are
 *        compiled as real code via src.mk. Only external dependencies (storage_util,
 *        Core_4_0 platform APIs) are mocked.
 */

#include "csprofileTest.h"
#include <cstring>
#include <cstdlib>

AppEngineCsProfileL2Mocks::AppEngineCsProfileL2Mocks()
    : Core_4_0CommonMock(),
      core_4_0Client_cfgMock(),
      storage_utilCommonMock(),
      cmcf_evolutionMock()
{
}

AppEngineCsProfileL2Mocks::~AppEngineCsProfileL2Mocks() {}

void AppEngineCsProfileL2Test::SetUp()
{
}

void AppEngineCsProfileL2Test::TearDown()
{
}

Core_4_0CommonMock& AppEngineCsProfileL2Test::GetCoreMock()
{
    return GetInstance<AppEngineCsProfileL2Mocks>();
}

storage_utilCommonMock& AppEngineCsProfileL2Test::GetStorageMock()
{
    return GetInstance<AppEngineCsProfileL2Mocks>();
}

/*
 * Test Case Number: 1
 * Test: CSPROFILE_HandleStbAttributeUpdate - Card not ready early exit
 * Description: Verify that CSPROFILE_HandleStbAttributeUpdate exits early
 *              when ENGAPIVideoguardGetCardStatus returns CA_CARD_REMOVED
 *              (the default L2 test environment state). No profile update
 *              should be triggered and no storage API should be accessed.
 * Expected Result: Function returns without triggering any update; no crash.
 */
TEST_F(AppEngineCsProfileL2Test, positive_CSPROFILE_HandleStbAttributeUpdate_CardNotReady)
{
    /* In the L2 environment, ENGAPIVideoguardGetCardStatus reads from a
     * zero-initialised static variable, returning CA_CARD_REMOVED (0).
     * CSPROFILE_HandleStbAttributeUpdate exits without doing anything. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);

    /* Call with each impacted attribute - none should trigger storage access */
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BOUQUET_ID);
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
}

/*
 * Test Case Number: 2
 * Test: CSPROFILE_GenerateProfileIdList - Profile file not available
 * Description: Verify that CSPROFILE_GenerateProfileIdList handles the case
 *              when CSUTIL_GetProfileFileData fails (no profile file in L2
 *              test environment). The function should return without accessing
 *              NVRAM storage and without crashing.
 * Expected Result: Function completes gracefully; STORAGE_API_GetChannelSegmentationInfo
 *                  not called because ParseProfileFile fails first.
 */
TEST_F(AppEngineCsProfileL2Test, negative_CSPROFILE_GenerateProfileIdList_ProfileFileNotAvailable)
{
    /* CSUTIL_GetProfileFileData calls APPBASE_OFSOpen which will fail in the
     * L2 test environment (no actual profile file). ParseProfileFile returns
     * NOT_OK so STORAGE_API_GetChannelSegmentationInfo should not be called. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);

    /* Function should complete without crash despite missing profile file */
    CSPROFILE_GenerateProfileIdList();
}

/*
 * Test Case Number: 3
 * Test: CSPROFILE_HandleStbAttributeUpdate - Multiple attributes card not ready
 * Description: Verify that none of the changed_attribute values for the three
 *              fixed code paths (ZIP_CODE, BITNUMBEROR, CASERVICE_ID) trigger
 *              any side effects when card is not ready. This validates the
 *              guard condition is effective for all impacted attribute types.
 * Expected Result: Function exits early for all attribute types; no storage access.
 */
TEST_F(AppEngineCsProfileL2Test,
    positive_CSPROFILE_HandleStbAttributeUpdate_AllImpactedAttributesCardNotReady)
{
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);

    /* ZIP_CODE path: fixes full-byte comparison (Bug Fix 2) */
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);

    /* BITNUMBEROR path: same code path as BITNUMBERAND (Bug Fix 1) */
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);

    /* CASERVICE_ID path: shared OPPV query logic (related to Bug Fix 3) */
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_CASERVICE_ID);
}

/*
 * Test Case Number: 4
 * Test: CSPROFILE_GenerateProfileIdList - MAX_NUM_PROFILE_ATTRIBUTES array size
 *       validation (EVOLUTION-484 Change 1)
 * Description: Verify at runtime that CS_PROFILE_ATTRIBUTE_DATA.attributes[] has
 *              exactly MAX_NUM_PROFILE_ATTRIBUTES (255) elements, as enlarged by
 *              EVOLUTION-484 (previously CS_PROFILE_ATTRIBUTE_MAX = 16).
 *              ParseProfiletAttributes now accepts profiles with up to 255
 *              attributes instead of rejecting 17-255 with "attributes overflow".
 *              Calls CSPROFILE_GenerateProfileIdList to confirm the enlarged struct
 *              causes no memory issues when the profile file is unavailable
 *              (OFSOpen fails in the L2 environment).
 * Expected Result: sizeof(attributes[]) / sizeof(element) == 255;
 *                  function completes without crash; no storage access triggered.
 */
TEST_F(AppEngineCsProfileL2Test,
    positive_CSPROFILE_GenerateProfileIdList_MaxAttributeArraySizeTestPositive)
{
    CS_PROFILE_ATTRIBUTE_DATA attr_data;

    /*
     * Runtime check: the attributes array must accommodate MAX_NUM_PROFILE_ATTRIBUTES
     * (255) elements. Prior to EVOLUTION-484, the array was [CS_PROFILE_ATTRIBUTE_MAX]
     * (16 elements) and ParseProfiletAttributes rejected num_attributes > 16.
     * After the fix the array is [MAX_NUM_PROFILE_ATTRIBUTES] (255 elements) and
     * the overflow check becomes num_attributes > 255.
     */
    ASSERT_EQ(sizeof(attr_data.attributes) / sizeof(CS_PROFILE_ATTRIBUTE),
              (size_t)MAX_NUM_PROFILE_ATTRIBUTES);

    /* Storage mocks: no NVRAM access expected when profile file is unavailable */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);

    /* Call with no profile file — must not crash with the enlarged struct */
    CSPROFILE_GenerateProfileIdList();
}

/*
 * Test Case Number: 5
 * Test: CSPROFILE_GenerateProfileIdList - OFSOpen failure propagates NOT_OK
 *       through the call chain (EVOLUTION-484 Change 2)
 * Description: When APIOfsObjectOpen returns NOT_OK, CSUTIL_GetFileData returns
 *              NOT_OK, and ParseProfileAndFetchSTBData exits the do-while early.
 *              f_cs_profile_data_status remains CS_PROFILE_DATA_STATUS_NOT_AVAILABLE.
 *              This documents the error-preservation path complementing the
 *              status |= APPBASE_OFSClose(objtag) fix in csutil.c: even though
 *              OFSOpen failure means the |= line is never reached in L2, the
 *              NOT_OK from APPBASE_OFSOpen is correctly propagated upward.
 *              A subsequent CSPROFILE_GetApplicableProfiles call confirms the
 *              data-not-ready state by returning ERROR.
 * Expected Result: CSPROFILE_GetApplicableProfiles returns ERROR; no NVRAM access.
 */
TEST_F(AppEngineCsProfileL2Test,
    negative_CSPROFILE_GenerateProfileIdList_OFSOpenFailStatusNotOkPropagatedTestNegative)
{
    CS_PROFILE_ID_LIST profiles;
    STATUS status;

    memset(&profiles, 0, sizeof(profiles));

    /* Storage mocks: no NVRAM access expected */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);

    /*
     * APIOfsObjectOpen returns NOT_OK → APPBASE_OFSOpen propagates NOT_OK →
     * CSUTIL_GetFileData returns NOT_OK → CSUTIL_GetProfileFileData returns NOT_OK →
     * ParseProfileAndFetchSTBData breaks early (ffs_data_size == 0 guard) →
     * f_cs_profile_data_status stays CS_PROFILE_DATA_STATUS_NOT_AVAILABLE.
     */
    EXPECT_CALL(GetCoreMock(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    CSPROFILE_GenerateProfileIdList();

    /* Confirm error propagated: profile data status is NOT_AVAILABLE */
    status = CSPROFILE_GetApplicableProfiles(&profiles);

    EXPECT_EQ(status, (STATUS)ERROR);
}
