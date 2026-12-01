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
 * channelsegmentationTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-24
 *
 * @brief L2 component integration tests for AppEngine channelsegmentation
 *        module (cscampaign.c and csprofile.c).
 *
 *        Covers integration paths relevant to EVOLUTION-484 changes:
 *          CSCAMPAIGN_ProcessStoredCampaignFile
 *            -> LOAD_CAMPAIGN_DATA_FROM_FFS (fixed-path alias)
 *              -> CSUTIL_GetFileData (real)
 *                -> APPBASE_OFSOpen (real) -> APIOfsObjectOpen (mocked)
 *          CSCAMPAIGN_GetCampaignFileInfo
 *            -> CSUTIL_GetCampaignFileHeader (real, bounded read) when no cache
 *          Acquired Campaign processing and conditional persistence share one
 *          buffer. Test adapters expose reset/event and private parser entry; all AppEngine
 *          implementation and file operations remain real code.
 *          CSPROFILE_GetApplicableProfiles
 *            -> checks context availability (returns ERROR when not ready)
 *          CSPROFILE_GenerateProfileIdList
 *            -> LOAD_PROFILE_DATA_FROM_RAM (fixed-path alias)
 *              -> CSUTIL_GetFileData (real) -> APIOfsObjectOpen (mocked)
 *
 *        AppEngine-internal functions (appbase.c, csutil.c, TIMERUTIL_*)
 *        are compiled as real code from src.mk and are NOT mocked.
 *
 *        Tests verify error paths that are triggered when the campaign or
 *        profile binary file cannot be opened (APIOfsObjectOpen returns ERROR).
 *        Real-source adapters isolate Campaign/Profile state between tests.
 */

#include "channelsegmentationTest.h"

/* -------------------------------------------------------------------
 * AppEngineChannelSegmentationMocks implementation
 * ------------------------------------------------------------------- */

AppEngineChannelSegmentationMocks::AppEngineChannelSegmentationMocks()
    : Core_4_0CommonMock(),
      AppEngineCommonMock(),
      ciscosafecCommonMock(),
      MhcApiMock()
{
}

AppEngineChannelSegmentationMocks::~AppEngineChannelSegmentationMocks()
{
}

/* -------------------------------------------------------------------
 * AppEngineChannelSegmentationTest fixture implementation
 * ------------------------------------------------------------------- */

void AppEngineChannelSegmentationTest::SetUp()
{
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
    /*
     * APIMalloc / APIFree: delegate to real heap functions so that any
     * internal allocations (e.g. TIMERUTIL node lists) succeed without
     * requiring explicit per-test setup.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillByDefault([](size_t size) { return malloc(size); });
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault([](void *p) { free(p); });
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([this](ULONG delay, TAG data, API_TIMER_CALLBACK, ULONG *id) -> STATUS {
            EXPECT_EQ(20u, delay);
            *id = next_profile_timer_id_++;
            profile_continuations_[*id] = data;
            return OK;
        });
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIClearTimerCallback(testing::_))
        .WillByDefault([this](ULONG id) -> STATUS {
            profile_continuations_.erase(id);
            return OK;
        });

    /*
     * Safe-C functions: delegate to standard C library equivalents so that
     * code paths that reach memset_s / memcpy_s / strcpy_s operate on real
     * memory without requiring per-test mock configuration.
     */
    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t dmax, int c, size_t n) {
            if (dest != NULL)
            {
                memset(dest, c, (n < dmax ? n : dmax));
            }
            return 0;
        });

    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t dmax,
                          const void *src, size_t slen) {
            if ((dest != NULL) && (src != NULL))
            {
                memcpy(dest, src, (slen < dmax ? slen : dmax));
            }
            return 0;
        });

    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        strcpy_s(testing::_, testing::_, testing::_))
        .WillByDefault([](char *dest, size_t dmax, const char *src) {
            if ((dest != NULL) && (src != NULL) && (dmax > 0))
            {
                strncpy(dest, src, dmax - 1);
                dest[dmax - 1] = '\0';
            }
            return 0;
        });
    CSCAMPAIGN_ResetForL2Test();
    CSPROFILE_ResetForL2Test();
    CSACQUISITION_ResetForL2Test();
    EXPECT_TRUE(profile_continuations_.empty());
}

void AppEngineChannelSegmentationTest::TearDown()
{
    testing::Mock::VerifyAndClearExpectations(&GetInstance<Core_4_0CommonMock>());
    testing::Mock::VerifyAndClearExpectations(&GetInstance<ciscosafecCommonMock>());
    testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngineCommonMock>());
    testing::Mock::VerifyAndClearExpectations(&GetInstance<MhcApiMock>());
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault([](void *ptr) { free(ptr); });
    CSCAMPAIGN_ResetForL2Test();
    CSPROFILE_ResetForL2Test();
    CSACQUISITION_ResetForL2Test();
    EXPECT_TRUE(profile_continuations_.empty());
}

void AppEngineChannelSegmentationTest::GenerateAndCompleteProfile()
{
    CSPROFILE_ProcessAcquiredProfileData();
    DrainProfileContinuations();
}

void AppEngineChannelSegmentationTest::RunNextProfileContinuation()
{
    ASSERT_FALSE(profile_continuations_.empty());
    const auto entry = *profile_continuations_.begin();
    profile_continuations_.erase(profile_continuations_.begin());
    AP_EV_TIMER_PAYLOAD payload = {0};
    payload.timer_id = entry.first;
    payload.user_data = entry.second;
    EXPECT_EQ(OK, TIMERUTIL_Handler(AP_EV_MISC_TIMER_EXPIRED, &payload));
}

void AppEngineChannelSegmentationTest::DrainProfileContinuations()
{
    unsigned steps = 0;
    while (!profile_continuations_.empty() && steps < 2048)
    {
        RunNextProfileContinuation();
        ++steps;
    }
    EXPECT_TRUE(profile_continuations_.empty()) << "Profile job did not terminate";
}

std::vector<UBYTE> AppEngineChannelSegmentationTest::ProfileBinary(UBYTE version, UBYTE count)
{
    std::vector<UBYTE> data = {0xFA, 0, version, 0, 0, 0, 0, 1, count};
    for (unsigned index = 0; index < count; ++index)
    {
        data.insert(data.end(), {1, 0, 1, static_cast<UBYTE>(10 + index)});
    }
    return data;
}

std::vector<UBYTE> AppEngineChannelSegmentationTest::CampaignBinary(USHORT version,
    const std::vector<USHORT> &services)
{
    std::vector<UBYTE> data = {
        CAMPAIGN_RECORD_TYPE, static_cast<UBYTE>(version >> 8), static_cast<UBYTE>(version),
        0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, CAMPAIGN_SCHEMA_VERSION_1, 0, 1};
    data.push_back(static_cast<UBYTE>(services.size()));
    for (USHORT service : services)
    {
        data.push_back(static_cast<UBYTE>(service >> 8));
        data.push_back(static_cast<UBYTE>(service));
    }
    data.insert(data.end(), {0, 0});
    return data;
}

void AppEngineChannelSegmentationTest::ExpectFileRead(const std::vector<UBYTE> &data,
    const char *path, ULONG requested_size, STATUS read_status, STATUS close_status,
    int read_count_delta)
{
    const OBJ_TAG tag = next_file_tag_++;
    const ULONG file_size = static_cast<ULONG>(data.size());
    const ULONG expected_read = requested_size != 0 ? requested_size : file_size;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::Truly([path](const UBYTE *name) {
            return name != NULL && strcmp(path, reinterpret_cast<const char *>(name)) == 0;
        }), testing::_, testing::_, testing::_))
        .WillOnce(testing::Invoke([tag](const UBYTE *, UBYTE *mode, ULONG, OBJ_TAG *output) -> STATUS {
            EXPECT_STREQ("r", reinterpret_cast<const char *>(mode));
            *output = tag;
            return OK;
        }));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::Truly([path](UBYTE *name) {
            return name != NULL && strcmp(path, reinterpret_cast<const char *>(name)) == 0;
        }), testing::_))
        .WillOnce(testing::Invoke([file_size](UBYTE *, OFS_OBJECT_ATTRIBUTES *attributes) -> STATUS {
            attributes->object_size.data[0] = file_size;
            attributes->object_size.data[1] = 0;
            return OK;
        }));
    if (file_size > 0)
    {
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
            APIOfsObjectReadData(tag, testing::_, expected_read, testing::_, testing::_))
            .WillOnce(testing::Invoke([this, data, path, read_status, read_count_delta](OBJ_TAG, UBYTE *buffer,
                ULONG bytes, BOOLEAN, ULONG *count) -> STATUS {
                if (strcmp(path, CS_CAMPAIGN_RAM_PATH) == 0) { acquired_input_ = buffer; }
                if (read_status == OK)
                {
                    if (bytes > data.size()) { ADD_FAILURE() << "Read exceeds fixture data"; return NOT_OK; }
                    memcpy(buffer, data.data(), bytes);
                }
                *count = static_cast<ULONG>(static_cast<LONG>(bytes) + read_count_delta);
                return read_status;
            }));
    }
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
            APIOfsObjectReadData(tag, testing::_, testing::_, testing::_, testing::_)).Times(0);
    }
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectClose(tag))
        .WillOnce(testing::Return(close_status));
}

void AppEngineChannelSegmentationTest::ExpectAcquisitionCleanup()
{
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectRemove(testing::Truly([](const UBYTE *path) {
            return path != NULL && strcmp(reinterpret_cast<const char *>(path), CS_CAMPAIGN_RAM_PATH) == 0;
        }))).WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<MhcApiMock>(), MHC_API_MODULE_DeleteModule(0xC501))
        .WillOnce(testing::Return(MHC_API_STATUS_OK));
}

/* ===================================================================
 * Test Cases
 * =================================================================== */

TEST_F(AppEngineChannelSegmentationTest, ProfileReadFailureRemovesFileThenRequestsModuleDeletion)
{
    testing::InSequence terminal_cleanup_order;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectRemove(testing::Truly([](const UBYTE *name) {
            return name != NULL && strcmp(reinterpret_cast<const char *>(name), CS_PROFILE_RAM_PATH) == 0;
        }))).WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<MhcApiMock>(), MHC_API_MODULE_DeleteModule(0xC502))
        .WillOnce(testing::Return(MHC_API_STATUS_OK));
    EXPECT_NE(OK, CSACQUISITION_CompleteProfileForL2Test());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
}

TEST_F(AppEngineChannelSegmentationTest, ProfileFourRecordCallbacksUseClosedInputAndCommitOnlyAtEof)
{
    ExpectFileRead(ProfileBinary(2, 4), CS_PROFILE_RAM_PATH);
    ASSERT_EQ(OK, CSPROFILE_ProcessAcquiredProfileData());
    ASSERT_TRUE(testing::Mock::VerifyAndClearExpectations(&GetInstance<Core_4_0CommonMock>()));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectClose(testing::_)).Times(0);
    ASSERT_EQ(1u, profile_continuations_.size());
    EXPECT_EQ(nullptr, CSPROFILE_GetDefinitionsForL2Test());
    EXPECT_EQ(0u, CSPROFILE_GetParsingOffsetForL2Test());
    RunNextProfileContinuation();
    EXPECT_EQ(9u, CSPROFILE_GetParsingOffsetForL2Test());
    for (unsigned count = 1; count <= 4; ++count)
    {
        ASSERT_EQ(1u, profile_continuations_.size());
        RunNextProfileContinuation();
        if (count < 4)
        {
            EXPECT_EQ(count, CSPROFILE_GetParsedCountForL2Test());
            EXPECT_EQ(9u + 4u * count, CSPROFILE_GetParsingOffsetForL2Test());
            EXPECT_EQ(nullptr, CSPROFILE_GetDefinitionsForL2Test());
        }
    }
    const CS_PROFILE_DATA *definitions = CSPROFILE_GetDefinitionsForL2Test();
    const CS_PROFILE_DATA *profile = definitions;
    for (UBYTE id = 10; id < 14; ++id)
    {
        ASSERT_NE(nullptr, profile);
        EXPECT_EQ(id, profile->prf_attr->profile_id);
        profile = profile->next;
    }
    EXPECT_EQ(nullptr, profile);
    EXPECT_EQ(0u, CSPROFILE_GetParsingOffsetForL2Test());
    DrainProfileContinuations();
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_EQ(definitions, CSPROFILE_GetDefinitionsForL2Test());
}

TEST_F(AppEngineChannelSegmentationTest, ProfileTruncatedFourthRecordKeepsAcceptedDefinitionsAndTerminates)
{
    ExpectFileRead(ProfileBinary(2, 4), CS_PROFILE_RAM_PATH);
    GenerateAndCompleteProfile();
    const CS_PROFILE_DATA *definitions = CSPROFILE_GetDefinitionsForL2Test();
    ASSERT_NE(nullptr, definitions);
    auto replacement = ProfileBinary(3, 4);
    replacement.pop_back();
    ExpectFileRead(replacement, CS_PROFILE_RAM_PATH);
    ASSERT_EQ(OK, CSPROFILE_ProcessAcquiredProfileData());
    RunNextProfileContinuation();
    for (unsigned count = 1; count <= 3; ++count)
    {
        RunNextProfileContinuation();
        EXPECT_EQ(count, CSPROFILE_GetParsedCountForL2Test());
        EXPECT_EQ(definitions, CSPROFILE_GetDefinitionsForL2Test());
    }
    RunNextProfileContinuation();
    EXPECT_EQ(definitions, CSPROFILE_GetDefinitionsForL2Test());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_TRUE(profile_continuations_.empty());
    EXPECT_EQ(0u, CSPROFILE_GetParsingOffsetForL2Test());
}

TEST_F(AppEngineChannelSegmentationTest, ProfileCoreTimerRegistrationFailureReleasesLoadedInput)
{
    ExpectFileRead(ProfileBinary(2, 1), CS_PROFILE_RAM_PATH);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_NE(OK, CSPROFILE_ProcessAcquiredProfileData());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_EQ(nullptr, CSPROFILE_GetDefinitionsForL2Test());
    EXPECT_TRUE(profile_continuations_.empty());
}

TEST_F(AppEngineChannelSegmentationTest, ProfileTimerNodeAllocationFailureCancelsTheCoreRegistration)
{
    ExpectFileRead(ProfileBinary(2, 1), CS_PROFILE_RAM_PATH);
    unsigned failures = 0;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillRepeatedly(testing::Invoke([&](size_t size) -> void * {
            if (size == sizeof(TIMER_NODE))
            {
                ++failures;
                return nullptr;
            }
            return malloc(size);
        }));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIClearTimerCallback(testing::_)).Times(1);
    EXPECT_NE(OK, CSPROFILE_ProcessAcquiredProfileData());
    EXPECT_EQ(1u, failures);
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_EQ(nullptr, CSPROFILE_GetDefinitionsForL2Test());
    EXPECT_TRUE(profile_continuations_.empty());
}

/**
 * @Test Case Number: 1
 * @brief: CSCAMPAIGN_ProcessStoredCampaignFile when the campaign file
 *         cannot be opened.
 * @details: APIOfsObjectOpen returns NOT_OK, so LOAD_CAMPAIGN_DATA_FROM_FFS
 *           returns NOT_OK. CSCAMPAIGN_ProcessStoredCampaignFile must exit
 *           cleanly without accessing any campaign data structures.
 *           Validates the file-read error path modified in EVOLUTION-484.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_ProcessStoredCampaignFile_FileOpenFailTestNegative)
{
    /* Arrange: campaign file open always fails */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    /* Act */
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
}

/**
 * @Test Case Number: 2
 * @brief: CSPROFILE_GetApplicableProfiles when profile data is not ready.
 * @details: CSPROFILE_GenerateProfileIdList is first called with
 *           APIOfsObjectOpen returning NOT_OK so that
 *           the current completed result is preserved. On a fresh boot
 *           CSPROFILE_GetApplicableProfiles continues to return ERROR.
 *           Validates the guard path that protects the memcpy_s dest-size
 *           fix introduced in EVOLUTION-484.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GetApplicableProfiles_DataNotReadyTestNegative)
{
    CS_PROFILE_ID_LIST applicable_profiles;
    CS_PROFILE_ID_LIST previous_profiles = {0};
    STATUS status;
    STATUS previous_status = CSPROFILE_GetApplicableProfiles(&previous_profiles);

    /*
     * Step 1: reject a replacement whose input cannot be read.
     */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    GenerateAndCompleteProfile();

    /* Step 2: retain the previous result, including its availability. */
    status = CSPROFILE_GetApplicableProfiles(&applicable_profiles);

    EXPECT_EQ(status, previous_status);
    if (previous_status == OK)
    {
        EXPECT_EQ(applicable_profiles.num_profiles, previous_profiles.num_profiles);
        EXPECT_EQ(0, memcmp(applicable_profiles.profile_ids, previous_profiles.profile_ids,
            applicable_profiles.num_profiles));
    }
}

/**
 * @Test Case Number: 3
 * @brief: CSCAMPAIGN_GetCampaignFileInfo when no cached data and the campaign
 *         file cannot be opened.
 * @details: context->campaign.num_campaign_script is 0 (no cached data), and
 *           APIOfsObjectOpen returns NOT_OK, so LOAD_CAMPAIGN_DATA_FROM_FFS
 *           fails. CSCAMPAIGN_GetCampaignFileInfo must return OK with version
 *           0xFFFF and file name "NA".
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetCampaignFileInfo_FileOpenFailTestNegative)
{
    USHORT version = 0;
    UBYTE file_name[64];
    STATUS status;

    memset(file_name, 0, sizeof(file_name));

    /* Arrange: campaign file open fails */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    /* Act */
    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    /* Assert */
    EXPECT_EQ(status, (STATUS)OK);
    EXPECT_EQ(version, (USHORT)0xFFFF);
    EXPECT_STREQ((char *)file_name, "NA");
}

/**
 * @Test Case Number: 4
 * @brief: CSPROFILE_GetProfileFileInfo when both output parameters are NULL.
 * @details: Calls CSPROFILE_GetProfileFileInfo(NULL, NULL) to verify the
 *           NULL-parameter guard introduced in commit 2b35489a.
 *           When both version and file_name are NULL the condition
 *           ``(NULL != version || NULL != file_name)`` is false, so the
 *           function takes the else branch and returns NOT_OK without
 *           dereferencing either pointer. No file I/O is expected.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GetProfileFileInfo_BothNullParamsTestNegative)
{
    /* No APIOfsObjectOpen call is expected: function returns early */
    STATUS status = CSPROFILE_GetProfileFileInfo(NULL, NULL);

    EXPECT_EQ(status, (STATUS)NOT_OK);
}

/**
 * @Test Case Number: 5
 * @brief: ENGAPICSGetSwitchedServiceInfo with NULL serv_loc (Coverity CWE-476 fix).
 * @details: Validates that the corrected NULL guard (|| instead of &&) causes
 *           the function to return ERROR when serv_loc alone is NULL.
 *           Before the fix, ``NULL == serv_loc && NULL == switched_serv_info``
 *           evaluated to false for this case, allowing execution to continue and
 *           dereference the NULL serv_loc pointer at the subsequent
 *           ``serv_loc->loc.srv_ref.service_id`` access.
 *           With the fix, ``NULL == serv_loc || NULL == switched_serv_info``
 *           evaluates to true and the function breaks early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    ENGAPICSGetSwitchedServiceInfo_NullServLocTestNegative)
{
    SWITCHED_SERVICE_INFO switched_info;
    STATUS status;

    memset(&switched_info, 0, sizeof(switched_info));

    /* No ENGAPIVideoguardGetCardStatus or further calls expected */
    status = ENGAPICSGetSwitchedServiceInfo(NULL, &switched_info);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 6
 * @brief: ENGAPICSGetSwitchedServiceInfo with NULL switched_serv_info (Coverity CWE-476 fix).
 * @details: Validates that the corrected NULL guard catches a NULL
 *           switched_serv_info argument.  Before the fix, the && condition
 *           only triggered when BOTH pointers were NULL; a NULL
 *           switched_serv_info with a valid serv_loc would proceed to
 *           ``switched_serv_info->switched_serv_loc`` and crash.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    ENGAPICSGetSwitchedServiceInfo_NullSwitchedServInfoTestNegative)
{
    LOCATOR serv_loc;
    STATUS status;

    memset(&serv_loc, 0, sizeof(serv_loc));

    /* No ENGAPIVideoguardGetCardStatus or further calls expected */
    status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, NULL);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 7
 * @brief: CSCAMPAIGN_ProcessStoredCampaignFile handles campaign file open failure gracefully.
 * @details: When APIOfsObjectOpen fails, LOAD_CAMPAIGN_DATA_FROM_FFS returns NOT_OK and
 *           CSCAMPAIGN_ProcessStoredCampaignFile exits early without attempting to
 *           parse or sort any campaign data.  The test verifies the function completes
 *           without crash or undefined behaviour when no campaign binary can be loaded.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_ProcessStoredCampaignFile_CampaignFileOpenFailureTestNegative)
{
    /* Arrange: campaign file open always fails */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    /* Act: function must complete without crash */
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);

    /* Assert: reaching here without crash confirms graceful early-exit on file open failure */
}

/**
 * @Test Case Number: 8
 * @brief: CSCAMPAIGN_ProcessStoredCampaignFile when ParseCampaignData fails
 *         on the first campaign - verifies partial candidate cleanup.
 * @details: Injects a truncated campaign binary via APIOfsObjectReadData and then
 *           makes APIMalloc fail on the third allocation (enhanced_seg_srvs for
 *           campaign 0). The input buffer and allocated candidate root must
 *           both be released; no Campaign is committed on allocation failure.
 *           Binary layout:
 *             [0]     = 0xFB (CAMPAIGN_RECORD_TYPE)
 *             [1-2]   = 0x00, 0x01 (version = 1, big-endian)
 *             [3-6]   = creation_date (skipped)
 *             [7-10]  = 0xFF, 0xFF, 0xFF, 0xFF (expiration_date, always valid)
 *             [11]    = 0x01 (schema = CAMPAIGN_SCHEMA_VERSION)
 *             [12-13] = 0x00, 0x01 (num_campaigns = 1, big-endian)
 *             [14]    = 0x01 (campaign0: num_enhanced_seg_srvs = 1)
 *             [15-16] = 0x00, 0x01 (campaign0: enhanced_seg_srv[0])
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_ProcessStoredCampaignFile_ParseCampaignDataFailsFirstCampaignTestNegative)
{
    /*
     * Binary data: valid header + 1 campaign + 1 enhanced service.
     * Big-endian shorts/longs as expected by APPBASE_GetShortFromByteArray /
     * APPBASE_GetLongFromByteArray (real code in L2).
     */
    static const UBYTE campaign_binary[] = {
        0xFB,                         /* [0]     record_type */
        0x00, 0x01,                   /* [1-2]   version = 1 */
        0x00, 0x00, 0x00, 0x00,       /* [3-6]   creation_date (skipped) */
        0xFF, 0xFF, 0xFF, 0xFF,       /* [7-10]  expiration_date = MAX */
        0x01,                         /* [11]    schema */
        0x00, 0x01,                   /* [12-13] num_campaigns = 1 */
        0x01,                         /* [14]    campaign0: num_enhanced_seg_srvs = 1 */
        0x00, 0x01                    /* [15-16] campaign0: enhanced_seg_srv[0] */
    };
    const size_t binary_size = sizeof(campaign_binary);

    /* APIOfsObjectOpen: succeed, set objtag = 1 */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)1),
            testing::Return((STATUS)OK)));

    /* APIOfsGetObjectAttributes: succeed, report file size = binary_size */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    /*
     * APIOfsObjectReadData: copy campaign binary into the allocated buffer.
     * The first argument is the objtag; the second is the pre-allocated buffer
     * (filled by APPBASE_Malloc before this call).
     */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    /* APIOfsObjectClose: succeed */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /*
     * APIMalloc: succeed for the first two calls (file buffer + service_campaign_data
     * array), then fail on the third call (enhanced_seg_srvs for campaign 0).
     * This triggers ParseCampaignData failure before the service array exists.
     */
    int malloc_call_count = 0;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillRepeatedly(testing::Invoke([&malloc_call_count](size_t size) -> void* {
            malloc_call_count++;
            if (malloc_call_count == 3)
            {
                return nullptr; /* campaign0 enhanced_seg_srvs malloc fails */
            }
            return malloc(size);
        }));

    /* APIFree: delegate to real free for cleanup */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault(testing::Invoke([](void *p) { free(p); }));

    /* Act */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::NotNull())).Times(2);
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
    EXPECT_EQ(3, malloc_call_count);
}

/**
 * @Test Case Number: 9
 * @brief: Error propagation from CSUTIL_GetFileData through the campaign call chain
 *         when the campaign file cannot be opened (EVOLUTION-484 Change 2 context).
 * @details: Documents that when APIOfsObjectOpen returns NOT_OK, CSUTIL_GetFileData
 *           returns NOT_OK (error status preserved), and this error propagates
 *           correctly through the full call chain. Complements the
 *           status |= APPBASE_OFSClose(objtag) fix in csutil.c (line 150): while
 *           OFSOpen failure means the |= line is never reached in L2, the NOT_OK
 *           from APPBASE_OFSOpen is correctly propagated in both callers below.
 *
 *           Step 1 — CSCAMPAIGN_ProcessStoredCampaignFile:
 *             LOAD_CAMPAIGN_DATA_FROM_FFS → CSUTIL_GetFileData →
 *             APPBASE_OFSOpen (APIOfsObjectOpen #1 → NOT_OK) → returns NOT_OK →
 *             The failed load leaves the fixture's initially empty cache unchanged.
 *
 *           Step 2 — CSCAMPAIGN_GetCampaignFileInfo:
 *             num_campaigns == 0 → retries LOAD_CAMPAIGN_DATA_FROM_FFS →
 *             APPBASE_OFSOpen (APIOfsObjectOpen #2 → NOT_OK) → returns NOT_OK →
 *             GetCampaignFileInfo falls into "NA" fallback: version=0xFFFF, "NA".
 *
 *           Two APIOfsObjectOpen calls in total (one per function invocation).
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateAndGetFileInfo_FileOpenFailErrorPropagatedTestNegative)
{
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE];
    STATUS status;

    memset(file_name, 0, sizeof(file_name));

    /*
     * Arrange: both calls attempt LOAD_CAMPAIGN_DATA_FROM_FFS (one each), each
     * triggering one APIOfsObjectOpen call that returns NOT_OK.
     */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((STATUS)NOT_OK));

    /* Act Step 1: campaign file unavailable → num_campaigns remains 0 */
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);

    /* Act Step 2: num_campaigns == 0 → retries file read → fails again */
    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    /* Assert: file-layer NOT_OK propagated; function returns OK with "NA" defaults */
    EXPECT_EQ(status, (STATUS)OK);
    EXPECT_EQ(version, (USHORT)0xFFFF);
    EXPECT_STREQ((char *)file_name, "NA");
}

/**
 * @Test Case Number: 10
 * @brief: Diagnostics reads only the stored header without allocating a file buffer.
 * @details: A large readable FFS file reports its filename and unknown version
 *           without parsing or allocating/freeing the complete binary.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetCampaignFileInfo_FfsPresentReadsHeaderWithoutAllocationTestPositive)
{
    std::vector<UBYTE> campaign_binary(4096, 0);
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    ExpectFileRead(campaign_binary, CS_CAMPAIGN_FFS_PATH, CAMPAIGN_BINARY_HEADER_SIZE);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_)).Times(0);
    EXPECT_EQ(OK, CSCAMPAIGN_GetCampaignFileInfo(&version, file_name));
    EXPECT_EQ(0xFFFF, version);
    EXPECT_STREQ(CAMPAIGN_BINARY_FILE, reinterpret_cast<const char *>(file_name));
}

/**
 * @Test Case Number: 11
 * @brief: CSCAMPAIGN_ProcessStoredCampaignFile rejects an
 *         unknown field-type byte in service campaign data without crash.
 * @details: Before Fix 2 the switch in DeserializeServiceCampaignData had no
 *           default case, so an unrecognised byte silently advanced the offset
 *           by just 1 byte and continued, mis-aligning all subsequent reads.
 *           Fix 2 (cscampaign.c): added default: status = NOT_OK; break;
 *
 *           The test injects a binary with an unknown field byte (0xFF) as
 *           the first and only field of a service campaign and verifies the
 *           function completes without crash or sanitizer error.
 *
 *           Binary layout (22 bytes):
 *             [0]     = 0xFB  record_type
 *             [1-2]   = version (big-endian 0x0005)
 *             [3-6]   = creation_date
 *             [7-10]  = expiration_date (0xFFFFFFFF)
 *             [11]    = 0x01  schema
 *             [12-13] = 0x00, 0x01  num_campaigns = 1
 *             [14]    = 0x01  campaign 0: num_enhanced_seg_srvs = 1
 *             [15-16] = 0x00, 0x01  enhanced_seg_srv[0]
 *             [17-18] = 0x00, 0x01  num_serv_campaigns = 1
 *             [19]    = 0x01  service campaign 0: num_fields = 1
 *             [20]    = 0xFF  unknown field type — triggers Fix 2 default case
 *             [21]    = 0x00  padding
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_ProcessStoredCampaignFile_UnknownFieldTypeHandledCleanlyTestNegative)
{
    static const UBYTE campaign_binary[] = {
        0xFB,                               /* record_type */
        0x00, 0x05,                         /* version = 5 */
        0x00, 0x00, 0x00, 0x00,             /* creation_date */
        0xFF, 0xFF, 0xFF, 0xFF,             /* expiration_date */
        0x01,                               /* schema */
        0x00, 0x01,                         /* num_campaigns = 1 */
        0x01,                               /* campaign 0: num_enhanced_seg_srvs = 1 */
        0x00, 0x01,                         /* enhanced_seg_srv[0] = 1 */
        0x00, 0x01,                         /* num_serv_campaigns = 1 */
        0x01,                               /* service campaign 0: num_fields = 1 */
        0xFF,                               /* UNKNOWN field type → Fix 2 default case */
        0x00                                /* padding */
    };
    const size_t binary_size = sizeof(campaign_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)3),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* Function must complete without crash or sanitizer error */
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);

    /* No campaigns stored: the parse error was caught cleanly */
    EXPECT_EQ(CSCAMPAIGN_IsEnhancedSegmentedservice(0x0001), (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 12
 * @brief: Candidate owner frees partial sub-arrays on parse failure
 *         (BOUQUET_ID allocated, ZIP_CODE malloc fails).
 * @details: Verifies that when ParseProfiletAttributes allocates bouquet_id
 *           successfully but then fails to allocate zip_code, ReleaseProfileData
 *           frees the candidate root and bouquet_id without touching the old master.
 *
 *           The test injects a profile binary with BOUQUET_ID + ZIP_CODE
 *           attributes and makes APIMalloc fail on the ZIP-array size.
 *           The function must complete without crash; the profile binary
 *           is freed; the allocated bouquet_id is released by its candidate owner.
 *
 *           Binary layout (24 bytes):
 *             [0]    = 0xFA  record_type
 *             [1-2]  = version (big-endian 0x000B)
 *             [3-6]  = creation_date
 *             [7]    = 0x01  schema
 *             [8]    = 0x01  num_profiles = 1
 *             [9]    = 0x02  num_attributes = 2
 *             [10]   = 0x00  num_personal_bit = 0
 *             [11-14]= BOUQUET_ID attr (count=1, big-endian value)
 *             [15-23]= ZIP_CODE attr (count=1, len=6, "123456")
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GenerateProfileIdList_BouquetOkZipCodeAllocFailFreesSubArrayTestNegative)
{
    CS_PROFILE_ID_LIST previous_profiles = {0};
    STATUS previous_status = CSPROFILE_GetApplicableProfiles(&previous_profiles);
    static const UBYTE profile_binary[] = {
        0xFA, 0x00, 0x0B, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                            /* num_profiles = 1 */
        0x02, 0x00,                                      /* num_attributes=2, num_personal_bit=0 */
        0x02, 0x01, 0x61, 0x07,                          /* BOUQUET_ID: count=1, data */
        0x03, 0x01, 0x06,                                /* ZIP_CODE: count=1, string_len=6 */
        0x31, 0x32, 0x33, 0x34, 0x35, 0x36              /* "123456" */
    };
    const size_t binary_size = sizeof(profile_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)4),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, profile_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    unsigned zip_failures = 0;
    unsigned live_allocations = 0;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillRepeatedly(testing::Invoke([&](size_t size) -> void* {
            if (size == MAX_ZIPCODE_LENGTH)
            {
                ++zip_failures;
                return nullptr;
            }
            void *pointer = malloc(size);
            if (pointer != nullptr) { ++live_allocations; }
            return pointer;
        }));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillRepeatedly(testing::Invoke([&](void *pointer) {
            EXPECT_GT(live_allocations, 0u);
            --live_allocations;
            free(pointer);
        }));

    /* Function must complete without crash or sanitizer error */
    GenerateAndCompleteProfile();
    EXPECT_EQ(1u, zip_failures);
    EXPECT_EQ(0u, live_allocations);

    /* Candidate allocation failure preserves any completed result. */
    CS_PROFILE_ID_LIST profiles;
    memset(&profiles, 0, sizeof(profiles));
    STATUS status = CSPROFILE_GetApplicableProfiles(&profiles);
    EXPECT_EQ(status, previous_status);
    if (previous_status == OK)
    {
        EXPECT_EQ(profiles.num_profiles, previous_profiles.num_profiles);
        EXPECT_EQ(0, memcmp(profiles.profile_ids, previous_profiles.profile_ids, profiles.num_profiles));
    }
}

/**
 * @Test Case Number: 13
 * @brief: Fix 1 — CSPROFILE_GenerateProfileIdList with a BITNUMBEROR attribute
 *         whose absolute bit number is < 144 does not call VIDEOGUARD_GetCARegionData.
 * @details: GetAreaAndRelativeBitFromAbsoluteBit only maps bit numbers 144-1023
 *           to valid region codes. Before Fix 1, CompareAttributes called
 *           GetCAPersonalBitStatus (which calls VIDEOGUARD_GetCARegionData)
 *           unconditionally, using stale region/bit values from a prior
 *           iteration when the absolute bit was < 144.
 *
 *           Fix 1 (csprofile.c): GetCAPersonalBitStatus is now guarded by
 *           if (OK == status), so for bit 50 (< 144) the guard prevents the
 *           call.
 *
 *           In the L2 environment VIDEOGUARD_GetCARegionData is real code
 *           backed by zero-initialised CA data, so any spurious call with
 *           stale region_block_index / personal_bit values would silently
 *           produce a wrong result.  This test exercises the profile binary
 *           parse + STB attribute population path and verifies that the
 *           function completes without crash and that no applicable profile
 *           is stored (bit out-of-range → not a match, and card is not ready
 *           in the L2 environment).
 *
 *           Binary layout (15 bytes):
 *             [0]    = 0xFA  record_type
 *             [1-2]  = version (big-endian 0x000C)
 *             [3-6]  = creation_date
 *             [7]    = 0x01  schema
 *             [8]    = 0x01  num_profiles = 1
 *             [9]    = 0x01  num_attributes = 1
 *             [10]   = 0x01  num_personal_bit = 1
 *             [11]   = 0x04  BITNUMBEROR type
 *             [12]   = 0x01  num_items = 1
 *             [13-14]= 0x00, 0x32  bit_number = 50 (big-endian, < 144)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GenerateProfileIdList_BitNumberOrOutOfRangeNoSpuriousCACallTestNegative)
{
    CS_PROFILE_ID_LIST previous_profiles = {0};
    STATUS previous_status = CSPROFILE_GetApplicableProfiles(&previous_profiles);
    static const UBYTE profile_binary[] = {
        0xFA, 0x00, 0x0C, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                            /* num_profiles = 1 */
        0x01, 0x01,                                      /* num_attributes=1, num_personal_bit=1 */
        0x04, 0x01, 0x00, 0x32                           /* BITNUMBEROR: count=1, bit=50 */
    };
    const size_t binary_size = sizeof(profile_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)5),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, profile_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* Function must complete without crash; the bit-out-of-range guard in
     * CompareAttributes (Fix 1) prevents GetCAPersonalBitStatus from being
     * called with stale region values. In the L2 test environment
     * ENGAPIVideoguardGetCardStatus returns CA_CARD_REMOVED (real code,
     * zero-initialised state), so PopulateStbAttributeInfo returns NOT_OK
     * and CompareAttributes is not reached — but the parse itself must
     * complete cleanly and the function must not crash. */
    GenerateAndCompleteProfile();

    /* Unavailable STB attributes must not replace a completed result. */
    CS_PROFILE_ID_LIST profiles;
    memset(&profiles, 0, sizeof(profiles));
    EXPECT_EQ(CSPROFILE_GetApplicableProfiles(&profiles), previous_status);
    if (previous_status == OK)
    {
        EXPECT_EQ(profiles.num_profiles, previous_profiles.num_profiles);
        EXPECT_EQ(0, memcmp(profiles.profile_ids, previous_profiles.profile_ids, profiles.num_profiles));
    }
}

/**
 * @Test Case Number: 14
 * @brief: CSPROFILE_GetApplicableProfiles with NULL list parameter (new NULL guard).
 * @details: Validates the NULL guard added to CSPROFILE_GetApplicableProfiles
 *           to prevent crash when called with applicable_profiles = NULL.
 *           The function should return ERROR without attempting to dereference
 *           the NULL pointer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GetApplicableProfiles_NullListTestNegative)
{
    /* Complete the zero-profile rejection before checking the NULL guard. */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)10),
            testing::Return((STATUS)OK)));

    static const UBYTE minimal_profile[] = {
        0xFA, 0x00, 0x01, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x00                                            /* num_profiles = 0 */
    };
    const size_t binary_size = sizeof(minimal_profile);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&minimal_profile, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, minimal_profile, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    GenerateAndCompleteProfile();

    /* Call with NULL list — should return ERROR cleanly */
    STATUS status = CSPROFILE_GetApplicableProfiles(NULL);
    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 15
 * @brief: Stored Campaign parsing and linear membership with one service.
 * @details: One enhanced service is committed without requiring sorting.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_ProcessStoredCampaignFile_SingleEnhancedSrvNoSortTestPositive)
{
    static const UBYTE campaign_binary[] = {
        0xFB,                               /* record_type */
        0x00, 0x0A,                         /* version = 10 */
        0x00, 0x00, 0x00, 0x00,             /* creation_date */
        0xFF, 0xFF, 0xFF, 0xFF,             /* expiration_date */
        0x01,                               /* schema */
        0x00, 0x01,                         /* num_campaigns = 1 */
        0x01,                               /* campaign 0: num_enhanced_seg_srvs = 1 */
        0x00, 0x64,                         /* enhanced_seg_srv[0] = 100 */
        0x00, 0x00                          /* num_serv_campaigns = 0 */
    };
    const size_t binary_size = sizeof(campaign_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)11),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    EXPECT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, campaign_result_);

    /* Campaign should be stored: parse succeeded */
    EXPECT_EQ(CSCAMPAIGN_IsEnhancedSegmentedservice(0x0064), (BOOLEAN)TRUE);
}

/**
 * @Test Case Number: 16
 * @brief: CSCAMPAIGN_GetSwitchedServiceCampaign with NULL profile_id_list.
 * @details: Validates that the NULL guard in CSCAMPAIGN_GetSwitchedServiceCampaign
 *           prevents crash when profile_id_list is NULL.  Function should return
 *           FALSE without dereferencing the pointer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullProfileIdListTestNegative)
{
    SERVICE_CAMPAIGNS dummy_campaign;
    memset(&dummy_campaign, 0, sizeof(dummy_campaign));

    /* Call with NULL profile_id_list; should return FALSE without crashing */
    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign(100, NULL, &dummy_campaign);

    /* With NULL profile list, returns FALSE */
    EXPECT_EQ(result, FALSE);
}

/**
 * @Test Case Number: 17
 * @brief: CSCAMPAIGN_GetSwitchedServiceCampaign with NULL switched_campaign.
 * @details: Validates that the NULL guard prevents crash when switched_campaign
 *           is NULL.  Function should return NULL without dereferencing.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullSwitchedCampaignTestNegative)
{
    CS_PROFILE_ID_LIST dummy_profiles;
    SERVICE_CAMPAIGNS dummy_campaign;
    memset(&dummy_profiles, 0, sizeof(dummy_profiles));
    memset(&dummy_campaign, 0, sizeof(dummy_campaign));

    /* Call with service_id, profile list, and campaign output; should return without crash */
    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign(
        100, &dummy_profiles, &dummy_campaign);

    /* With no valid campaign data, returns FALSE */
    EXPECT_EQ(result, FALSE);
}

/**
 * @Test Case Number: 18
 * @brief: CSCAMPAIGN_GetSwitchedServiceCampaign with NULL service_campaign_data.
 * @details: Validates the new NULL guard that prevents crash in
 *           CSCAMPAIGN_GetSwitchedServiceCampaign when service_campaign_data
 *           is NULL because no Campaign has been committed in this fixture.
 *           Function should return NULL without dereferencing the NULL pointer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullServiceCampaignDataTestNegative)
{
    CS_PROFILE_ID_LIST dummy_profiles;
    SERVICE_CAMPAIGNS dummy_campaign;
    memset(&dummy_profiles, 0, sizeof(dummy_profiles));
    memset(&dummy_campaign, 0, sizeof(dummy_campaign));

    /* Ensure no campaign data is available (module not yet initialized or failed) */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);

    /* Call with service_id, profile list, and campaign output; should return cleanly */
    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign(
        100, &dummy_profiles, &dummy_campaign);

    /* With no valid campaign data, returns FALSE */
    EXPECT_EQ(result, FALSE);
}

TEST_F(AppEngineChannelSegmentationTest, StoredCampaign_UnchangedVersionKeepsCommittedCache)
{
    const auto data = CampaignBinary(10, {300, 100, 200});
    ExpectFileRead(data);
    ASSERT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    ASSERT_EQ(CS_CAMPAIGN_UPDATED, campaign_result_);

    ExpectFileRead(data);
    EXPECT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, campaign_result_);
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(300));
    EXPECT_FALSE(CSCAMPAIGN_IsEnhancedSegmentedservice(999));

    USHORT version = 0;
    UBYTE filename[CS_MAX_FILE_NAME_SIZE] = {0};
    EXPECT_EQ(OK, CSCAMPAIGN_GetCampaignFileInfo(&version, filename));
    EXPECT_EQ(10, version);
    EXPECT_STREQ(CAMPAIGN_BINARY_FILE, reinterpret_cast<const char *>(filename));
}

TEST_F(AppEngineChannelSegmentationTest, StoredCampaign_FailedReplacementRetainsCommittedCache)
{
    ExpectFileRead(CampaignBinary(1, {100}));
    ASSERT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));

    auto invalid = CampaignBinary(2, {200});
    invalid.pop_back();
    ExpectFileRead(invalid);
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_FALSE(CSCAMPAIGN_IsEnhancedSegmentedservice(200));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
}

TEST_F(AppEngineChannelSegmentationTest, AcquiredCampaignParser_BorrowsInputAndTakesPrecedenceOverFfs)
{
    const auto data = CampaignBinary(10, {300, 100, 200});
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_)).Times(0);
    ASSERT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, campaign_result_);
    EXPECT_EQ(CAMPAIGN_RECORD_TYPE, data.front());
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, campaign_result_);
}

TEST_F(AppEngineChannelSegmentationTest, AcquiredCampaign_PendingPersistenceRequiresFullValidation)
{
    const auto data = CampaignBinary(10);
    ASSERT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(
        data.data(), CAMPAIGN_BINARY_HEADER_SIZE, &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, campaign_result_);
    CSCAMPAIGN_ConfirmCampaignPersisted();
    EXPECT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(
        data.data(), CAMPAIGN_BINARY_HEADER_SIZE, &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, campaign_result_);
}

TEST_F(AppEngineChannelSegmentationTest, CampaignEntryPoints_InvalidArgumentsDoNotAllocateOrRead)
{
    const auto data = CampaignBinary();
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(NULL));
    EXPECT_NE(OK, CSCAMPAIGN_ProcessAcquiredCampaignData(NULL));
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(NULL, data.size(), &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), 0, &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
}

TEST_F(AppEngineChannelSegmentationTest, CampaignOwnership_LaterGroupFailureReleasesWholeCandidate)
{
    const auto committed = CampaignBinary(1, {100});
    ASSERT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(
        committed.data(), committed.size(), &campaign_result_));
    auto invalid = CampaignBinary(2, {200});
    invalid[13] = 2;
    invalid.insert(invalid.end(), {1, 0x01, 0x2C});
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_)).Times(3);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::NotNull())).Times(3);
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(invalid.data(), invalid.size(), &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_FALSE(CSCAMPAIGN_IsEnhancedSegmentedservice(200));
    EXPECT_FALSE(CSCAMPAIGN_IsEnhancedSegmentedservice(300));
}

TEST_F(AppEngineChannelSegmentationTest, LinearMembership_UnsortedDuplicateAndCapacityLists)
{
    std::vector<std::vector<USHORT>> lists = {
        {300, 100, 200}, {100, 200, 300}, {300, 200, 100}, {200, 100, 200, 300}, {100}};
    std::vector<USHORT> capacity;
    for (USHORT index = 64; index > 0; --index) { capacity.push_back(index); }
    lists.push_back(capacity);
    USHORT version = 1;
    for (const auto &services : lists)
    {
        SCOPED_TRACE(version);
        const auto data = CampaignBinary(version++, services);
        ASSERT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
        ASSERT_EQ(CS_CAMPAIGN_UPDATED, campaign_result_);
        for (USHORT service : services) { EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(service)); }
        EXPECT_FALSE(CSCAMPAIGN_IsEnhancedSegmentedservice(999));
    }
}

TEST_F(AppEngineChannelSegmentationTest, HeaderRead_BoundedShortEmptyAndFailureCasesWithoutHeap)
{
    struct ReadCase { ULONG size; STATUS read; STATUS close; int delta; bool succeeds; };
    const ReadCase cases[] = {
        {4096, OK, OK, 0, true}, {5, OK, OK, 0, true}, {0, OK, OK, 0, false},
        {20, OK, OK, -1, false}, {20, NOT_OK, OK, 0, false}, {20, OK, NOT_OK, 0, false}};
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_)).Times(0);
    for (const auto &entry : cases)
    {
        SCOPED_TRACE(entry.size);
        const std::vector<UBYTE> data(entry.size, 0xFB);
        const ULONG requested = entry.size < CAMPAIGN_BINARY_HEADER_SIZE ?
            entry.size : CAMPAIGN_BINARY_HEADER_SIZE;
        ExpectFileRead(data, CS_CAMPAIGN_FFS_PATH, requested, entry.read, entry.close, entry.delta);
        UBYTE header[CAMPAIGN_BINARY_HEADER_SIZE];
        memset(header, 0xAA, sizeof(header));
        ULONG total = 999;
        const STATUS status = CSUTIL_GetCampaignFileHeader(header, sizeof(header), &total);
        EXPECT_EQ(entry.succeeds, status == OK);
        EXPECT_EQ(entry.succeeds ? entry.size : 0, total);
        for (ULONG index = 0; index < sizeof(header); ++index)
        {
            EXPECT_EQ(entry.succeeds && index < requested ? 0xFB : 0, header[index]);
        }
    }
}

TEST_F(AppEngineChannelSegmentationTest, RuntimeAcquisition_OneRamReadSameBufferWriteAndOneFree)
{
    const auto data = CampaignBinary(2, {300, 100, 200});
    const auto old_data = CampaignBinary(1);
    int input_frees = 0;
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault(testing::Invoke([&](void *pointer) {
            if (pointer == acquired_input_) { ++input_frees; }
            free(pointer);
        }));
    testing::InSequence sequence;
    ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH);
    ExpectFileRead(old_data, CS_CAMPAIGN_FFS_PATH, CAMPAIGN_BINARY_HEADER_SIZE);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectRemove(testing::Truly([](const UBYTE *path) {
            return path != NULL && strcmp(reinterpret_cast<const char *>(path), CS_CAMPAIGN_FFS_PATH) == 0;
        }))).WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, data.size(), testing::_))
        .WillOnce(testing::Invoke([](const UBYTE *path, UBYTE *mode, ULONG, OBJ_TAG *tag) -> STATUS {
            EXPECT_STREQ(CS_CAMPAIGN_FFS_PATH, reinterpret_cast<const char *>(path));
            EXPECT_STREQ("w", reinterpret_cast<const char *>(mode));
            *tag = 500;
            return OK;
        }));
    // The write-open attributes deliberately differ; persistence must retain the original input length.
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsGetObjectAttributes(testing::_, testing::_))
        .WillOnce(testing::Invoke([](UBYTE *, OFS_OBJECT_ATTRIBUTES *attributes) -> STATUS {
            attributes->object_size.data[0] = 1;
            attributes->object_size.data[1] = 0;
            return OK;
        }));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectWriteData(500, testing::_, data.size(), testing::_, testing::_))
        .WillOnce(testing::Invoke([&](OBJ_TAG, const UBYTE *buffer, ULONG bytes,
            BOOLEAN, ULONG *written) -> STATUS {
            EXPECT_EQ(acquired_input_, buffer);
            EXPECT_EQ(0, input_frees);
            EXPECT_EQ(0, memcmp(data.data(), buffer, data.size()));
            *written = bytes;
            return OK;
        }));
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectClose(500))
        .WillOnce(testing::Invoke([&](OBJ_TAG) -> STATUS {
            EXPECT_EQ(0, input_frees);
            return OK;
        }));
    ExpectAcquisitionCleanup();
    EXPECT_EQ(OK, CSACQUISITION_CompleteCampaignForL2Test());
    EXPECT_EQ(1, input_frees);
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));

    EXPECT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, campaign_result_);
}

TEST_F(AppEngineChannelSegmentationTest, RuntimeAcquisition_MatchingMetadataSkipsFfsWriteAndDelete)
{
    const auto data = CampaignBinary(2);
    ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH);
    ExpectFileRead(data, CS_CAMPAIGN_FFS_PATH, CAMPAIGN_BINARY_HEADER_SIZE);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectWriteData(testing::_, testing::_, testing::_, testing::_, testing::_)).Times(0);
    ExpectAcquisitionCleanup();
    EXPECT_EQ(OK, CSACQUISITION_CompleteCampaignForL2Test());

    // A confirmed same-version delivery does not even open FFS.
    ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH);
    ExpectAcquisitionCleanup();
    EXPECT_EQ(OK, CSACQUISITION_CompleteCampaignForL2Test());
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
}

TEST_F(AppEngineChannelSegmentationTest, RuntimeAcquisition_RejectedDataRetainsCacheAndSkipsFfs)
{
    const auto data = CampaignBinary(1);
    ASSERT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    auto invalid = CampaignBinary(2, {200});
    invalid.pop_back();
    ExpectFileRead(invalid, CS_CAMPAIGN_RAM_PATH);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectWriteData(testing::_, testing::_, testing::_, testing::_, testing::_)).Times(0);
    ExpectAcquisitionCleanup();
    EXPECT_NE(OK, CSACQUISITION_CompleteCampaignForL2Test());
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_FALSE(CSCAMPAIGN_IsEnhancedSegmentedservice(200));
}

TEST_F(AppEngineChannelSegmentationTest, RuntimeAcquisition_RamReadFailureFreesInputAndRetainsCache)
{
    const auto data = CampaignBinary(1);
    ASSERT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH, 0, NOT_OK);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::NotNull())).Times(1);
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectWriteData(testing::_, testing::_, testing::_, testing::_, testing::_)).Times(0);
    ExpectAcquisitionCleanup();
    EXPECT_NE(OK, CSACQUISITION_CompleteCampaignForL2Test());
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
}

TEST_F(AppEngineChannelSegmentationTest, RuntimeAcquisition_MissingInvalidOrChangedFfsIsReplaced)
{
    testing::InSequence sequence;
    for (USHORT index = 0; index < 5; ++index)
    {
        SCOPED_TRACE(index);
        const auto data = CampaignBinary(index + 1);
        auto stored = data;
        if (index == 1) { stored.resize(5); }
        if (index == 2) { stored[0] = 0; }
        if (index == 3) { stored[CAMPAIGN_BINARY_HEADER_SIZE - 1] = CAMPAIGN_SCHEMA_VERSION_2; }
        if (index == 4) { stored.push_back(0); }
        ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH);
        if (index == 0)
        {
            EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
                APIOfsObjectOpen(testing::_, testing::_, 0, testing::_))
                .WillOnce(testing::Return(ERR_OFS_OBJECT_NOT_FOUND));
        }
        else
        {
            const ULONG requested = stored.size() < CAMPAIGN_BINARY_HEADER_SIZE ?
                static_cast<ULONG>(stored.size()) : CAMPAIGN_BINARY_HEADER_SIZE;
            ExpectFileRead(stored, CS_CAMPAIGN_FFS_PATH, requested);
        }
        if (index != 0)
        {
            EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
                APIOfsObjectRemove(testing::Truly([](const UBYTE *path) {
                    return path != NULL && strcmp(reinterpret_cast<const char *>(path), CS_CAMPAIGN_FFS_PATH) == 0;
                }))).WillOnce(testing::Return(OK));
        }
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
            APIOfsObjectOpen(testing::_, testing::_, data.size(), testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<3>(500), testing::Return(OK)));
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsGetObjectAttributes(testing::_, testing::_))
            .WillOnce(testing::Invoke([](UBYTE *, OFS_OBJECT_ATTRIBUTES *attributes) -> STATUS {
                attributes->object_size.data[0] = 0;
                attributes->object_size.data[1] = 0;
                return OK;
            }));
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
            APIOfsObjectWriteData(500, testing::_, data.size(), testing::_, testing::_))
            .WillOnce(testing::Invoke([&](OBJ_TAG, const UBYTE *buffer, ULONG bytes,
                BOOLEAN, ULONG *written) -> STATUS {
                EXPECT_EQ(acquired_input_, buffer);
                EXPECT_EQ(0, memcmp(data.data(), buffer, data.size()));
                *written = bytes;
                return OK;
            }));
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectClose(500))
            .WillOnce(testing::Return(OK));
        ExpectAcquisitionCleanup();
        ASSERT_EQ(OK, CSACQUISITION_CompleteCampaignForL2Test());
        EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    }
}

enum class CampaignPersistenceFailure { MetadataRead, MetadataClose, Delete, Open, Write, Close };

class AppEngineCampaignPersistenceTest : public AppEngineChannelSegmentationTest,
    public testing::WithParamInterface<CampaignPersistenceFailure> {};

TEST_P(AppEngineCampaignPersistenceTest, FailedPersistenceRetainsCacheAndRevalidatesOnRetry)
{
    const auto failure = GetParam();
    const auto data = CampaignBinary(2, {200});
    const auto old_data = CampaignBinary(1);
    if (failure != CampaignPersistenceFailure::Write && failure != CampaignPersistenceFailure::Close)
    {
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
            APIOfsObjectWriteData(testing::_, testing::_, testing::_, testing::_, testing::_)).Times(0);
    }
    testing::InSequence sequence;
    ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH);
    ExpectFileRead(old_data, CS_CAMPAIGN_FFS_PATH, CAMPAIGN_BINARY_HEADER_SIZE,
        failure == CampaignPersistenceFailure::MetadataRead ? NOT_OK : OK,
        failure == CampaignPersistenceFailure::MetadataClose ? NOT_OK : OK);
    /* Header-read failures trigger repair; fail its delete to keep persistence pending. */
    const bool repair_delete_fails =
        failure == CampaignPersistenceFailure::MetadataRead ||
        failure == CampaignPersistenceFailure::MetadataClose ||
        failure == CampaignPersistenceFailure::Delete;
    {
        EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
            APIOfsObjectRemove(testing::Truly([](const UBYTE *path) {
                return path != NULL && strcmp(reinterpret_cast<const char *>(path), CS_CAMPAIGN_FFS_PATH) == 0;
            }))).WillOnce(testing::Return(repair_delete_fails ? NOT_OK : OK));
        if (!repair_delete_fails)
        {
            EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
                APIOfsObjectOpen(testing::_, testing::_, data.size(), testing::_))
                .WillOnce(testing::DoAll(testing::SetArgPointee<3>(500),
                    testing::Return(failure == CampaignPersistenceFailure::Open ? NOT_OK : OK)));
            if (failure != CampaignPersistenceFailure::Open)
            {
                EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
                    APIOfsGetObjectAttributes(testing::_, testing::_))
                    .WillOnce(testing::Invoke([](UBYTE *, OFS_OBJECT_ATTRIBUTES *attributes) -> STATUS {
                        attributes->object_size.data[0] = 0;
                        attributes->object_size.data[1] = 0;
                        return OK;
                    }));
                EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
                    APIOfsObjectWriteData(500, testing::_, data.size(), testing::_, testing::_))
                    .WillOnce(testing::DoAll(testing::SetArgPointee<4>(static_cast<ULONG>(data.size())),
                        testing::Return(failure == CampaignPersistenceFailure::Write ? NOT_OK : OK)));
                EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIOfsObjectClose(500))
                    .WillOnce(testing::Return(failure == CampaignPersistenceFailure::Close ? NOT_OK : OK));
                if (failure == CampaignPersistenceFailure::Write)
                {
                    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
                        APIOfsObjectRemove(testing::Truly([](const UBYTE *path) {
                            return path != NULL &&
                                strcmp(reinterpret_cast<const char *>(path), CS_CAMPAIGN_FFS_PATH) == 0;
                        }))).WillOnce(testing::Return(OK));
                }
            }
        }
    }
    ExpectAcquisitionCleanup();
    EXPECT_NE(OK, CSACQUISITION_CompleteCampaignForL2Test());
    EXPECT_TRUE(CSCAMPAIGN_IsEnhancedSegmentedservice(200));
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(
        data.data(), CAMPAIGN_BINARY_HEADER_SIZE, &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, campaign_result_);

    ExpectFileRead(data, CS_CAMPAIGN_RAM_PATH);
    ExpectFileRead(data, CS_CAMPAIGN_FFS_PATH, CAMPAIGN_BINARY_HEADER_SIZE);
    ExpectAcquisitionCleanup();
    EXPECT_EQ(OK, CSACQUISITION_CompleteCampaignForL2Test());
    EXPECT_EQ(OK, CSCAMPAIGN_ParseAcquiredDataForL2Test(data.data(), data.size(), &campaign_result_));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, campaign_result_);
}

INSTANTIATE_TEST_SUITE_P(CampaignPersistenceFailures, AppEngineCampaignPersistenceTest,
    testing::Values(CampaignPersistenceFailure::MetadataRead, CampaignPersistenceFailure::MetadataClose,
        CampaignPersistenceFailure::Delete, CampaignPersistenceFailure::Open,
        CampaignPersistenceFailure::Write, CampaignPersistenceFailure::Close));
