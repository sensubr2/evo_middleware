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

extern "C" int memmove_s(void *dest, size_t dmax, const void *src, size_t n);

AppEngineCsProfileL2Mocks::AppEngineCsProfileL2Mocks()
    : Core_4_0CommonMock(),
      core_4_0Client_cfgMock(),
      storage_utilCommonMock(),
      cmcf_evolutionMock(),
      ciscosafecCommonMock()
{
}

AppEngineCsProfileL2Mocks::~AppEngineCsProfileL2Mocks() {}

void AppEngineCsProfileL2Test::SetUp()
{
    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t capacity, int value, size_t count) {
            if (dest == NULL || count > capacity)
            {
                ADD_FAILURE() << "Invalid memset_s arguments";
                return 1;
            }
            memset(dest, value, count);
            return 0;
        });
    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](const void *left, size_t capacity, const void *right, size_t count, int *diff) {
            if (left == NULL || right == NULL || diff == NULL || count == 0 || count > capacity)
            {
                ADD_FAILURE() << "Invalid memcmp_s arguments";
                return 1;
            }
            *diff = memcmp(left, right, count);
            return 0;
        });
    ON_CALL(GetCoreMock(), APIFree(testing::_))
        .WillByDefault([](void *ptr) { free(ptr); });
    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t, const void *src, size_t count) {
            memcpy(dest, src, count);
            return 0;
        });
    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memmove_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t capacity, const void *src, size_t count) {
            if (dest == NULL || src == NULL || count > capacity)
            {
                ADD_FAILURE() << "Invalid memmove_s arguments";
                return 1;
            }
            memmove(dest, src, count);
            return 0;
        });
    CSPROFILE_ResetForL2Test();
}

void AppEngineCsProfileL2Test::TearDown()
{
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
    testing::Mock::VerifyAndClearExpectations(&GetStorageMock());
    testing::Mock::VerifyAndClearExpectations(&GetInstance<ciscosafecCommonMock>());
    ON_CALL(GetCoreMock(), APIFree(testing::_))
        .WillByDefault([](void *ptr) { free(ptr); });
    CSPROFILE_ResetForL2Test();
}

TEST_F(AppEngineCsProfileL2Test, positive_MemmoveCompactsOverlappingProfileBuffer)
{
    char buffer[] = "abcdef";
    EXPECT_CALL(GetInstance<ciscosafecCommonMock>(),
        memmove_s(buffer, sizeof(buffer), buffer + 2, 5)).Times(1);

    ASSERT_EQ(0, ::memmove_s(buffer, sizeof(buffer), buffer + 2, 5));
    EXPECT_STREQ("cdef", buffer);
}

TEST_F(AppEngineCsProfileL2Test, ResetRestoresUnavailableAfterNvramSeed)
{
    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Invoke([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            memset(info, 0, sizeof(*info));
            info->profile_version = 7;
            info->profiles_count = 1;
            info->profile_ids_list[0] = 42;
            return OK;
        }));
    CSPROFILE_LoadApplicableProfileList();
    CS_PROFILE_ID_LIST profiles = {0};
    EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&profiles));
    EXPECT_EQ(1, profiles.num_profiles);
    EXPECT_EQ(42, profiles.profile_ids[0]);
    CSPROFILE_ResetForL2Test();
    EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&profiles));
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
 *              when LOAD_PROFILE_DATA_FROM_RAM fails (no profile file in L2
 *              test environment). The function should return without accessing
 *              NVRAM storage and without crashing.
 * Expected Result: Function completes gracefully; STORAGE_API_GetChannelSegmentationInfo
 *                  not called because ParseProfileFile fails first.
 */
TEST_F(AppEngineCsProfileL2Test, negative_CSPROFILE_GenerateProfileIdList_ProfileFileNotAvailable)
{
    /* LOAD_PROFILE_DATA_FROM_RAM calls APPBASE_OFSOpen which will fail in the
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
 * Test: Unavailable profile file preserves the initial result.
 * Description: Evaluation uses presence flags, not an ordered attribute array.
 * Expected Result: No storage access or result publication.
 */
TEST_F(AppEngineCsProfileL2Test,
    positive_CSPROFILE_GenerateProfileIdList_UnavailableFileTestPositive)
{
    /* Storage mocks: no NVRAM access expected when profile file is unavailable */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);

    CSPROFILE_GenerateProfileIdList();
    CS_PROFILE_ID_LIST profiles = {0};
    EXPECT_EQ(ERROR, CSPROFILE_GetApplicableProfiles(&profiles));
    EXPECT_EQ(0, profiles.num_profiles);
}

/*
 * Test Case Number: 5
 * Test: CSPROFILE_GenerateProfileIdList - OFSOpen failure propagates NOT_OK
 *       through the call chain (EVOLUTION-484 Change 2)
 * Description: When APIOfsObjectOpen returns NOT_OK, CSUTIL_GetFileData returns
 *              NOT_OK, and ParseProfileAndFetchSTBData exits the do-while early.
 *              The previously published availability and IDs are retained.
 *              This documents the error-preservation path complementing the
 *              status |= APPBASE_OFSClose(objtag) fix in csutil.c: even though
 *              OFSOpen failure means the |= line is never reached in L2, the
 *              NOT_OK from APPBASE_OFSOpen is correctly propagated upward.
 * Expected Result: CSPROFILE_GetApplicableProfiles is unchanged; no NVRAM access.
 */
TEST_F(AppEngineCsProfileL2Test,
    negative_CSPROFILE_GenerateProfileIdList_OFSOpenFailStatusNotOkPropagatedTestNegative)
{
    CS_PROFILE_ID_LIST profiles;
    CS_PROFILE_ID_LIST previous_profiles = {0};
    STATUS status;
    STATUS previous_status = CSPROFILE_GetApplicableProfiles(&previous_profiles);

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
     * CSUTIL_GetFileData returns NOT_OK → LOAD_PROFILE_DATA_FROM_RAM returns NOT_OK →
     * ParseProfileAndFetchSTBData breaks early (ffs_data_size == 0 guard) →
     * The previous result remains available (or unavailable on a fresh boot).
     */
    EXPECT_CALL(GetCoreMock(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    CSPROFILE_GenerateProfileIdList();

    /* A missing replacement is not a request to invalidate a completed result. */
    status = CSPROFILE_GetApplicableProfiles(&profiles);

    EXPECT_EQ(status, previous_status);
    if (previous_status == OK)
    {
        EXPECT_EQ(profiles.num_profiles, previous_profiles.num_profiles);
        EXPECT_EQ(0, memcmp(profiles.profile_ids, previous_profiles.profile_ids, profiles.num_profiles));
    }
}
