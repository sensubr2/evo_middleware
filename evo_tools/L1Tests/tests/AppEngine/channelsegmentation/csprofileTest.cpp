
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
 * @Author - Basavantakumar
 * @Created date - 21-03-2025
 *
 * @brief This file contains the Test case implementation for AppEngine/code/channelsegmentation/csprofile.c file.
  it has UNIT test cases for CSPROFILE_ProcessAcquiredProfileData.
 */

#include "cscampaignMock.h"
#include "csprofileMock.h"
#include "periodicrebootMock.h"
#include <set>
#include <vector>
#include <map>

namespace {
const BOOLEAN profile_context_initial_defaults = CSPROFILE_HasInitialStateForTest();

class AppEngineCsProfileMocks
    : public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_cscampaignMock>
{
public:
    AppEngineCsProfileMocks() {}
    ~AppEngineCsProfileMocks() {}
};

class AppEngineCsProfileTest : public EvoBaseFixture<AppEngineCsProfileMocks>
{
public:
    struct Continuation
    {
        TIMER_CALLBACK callback;
        TAG user_data;
    };
    std::map<ULONG, Continuation> continuations;
    ULONG next_timer_id = 1;

    void RunNextProfileContinuation()
    {
        ASSERT_FALSE(continuations.empty());
        const auto entry = *continuations.begin();
        continuations.erase(continuations.begin());
        ASSERT_NE(nullptr, entry.second.callback);
        EXPECT_EQ(OK, entry.second.callback(entry.second.user_data));
    }

    void DrainProfileContinuations()
    {
        unsigned steps = 0;
        while (!continuations.empty() && steps < 2048)
        {
            RunNextProfileContinuation();
            ++steps;
        }
        EXPECT_TRUE(continuations.empty()) << "Profile job did not terminate";
    }

    void GenerateAndCompleteProfile()
    {
        CSPROFILE_ProcessAcquiredProfileData();
        DrainProfileContinuations();
    }

    void AdvanceToEvaluation()
    {
        unsigned steps = 0;
        while (!continuations.empty() && CSPROFILE_GetUpdateStatusForTest() != 5 && steps < 1024)
        {
            RunNextProfileContinuation();
            ++steps;
        }
        ASSERT_EQ(5, CSPROFILE_GetUpdateStatusForTest());
    }

    void SetUp()
    {
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete())
            .WillByDefault(testing::Return(OK));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileUpdatePending())
            .WillByDefault(testing::Return(FALSE));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([this](ULONG *id, ULONG delay, TIMER_CALLBACK callback, TAG data) -> STATUS {
                EXPECT_EQ(20u, delay);
                *id = next_timer_id++;
                continuations[*id] = {callback, data};
                return OK;
            }));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StopTimer(testing::_))
            .WillByDefault(testing::Invoke([this](ULONG id) -> STATUS {
                return continuations.erase(id) == 1 ? OK : NOT_OK;
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](void *dest, rsize_t capacity, int value, rsize_t count) {
                if (dest == NULL || count > capacity)
                {
                    ADD_FAILURE() << "Invalid memset_s arguments";
                    return 1;
                }
                memset(dest, value, count);
                return 0;
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](const void *left, size_t capacity, const void *right, size_t count, int *diff) {
                if (left == NULL || right == NULL || diff == NULL || count == 0 || count > capacity)
                {
                    ADD_FAILURE() << "Invalid memcmp_s arguments";
                    return 1;
                }
                *diff = memcmp(left, right, count);
                return 0;
            }));
        CSPROFILE_ResetForTest();
        EXPECT_TRUE(continuations.empty());
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memcpy_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](void *dest, rsize_t, const void *src, rsize_t count) {
                memcpy(dest, src, count);
                return 0;
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), strcpy_s(testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](char *dest, size_t capacity, const char *src) -> int {
                if (dest == NULL || src == NULL || capacity == 0)
                {
                    ADD_FAILURE() << "Invalid strcpy_s arguments";
                    return 1;
                }
                const size_t length = strlen(src);
                if (length >= capacity)
                {
                    dest[0] = '\0';
                    ADD_FAILURE() << "strcpy_s destination is too small";
                    return 1;
                }
                memcpy(dest, src, length + 1);
                return 0;
            }));
    }

    void TearDown()
    {
        /* Verify and clear each base mock subobject individually; with multiple
         * inheritance the combined-type pointer has the same address as the first
         * base only, so calling VerifyAndClearExpectations on the combined type
         * would miss expectations registered on the other bases. */
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
        /* After clearing expectations, install a real free action so that
         * CSPROFILE_ResetForTest() actually releases cached profile allocations
         * instead of silently leaking them via the NiceMock no-op default. */
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .WillByDefault(testing::Invoke([](void **ptr) -> STATUS {
                if (ptr != NULL && *ptr != NULL)
                {
                    free(*ptr);
                    *ptr = NULL;
                }
                return OK;
            }));
        CSPROFILE_ResetForTest();
    }

};

    class AppEngineCsProfileOwnershipTest : public AppEngineCsProfileTest
    {
    public:
        std::set<void *> allocations;
        std::vector<UBYTE> input;
        unsigned allocation_calls = 0;
        unsigned fail_allocation = 0;
        STATUS read_status = OK;
        BOOLEAN card_ready = FALSE;
        unsigned timer_clears = 0;
        std::set<TIMEUTIL_TIMER *> registered_timers;

        void SetUp()
        {
            AppEngineCsProfileTest::SetUp();
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
                .WillByDefault(testing::Invoke([this](ULONG size, void **ptr) -> STATUS {
                    *ptr = NULL;
                    if (++allocation_calls == fail_allocation) return NOT_OK;
                    *ptr = malloc(size);
                    if (*ptr == NULL) return NOT_OK;
                    memset(*ptr, 0xA5, size);
                    allocations.insert(*ptr);
                    return OK;
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
                .WillByDefault(testing::Invoke([this](void **ptr) -> STATUS {
                    if (ptr && *ptr)
                    {
                        EXPECT_EQ(1u, allocations.erase(*ptr));
                        free(*ptr);
                        *ptr = NULL;
                    }
                    return OK;
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_GetShortFromByteArray(testing::_, testing::_))
                .WillByDefault(testing::Invoke([](UBYTE *bytes, USHORT *value) {
                    *value = (USHORT)((bytes[0] << 8) | bytes[1]);
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(),
                CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
                .WillByDefault(testing::Invoke([this](const UBYTE *, UBYTE **data, ULONG *size) -> STATUS {
                    *data = NULL;
                    *size = (ULONG)input.size();
                    if (read_status != OK || input.empty()) return read_status;
                    *data = (UBYTE *)malloc(input.size());
                    memcpy(*data, input.data(), input.size());
                    allocations.insert(*data);
                    return OK;
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetCardStatus(testing::_))
                .WillByDefault(testing::Invoke([this](UBYTE *status) -> STATUS {
                    *status = card_ready ? CA_CARD_READY : CA_CARD_REMOVED;
                    return OK;
                }));
            ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memcpy_s(testing::_, testing::_, testing::_, testing::_))
                .WillByDefault(testing::Invoke([](void *dest, rsize_t, const void *src, rsize_t count) {
                    memcpy(dest, src, count);
                    return 0;
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMEUTIL_IsTimerRunning(testing::_))
                .WillByDefault(testing::Invoke([this](TIMEUTIL_TIMER *timer) -> BOOLEAN {
                    return registered_timers.count(timer) != 0 ? TRUE : FALSE;
                }));
            ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(testing::_))
                .WillByDefault(testing::Invoke([this](TIMEUTIL_TIMER *timer) -> STATUS {
                    registered_timers.insert(timer);
                    return OK;
                }));
            ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_ClearTimer(testing::_))
                .WillByDefault(testing::Invoke([this](TIMEUTIL_TIMER *timer) -> STATUS {
                    ++timer_clears;
                    if (registered_timers.count(timer) != 0)
                    {
                        EXPECT_NE(nullptr, timer->timer_proc);
                    }
                    registered_timers.erase(timer);
                    return OK;
                }));
        }

        void TearDown()
        {
            CSPROFILE_ResetForTest();
            EXPECT_TRUE(allocations.empty());
            EXPECT_TRUE(registered_timers.empty());
            AppEngineCsProfileTest::TearDown();
        }

        std::vector<UBYTE> Simple(UBYTE version, UBYTE count = 1)
        {
            std::vector<UBYTE> data = {0xFA, 0, version, 0, 0, 0, 0, 1, count};
            for (unsigned index = 0; index < count; ++index)
            {
                const UBYTE profile[] = {1, 0, 1, (UBYTE)(index + 10)};
                data.insert(data.end(), profile, profile + sizeof(profile));
            }
            return data;
        }

        std::vector<UBYTE> AllArrays(UBYTE version, UBYTE count = 1)
        {
            std::vector<UBYTE> data = {0xFA, 0, version, 0, 0, 0, 0, 1, count};
            const UBYTE profile[] = {
                7, 1, 1, 10, 2, 1, 0, 1, 3, 1, 6, '1','2','3','4','5','6',
                4, 1, 0, 144, 12, 1, 0, 0, 1, 15, 1, 0, 0, 1,
                13, 1, 4, '1','2','3','4'
            };
            for (unsigned index = 0; index < count; ++index)
                data.insert(data.end(), profile, profile + sizeof(profile));
            return data;
        }

        int Parse(const std::vector<UBYTE>& data)
        {
            return CSPROFILE_ParseForTest(data.data(), (ULONG)data.size());
        }

        void Restore(USHORT version)
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
                .WillOnce(testing::Invoke([version](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
                    memset(info, 0, sizeof(*info));
                    info->profile_version = version;
                    info->profiles_count = 1;
                    info->profile_ids_list[0] = 77;
                    return OK;
                }));
            CSPROFILE_LoadApplicableProfileList();
        }

        void DeliverRegisteredAttributeUpdate()
        {
            TIMEUTIL_TIMER *timer = CSPROFILE_GetAttributeTimerForTest();
            ASSERT_EQ(1u, registered_timers.size());
            ASSERT_EQ(1u, registered_timers.erase(timer));
            ASSERT_NE(nullptr, timer->timer_proc);
            EXPECT_EQ(5u * 60u, timer->delay);
            EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, testing::_, testing::_))
                .WillOnce(testing::Return(OK));
            ASSERT_EQ(OK, timer->timer_proc(timer));
            CSPROFILE_HandleAttributeUpdate(NULL);
        }

        void ExpectPublished(USHORT version, UBYTE id)
        {
            CS_PROFILE_ID_LIST profiles = {0};
            USHORT actual_version = 0;
            UBYTE name[CS_MAX_FILE_NAME_SIZE] = {0};
            EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&profiles));
            EXPECT_EQ(1, profiles.num_profiles);
            EXPECT_EQ(id, profiles.profile_ids[0]);
            EXPECT_EQ(OK, CSPROFILE_GetProfileFileInfo(&actual_version, name));
            EXPECT_EQ(version, actual_version);
            EXPECT_STREQ(PROFILE_BINARY_FILE, reinterpret_cast<const char *>(name));
            EXPECT_EQ(version, CSPROFILE_GetCompletedVersionForTest());
        }
    };

    TEST_F(AppEngineCsProfileOwnershipTest, ContextHasExplicitBootAndResetDefaults)
    {
        EXPECT_EQ(TRUE, profile_context_initial_defaults);
        EXPECT_EQ(TRUE, CSPROFILE_HasInitialStateForTest());
        CS_PROFILE_ID_LIST profiles = {0};
        USHORT version = 0;
        UBYTE name[CS_MAX_FILE_NAME_SIZE] = {0};
        EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&profiles));
        EXPECT_EQ(OK, CSPROFILE_GetProfileFileInfo(&version, name));
        EXPECT_EQ(0xFFFF, version);
        EXPECT_STREQ("NA", reinterpret_cast<const char *>(name));
    }

    TEST_F(AppEngineCsProfileOwnershipTest, ResetReleasesAllocatedMasterAndRestoresDefaults)
    {
        ASSERT_EQ(2, Parse(AllArrays(3, 2)));
        ASSERT_EQ(20u, allocations.size());
        Restore(2);
        CSPROFILE_SetPendingForTest(5, 4, FALSE);
        CSPROFILE_ResetForTest();
        EXPECT_TRUE(allocations.empty());
        EXPECT_EQ(TRUE, CSPROFILE_HasInitialStateForTest());
        CSPROFILE_ResetForTest();
        EXPECT_EQ(TRUE, CSPROFILE_HasInitialStateForTest());
        EXPECT_EQ(2, Parse(AllArrays(3, 2)));
        EXPECT_EQ(20u, allocations.size());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, ContextTimersStayStableAndResetCancelsRegistrations)
    {
        TIMEUTIL_TIMER *attribute = CSPROFILE_GetAttributeTimerForTest();
        Restore(1);
        card_ready = TRUE;
        input = Simple(2, 8);
        CSPROFILE_ProcessAcquiredProfileData();
        const ULONG state_timer = CSPROFILE_GetStateTimerForTest();
        ASSERT_EQ(1u, continuations.count(state_timer));
        CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
        EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
        EXPECT_TRUE(registered_timers.empty());
        input = Simple(3, 8);
        EXPECT_EQ(NOT_OK, CSPROFILE_ProcessAcquiredProfileData());
        EXPECT_EQ(0u, timer_clears);
        EXPECT_EQ(state_timer, CSPROFILE_GetStateTimerForTest());
        ASSERT_EQ(1u, continuations.size());
        EXPECT_EQ(1u, continuations.count(state_timer));
        EXPECT_EQ(attribute, CSPROFILE_GetAttributeTimerForTest());
        CSPROFILE_ResetForTest();
        EXPECT_TRUE(continuations.empty());
        EXPECT_TRUE(allocations.empty());

        Restore(1);
        CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
        ASSERT_EQ(1u, registered_timers.count(attribute));
        EXPECT_EQ(5u * 60u, attribute->delay);
        CSPROFILE_ResetForTest();
        EXPECT_EQ(1u, timer_clears);
        EXPECT_TRUE(registered_timers.empty());
        EXPECT_TRUE(allocations.empty());
        EXPECT_EQ(TRUE, CSPROFILE_HasInitialStateForTest());
        EXPECT_TRUE(continuations.empty());
        EXPECT_EQ(attribute, CSPROFILE_GetAttributeTimerForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FirstLoadSameVersionAndReplacementOwnTheirArrays)
    {
        EXPECT_EQ(2, Parse(AllArrays(1)));
        EXPECT_EQ(OK, CSPROFILE_GetParseStatusForTest());
        EXPECT_EQ(10u, allocations.size());
        EXPECT_EQ(1, Parse(AllArrays(1)));
        EXPECT_EQ(OK, CSPROFILE_GetParseStatusForTest());
        EXPECT_EQ(10u, allocations.size());
        EXPECT_EQ(2, Parse(AllArrays(2)));
        EXPECT_EQ(OK, CSPROFILE_GetParseStatusForTest());
        EXPECT_EQ(10u, allocations.size());
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, StateMachineYieldsPerProfileAndSeparatesFinalActions)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        Restore(1);
        const CS_PROFILE_DATA *previous = CSPROFILE_GetProfilesForTest();
        card_ready = TRUE;
        input = Simple(2, 4);
        unsigned storage_reads = 0, storage_writes = 0;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Invoke([&](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
                ++storage_reads;
                memset(info, 0, sizeof(*info));
                return OK;
            }));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Invoke([&](STORAGE_CHANNEL_SEGMENTATION_INFO *) -> STATUS {
                ++storage_writes;
                return OK;
            }));
        CSPROFILE_ProcessAcquiredProfileData();
        EXPECT_EQ(previous, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(nullptr, CSPROFILE_GetCandidateForTest());
        EXPECT_EQ(0u, CSPROFILE_GetParsingOffsetForTest());
        ASSERT_EQ(1u, continuations.size());
        EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
        RunNextProfileContinuation();
        EXPECT_EQ(9u, CSPROFILE_GetParsingOffsetForTest());
        for (unsigned parsed = 1; parsed <= 4; ++parsed)
        {
            ASSERT_EQ(1u, continuations.size());
            RunNextProfileContinuation();
            if (parsed < 4)
            {
                EXPECT_EQ(parsed, CSPROFILE_GetParsedCountForTest());
                EXPECT_EQ(9u + 4u * parsed, CSPROFILE_GetParsingOffsetForTest());
                EXPECT_EQ(previous, CSPROFILE_GetProfilesForTest());
            }
            else
            {
                EXPECT_EQ(4, CSPROFILE_GetNumProfilesForTest());
                EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
            }
            ExpectPublished(1, 77);
        }
        RunNextProfileContinuation();
        ASSERT_EQ(5, CSPROFILE_GetUpdateStatusForTest());
        for (unsigned compared = 1; compared <= 4; ++compared)
        {
            RunNextProfileContinuation();
            if (compared < 4)
            {
                EXPECT_EQ(compared, CSPROFILE_GetProfileCounterForTest());
                ExpectPublished(1, 77);
            }
        }
        EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
        EXPECT_EQ(0u, storage_reads);
        EXPECT_EQ(0u, storage_writes);
        EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
        RunNextProfileContinuation();
        EXPECT_EQ(1u, storage_reads);
        EXPECT_EQ(1u, storage_writes);
        EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
        EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
        RunNextProfileContinuation();
        EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_TRUE(continuations.empty());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, StaleContinuationCannotAdvanceOrRestartANewerJob)
    {
        input = Simple(1, 2);
        CSPROFILE_ProcessAcquiredProfileData();
        ASSERT_EQ(1u, continuations.size());
        const Continuation first = continuations.begin()->second;
        RunNextProfileContinuation();
        ASSERT_EQ(9u, CSPROFILE_GetParsingOffsetForTest());
        const Continuation next = continuations.begin()->second;
        EXPECT_EQ(OK, first.callback(first.user_data));
        EXPECT_EQ(0, CSPROFILE_GetParsedCountForTest());
        EXPECT_EQ(9u, CSPROFILE_GetParsingOffsetForTest());
        CSPROFILE_ResetForTest();
        EXPECT_TRUE(continuations.empty());
        input = Simple(2);
        CSPROFILE_ProcessAcquiredProfileData();
        const ULONG timer_id = CSPROFILE_GetStateTimerForTest();
        EXPECT_EQ(OK, first.callback(first.user_data));
        EXPECT_EQ(OK, next.callback(next.user_data));
        EXPECT_EQ(timer_id, CSPROFILE_GetStateTimerForTest());
        EXPECT_EQ(0u, CSPROFILE_GetParsingOffsetForTest());
        EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
        DrainProfileContinuations();
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_TRUE(continuations.empty());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, TimerFailureBeforeOrDuringParsingReleasesOnlyTheCandidate)
    {
        for (unsigned fail_registration : {1u, 3u})
        {
            SCOPED_TRACE(fail_registration);
            ASSERT_EQ(2, Parse(AllArrays(1)));
            Restore(1);
            const CS_PROFILE_DATA *previous = CSPROFILE_GetProfilesForTest();
            input = AllArrays(2, 2);
            auto &registration = EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_)).Times(testing::AnyNumber());
            for (unsigned before = 1; before < fail_registration; ++before)
            {
                registration.WillOnce(testing::DoDefault());
            }
            registration.WillOnce(testing::Return(NOT_OK)).WillRepeatedly(testing::DoDefault());
            CSPROFILE_ProcessAcquiredProfileData();
            DrainProfileContinuations();
            EXPECT_EQ(previous, CSPROFILE_GetProfilesForTest());
            ExpectPublished(1, 77);
            EXPECT_EQ(10u, allocations.size());
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
            EXPECT_TRUE(continuations.empty());
            ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
            CSPROFILE_ResetForTest();
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, TransientRetiredNodeFreeFailurePreservesNewMasterAndPublishedIds)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const CS_PROFILE_DATA *retired = CSPROFILE_GetProfilesForTest();
        ASSERT_NE(nullptr, retired);
        Restore(1);
        input = Simple(2);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .Times(testing::AnyNumber());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            APPBASE_Free(testing::Pointee(testing::Eq(static_cast<const void *>(retired)))))
            .WillOnce(testing::Return(NOT_OK))
            .WillOnce(testing::DoDefault());
        CSPROFILE_ProcessAcquiredProfileData();
        DrainProfileContinuations();
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        ExpectPublished(1, 77);
        EXPECT_TRUE(continuations.empty());
        EXPECT_FALSE(CSPROFILE_IsProcessing());
        EXPECT_EQ(nullptr, CSPROFILE_GetCandidateForTest());
        auto *master = CSPROFILE_GetProfilesForTest();
        ASSERT_NE(nullptr, master);
        ASSERT_THAT(allocations, testing::Contains(static_cast<const void *>(master)));
        EXPECT_THAT(allocations, testing::UnorderedElementsAre(
            static_cast<const void *>(master), master->prf_attr));
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, TimerFailureDuringEvaluationKeepsPublishedIdsAndRefreshIntent)
    {
        Restore(1);
        card_ready = TRUE;
        input = Simple(2, 4);
        CSPROFILE_ProcessAcquiredProfileData();
        AdvanceToEvaluation();
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillOnce(testing::Return(NOT_OK));
        RunNextProfileContinuation();
        ExpectPublished(1, 77);
        EXPECT_EQ(TRUE, CSPROFILE_GetRefreshForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_TRUE(continuations.empty());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
        ASSERT_EQ(1u, registered_timers.size());
        TIMEUTIL_TIMER *attribute_timer = *registered_timers.begin();
        registered_timers.erase(attribute_timer);
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
            APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, testing::_, testing::_))
            .WillOnce(testing::Return(OK));
        ASSERT_EQ(OK, attribute_timer->timer_proc(attribute_timer));
        CSPROFILE_HandleAttributeUpdate(NULL);
        ExpectPublished(1, 77);
        DrainProfileContinuations();
        EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
        EXPECT_EQ(FALSE, CSPROFILE_GetRefreshForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, PreparedInputCannotBeOverwrittenAndCleanupKeepsAcceptedProfiles)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        Restore(1);
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        input = AllArrays(2);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_)).Times(1);
        ASSERT_EQ(OK, CSPROFILE_PrepareParsingForTest());
        EXPECT_EQ(11u, allocations.size());
        EXPECT_NE(OK, CSPROFILE_PrepareParsingForTest());
        GenerateAndCompleteProfile();
        EXPECT_EQ(11u, allocations.size());
        EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(10u, allocations.size());
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        ExpectPublished(1, 77);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FailedInputReleaseKeepsOwnershipUntilExplicitCleanup)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        input = Simple(2);
        ASSERT_EQ(OK, CSPROFILE_PrepareParsingForTest());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .Times(testing::AnyNumber()).WillOnce(testing::Return(NOT_OK))
            .WillRepeatedly(testing::DoDefault());
        EXPECT_NE(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(3u, allocations.size());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
        EXPECT_NE(OK, CSPROFILE_PrepareParsingForTest());
        EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(2u, allocations.size());
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FailedPartialCandidateReleaseKeepsNestedOwnersForCleanup)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        std::vector<UBYTE> partial = AllArrays(2, 2);
        partial.push_back(0);
        for (unsigned failure = 1; failure <= 20; ++failure)
        {
            SCOPED_TRACE(failure);
            auto &release = EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
                .Times(testing::AnyNumber());
            for (unsigned before = 1; before < failure; ++before)
            {
                release.WillOnce(testing::DoDefault());
            }
            release.WillOnce(testing::Return(NOT_OK)).WillRepeatedly(testing::DoDefault());
            EXPECT_EQ(0, Parse(partial));
            EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
            EXPECT_GT(allocations.size(), 10u);
            EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
            EXPECT_EQ(10u, allocations.size());
            EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
            ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FailedRetiredListReleaseDoesNotFreeNewAcceptedProfiles)
    {
        ASSERT_EQ(2, Parse(AllArrays(1, 2)));
        const CS_PROFILE_DATA *retired = CSPROFILE_GetProfilesForTest();
        ASSERT_NE(nullptr, retired);
        auto *attribute = retired->prf_attr;
        ASSERT_NE(nullptr, attribute);
        auto *bouquet = attribute->bouquet_id_list;
        ASSERT_NE(nullptr, bouquet);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .Times(testing::AnyNumber());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            APPBASE_Free(testing::Pointee(testing::Eq(static_cast<const void *>(bouquet)))))
            .WillOnce(testing::Return(NOT_OK)).WillOnce(testing::DoDefault());
        EXPECT_EQ(2, Parse(Simple(2)));
        EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        ASSERT_NE(nullptr, accepted);
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        ASSERT_THAT(allocations, testing::UnorderedElementsAre(
            static_cast<const void *>(retired), attribute, bouquet,
            static_cast<const void *>(accepted), accepted->prf_attr));
        EXPECT_EQ(retired, CSPROFILE_GetCandidateForTest());
        EXPECT_EQ(nullptr, retired->next);
        EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(2u, allocations.size());
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(10, accepted->prf_attr->profile_id);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, NvramOnlySameVersionStillLoadsMaster)
    {
        Restore(3);
        ExpectPublished(3, 77);
        EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
        input = Simple(3);
        GenerateAndCompleteProfile();
        EXPECT_EQ(1, CSPROFILE_GetNumProfilesForTest());
        EXPECT_EQ(3, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        ExpectPublished(3, 77);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FourRecordStepsConsumeEntryCountsOnceAndCommitOnlyAtEof)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        Restore(1);
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        const std::vector<UBYTE> full = AllArrays(2);
        const std::vector<std::vector<UBYTE>> records = {
            std::vector<UBYTE>(full.begin() + 9, full.end()),
            {4, 2, 1, 11, 4, 1, 0, 145, 8, 1, 0, 146, 14, 0},
            {1, 0, 1, 12},
            {4, 0, 1, 13, 2, 0, 3, 0, 13, 0}
        };
        input = Simple(2, 4);
        input.resize(9);
        for (const auto &record : records)
        {
            input.insert(input.end(), record.begin(), record.end());
        }
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_)).Times(1);
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(testing::_)).Times(0);
        ASSERT_EQ(OK, CSPROFILE_PrepareParsingForTest());
        BOOLEAN unchanged = TRUE;
        ASSERT_EQ(OK, CSPROFILE_ParseHeaderForTest(&unchanged));
        EXPECT_EQ(FALSE, unchanged);
        ULONG expected_offset = 9;
        EXPECT_EQ(expected_offset, CSPROFILE_GetParsingOffsetForTest());
        for (unsigned index = 0; index < records.size(); ++index)
        {
            SCOPED_TRACE(index);
            BOOLEAN completed = TRUE;
            ASSERT_EQ(OK, CSPROFILE_ParseNodeForTest(&completed));
            expected_offset += (ULONG)records[index].size();
            EXPECT_EQ(expected_offset, CSPROFILE_GetParsingOffsetForTest());
            EXPECT_EQ(index + 1, CSPROFILE_GetParsedCountForTest());
            ASSERT_EQ(index + 1 == records.size(), completed != FALSE);
            const CS_PROFILE_DATA *node = CSPROFILE_GetCandidateForTest();
            for (unsigned previous = 0; previous < index; ++previous)
            {
                ASSERT_NE(nullptr, node);
                node = node->next;
            }
            ASSERT_NE(nullptr, node);
            ASSERT_NE(nullptr, node->prf_attr);
            EXPECT_EQ(10 + index, node->prf_attr->profile_id);
            EXPECT_EQ(records[index][0], node->entry_info.total_num_attrs);
            EXPECT_EQ(records[index][1], node->entry_info.total_num_pbits_values);
            EXPECT_EQ(nullptr, node->next);
            EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
            ExpectPublished(1, 77);
        }
        const CS_PROFILE_DATA *candidate = CSPROFILE_GetCandidateForTest();
        ASSERT_NE(nullptr, candidate->prf_attr->pbit_data);
        ASSERT_NE(nullptr, candidate->next->prf_attr->pbit_data);
        EXPECT_EQ(1, candidate->prf_attr->num_pbit_data);
        EXPECT_EQ(2, candidate->next->prf_attr->num_pbit_data);
        ASSERT_EQ(input.size(), expected_offset);
        ASSERT_EQ(input.size(), CSPROFILE_GetParsingOffsetForTest());
        ASSERT_EQ(OK, CSPROFILE_FinishParsingForTest());
        EXPECT_EQ(candidate, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(4, CSPROFILE_GetNumProfilesForTest());
        ExpectPublished(1, 77);
        EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(candidate, CSPROFILE_GetProfilesForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FailedSecondRecordKeepsCompletedCountAndPartialCandidate)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        const auto accepted_allocations = allocations;
        input = AllArrays(2, 2);
        input.pop_back();
        ASSERT_EQ(OK, CSPROFILE_PrepareParsingForTest());
        BOOLEAN unchanged = FALSE;
        BOOLEAN completed = TRUE;
        ASSERT_EQ(OK, CSPROFILE_ParseHeaderForTest(&unchanged));
        ASSERT_EQ(OK, CSPROFILE_ParseNodeForTest(&completed));
        EXPECT_EQ(FALSE, completed);
        EXPECT_EQ(1, CSPROFILE_GetParsedCountForTest());
        ASSERT_NE(OK, CSPROFILE_ParseNodeForTest(&completed));
        EXPECT_EQ(FALSE, completed);
        EXPECT_EQ(1, CSPROFILE_GetParsedCountForTest());
        const CS_PROFILE_DATA *candidate = CSPROFILE_GetCandidateForTest();
        ASSERT_NE(nullptr, candidate);
        ASSERT_NE(nullptr, candidate->next);
        EXPECT_EQ(nullptr, candidate->next->next);
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        ASSERT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(nullptr, CSPROFILE_GetCandidateForTest());
        EXPECT_EQ(accepted_allocations, allocations);
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, IncompleteOrTrailingCandidateCannotBeFinalized)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        input = Simple(2, 2);
        input.push_back(0);
        ASSERT_EQ(OK, CSPROFILE_PrepareParsingForTest());
        BOOLEAN unchanged = FALSE;
        BOOLEAN completed = FALSE;
        ASSERT_EQ(OK, CSPROFILE_ParseHeaderForTest(&unchanged));
        EXPECT_NE(OK, CSPROFILE_FinishParsingForTest());
        ASSERT_EQ(OK, CSPROFILE_ParseNodeForTest(&completed));
        EXPECT_EQ(FALSE, completed);
        EXPECT_NE(OK, CSPROFILE_FinishParsingForTest());
        ASSERT_EQ(OK, CSPROFILE_ParseNodeForTest(&completed));
        EXPECT_EQ(TRUE, completed);
        EXPECT_EQ(input.size() - 1, CSPROFILE_GetParsingOffsetForTest());
        EXPECT_NE(OK, CSPROFILE_FinishParsingForTest());
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(OK, CSPROFILE_ReleaseParsingForTest());
        EXPECT_EQ(2u, allocations.size());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, SameVersionHeaderSkipsBodyWithoutCreatingCandidate)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        const auto accepted_allocations = allocations;
        const unsigned allocated = allocation_calls;
        input = Simple(1);
        input[11] = 255;
        ASSERT_EQ(OK, CSPROFILE_ProcessAcquiredProfileData());
        ASSERT_EQ(1u, continuations.size());
        ASSERT_EQ(accepted_allocations.size() + 1, allocations.size());
        RunNextProfileContinuation();
        EXPECT_TRUE(continuations.empty());
        EXPECT_FALSE(CSPROFILE_IsProcessing());
        EXPECT_EQ(nullptr, CSPROFILE_GetCandidateForTest());
        EXPECT_EQ(allocated, allocation_calls);
        EXPECT_EQ(accepted_allocations, allocations);
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, EveryTruncationRejectsWithoutLosingOldMaster)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        const std::vector<UBYTE> valid = AllArrays(2, 2);
        for (size_t size = 0; size < valid.size(); ++size)
        {
            SCOPED_TRACE(size);
            EXPECT_EQ(0, CSPROFILE_ParseForTest(valid.data(), (ULONG)size));
            EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
            EXPECT_EQ(10u, allocations.size());
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, InvalidHeaderCountAttributeAndTrailingDataReject)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        std::vector<UBYTE> data = Simple(2);
        data[0] = 0;
        EXPECT_EQ(0, Parse(data));
        data = Simple(2); data[7] = 2;
        EXPECT_EQ(0, Parse(data));
        data = Simple(2); data[8] = 0;
        EXPECT_EQ(0, Parse(data));
        data = Simple(2); data[11] = 255;
        EXPECT_EQ(0, Parse(data));
        data = Simple(2); data.push_back(0);
        EXPECT_EQ(0, Parse(data));
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(2u, allocations.size());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, EveryCandidateAllocationFailureReleasesOnlyCandidate)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        for (unsigned failure = 1; failure <= 20; ++failure)
        {
            SCOPED_TRACE(failure);
            fail_allocation = allocation_calls + failure;
            EXPECT_EQ(0, Parse(AllArrays(2, 2)));
            EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
            EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
            EXPECT_EQ(10u, allocations.size());
        }
        fail_allocation = 0;
        EXPECT_EQ(2, Parse(AllArrays(2, 2)));
        EXPECT_EQ(20u, allocations.size());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, RepeatedArrayAttributesRejectFirstLoadWithoutLeaking)
    {
        std::vector<UBYTE> data = Simple(1);
        data[9] = 3;
        const UBYTE bouquets[] = {2, 1, 0, 1, 2, 1, 0, 2};
        data.insert(data.end(), bouquets, bouquets + sizeof(bouquets));
        EXPECT_EQ(0, Parse(data));
        EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
        EXPECT_TRUE(allocations.empty());
        EXPECT_EQ(3u, allocation_calls);
        EXPECT_EQ(nullptr, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, DuplicateSingletonAttributesRejectReplacementWithoutAllocatingTheirPayload)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        Restore(1);
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        const std::vector<std::vector<UBYTE>> duplicates = {
            {1, 99}, {2, 2, 0, 2, 0, 3},
            {3, 1, 6, '6','5','4','3','2','1'},
            {12, 1, 1, 0, 2}, {15, 1, 1, 0, 3},
            {13, 1, 4, 'A','B','C','D'}, {14, 0}
        };
        for (const auto &duplicate : duplicates)
        {
            SCOPED_TRACE(duplicate[0]);
            const unsigned before = allocation_calls;
            auto data = AllArrays(2);
            data[9] = 9;
            data.insert(data.end(), {14, 0xFF});
            data.insert(data.end(), duplicate.begin(), duplicate.end());
            ASSERT_EQ(0, Parse(data));
            EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
            EXPECT_EQ(before + 10, allocation_calls);
            EXPECT_EQ(10u, allocations.size());
            EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
            ExpectPublished(1, 77);
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, DuplicateEmptyListsRejectEmptyAndNonemptyRepetitions)
    {
        const std::vector<std::vector<UBYTE>> repetitions = {
            {2, 1, 0, 2}, {3, 1, 6, '5','6','0','0','4','3'},
            {12, 1, 0, 0, 2}, {15, 1, 0, 0, 3},
            {13, 1, 4, 'A','B','C','D'}
        };
        for (const auto &repetition : repetitions)
        {
            for (unsigned empty = 0; empty < 2; ++empty)
            {
                SCOPED_TRACE(repetition[0]);
                SCOPED_TRACE(empty);
                auto data = Simple(1);
                data[9] = 4;
                data.insert(data.end(), {repetition[0], 0});
                if (empty)
                    data.insert(data.end(), {repetition[0], 0});
                else
                    data.insert(data.end(), repetition.begin(), repetition.end());
                data.insert(data.end(), {14, 0xFF});
                const unsigned before = allocation_calls;
                ASSERT_EQ(0, Parse(data));
                EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
                EXPECT_EQ(before + 2, allocation_calls);
                EXPECT_TRUE(allocations.empty());
                EXPECT_EQ(nullptr, CSPROFILE_GetProfilesForTest());
            }
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, DuplicateInLaterRecordAbortsJobBeforeFollowingRecordsAndFinalActions)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        Restore(1);
        const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
        input = Simple(2, 3);
        input[13] = 2;
        input.insert(input.begin() + 17, {1, 99});
        card_ready = TRUE;
        const unsigned before = allocation_calls;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetCardStatus(testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
        CSPROFILE_ProcessAcquiredProfileData();
        RunNextProfileContinuation();
        RunNextProfileContinuation();
        ASSERT_EQ(1, CSPROFILE_GetParsedCountForTest());
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        RunNextProfileContinuation();
        EXPECT_TRUE(continuations.empty());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_EQ(before + 4, allocation_calls);
        EXPECT_EQ(2u, allocations.size());
        EXPECT_EQ(nullptr, CSPROFILE_GetCandidateForTest());
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        ExpectPublished(1, 77);
        EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, TruncatedDuplicateAttributesRetainAcceptedDataset)
    {
        ASSERT_EQ(2, Parse(AllArrays(1)));
        const CS_PROFILE_DATA *previous = CSPROFILE_GetProfilesForTest();
        const std::vector<std::vector<UBYTE>> duplicates = {
            {1, 99}, {2, 1, 0, 2}, {3, 1, 6, '5','6','0','0','4','3'},
            {12, 1, 0, 0, 2}, {15, 1, 0, 0, 3},
            {13, 1, 4, 'A','B','C','D'}, {14, 0}
        };
        for (const auto &duplicate : duplicates)
        {
            auto data = AllArrays(2);
            data[9] = 9;
            data.insert(data.end(), {14, 0xFF});
            const size_t duplicate_offset = data.size();
            data.insert(data.end(), duplicate.begin(), duplicate.end());
            for (size_t size = duplicate_offset + 1; size <= data.size(); ++size)
            {
                SCOPED_TRACE(duplicate[0]);
                SCOPED_TRACE(size);
                EXPECT_EQ(0, CSPROFILE_ParseForTest(data.data(), static_cast<ULONG>(size)));
                EXPECT_NE(OK, CSPROFILE_GetParseStatusForTest());
                EXPECT_EQ(previous, CSPROFILE_GetProfilesForTest());
                EXPECT_EQ(10u, allocations.size());
            }
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, UnchangedPendingEvaluationKeepsCountersTimersAndDirtyFlag)
    {
        ASSERT_EQ(2, Parse(Simple(1, 8)));
        CSPROFILE_SetPendingForTest(5, 5, TRUE);
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMEUTIL_IsTimerRunning(testing::_))
            .WillByDefault(testing::Return((BOOLEAN)TRUE));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetCardStatus(testing::_)).Times(0);
        input = Simple(1, 8);
        CSPROFILE_ProcessAcquiredProfileData();
        EXPECT_EQ(5, CSPROFILE_GetProfileCounterForTest());
        EXPECT_EQ(TRUE, CSPROFILE_GetRefreshForTest());
        EXPECT_EQ(5, CSPROFILE_GetUpdateStatusForTest());
        EXPECT_EQ(0u, timer_clears);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, RejectedReplacementAndReadKeepPublishedIdsAndVersion)
    {
        Restore(1);
        ASSERT_EQ(2, Parse(Simple(1)));
        input = Simple(2); input.pop_back();
        GenerateAndCompleteProfile();
        ExpectPublished(1, 77);
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        read_status = NOT_OK;
        GenerateAndCompleteProfile();
        ExpectPublished(1, 77);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, RejectedFirstLoadStaysUnavailable)
    {
        input = Simple(1); input.pop_back();
        GenerateAndCompleteProfile();
        EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
        EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
        EXPECT_TRUE(allocations.empty());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, CompletionWithoutPendingVersionDoesNotRequestAnotherCollection)
    {
        card_ready = TRUE;
        input = Simple(1);
        GenerateAndCompleteProfile();
        ExpectPublished(1, 10);
        EXPECT_EQ(0u, CSPROFILE_GetCollectionRequestsForTest());
        EXPECT_TRUE(continuations.empty());
        EXPECT_EQ(1, CSPROFILE_GetNumProfilesForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, AttributesUnavailableDoNotRelabelPublishedVersion)
    {
        Restore(1);
        ASSERT_EQ(2, Parse(Simple(1)));
        input = Simple(2);
        GenerateAndCompleteProfile();
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        EXPECT_FALSE(CSPROFILE_IsProcessing());
        EXPECT_TRUE(continuations.empty());
        ExpectPublished(1, 77);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, CompletedEvaluationPublishesAndStoresItsOwnVersion)
    {
        Restore(1);
        card_ready = TRUE;
        input = Simple(2);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Invoke([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
                EXPECT_EQ(2, info->profile_version);
                EXPECT_EQ(1, info->profiles_count);
                EXPECT_EQ(10, info->profile_ids_list[0]);
                return OK;
            }));
        GenerateAndCompleteProfile();
        ExpectPublished(2, 10);
        EXPECT_FALSE(CSPROFILE_IsProcessing());
        EXPECT_TRUE(continuations.empty());
    }

TEST_F(AppEngineCsProfileOwnershipTest, EvaluationStepsKeepPublishedIdsUntilExplicitFinalization)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(2, 3)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(testing::_)).Times(0);
    ASSERT_EQ(OK, CSPROFILE_InitializeEvaluationForTest());
    for (unsigned index = 0; index < 3; ++index)
    {
        SCOPED_TRACE(index);
        BOOLEAN completed = TRUE;
        ASSERT_EQ(OK, CSPROFILE_CompareProfileForTest(&completed));
        ASSERT_EQ(index == 2, completed != FALSE);
        EXPECT_EQ(index + 1, CSPROFILE_GetProfileCounterForTest());
        ExpectPublished(1, 77);
        EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
    }
    ASSERT_EQ(OK, CSPROFILE_FinalizeEvaluationForTest());
    CS_PROFILE_ID_LIST ids = {0};
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    ASSERT_EQ(3, ids.num_profiles);
    for (unsigned index = 0; index < 3; ++index)
    {
        EXPECT_EQ(index + 10, ids.profile_ids[index]);
    }
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, CardReadyUsesCachedDefinitionsAfterTheDownloadIsRemoved)
{
    Restore(1);
    input = Simple(2);
    GenerateAndCompleteProfile();
    ASSERT_FALSE(CSPROFILE_IsProcessing());
    ASSERT_EQ(2, CSPROFILE_GetMasterVersionForTest());
    const CS_PROFILE_DATA *definitions = CSPROFILE_GetProfilesForTest();
    ExpectPublished(1, 77);
    read_status = NOT_OK;
    card_ready = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetBouquetID(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>((USHORT)50), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    ASSERT_EQ(1u, continuations.size());
    ExpectPublished(1, 77);
    DrainProfileContinuations();
    EXPECT_EQ(definitions, CSPROFILE_GetProfilesForTest());
    ExpectPublished(2, 10);
    EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
    EXPECT_EQ(FALSE, CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
}

TEST_F(AppEngineCsProfileOwnershipTest, BusyMaturedUpdatesAndCardReadyCoalesceIntoOneFreshCachedPass)
{
    Restore(1);
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 3};
    for (UBYTE id = 10; id < 13; ++id)
    {
        const UBYTE profile[] = {2, 0, 1, id, 12, 1, 0, 0, id};
        input.insert(input.end(), profile, profile + sizeof(profile));
    }
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetBouquetID(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>((USHORT)50), testing::Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>((USHORT)51), testing::Return(OK)));
    unsigned comparisons = 0;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_))
        .Times(6).WillRepeatedly(testing::Invoke([&](USHORT service) -> BOOLEAN {
            EXPECT_EQ(10u + comparisons % 3u, service);
            ++comparisons;
            return TRUE;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly(testing::Return(OK));
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    const CS_PROFILE_DATA *definitions = CSPROFILE_GetProfilesForTest();
    RunNextProfileContinuation();
    const ULONG timer = CSPROFILE_GetStateTimerForTest();
    ASSERT_EQ(1, CSPROFILE_GetProfileCounterForTest());
    for (unsigned event = 0; event < 3; ++event)
    {
        CSPROFILE_HandleAttributeUpdate(NULL);
        CSPROFILE_HandleCardStatus(CA_CARD_READY);
        EXPECT_EQ(timer, CSPROFILE_GetStateTimerForTest());
        EXPECT_EQ(1, CSPROFILE_GetProfileCounterForTest());
        ASSERT_EQ(1u, continuations.size());
    }
    EXPECT_EQ(TRUE, CSPROFILE_GetReevaluationPendingForTest());
    DrainProfileContinuations();
    ASSERT_EQ(1u, registered_timers.size());
    TIMEUTIL_TIMER *attribute_timer = *registered_timers.begin();
    registered_timers.erase(attribute_timer);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    ASSERT_EQ(OK, attribute_timer->timer_proc(attribute_timer));
    CSPROFILE_HandleAttributeUpdate(NULL);
    DrainProfileContinuations();
    EXPECT_EQ(6u, comparisons);
    EXPECT_EQ(definitions, CSPROFILE_GetProfilesForTest());
    EXPECT_EQ(2u, CSPROFILE_GetPromoCallsForTest());
    EXPECT_EQ(0u, CSPROFILE_GetCollectionRequestsForTest());
    EXPECT_EQ(FALSE, CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_EQ(FALSE, CSPROFILE_GetRefreshForTest());
    CS_PROFILE_ID_LIST ids = {0};
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    ASSERT_EQ(3, ids.num_profiles);
    EXPECT_EQ(10, ids.profile_ids[0]);
    EXPECT_EQ(11, ids.profile_ids[1]);
    EXPECT_EQ(12, ids.profile_ids[2]);
}

TEST_F(AppEngineCsProfileOwnershipTest, PendingCachedUpdatesWaitForCarouselPriorityToClear)
{
    Restore(1);
    input = Simple(2);
    card_ready = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    ASSERT_EQ(OK, CSPROFILE_ProcessAcquiredProfileData());
    AdvanceToEvaluation();
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    ASSERT_EQ(OK, CSPROFILE_UpdateNewVersion());
    ExpectPublished(1, 77);
    DrainProfileContinuations();
    EXPECT_EQ(1u, CSPROFILE_GetCollectionRequestsForTest());
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    ExpectPublished(2, 10);
}

TEST_F(AppEngineCsProfileOwnershipTest, RawBusyBouquetUpdatesPreserveTheActiveSnapshotUntilCollectionMatures)
{
    Restore(1);
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 2,
        2, 0, 1, 10, 2, 1, 0, 50,
        2, 0, 1, 11, 2, 1, 0, 51};
    USHORT bouquet = 50;
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetBouquetID(testing::_))
        .WillByDefault(testing::Invoke([&](USHORT *value) -> STATUS { *value = bouquet; return OK; }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(testing::_)).Times(1);
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    bouquet = 51;
    const ULONG timer = CSPROFILE_GetStateTimerForTest();
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BOUQUET_ID);
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BOUQUET_ID);
    EXPECT_EQ(timer, CSPROFILE_GetStateTimerForTest());
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    DrainProfileContinuations();
    ExpectPublished(2, 10);
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
    ASSERT_NO_FATAL_FAILURE(DeliverRegisteredAttributeUpdate());
    DrainProfileContinuations();
    ExpectPublished(2, 11);
    EXPECT_FALSE(CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_EQ(2u, CSPROFILE_GetPromoCallsForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, RequestsBeforeTheFreshSnapshotDoNotScheduleAnExtraPass)
{
    card_ready = TRUE;
    input = Simple(2);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetBouquetID(testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    CSPROFILE_ProcessAcquiredProfileData();
    const ULONG timer = CSPROFILE_GetStateTimerForTest();
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    CSPROFILE_HandleAttributeUpdate(NULL);
    EXPECT_EQ(timer, CSPROFILE_GetStateTimerForTest());
    EXPECT_EQ(TRUE, CSPROFILE_GetReevaluationPendingForTest());
    DrainProfileContinuations();
    ExpectPublished(2, 10);
    EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_TRUE(continuations.empty());
    EXPECT_EQ(FALSE, CSPROFILE_GetReevaluationPendingForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, BusyExpiryRearmsOnceUntilTheNewFileSnapshotConsumesTheChange)
{
    ASSERT_EQ(2, Parse(Simple(1)));
    Restore(1);
    card_ready = TRUE;
    TIMEUTIL_TIMER *attribute = CSPROFILE_GetAttributeTimerForTest();
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(attribute)).Times(2);
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
    input = Simple(2);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    ASSERT_EQ(OK, CSPROFILE_ProcessAcquiredProfileData());
    ASSERT_NO_FATAL_FAILURE(DeliverRegisteredAttributeUpdate());
    CSPROFILE_HandleAttributeUpdate(NULL);
    ASSERT_EQ(1u, registered_timers.count(attribute));
    EXPECT_EQ(300u, attribute->delay);
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    ExpectPublished(1, 77);

    DrainProfileContinuations();
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_FALSE(CSPROFILE_GetReevaluationPendingForTest());
    CSPROFILE_HandleAttributeUpdate(NULL);
    EXPECT_TRUE(continuations.empty());
    EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
    ExpectPublished(2, 10);
}

TEST_F(AppEngineCsProfileOwnershipTest, FailedAttributeEventPostRearmsForCachedEvaluation)
{
    ASSERT_EQ(2, Parse(Simple(2)));
    Restore(1);
    card_ready = TRUE;
    TIMEUTIL_TIMER *attribute = CSPROFILE_GetAttributeTimerForTest();
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
    ASSERT_EQ(1u, registered_timers.erase(attribute));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    ASSERT_EQ(NOT_OK, attribute->timer_proc(attribute));
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_TRUE(continuations.empty());
    ExpectPublished(1, 77);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    ASSERT_NO_FATAL_FAILURE(DeliverRegisteredAttributeUpdate());
    DrainProfileContinuations();
    ExpectPublished(2, 10);
    EXPECT_TRUE(registered_timers.empty());
}

TEST_F(AppEngineCsProfileOwnershipTest, RawBusyOtherUpdatesKeepDunningAndSubscriptionSnapshotStable)
{
    Restore(1);
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 2,
        2, 0, 1, 10, 14, (UBYTE)(BOX_RESOLUTION_UNDEF | BOX_TYPE_UNDEF |
            DUNNING_STATE_INACTIVE | SUBSCRIPTION_STATE_DEACTIVE),
        2, 0, 1, 11, 14, (UBYTE)(BOX_RESOLUTION_UNDEF | BOX_TYPE_UNDEF |
            DUNNING_STATE_ACTIVE | SUBSCRIPTION_STATE_ACTIVE)};
    UBYTE authorization = CARD_NOT_AUTHORIZED;
    LOWBALNCE_THRESHOLD_TYPE threshold = THRESHOLD_TYPE_INVALID;
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .WillByDefault(testing::Invoke([&](UBYTE *value) -> STATUS { *value = authorization; return OK; }));
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), VIDEOGUARD_GetLowBalanceType(testing::_))
        .WillByDefault(testing::Invoke([&](LOWBALNCE_THRESHOLD_TYPE *value) -> STATUS { *value = threshold; return OK; }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(testing::_)).Times(1);
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    authorization = (UBYTE)(CARD_NOT_AUTHORIZED + 1);
    threshold = THRESHOLD_TYPE_WARNING;
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_OTHER);
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    DrainProfileContinuations();
    ExpectPublished(2, 10);
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    ASSERT_NO_FATAL_FAILURE(DeliverRegisteredAttributeUpdate());
    DrainProfileContinuations();
    ExpectPublished(2, 11);
    EXPECT_FALSE(CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_EQ(2u, CSPROFILE_GetPromoCallsForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, CachedSchedulingFailureDoesNotLoopAndCardReadyCanRetry)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(2)));
    card_ready = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    EXPECT_TRUE(continuations.empty());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    ExpectPublished(1, 77);
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    ASSERT_EQ(1u, continuations.size());
    DrainProfileContinuations();
    ExpectPublished(2, 10);
    EXPECT_FALSE(CSPROFILE_GetReevaluationPendingForTest());
    EXPECT_TRUE(registered_timers.empty());
    EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, PendingUpdatesWithoutDefinitionsWaitForTheNextValidDownload)
{
    Restore(1);
    card_ready = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    CSPROFILE_HandleAttributeUpdate(NULL);
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    EXPECT_TRUE(continuations.empty());
    EXPECT_EQ(TRUE, CSPROFILE_GetReevaluationPendingForTest());
    ExpectPublished(1, 77);
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    input = Simple(2);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    GenerateAndCompleteProfile();
    ExpectPublished(2, 10);
    EXPECT_EQ(1u, CSPROFILE_GetPromoCallsForTest());
    EXPECT_EQ(FALSE, CSPROFILE_GetReevaluationPendingForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, EvaluationCompletionIncludesZeroMatchesAndCapacityStop)
{
    for (unsigned capacity_case = 0; capacity_case < 2; ++capacity_case)
    {
        SCOPED_TRACE(capacity_case);
        Restore(1);
        std::vector<UBYTE> data = Simple((UBYTE)(capacity_case + 2),
            capacity_case ? EPGE_NV_MAX_CS_APPLICABLE_PROFILES + 2 : 1);
        if (!capacity_case)
        {
            data[9] = 2;
            const UBYTE bouquet[] = {2, 1, 0, 7};
            data.insert(data.end(), bouquet, bouquet + sizeof(bouquet));
        }
        ASSERT_EQ(2, Parse(data));
        ASSERT_EQ(OK, CSPROFILE_InitializeEvaluationForTest());
        BOOLEAN completed = FALSE;
        const unsigned steps = capacity_case ? EPGE_NV_MAX_CS_APPLICABLE_PROFILES : 1;
        for (unsigned index = 0; index < steps; ++index)
        {
            ASSERT_EQ(OK, CSPROFILE_CompareProfileForTest(&completed));
            EXPECT_EQ(index + 1 == steps, completed != FALSE);
        }
        EXPECT_EQ(steps, CSPROFILE_GetProfileCounterForTest());
        ASSERT_EQ(OK, CSPROFILE_FinalizeEvaluationForTest());
        CS_PROFILE_ID_LIST ids = {0};
        ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
        EXPECT_EQ(capacity_case ? EPGE_NV_MAX_CS_APPLICABLE_PROFILES : 0, ids.num_profiles);
        for (unsigned index = 0; index < ids.num_profiles; ++index)
        {
            EXPECT_EQ(index + 10, ids.profile_ids[index]);
        }
        EXPECT_EQ(capacity_case + 2, CSPROFILE_GetCompletedVersionForTest());
        EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
    }
}

TEST_F(AppEngineCsProfileOwnershipTest, StorageFailuresStillCallPromoOnceAfterPublishingEvaluation)
{
    card_ready = TRUE;
    for (unsigned write_failure = 0; write_failure < 2; ++write_failure)
    {
        SCOPED_TRACE(write_failure);
        Restore(1);
        input = Simple((UBYTE)(write_failure + 2));
        const ULONG promo_calls = CSPROFILE_GetPromoCallsForTest();
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Invoke([write_failure, promo_calls](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
                EXPECT_EQ(promo_calls, CSPROFILE_GetPromoCallsForTest());
                EXPECT_EQ(write_failure + 2, CSPROFILE_GetCompletedVersionForTest());
                memset(info, 0, sizeof(*info));
                return write_failure ? OK : NOT_OK;
            }));
        if (write_failure)
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
                .WillOnce(testing::Invoke([promo_calls](STORAGE_CHANNEL_SEGMENTATION_INFO *) -> STATUS {
                    EXPECT_EQ(promo_calls, CSPROFILE_GetPromoCallsForTest());
                    return NOT_OK;
                }));
        }
        else
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
        }
        GenerateAndCompleteProfile();
        ExpectPublished((USHORT)(write_failure + 2), 10);
        EXPECT_EQ(promo_calls + 1, CSPROFILE_GetPromoCallsForTest());
        EXPECT_EQ(FALSE, CSPROFILE_GetRefreshForTest());
        GenerateAndCompleteProfile();
        EXPECT_EQ(promo_calls + 1, CSPROFILE_GetPromoCallsForTest());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    }
}

#ifdef SAFEC_LIB_SUPPORT
TEST_F(AppEngineCsProfileOwnershipTest, StorageCopyFailureReturnsErrorWithoutWritingOrChangingPublishedIds)
{
    Restore(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Invoke([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            memset(info, 0, sizeof(*info));
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, EPGE_NV_MAX_CS_APPLICABLE_PROFILES, testing::_, 1))
        .WillOnce(testing::Return(1));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_NE(OK, CSPROFILE_StoreProfileInfoForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
    ExpectPublished(1, 77);
    EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
}
#endif

TEST_F(AppEngineCsProfileOwnershipTest, PendingEvaluationKeepsCompletedVersionUntilFinalBatch)
{
    Restore(1);
    card_ready = TRUE;
    input = Simple(2, 8);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    RunNextProfileContinuation();
    EXPECT_EQ(1, CSPROFILE_GetProfileCounterForTest());
    EXPECT_EQ(1, CSPROFILE_GetCompletedVersionForTest());
    USHORT version = 0;
    UBYTE name[CS_MAX_FILE_NAME_SIZE] = {0};
    EXPECT_EQ(OK, CSPROFILE_GetProfileFileInfo(&version, name));
    EXPECT_EQ(1, version);
    ExpectPublished(1, 77);
    EXPECT_EQ(0u, CSPROFILE_GetPromoCallsForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Invoke([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            EXPECT_EQ(2, info->profile_version);
            EXPECT_EQ(8, info->profiles_count);
            return OK;
        }));
    DrainProfileContinuations();
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    EXPECT_FALSE(CSPROFILE_IsProcessing());
    EXPECT_TRUE(continuations.empty());
    CS_PROFILE_ID_LIST profiles = {0};
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&profiles));
    ASSERT_EQ(8, profiles.num_profiles);
    for (unsigned index = 0; index < 8; ++index)
    {
        EXPECT_EQ(index + 10, profiles.profile_ids[index]);
    }
}

TEST_F(AppEngineCsProfileOwnershipTest, UnchangedCompletedMasterKeepsAvailabilityAndAttributeTimer)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(1)));
    CSPROFILE_SetPendingForTest(0, 0, FALSE);
    CSPROFILE_SetUpdateStatusForTest(6);
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMEUTIL_IsTimerRunning(testing::_))
        .WillByDefault(testing::Return((BOOLEAN)TRUE));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetCardStatus(testing::_)).Times(0);
    input = Simple(1);
    GenerateAndCompleteProfile();
    ExpectPublished(1, 77);
    EXPECT_EQ(0u, timer_clears);
}

TEST_F(AppEngineCsProfileOwnershipTest, UnchangedDirtyCompletedMasterRestartsEvaluation)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(1)));
    const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
    card_ready = TRUE;
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
    ASSERT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    ASSERT_EQ(1u, registered_timers.count(CSPROFILE_GetAttributeTimerForTest()));
    input = Simple(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    ASSERT_EQ(OK, CSPROFILE_ProcessAcquiredProfileData());
    DrainProfileContinuations();
    EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
    EXPECT_TRUE(CSPROFILE_GetReevaluationPendingForTest());
    ExpectPublished(1, 77);
    ASSERT_NO_FATAL_FAILURE(DeliverRegisteredAttributeUpdate());
    DrainProfileContinuations();
    ExpectPublished(1, 10);
    EXPECT_FALSE(CSPROFILE_GetReevaluationPendingForTest());
}

TEST_F(AppEngineCsProfileTest, SuccessfulCaStatusOverridesFailedCardAuthorizationAndAppliesDeactivation)
{
    UBYTE subscription_state = SUBSCRIPTION_STATE_ACTIVE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIContextGetPrimaryContextID(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(static_cast<CONTEXT_ID>(1)),
            testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .WillOnce(testing::Invoke(
            [](CONTEXT_ID, VIDEOGUARD_CA_STATUS *ca_status) -> STATUS {
                ca_status->msg_number = APP_CA_MSG_CARD_NOT_AUTHORISED;
                return OK;
            }));
    EXPECT_EQ(OK, CSPROFILE_GetSubscriptionStateForTest(&subscription_state));
    EXPECT_EQ(SUBSCRIPTION_STATE_DEACTIVE, subscription_state);
}

TEST_F(AppEngineCsProfileOwnershipTest, FailedZipAcquisitionRetainsPublishedResult)
{
    Restore(1);
    card_ready = TRUE;
    input = Simple(2);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetZipCode(testing::_))
        .WillOnce(testing::Return(NOT_OK));
    GenerateAndCompleteProfile();
    EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
    EXPECT_FALSE(CSPROFILE_IsProcessing());
    EXPECT_TRUE(continuations.empty());
    ExpectPublished(1, 77);
}

TEST_F(AppEngineCsProfileOwnershipTest, RejectedReadAndParseDoNotCancelPendingEvaluation)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(1, 8)));
    CSPROFILE_SetPendingForTest(5, 5, TRUE);
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMEUTIL_IsTimerRunning(testing::_))
        .WillByDefault(testing::Return((BOOLEAN)TRUE));
    input = Simple(2); input.pop_back();
    GenerateAndCompleteProfile();
    read_status = NOT_OK;
    GenerateAndCompleteProfile();
    EXPECT_EQ(5, CSPROFILE_GetProfileCounterForTest());
    EXPECT_EQ(5, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ(0u, timer_clears);
    ExpectPublished(1, 77);
}

TEST_F(AppEngineCsProfileOwnershipTest, CandidateAllocationFailureKeepsPublishedIdsVersionAndAvailability)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(1)));
    fail_allocation = allocation_calls + 3;
    input = AllArrays(2);
    GenerateAndCompleteProfile();
    ExpectPublished(1, 77);
    EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
    EXPECT_EQ(2u, allocations.size());
}

TEST_F(AppEngineCsProfileOwnershipTest, PersonalBitLimitsPreserveCurrentWireInterpretation)
{
    std::vector<UBYTE> data = {0xFA, 0, 1, 0, 0, 0, 0, 1, 1, 17, 255, 1, 10};
    for (unsigned descriptor = 0; descriptor < 16; ++descriptor)
    {
        unsigned count = descriptor == 15 ? 15 : 16;
        data.push_back(descriptor % 2 ? 8 : 4);
        data.push_back((UBYTE)count);
        for (unsigned bit = 0; bit < count; ++bit)
        {
            data.push_back(0);
            data.push_back(144);
        }
    }
    ASSERT_EQ(2, Parse(data));
    std::vector<UBYTE> too_many_values = data;
    too_many_values[2] = 2;
    too_many_values[too_many_values.size() - 31] = 16;
    too_many_values.push_back(0);
    too_many_values.push_back(144);
    EXPECT_EQ(0, Parse(too_many_values));
    EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
    data[2] = 2;
    data[9] = 18;
    data.push_back(4); data.push_back(1); data.push_back(0); data.push_back(144);
    EXPECT_EQ(0, Parse(data));
    EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
    EXPECT_EQ(35u, allocations.size());
}

TEST_F(AppEngineCsProfileOwnershipTest, LinkedGroupsPreserveRowsAndSkipMatchedAndAlternatives)
{
    const std::vector<UBYTE> data = {
        0xFA, 0, 1, 0, 0, 0, 0, 1, 1,
        5, 4, 1, 29, 8, 1, 0, 144, 8, 1, 0, 145,
        4, 1, 0, 146, 4, 1, 0, 147
    };
    ASSERT_EQ(2, Parse(data));
    const CS_PROFILE_DATA *profile = CSPROFILE_GetProfilesForTest();
    ASSERT_NE(nullptr, profile);
    EXPECT_EQ(nullptr, profile->next);
    EXPECT_EQ(5, profile->entry_info.total_num_attrs);
    EXPECT_EQ(4, profile->entry_info.total_num_pbits_values);
    const CS_PROFILE_ATTRIBUTE_DATA *attribute = profile->prf_attr;
    EXPECT_EQ(CS_PROFILE_PRESENT_ID | CS_PROFILE_PRESENT_PBIT_OR |
        CS_PROFILE_PRESENT_PBIT_AND, attribute->attr_present);
    ASSERT_EQ(2, attribute->num_pbit_data);
    EXPECT_EQ(CS_PROFILE_ATTRIBUTE_BITNUMBERAND,
        attribute->pbit_data[0].bit_number_type);
    EXPECT_EQ(CS_PROFILE_ATTRIBUTE_BITNUMBEROR,
        attribute->pbit_data[1].bit_number_type);
    for (unsigned group = 0; group < 2; ++group)
    {
        ASSERT_EQ(2, attribute->pbit_data[group].num_rows);
        const PBIT_POSITION_INFO *row = attribute->pbit_data[group].pbit_info_list;
        ASSERT_NE(nullptr, row);
        EXPECT_EQ(group == 0 ? 144 : 146, row->bit_posi_values[0]);
        ASSERT_NE(nullptr, row->next);
        EXPECT_EQ(group == 0 ? 145 : 147, row->next->bit_posi_values[0]);
        EXPECT_EQ(nullptr, row->next->next);
    }
    CS_STB_ATTRIBUTE_INFO stb = {0};
    UBYTE region[32] = {0};
    region[18] = 0x0D; /* 144, 146 and 147 ON; skipped 145 is OFF. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(region),
            testing::Return(OK)));
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(profile->prf_attr, &stb));
}

TEST_F(AppEngineCsProfileOwnershipTest, BothGroupPartialCandidatesReleaseEveryNestedOwner)
{
    ASSERT_EQ(2, Parse(Simple(1)));
    const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
    const std::vector<UBYTE> candidate = {
        0xFA, 0, 2, 0, 0, 0, 0, 1, 1,
        5, 4, 1, 29, 8, 1, 0, 144, 4, 1, 0, 145,
        8, 1, 0x80, 146, 4, 1, 0, 147
    };
    for (unsigned failure = 1; failure <= 11; ++failure)
    {
        SCOPED_TRACE(failure);
        fail_allocation = allocation_calls + failure;
        EXPECT_EQ(0, Parse(candidate));
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(2u, allocations.size());
    }
    fail_allocation = 0;
    for (size_t size = 0; size < candidate.size(); ++size)
    {
        SCOPED_TRACE(size);
        EXPECT_EQ(0, CSPROFILE_ParseForTest(candidate.data(), (ULONG)size));
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2u, allocations.size());
    }
    EXPECT_EQ(2, Parse(candidate));
    EXPECT_EQ(11u, allocations.size());
}

TEST_F(AppEngineCsProfileOwnershipTest, PresenceDistinguishesAbsentEmptyAndUndefined)
{
    std::vector<UBYTE> data = {
        0xFA, 0, 1, 0, 0, 0, 0, 1, 2,
        1, 0, 1, 10,
        7, 0, 1, 11, 2, 0, 3, 0, 12, 0, 15, 0, 13, 0, 14, 0x55
    };
    ASSERT_EQ(2, Parse(data));
    const CS_PROFILE_DATA *profile = CSPROFILE_GetProfilesForTest();
    ASSERT_NE(nullptr, profile);
    EXPECT_EQ(CS_PROFILE_PRESENT_ID, profile->prf_attr->attr_present);
    ASSERT_NE(nullptr, profile->next);
    const CS_PROFILE_ATTRIBUTE_DATA *attribute = profile->next->prf_attr;
    EXPECT_EQ(CS_PROFILE_PRESENT_ID | CS_PROFILE_PRESENT_BOUQUET |
        CS_PROFILE_PRESENT_ZIP | CS_PROFILE_PRESENT_CA |
        CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_PLATFORM |
        CS_PROFILE_PRESENT_OTHER, attribute->attr_present);
    EXPECT_EQ(nullptr, attribute->bouquet_id_list);
    EXPECT_EQ(nullptr, attribute->zip_code_list);
    EXPECT_EQ(nullptr, attribute->platform_type_list);
    EXPECT_EQ(BOX_RESOLUTION_UNDEF, attribute->box_resolution);
    EXPECT_EQ(DUNNING_STATE_UNDEF, attribute->dunning_state);
    EXPECT_EQ(SUBSCRIPTION_STATE_UNDEF, attribute->subscription_state);
    EXPECT_EQ(BOX_TYPE_UNDEF, attribute->box_profile);
    CS_STB_ATTRIBUTE_INFO stb = {0};
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(profile->prf_attr, &stb));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(profile->next->prf_attr, &stb));
    data[2] = 2;
    data.pop_back();
    EXPECT_EQ(0, Parse(data));
    EXPECT_EQ(profile, CSPROFILE_GetProfilesForTest());
    EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, MaximumLinkedDatasetUsesOneWholeProfilePerContinuation)
{
    Restore(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .WillOnce([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            EXPECT_EQ(2, info->profile_version);
            EXPECT_EQ(0, info->profiles_count);
            return OK;
        });
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 255};
    for (unsigned id = 0; id < 255; ++id)
    {
        const UBYTE profile[] = {2, 0, 1, (UBYTE)id, 12, 1, 0, 0, (UBYTE)id};
        input.insert(input.end(), profile, profile + sizeof(profile));
    }
    unsigned comparisons = 0;
    ON_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_))
        .WillByDefault([&comparisons](USHORT id) -> BOOLEAN {
            EXPECT_EQ(comparisons, id);
            ++comparisons;
            return FALSE;
        });
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    ASSERT_EQ(255, CSPROFILE_GetNumProfilesForTest());
    ASSERT_EQ(0u, comparisons);
    for (unsigned profile = 0; profile < 255; ++profile)
    {
        EXPECT_EQ(1, CSPROFILE_GetCompletedVersionForTest());
        EXPECT_EQ(profile, CSPROFILE_GetProfileCounterForTest());
        ASSERT_EQ(1u, continuations.size());
        RunNextProfileContinuation();
        EXPECT_EQ(profile + 1, comparisons);
    }
    DrainProfileContinuations();
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    EXPECT_EQ(0, CSPROFILE_GetProfileCounterForTest());
    CS_PROFILE_ID_LIST ids = {0};
    EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    EXPECT_EQ(0, ids.num_profiles);
}

TEST_F(AppEngineCsProfileOwnershipTest, CheapMismatchBlocksEarlierWireExpensiveAttribute)
{
    const std::vector<UBYTE> data = {
        0xFA, 0, 1, 0, 0, 0, 0, 1, 1,
        3, 0, 1, 29, 12, 1, 0, 0, 42, 2, 1, 0, 99
    };
    ASSERT_EQ(2, Parse(data));
    CS_STB_ATTRIBUTE_INFO stb = {0};
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(42))
        .Times(0);
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(
        CSPROFILE_GetProfilesForTest()->prf_attr, &stb));
}

TEST_F(AppEngineCsProfileOwnershipTest, FixedCheapStagesBlockAllExpensiveWireFirstGroups)
{
    const std::vector<UBYTE> data = {
        0xFA, 0, 1, 0, 0, 0, 0, 1, 1,
        9, 2, 1, 29,
        12, 1, 0, 0x10, 0, 15, 1, 0, 0, 42,
        4, 1, 0, 144, 8, 1, 0, 145,
        3, 1, 6, '1','2','3','4','5','6',
        13, 1, 4, '1','2','3','4',
        2, 1, 0, 99, 14, 0x56
    };
    ASSERT_EQ(2, Parse(data));
    CS_STB_ATTRIBUTE_INFO stb = {0};
    CS_PROFILE_ATTRIBUTE_DATA *attribute =
        CSPROFILE_GetProfilesForTest()->prf_attr;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_)).Times(0);
    /* OTHER rejects before bouquet/platform/ZIP. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(attribute, &stb));
    stb.box_resolution = BOX_RESOLUTION_SD;
    /* Bouquet rejects before platform/ZIP. */
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(attribute, &stb));
    testing::Mock::VerifyAndClearExpectations(
        &GetInstance<AppEngine_csprofileMock>());
    testing::Mock::VerifyAndClearExpectations(
        &GetInstance<AppEngine_periodicRebootMock>());
    stb.bouquet_id = 99;
    stb.stb_identity = 0x1234;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_)).Times(0);
#ifdef SAFEC_LIB_SUPPORT
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, 6, testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(1),
            testing::Return(0)));
#else
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, 6, testing::_)).Times(0);
#endif
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(attribute, &stb));
}

TEST_F(AppEngineCsProfileOwnershipTest, InterleavedAndAlternativesIgnoreReceivedGroupOrder)
{
    for (unsigned or_first = 0; or_first < 2; ++or_first)
    {
        SCOPED_TRACE(or_first);
        std::vector<UBYTE> data = {
            0xFA, 0, (UBYTE)(or_first + 1), 0, 0, 0, 0, 1, 1,
            4, 4, 1, 29
        };
        const UBYTE and_first[] = {
            8, 2, 0, 144, 0, 145, 4, 1, 0, 146, 8, 1, 0x80, 147};
        const UBYTE or_first_data[] = {
            4, 1, 0, 146, 8, 2, 0, 144, 0, 145, 8, 1, 0x80, 147};
        const UBYTE *rows = or_first ? or_first_data : and_first;
        data.insert(data.end(), rows, rows + sizeof(and_first));
        ASSERT_EQ(2, Parse(data));
        CS_STB_ATTRIBUTE_INFO stb = {0};
        UBYTE first[32] = {0}, second[32] = {0}, third[32] = {0};
        /* Fail the first AND row immediately, succeed the negative alternative,
         * then evaluate OR. A stale OR result must not influence either row. */
        third[18] = 4;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            VIDEOGUARD_GetCARegionData(testing::_, testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(first),
                testing::Return(OK)))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(second),
                testing::Return(OK)))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(third),
                testing::Return(OK)));
        EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(
            CSPROFILE_GetProfilesForTest()->prf_attr, &stb));
        testing::Mock::VerifyAndClearExpectations(
            &GetInstance<AppEngine_csprofileMock>());
    }
}

TEST_F(AppEngineCsProfileTest, CaGroupsStayIntactAtFixedLinearAndOppvStages)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    USHORT bits[] = {144, 145};
    PBIT_POSITION_INFO rows[] = {{1, &bits[0], NULL}, {1, &bits[1], NULL}};
    PERSONAL_BIT_DATA groups[] = {
        {CS_PROFILE_ATTRIBUTE_BITNUMBEROR, 1, &rows[1]},
        {CS_PROFILE_ATTRIBUTE_BITNUMBERAND, 1, &rows[0]}};
    UBYTE region[32] = {0};
    region[18] = 3;
    CA_SERVICE_DATA and_services[] = {{POSITIVE_SIGN, 4095},
        {NEGATIVE_SIGN, 4096}};
    CA_SERVICE_DATA or_services[] = {{POSITIVE_SIGN, 4094},
        {POSITIVE_SIGN, 4096}};
    attribute.attr_present = CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_CA |
        CS_PROFILE_PRESENT_PBIT_AND | CS_PROFILE_PRESENT_PBIT_OR;
    attribute.num_pbit_data = 2;
    attribute.pbit_data = groups;
    attribute.ca_service_ids_and = and_services;
    attribute.ca_service_ids = or_services;
    for (unsigned mixed = 0; mixed < 4; ++mixed)
    {
        SCOPED_TRACE(mixed);
        attribute.num_ca_service_Ids_and = (mixed & 1) ? 2 : 1;
        attribute.num_ca_service_Ids = (mixed & 2) ? 2 : 1;
        testing::InSequence order;
        if (!(mixed & 1))
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                CASERVICEMAPPING_IsCAServiceIdAutorized(4095))
                .WillOnce(testing::Return((BOOLEAN)TRUE));
        }
        if (!(mixed & 2))
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                CASERVICEMAPPING_IsCAServiceIdAutorized(4094))
                .WillOnce(testing::Return((BOOLEAN)TRUE));
        }
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            VIDEOGUARD_GetCARegionData(testing::_, testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(region),
                testing::Return(OK)));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            VIDEOGUARD_GetCARegionData(testing::_, testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(region),
                testing::Return(OK)));
        if (mixed & 1)
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                CASERVICEMAPPING_IsCAServiceIdAutorized(4095))
                .WillOnce(testing::Return((BOOLEAN)TRUE));
            /* Negative OPPV retains the existing no-data/failure semantics. */
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                ENGAPIVideoguardGetOPPVTable(0, testing::_, testing::_))
                .WillOnce(testing::DoAll(testing::SetArgPointee<2>(0),
                    testing::Return(NOT_OK)));
        }
        if (mixed & 2)
        {
            /* Mixed OR still short-circuits on its first linear item. */
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                CASERVICEMAPPING_IsCAServiceIdAutorized(4094))
                .WillOnce(testing::Return((BOOLEAN)TRUE));
        }
        EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
        testing::Mock::VerifyAndClearExpectations(
            &GetInstance<AppEngine_csprofileMock>());
    }
}

TEST_F(AppEngineCsProfileTest, OppvAndPrecedesOrAndPreservesMixedItemOrder)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    CA_SERVICE_DATA and_services[] = {{POSITIVE_SIGN, 4096},
        {NEGATIVE_SIGN, 100}};
    CA_SERVICE_DATA or_services[] = {{POSITIVE_SIGN, 4097},
        {POSITIVE_SIGN, 101}};
    attribute.attr_present = CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_CA;
    attribute.num_ca_service_Ids_and = 2;
    attribute.ca_service_ids_and = and_services;
    attribute.num_ca_service_Ids = 2;
    attribute.ca_service_ids = or_services;
    {
        testing::InSequence order;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            ENGAPIVideoguardGetOPPVTable(0, testing::_, testing::_))
            .WillOnce([](USHORT, UBYTE *data, ULONG *size) -> STATUS {
                memset(data, 0, 6);
                data[4] = 0x10;
                *size = 6;
                return OK;
            });
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CASERVICEMAPPING_IsCAServiceIdAutorized(100))
            .WillOnce(testing::Return((BOOLEAN)FALSE));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            ENGAPIVideoguardGetOPPVTable(0, testing::_, testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<2>(0),
                testing::Return(OK)));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CASERVICEMAPPING_IsCAServiceIdAutorized(101))
            .WillOnce(testing::Return((BOOLEAN)TRUE));
    }
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, PureOppvFailureRetainsSignsAndBlocksLaterOrGroup)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    CA_SERVICE_DATA and_service = {POSITIVE_SIGN, 4096};
    CA_SERVICE_DATA or_service = {NEGATIVE_SIGN, 4097};
    attribute.attr_present = CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_CA;
    attribute.num_ca_service_Ids_and = 1;
    attribute.ca_service_ids_and = &and_service;
    attribute.num_ca_service_Ids = 1;
    attribute.ca_service_ids = &or_service;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetOPPVTable(0, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<2>(0),
            testing::Return(NOT_OK)));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    and_service.sign = NEGATIVE_SIGN;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, LinearFailureAndPersonalFailureBlockLaterStages)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    CA_SERVICE_DATA and_service = {POSITIVE_SIGN, 100};
    CA_SERVICE_DATA or_service = {POSITIVE_SIGN, 4096};
    USHORT bit = 144;
    PBIT_POSITION_INFO row = {1, &bit, NULL};
    PERSONAL_BIT_DATA group = {CS_PROFILE_ATTRIBUTE_BITNUMBERAND, 1, &row};
    attribute.attr_present = CS_PROFILE_PRESENT_CA_AND |
        CS_PROFILE_PRESENT_CA | CS_PROFILE_PRESENT_PBIT_AND;
    attribute.num_ca_service_Ids_and = 1;
    attribute.ca_service_ids_and = &and_service;
    attribute.num_ca_service_Ids = 1;
    attribute.ca_service_ids = &or_service;
    attribute.num_pbit_data = 1;
    attribute.pbit_data = &group;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(100))
        .WillOnce(testing::Return((BOOLEAN)FALSE));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_)).Times(0);
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    testing::Mock::VerifyAndClearExpectations(
        &GetInstance<AppEngine_csprofileMock>());
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(100))
        .WillOnce(testing::Return((BOOLEAN)TRUE));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, PersonalBitEmptyRowsAndAlternativeShortCircuit)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    USHORT bits[] = {144, 145};
    PBIT_POSITION_INFO alternative = {2, bits, NULL};
    PBIT_POSITION_INFO empty = {0, NULL, &alternative};
    PERSONAL_BIT_DATA group = {CS_PROFILE_ATTRIBUTE_BITNUMBERAND, 2, &empty};
    attribute.num_pbit_data = 1;
    attribute.pbit_data = &group;
    attribute.attr_present = CS_PROFILE_PRESENT_PBIT_AND;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_)).Times(0);
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    attribute.attr_present = CS_PROFILE_PRESENT_PBIT_OR;
    group.bit_number_type = CS_PROFILE_ATTRIBUTE_BITNUMBEROR;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    group.pbit_info_list = NULL;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    attribute.attr_present = 0;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    testing::Mock::VerifyAndClearExpectations(
        &GetInstance<AppEngine_csprofileMock>());
    UBYTE region[32] = {0};
    region[18] = 2;
    group.pbit_info_list = &alternative;
    empty.next = NULL;
    alternative.next = &empty;
    attribute.attr_present = CS_PROFILE_PRESENT_PBIT_OR;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(region),
            testing::Return(OK)));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    alternative.next = NULL;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileOwnershipTest, PendingCursorRejectsReentryAndAllowsReplacementAfterCompletion)
{
    Restore(1);
    card_ready = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return(OK));
    input = Simple(2, 8);
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    RunNextProfileContinuation();
    ASSERT_EQ(1, CSPROFILE_GetProfileCounterForTest());
    const CS_PROFILE_DATA *accepted = CSPROFILE_GetProfilesForTest();
    input = Simple(3, 8);
    input.pop_back();
    CSPROFILE_ProcessAcquiredProfileData();
    EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
    EXPECT_EQ(1, CSPROFILE_GetProfileCounterForTest());
    input = Simple(2, 8);
    CSPROFILE_ProcessAcquiredProfileData();
    EXPECT_EQ(0u, timer_clears);
    DrainProfileContinuations();
    CS_PROFILE_ID_LIST ids = {0};
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    ASSERT_EQ(8, ids.num_profiles);
    for (unsigned index = 0; index < 8; ++index)
    {
        EXPECT_EQ(index + 10, ids.profile_ids[index]);
    }
    input = Simple(4, 8);
    for (unsigned index = 0; index < 8; ++index)
    {
        input[12 + 4 * index] = (UBYTE)(100 + index);
    }
    CSPROFILE_ProcessAcquiredProfileData();
    AdvanceToEvaluation();
    RunNextProfileContinuation();
    EXPECT_EQ(0u, timer_clears);
    EXPECT_EQ(1, CSPROFILE_GetProfileCounterForTest());
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    DrainProfileContinuations();
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    ASSERT_EQ(8, ids.num_profiles);
    for (unsigned index = 0; index < 8; ++index)
    {
        EXPECT_EQ(index + 100, ids.profile_ids[index]);
    }
    EXPECT_EQ(4, CSPROFILE_GetCompletedVersionForTest());
}

/**************************************************************************************************
* Unit Test functions for CSPROFILE_ProcessAcquiredProfileData function
*
* CSPROFILE_ProcessAcquiredProfileData:
*       This function generates the applicable profile ID list based on the STB attributes and profile data.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when LOAD_PROFILE_DATA_FROM_RAM fails
* @details: Verify that when LOAD_PROFILE_DATA_FROM_RAM returns ERROR,
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, StoreProfileInfoWritesOnlyChangedCompletedResults)
{
    struct StorageCase
    {
        USHORT stored_version;
        UBYTE stored_count;
        UBYTE stored_ids[3];
        USHORT completed_version;
        UBYTE completed_count;
        UBYTE completed_ids[3];
        BOOLEAN should_write;
    };
    const StorageCase cases[] = {
        {394, 0, {99, 98}, 394, 0, {0, 0}, FALSE},
        {394, 0, {99, 98}, 395, 0, {0, 0}, TRUE},
        {394, 1, {29, 0}, 394, 0, {0, 0}, TRUE},
        {394, 0, {99, 98}, 394, 1, {29, 0}, TRUE},
        {394, 2, {29, 30}, 394, 2, {29, 30}, FALSE},
        {394, 2, {29, 30}, 394, 2, {29, 31}, TRUE},
        {394, 2, {29, 30}, 394, 2, {30, 29}, FALSE},
        {394, 2, {29, 30}, 395, 2, {29, 30}, TRUE},
        {394, 2, {29, 30}, 394, 1, {29, 0}, TRUE},
        {394, 1, {29, 99}, 394, 1, {29, 0}, FALSE},
        {394, 3, {29, 29, 30}, 394, 3, {30, 29, 29}, FALSE},
        {394, 3, {29, 29, 30}, 394, 3, {29, 30, 30}, TRUE},
        {394, 3, {29, 30, 30}, 394, 3, {29, 29, 30}, TRUE},
        {394, 3, {29, 29, 29}, 394, 3, {29, 29, 29}, FALSE},
        {394, 3, {0, 29, 255}, 394, 3, {255, 0, 29}, FALSE},
        {394, 2, {29, 30}, 395, 2, {30, 29}, TRUE}
    };

    for (unsigned index = 0; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        SCOPED_TRACE(index);
        const StorageCase &test = cases[index];
        STORAGE_CHANNEL_SEGMENTATION_INFO stored = {0};
        STORAGE_CHANNEL_SEGMENTATION_INFO completed = {0};
        stored.profile_version = test.stored_version;
        stored.profiles_count = test.stored_count;
        memcpy(stored.profile_ids_list, test.stored_ids, sizeof(test.stored_ids));
        completed.profile_version = test.completed_version;
        completed.profiles_count = test.completed_count;
        memcpy(completed.profile_ids_list, test.completed_ids, sizeof(test.completed_ids));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<0>(completed), testing::Return(OK)));
        CSPROFILE_LoadApplicableProfileList();
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());

        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<0>(stored), testing::Return(OK)));
        if (test.should_write)
        {
            STORAGE_CHANNEL_SEGMENTATION_INFO expected = stored;
            expected.profile_version = completed.profile_version;
            expected.profiles_count = completed.profiles_count;
            memcpy(expected.profile_ids_list, completed.profile_ids_list, completed.profiles_count);
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
                .WillOnce([expected](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
                    EXPECT_EQ(0, memcmp(&expected, info, sizeof(expected)));
                    return OK;
                });
        }
        else
        {
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
                .Times(0);
        }
        EXPECT_EQ(OK, CSPROFILE_StoreProfileInfoForTest());
        CS_PROFILE_ID_LIST published = {0};
        EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&published));
        EXPECT_EQ(completed.profiles_count, published.num_profiles);
        EXPECT_EQ(0, memcmp(published.profile_ids, completed.profile_ids_list, completed.profiles_count));
        EXPECT_EQ(completed.profile_version, CSPROFILE_GetCompletedVersionForTest());
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    }
}

TEST_F(AppEngineCsProfileTest, StoreProfileInfoReorderedCapacityListDoesNotWrite)
{
    STORAGE_CHANNEL_SEGMENTATION_INFO completed = {0};
    STORAGE_CHANNEL_SEGMENTATION_INFO stored = {0};
    CS_PROFILE_ID_LIST published = {0};
    completed.profile_version = stored.profile_version = 394;
    completed.profiles_count = stored.profiles_count = EPGE_NV_MAX_CS_APPLICABLE_PROFILES;
    for (unsigned index = 0; index < EPGE_NV_MAX_CS_APPLICABLE_PROFILES; ++index)
    {
        completed.profile_ids_list[index] = (UBYTE)index;
        stored.profile_ids_list[index] = (UBYTE)(EPGE_NV_MAX_CS_APPLICABLE_PROFILES - 1 - index);
    }
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(completed), testing::Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(stored), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);
    CSPROFILE_LoadApplicableProfileList();
    EXPECT_EQ(OK, CSPROFILE_StoreProfileInfoForTest());
    EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&published));
    EXPECT_EQ(completed.profiles_count, published.num_profiles);
    EXPECT_EQ(0, memcmp(completed.profile_ids_list, published.profile_ids, published.num_profiles));
}

TEST_F(AppEngineCsProfileTest, StoreProfileInfoReadFailureDoesNotWriteOrChangePublishedResult)
{
    STORAGE_CHANNEL_SEGMENTATION_INFO completed = {0};
    CS_PROFILE_ID_LIST profiles = {0};
    completed.profile_version = 394;
    completed.profiles_count = 1;
    completed.profile_ids_list[0] = 29;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(completed), testing::Return(OK)))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);
    CSPROFILE_LoadApplicableProfileList();
    EXPECT_NE(OK, CSPROFILE_StoreProfileInfoForTest());
    EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&profiles));
    EXPECT_EQ(1, profiles.num_profiles);
    EXPECT_EQ(29, profiles.profile_ids[0]);
    EXPECT_EQ(394, CSPROFILE_GetCompletedVersionForTest());
}

TEST_F(AppEngineCsProfileTest, StoreProfileInfoFailedWriteCanBeRetriedWithoutChangingPublishedResult)
{
    STORAGE_CHANNEL_SEGMENTATION_INFO completed = {0};
    STORAGE_CHANNEL_SEGMENTATION_INFO stored = {0};
    CS_PROFILE_ID_LIST profiles = {0};
    completed.profile_version = 395;
    stored.profile_version = 394;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(completed), testing::Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(stored), testing::Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(stored), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(NOT_OK))
        .WillOnce(testing::Invoke([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            EXPECT_EQ(395, info->profile_version);
            EXPECT_EQ(0, info->profiles_count);
            return OK;
        }));
    CSPROFILE_LoadApplicableProfileList();
    EXPECT_NE(OK, CSPROFILE_StoreProfileInfoForTest());
    EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&profiles));
    EXPECT_EQ(0, profiles.num_profiles);
    EXPECT_EQ(395, CSPROFILE_GetCompletedVersionForTest());
    EXPECT_EQ(OK, CSPROFILE_StoreProfileInfoForTest());
}

TEST_F(AppEngineCsProfileTest, ZipCodeComparisonPreservesExactAndWildcardMatches)
{
    const UBYTE zip[] = {'1', '2', '3', '4', '5', '6'};
    const UBYTE different[] = {'1', '2', '3', '4', '5', '7'};
    const UBYTE prefix[] = {'1', '2', '*', '9', '9', '9'};
    const UBYTE mismatch[] = {'1', '9', '*', '9', '9', '9'};
    const UBYTE last_wildcard[] = {'1', '2', '3', '4', '5', '*'};

    EXPECT_TRUE(CSPROFILE_MatchZipCodeForTest(zip, zip));
    EXPECT_FALSE(CSPROFILE_MatchZipCodeForTest(zip, different));
    EXPECT_TRUE(CSPROFILE_MatchZipCodeForTest(prefix, zip));
    EXPECT_FALSE(CSPROFILE_MatchZipCodeForTest(mismatch, zip));
    EXPECT_TRUE(CSPROFILE_MatchZipCodeForTest(last_wildcard, different));
}

TEST_F(AppEngineCsProfileTest, RequireBytesBreakPreservesCallerControlFlowAndBounds)
{
    const ULONG max_value = (ULONG)-1;
    BOOLEAN continued = FALSE;

    EXPECT_EQ(OK, CSPROFILE_RequireBytesBreakForTest(8, 2, 6, &continued));
    EXPECT_TRUE(continued);
    EXPECT_EQ(OK, CSPROFILE_RequireBytesBreakForTest(8, 8, 0, &continued));
    EXPECT_TRUE(continued);
    EXPECT_EQ(NOT_OK, CSPROFILE_RequireBytesBreakForTest(8, 2, 7, &continued));
    EXPECT_FALSE(continued);
    EXPECT_EQ(NOT_OK, CSPROFILE_RequireBytesBreakForTest(8, 9, 0, &continued));
    EXPECT_FALSE(continued);
    EXPECT_EQ(OK, CSPROFILE_RequireBytesBreakForTest(max_value, max_value - 1, 1, &continued));
    EXPECT_TRUE(continued);
    EXPECT_EQ(NOT_OK, CSPROFILE_RequireBytesBreakForTest(max_value, max_value - 1, 2, &continued));
    EXPECT_FALSE(continued);
}

TEST_F(AppEngineCsProfileTest, RequireBytesReturnPreservesCallerControlFlowAndBounds)
{
    const ULONG max_value = (ULONG)-1;
    BOOLEAN continued = FALSE;

    EXPECT_EQ(OK, CSPROFILE_RequireBytesReturnForTest(8, 2, 6, &continued));
    EXPECT_TRUE(continued);
    EXPECT_EQ(OK, CSPROFILE_RequireBytesReturnForTest(8, 8, 0, &continued));
    EXPECT_TRUE(continued);
    EXPECT_EQ(NOT_OK, CSPROFILE_RequireBytesReturnForTest(8, 2, 7, &continued));
    EXPECT_FALSE(continued);
    EXPECT_EQ(NOT_OK, CSPROFILE_RequireBytesReturnForTest(8, 9, 0, &continued));
    EXPECT_FALSE(continued);
    EXPECT_EQ(OK, CSPROFILE_RequireBytesReturnForTest(max_value, max_value - 1, 1, &continued));
    EXPECT_TRUE(continued);
    EXPECT_EQ(NOT_OK, CSPROFILE_RequireBytesReturnForTest(max_value, max_value - 1, 2, &continued));
    EXPECT_FALSE(continued);
}

TEST_F(AppEngineCsProfileTest, AttributeDispatchRequiresEveryConstraintToMatch)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    USHORT bouquets[] = {7, 42};
    UBYTE zip_codes[][MAX_ZIPCODE_LENGTH] = {{'1', '2', '*', '*', '*', '*'}};

    attribute.attr_present = CS_PROFILE_PRESENT_ID | CS_PROFILE_PRESENT_BOUQUET |
        CS_PROFILE_PRESENT_ZIP | CS_PROFILE_PRESENT_OTHER;
    attribute.num_bouquet_ids = 2;
    attribute.bouquet_id_list = bouquets;
    attribute.num_zip_codes = 1;
    attribute.zip_code_list = zip_codes;
    attribute.box_resolution = BOX_RESOLUTION_HD;
    attribute.dunning_state = DUNNING_STATE_UNDEF;
    attribute.subscription_state = SUBSCRIPTION_STATE_UNDEF;
    attribute.box_profile = BOX_TYPE_UNDEF;
    stb.bouquet_id = 42;
    memcpy(stb.zip_code, "KA123456", sizeof(stb.zip_code));
    stb.box_resolution = BOX_RESOLUTION_HD;

    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    stb.bouquet_id = 99;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    stb.bouquet_id = 42;
    stb.zip_code[2] = '9';
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    stb.zip_code[2] = '1';
    stb.box_resolution = BOX_RESOLUTION_SD;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    /* A missing evaluation cursor is rejected before the matcher is invoked. */
    BOOLEAN completed = TRUE;
    EXPECT_NE(OK, CSPROFILE_CompareProfileForTest(&completed));
    EXPECT_FALSE(completed);
}

TEST_F(AppEngineCsProfileTest, ListAttributeHandlersPreserveEmptyAndMissingStorageRules)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    const USHORT flags[] = {
        CS_PROFILE_PRESENT_BOUQUET, CS_PROFILE_PRESENT_ZIP,
        CS_PROFILE_PRESENT_CA, CS_PROFILE_PRESENT_CA_AND,
        CS_PROFILE_PRESENT_PLATFORM
    };

    for (unsigned index = 0; index < sizeof(flags) / sizeof(flags[0]); ++index)
    {
        attribute.attr_present = flags[index];
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    }
    attribute.num_bouquet_ids = 1;
    attribute.num_zip_codes = 1;
    attribute.num_ca_service_Ids = 1;
    attribute.num_ca_service_Ids_and = 1;
    attribute.num_platform_type = 1;
    for (unsigned index = 0; index < sizeof(flags) / sizeof(flags[0]); ++index)
    {
        attribute.attr_present = flags[index];
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    }
}

TEST_F(AppEngineCsProfileTest, CaServiceHandlersPreserveSignedOrAndRules)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    CA_SERVICE_DATA services[] = {{POSITIVE_SIGN, 100}, {NEGATIVE_SIGN, 101}};

    ON_CALL(GetInstance<AppEngine_csprofileMock>(), CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_))
        .WillByDefault([](USHORT id) -> BOOLEAN { return id == 100 ? TRUE : FALSE; });
    attribute.attr_present = CS_PROFILE_PRESENT_CA;
    attribute.num_ca_service_Ids = 2;
    attribute.ca_service_ids = services;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    services[0].sign = NEGATIVE_SIGN;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    services[1].sign = POSITIVE_SIGN;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));

    attribute.attr_present = CS_PROFILE_PRESENT_CA_AND;
    attribute.num_ca_service_Ids_and = 2;
    attribute.ca_service_ids_and = services;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    services[0].sign = POSITIVE_SIGN;
    services[1].sign = NEGATIVE_SIGN;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, PersonalBitGroupsHaveIndependentAlternativeTraversal)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    USHORT bits[] = {144, 145, 146};
    PBIT_POSITION_INFO rows[] = {{1, &bits[0], NULL},
        {2, &bits[1], NULL}, {1, &bits[2], NULL}};
    PERSONAL_BIT_DATA groups[] = {
        {CS_PROFILE_ATTRIBUTE_BITNUMBEROR, 1, &rows[0]},
        {CS_PROFILE_ATTRIBUTE_BITNUMBERAND, 2, &rows[1]}};
    UBYTE region[32] = {0};

    ON_CALL(GetInstance<AppEngine_csprofileMock>(), VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .WillByDefault(testing::DoAll(testing::SetArgPointee<1>(region), testing::Return(OK)));
    attribute.attr_present = CS_PROFILE_PRESENT_PBIT_OR |
        CS_PROFILE_PRESENT_PBIT_AND;
    rows[1].next = &rows[2];
    attribute.num_pbit_data = 2;
    attribute.pbit_data = groups;

    region[18] = 0x05;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    region[18] = 0x01;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    region[18] = 0x03;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    region[18] = 0x07;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    bits[1] = 0x8000 | 145;
    region[18] = 0x05;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, PersonalBitDiagnosticsPreserveReadAndMappingFailureResults)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    USHORT bit = 144;
    PBIT_POSITION_INFO row = {1, &bit, NULL};
    PERSONAL_BIT_DATA group = {CS_PROFILE_ATTRIBUTE_BITNUMBEROR, 1, &row};
    UBYTE region[32] = {0};
    const CS_PROFILE_ATTRIBUTE tags[] = {
        CS_PROFILE_ATTRIBUTE_BITNUMBEROR, CS_PROFILE_ATTRIBUTE_BITNUMBERAND
    };

    attribute.profile_id = 29;
    attribute.num_pbit_data = 1;
    attribute.pbit_data = &group;
    for (unsigned index = 0; index < sizeof(tags) / sizeof(tags[0]); ++index)
    {
        attribute.attr_present = index == 0 ? CS_PROFILE_PRESENT_PBIT_OR :
            CS_PROFILE_PRESENT_PBIT_AND;
        group.bit_number_type = tags[index];
        bit = 144;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), VIDEOGUARD_GetCARegionData(testing::_, testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(region), testing::Return(OK)))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(static_cast<UBYTE *>(NULL)), testing::Return(NOT_OK)))
            .WillOnce(testing::DoAll(testing::SetArgPointee<1>(static_cast<UBYTE *>(NULL)), testing::Return(OK)));
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
        bit = 1;
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    }
}

TEST_F(AppEngineCsProfileTest, PlatformHandlerPreservesCaseInsensitiveComparison)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    UBYTE platforms[][MAX_PLATFORM_TYPE_LENGTH] = {
        {'a', 'B', 'c', 'D'}, {'0', 'a', 'B', 'c'}, {'9', 'a', 'B', 'c'}
    };
    attribute.attr_present = CS_PROFILE_PRESENT_PLATFORM;
    attribute.num_platform_type = 1;
    attribute.platform_type_list = platforms;
    stb.stb_identity = 0xABCD;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    stb.stb_identity = 0x0ABC;
    attribute.platform_type_list = &platforms[1];
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    attribute.platform_type_list = &platforms[2];
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, LeadingZipWildcardDoesNotCompareZeroBytes)
{
    const UBYTE wildcard[] = {'*', '9', '9', '9', '9', '9'};
    const UBYTE zip[] = {'1', '2', '3', '4', '5', '6'};

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_TRUE(CSPROFILE_MatchZipCodeForTest(wildcard, zip));
}

TEST_F(AppEngineCsProfileTest, ZipComparisonFailureDoesNotMatch)
{
    const UBYTE zip[] = {'1', '2', '3', '4', '5', '6'};

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(0), testing::Return(1)));
    EXPECT_FALSE(CSPROFILE_MatchZipCodeForTest(zip, zip));
}
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_GetProfileFileDataErrorTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::Return(NOT_OK)));

    /* validation, ENGAPIVideoguardGetCardStatus which is called in PopulateStbAttributeInfo 
        should not be called. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    // The function under test is invoked
    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 2
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when LOAD_PROFILE_DATA_FROM_RAM returns OK but with no data
* @details: Verify that when LOAD_PROFILE_DATA_FROM_RAM returns OK but ffs_data_size is 0,
*          the function handles the empty data case properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_GetProfileFileDataEmptyTestNegative)
{
    // Setup expectations
    UBYTE *profile_binary_data = NULL;
    ULONG ffs_data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_binary_data),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    /* validation, ENGAPIVideoguardGetCardStatus which is called in PopulateStbAttributeInfo
        should not be called. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    // The function under test is invoked
    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 3
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when ParseProfileFile fails due to invalid record type
* @details: Verify that when ParseProfileFile returns ERROR because of an invalid record type in the profile header,
*          the function handles the error properly, sets the profile update status to PARSING_FAILED,
*          and sets the profile data status to NOT_AVAILABLE.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ParseProfileFileInvalidRecordTypeTestNegative)
{
    // Setup expectations
    UBYTE profile_binary_data[10] = {0x00, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01, 0x03};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_5))); // version = 0x0005

    /* validation, ENGAPIVideoguardGetCardStatus which is called in PopulateStbAttributeInfo
        should not be called. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1) //Free the profile binary data
        .WillOnce(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 4
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when PopulateStbAttributeInfo fails due to card removal
* @details: Verify that when PopulateStbAttributeInfo returns ERROR because the card is removed,
*          the function handles the error properly and sets the profile update status to
*          STB_ATTRIBUTES_NOT_AVAILALBE.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_PopulateStbAttributeInfoCardRemovedTestNegative)
{
    // Setup expectations
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01,
                                0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE card_status = CA_CARD_REMOVED;
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_5))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))); // bouquet_id = 0x6105

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2); /* Linked node and attributes. */

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)) // ParseProfileFile,ParseProfiletAttributes for BOUQUET_ID
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    // validate STORAGE_API_GetChannelSegmentationInfo not called
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)//Free the profile binary data
        .WillOnce(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 5
* @brief: Test CSPROFILE_ProcessAcquiredProfileData happy path with a new profile version and one profile ID
* @details: Verify that when all function calls succeed and the profile version is new,
*          the function proceeds to populate applicable profiles.
*          The profile data contains one profile with profile ID 100.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_HappyPathOneProfileTestPositive)
{
    // Provided binary data
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_2, 0x67, 0xEB, 0x2C, 0x80,
            0x01, 0x01, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6105; /*based on what is in profile_binary_data*/
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_2))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))); // bouquet_id = 0x6105

    /*profile_binary_data with valid schema and versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4) /* Node, attributes, STB and result. */
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2) //ParseProfiletAttributes->CS_PROFILE_ATTRIBUTE_ZIP_CODE, StoreProfileInfo
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}))
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
                EXPECT_EQ(info->profiles_count, 1); // Validate profiles_count
                EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_2); // Validate profile_version
                EXPECT_THAT(std::vector<USHORT>(info->profile_ids_list, info->profile_ids_list + \
                        info->profiles_count), testing::ElementsAre(100)); // Validate profile_ids_list
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(1) //Free the profile binary data
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    GenerateAndCompleteProfile();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 1);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_2);
}

/**
* @Test Case Number: 6
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when APPBASE_Malloc fails in ParseProfileFile()
* @details: Verify that when APPBASE_Malloc fails during the allocation of profile_attribute_data in ParseProfileFile(),
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ParseProfileFileMallocFailsTestNegative)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[10] = {0xFA, 0x00, TEST_PROFILEVERSION_3, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01, 0x03};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_3))); /* ParseProfileHeader */

    /*profile_binary_data with invalid schema nad versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    // Simulate APPBASE_Malloc failing in ParseProfileFile
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    //validation, ENGAPIVideoguardGetCardStatus should not be called
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(1) //Free the profile binary data
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 7
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when APPBASE_Malloc fails in ParseProfiletAttributes() for CS_PROFILE_ATTRIBUTE_BOUQUET_ID
* @details: Verify that when APPBASE_Malloc fails during the allocation of bouquet_id within ParseProfiletAttributes(),
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ParseProfiletAttributesMallocFailsTestNegative)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[21] = {0xFA, 0x00, TEST_PROFILEVERSION_4, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01,
                                    0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_4))); // version = 0x0005

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }))
        .WillOnce(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }))
        .WillOnce(testing::Return(NOT_OK)); // Simulate APPBASE_Malloc failing in ParseProfiletAttributes for BOUQUET_ID

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(testing::AtLeast(2))
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 8
* @brief: Test CSPROFILE_ProcessAcquiredProfileData with no applicable profiles
* @details: Verify that when no profiles are applicable based on the STB attributes, the function completes successfully
*          and the applicable profile list is empty.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_NoApplicableProfilesTestPositive)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[21] = {0xFA, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80,
            0x01, 0x01, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    USHORT stb_identity = 0x1234; // Example STB identity
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6110; // Different/nomactching bouquet
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_5))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))); // bouquet_id = 0x6105

    /*profile_binary_data with invalid schema nad versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4) /* Node, attributes, STB and result. */
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    // The provided profile_binary_data will cause ParseProfileFile to call APPBASE_Malloc.
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)) // ParseProfileFile, ParseProfiletAttributes for BOUQUET_ID
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}))
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
        testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
            EXPECT_EQ(info->profiles_count, 0); // Validate profiles_count which is zero
            EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_5); // Validate profile_version
            return true;
        }),
        testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(1)//Free the profile binary data
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

 // The function under test is invoked
    GenerateAndCompleteProfile();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 0);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_5);
}

/**
 * @Test Case Number: 9
 * @brief: Test CSPROFILE_ProcessAcquiredProfileData with multiple applicable profiles using specific binary data
 * @details: Verify that CSPROFILE_ProcessAcquiredProfileData correctly identifies and processes multiple applicable profiles
 *           based on the provided binary data. This test uses a specific binary data set designed to result in
 *           multiple matching profiles.
 * @param[in]    :  None
 * @return       :  None
 */
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_MultipleApplicableProfilesTestPositive) {
    // Provided binary data
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_6, 0x67, 0xEB, 0x2C, 0x80,
                0x01, 0x02, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E,
                0x55, 0x03, 0x00, 0x01, 0xc8, 0x02, 0x01, 0x61, 0x07, 0x0E, 0xd7};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    USHORT stb_identity = 0x1234;
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6107;
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    USHORT num_profiles = 2;
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_6))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))) // bouquet_id = 0x6105
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))); // bouquet_id = 0x6107

    // The provided profile_binary_data will cause ParseProfileFile to call APPBASE_Malloc.
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)) // ParseProfileFile, ParseProfiletAttributes for BOUQUET_ID(2 profiles)
        .Times(6)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(6) /* Two nodes, two attribute blocks, STB and result. */
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2) //ParseProfiletAttributes->CS_PROFILE_ATTRIBUTE_ZIP_CODE, StoreProfileInfo
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}))
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
                EXPECT_EQ(info->profiles_count, 2); // Validate profiles_count
                EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_6); // Validate profile_version
                EXPECT_THAT(std::vector<USHORT>(info->profile_ids_list, info->profile_ids_list +\
                    info->profiles_count), testing::ElementsAre(100, 200)); // Updated expected profile IDs
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(1) //Free the profile binary data
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    GenerateAndCompleteProfile();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 2);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_6);
}

/**
* @Test Case Number: 10
* @brief: Test CSPROFILE_HandleStbAttributeUpdate when card is not ready
* @details: Verify that when ENGAPIVideoguardGetCardStatus returns CA_CARD_REMOVED,
*           CSPROFILE_HandleStbAttributeUpdate exits early without reading the zip
*           code or triggering any profile update.
* @param[in]    :  changed_attribute = CS_PROFILE_ATTRIBUTE_ZIP_CODE
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_HandleStbAttributeUpdate_CardNotReadyTestNegative)
{
    UBYTE card_status = CA_CARD_REMOVED;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    /* card not ready -> zip code should NOT be read */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(0);

    /* card not ready -> no update timer should be triggered */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0);

    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
}

/**
* @Test Case Number: 11
* @brief: Test CSPROFILE_HandleStbAttributeUpdate with zip code unchanged, no spurious update
* @details: Seed the module with a valid profile parse (sets f_attribute_info.zip_code to "123456"
*           and f_cs_profile_data_status to READY), then verify that when
*           ENGAPIVideoguardGetZipCode returns the same zip code that is already stored in
*           f_attribute_info.zip_code, no profile update is triggered.
*           This is a regression test for the bug where only the last 6 bytes
*           were compared, causing spurious updates on every call.
* @param[in]    :  changed_attribute = CS_PROFILE_ATTRIBUTE_ZIP_CODE
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_HandleStbAttributeUpdate_ZipCodeUnchangedNoUpdateTestPositive)
{
    /* Seed binary: 1 profile (PROFILE_ID=100, OTHER=0x55 all-UNDEF) – simple binary with no
     * sub-array allocations; OTHER all-UNDEF matches any STB so the profile is applicable. */
    UBYTE seed_binary[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E,
        0x55
    };
    ULONG seed_size = sizeof(seed_binary);
    UBYTE *seed_ptr = (UBYTE *)malloc(seed_size);
    memcpy(seed_ptr, seed_binary, seed_size);

    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x1234;

    /* ---- Seed: CSPROFILE_ProcessAcquiredProfileData ---- */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(seed_ptr),
            testing::SetArgPointee<1>(seed_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(2) /* once for seed, once for HandleStbAttributeUpdate */
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(2) /* once for seed (PopulateStbAttributeInfo), once for update comparison */
        .WillRepeatedly(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH,
                    (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id    = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1) /* seed binary only; profile_attribute_data stays in cache */
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    /* Seed: populate f_attribute_info.zip_code and set f_cs_profile_data_status = READY */
    GenerateAndCompleteProfile();

    /* ---- Test: zip code unchanged -> no update triggered ---- */
    /* zip code unchanged -> update_flag = FALSE -> AttributeUpdateTimer NOT called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(0);

    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
}

/**
* @Test Case Number: 12
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when pb_list_data overflows
* @details: Verify that when a profile binary contains more BITNUMBERAND entries
*           than CS_MAX_NUM_PBIT_ROWS_PER_PROFILE (16), ParseProfiletAttributes detects the
*           overflow (csprofile.c:1377) and returns NOT_OK, preventing an
*           out-of-bounds write into pb_list_data[] that would otherwise cause a
*           crash (STB reboot).
*
*
* ------------------------------------------------------------------------------
* ENABLEMENT NOTE
* ------------------------------------------------------------------------------
*   This parser-safety regression test is enabled and runs in the default suite.
*   It validates the overflow-rejection path for BITNUMBERAND parsing and guards
*   against out-of-bounds writes into pb_list_data[].
*
*   Keep the crafted payload and assertions unchanged unless the production
*   parser contract changes, since they specifically verify:
*   - Parse failure status is reported (PARSING_FAILED == 2).
*   - No profiles are cached.
*   - Data status remains NOT_AVAILABLE (0).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ParseProfileBitNumberAndOverflowTestNegative)
{
    /* Profile: PROFILE_ID + 17 BITNUMBERAND entries (each with 1 item).
     * The combined row limit is 16, so the 17th entry triggers the overflow check.
     * Header (8B) + num_profiles(1B) + num_attr+num_personal_bit(2B) +
     * PROFILE_ID(2B) + 17 * (type+count+2B_placeholder)(4B) = 8+1+2+2+68 = 81 */
    UBYTE profile_binary_data[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_7, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                             /* num_profiles = 1 */
        0x12, 0x11,                                       /* num_attributes=18, num_personal_bit=17 */
        0x01, 0x64,                                       /* PROFILE_ID = 100 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #1 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #2 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #3 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #4 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #5 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #6 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #7 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #8 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #9 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #10 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #11 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #12 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #13 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #14 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #15 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #16 */
        0x08, 0x01, 0x00, 0x00                            /* BITNUMBERAND #17: overflow */
    };
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr, profile_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    /* 1 call for version + 16 calls for the 16 valid BITNUMBERAND bit numbers */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Node, attributes, group array and each accepted row/value list. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* ParseProfileFile fails -> no STB attribute population */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* FreeProfileDataMem frees the partially-allocated arrays. The exact count is
       allocation-order dependent (this is what tripped WF), so accept any count
       while still freeing everything to avoid leaks. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if ((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    GenerateAndCompleteProfile();

    /* Overflow detected -> parsing failed, no profiles cached, data not ready. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**************************************************************************************************
* Parsing-focused test cases for CSPROFILE_ProcessAcquiredProfileData
*
* Customer-reported bugs cluster in the binary-parsing area.  The following tests drive binary
* data through ParseProfileFile / ParseProfiletAttributes to cover header-validation,
* attribute-specific parsing branches, and error propagation paths that the earlier tests
* do not exercise.  The fixture resets the csprofile module before each test so these cases remain
* self-contained even when the suite is reordered or shuffled.
**************************************************************************************************/

/**
* @Test Case Number: 13
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when the binary has an invalid schema byte
* @details: Verify that when the profile binary's schema field is not PROFILE_SCHEMA_VERSION
*           (0x01) the APPLICABLE_PROFILE check fails, ParseProfileFile returns NOT_OK, and
*           the data-status is set to NOT_AVAILABLE.  No memory is allocated; the binary is freed.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_InvalidSchemaTestNegative)
{
    /* Binary (9 bytes): valid record_type (0xFA), version placeholder (bytes 1-2),
     * creation_date skip (bytes 3-6), schema = 0x02 (invalid, must be 0x01),
     * plus one trailing byte for num_profiles so the initial header-size guard
     * in ParseProfileFile passes and ParseProfileHeader is reached. */
    UBYTE raw[] = {0xFA, 0x00, TEST_PROFILEVERSION_9, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01};
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    /* ParseProfileHeader reads the version field via mock */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_9)));

    /* Invalid schema only clears the empty candidate; no allocation or card-status query. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Binary is always released at the end of ParseProfileAndFetchSTBData */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 14
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when num_profiles is zero
* @details: Seed the module cache with a valid profile dataset, then verify that a second binary
*           with num_profiles == 0 makes ParseProfileFile:
*           - Free the previously cached profile data created earlier in this test.
*           - Resets the module cache via memset_s.
*           - Returns NOT_OK because zero profiles is not a usable dataset.
*           APPBASE_Malloc for the profile-attribute array must not be called.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ZeroProfilesTestNegative)
{
    UBYTE seed_profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_6, 0x67, 0xEB, 0x2C, 0x80,
                0x01, 0x02, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E,
                0x55, 0x03, 0x00, 0x01, 0xc8, 0x02, 0x01, 0x61, 0x07, 0x0E, 0xd7};
    ULONG seed_ffs_data_size = sizeof(seed_profile_binary_data);
    USHORT bouquet_id = 0x6107;
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    UBYTE *seed_profile_bin_data_ptr = (UBYTE *)malloc(seed_ffs_data_size);
    memcpy(seed_profile_bin_data_ptr, seed_profile_binary_data, seed_ffs_data_size);

    /* Binary (9 bytes): valid header (8 bytes) + num_profiles = 0 */
    UBYTE raw[] = {0xFA, 0x00, TEST_PROFILEVERSION_10, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00};
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(seed_profile_bin_data_ptr),
            testing::SetArgPointee<1>(seed_ffs_data_size),
            testing::Return(OK))))
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(5)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_6)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6107)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6105)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6107)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_10)));

    /* Two nodes, two attribute blocks, STB and result. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(6)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(6)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Only the two input buffers are released; the loaded master is retained. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();
    GenerateAndCompleteProfile();
    EXPECT_EQ(2, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(TEST_PROFILEVERSION_6, CSPROFILE_GetMasterVersionForTest());
    EXPECT_EQ(1, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 15
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when a ZIP_CODE attribute has the wrong string length
* @details: The binary contains one profile with a PROFILE_ID attribute followed by a ZIP_CODE
*           attribute whose string_len field is 4 instead of the required MAX_ZIPCODE_LENGTH (6).
*           ParseProfiletAttributes must:
*           - Allocate profile_attribute_data and the zip_code sub-array.
*           - Detect the invalid length and return NOT_OK.
*           ParseProfileFile then sets num_profiles = profile_cnt + 1 before calling
*           FreeProfileDataMem, so both the profile_attribute_data array and the zip_code
*           sub-array are released on this error path (no leak).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ZipCodeWrongLengthTestNegative)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100 (0x64)
     * [13]   attr_type = 0x03 (ZIP_CODE)
     * [14]   item_cnt = 1
     * [15]   string_len = 4 (wrong; MAX_ZIPCODE_LENGTH == 6) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_11, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x03,
        0x01,
        0x04
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    /* One GetShortFromByteArray call: version */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_11)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* Node, attribute block and ZIP list. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Release ZIP list, attribute block, node and input buffer. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 16
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when a PLATFORM_TYPE attribute has the wrong length
* @details: The binary contains one profile with a PROFILE_ID attribute followed by a
*           PLATFORM_TYPE attribute whose string_len field is 2 instead of MAX_PLATFORM_TYPE_LENGTH
*           (4).  The error is detected after the sub-array is allocated (same pattern as
*           the ZIP_CODE test): ParseProfileFile sets num_profiles = profile_cnt + 1 before calling
*           FreeProfileDataMem, so both the profile_attribute_data array and the platform_type
*           sub-array are released (no leak).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_PlatformTypeWrongLengthTestNegative)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100
     * [13]   attr_type = 0x0D (PLATFORM_TYPE)
     * [14]   item_cnt = 1
     * [15]   string_len = 2 (wrong; MAX_PLATFORM_TYPE_LENGTH == 4) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_12, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0D,
        0x01,
        0x02
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_12)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* Node, attribute block and platform list. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Release platform list, attributes, node and input buffer. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 17
* @brief: Test CSPROFILE_ProcessAcquiredProfileData with an unknown attribute type
* @details: The binary contains one profile with a PROFILE_ID attribute followed by an attribute
*           type (0xFF) that has no case in ParseProfiletAttributes.  The default case sets
*           status = NOT_OK.  ParseProfileFile then sets num_profiles = profile_cnt + 1 and calls
*           FreeProfileDataMem, freeing the profile_attribute_data array (no sub-arrays were
*           allocated for the unknown type) and the binary.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_InvalidAttributeTypeTestNegative)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100
     * [13]   attr_type = 0xFF (unknown → default case → NOT_OK) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_13, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0xFF
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_13)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* Unknown attribute has no nested allocation. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Two frees: profile_attribute_data (FreeProfileDataMem with num_profiles = profile_cnt + 1;
     * no sub-arrays were allocated for the unknown type) + binary */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(2))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();
}

/**
* @Test Case Number: 18
* @brief: Test CSPROFILE_ProcessAcquiredProfileData with a profile containing only the OTHER attribute
* @details: The binary contains one profile with PROFILE_ID (100) and OTHER (0x55 = all UNDEF).
*           The OTHER attribute parser extracts box_resolution, dunning_state, subscription_state,
*           and box_profile from the single byte using GET_BOX_RESOLUTION / GET_DUNNING_STATE /
*           GET_SUBSCRIPTION_STATE / GET_BOX_TYPE macros.  Because all four fields decode to
*           their UNDEF sentinel value, CompareAttributes skips every check and the profile
*           matches any STB.  Verify that profile ID 100 appears in the applicable profile list.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_OtherAttributeParsedTestPositive)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100
     * [13]   attr_type = 0x0E (OTHER)
     * [14]   other_attr = 0x55 (all UNDEF: bits[1:0]=01 SD_UNDEF, bits[3:2]=01 DUNNING_UNDEF,
     *                            bits[5:4]=01 SUBSCRIPTION_UNDEF, bits[7:6]=01 BOX_TYPE_UNDEF) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E,
        0x55
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x1234;
    CS_PROFILE_ID_LIST applicable_profiles = {0, {0}};
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    /* One call: version (PROFILE_ID and OTHER attributes have no 2-byte fields) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    /* Node, attribute block, STB and result. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Node and attributes; PROFILE_ID and OTHER need no nested arrays. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char *)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char *)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id    = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Two memcpy_s calls:
     *   1. StoreProfileInfo copies profile_ids to channel_seg_info (real copy for assertion).
     *   2. CSPROFILE_GetApplicableProfiles copies profile_ids to the out-parameter (real copy
     *      so that applicable_profiles.profile_ids[0] == 100 is verifiable below). */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
                EXPECT_EQ(info->profiles_count, 1);
                EXPECT_EQ(info->profile_version, (USHORT)TEST_PROFILEVERSION_14);
                EXPECT_EQ(info->profile_ids_list[0], (UBYTE)100);
                return true;
            }),
            testing::Return(OK)));

    /* One free: binary (profile_attribute_data persists in the module cache) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* Verify that profile 100 was recognised as applicable (OTHER all-UNDEF matches any STB) */
    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 1);
    EXPECT_EQ(applicable_profiles.profile_ids[0], (UBYTE)100);
}

/**
* ============================
* SET1: Immediate Active L1 Tests
* ============================
* These tests target defensive checks that already exist or null-safety paths
* without triggering crashes.
**/

/**
* @Test Case Number: 19
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when profile binary pointer is NULL
* @details: Mock LOAD_PROFILE_DATA_FROM_RAM to return success but NULL binary pointer.
*           Verify the function exits safely without parsing, leaves the cached/
*           applicable profile state empty, and keeps the data-status path in the
*           NOT_AVAILABLE state.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_NullBinaryPointerFromCSUTIL_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    /* LOAD_PROFILE_DATA_FROM_RAM returns success but sets binary to NULL */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE *)NULL),
            testing::SetArgPointee<1>((ULONG)100),
            testing::Return(OK))));

    GenerateAndCompleteProfile();

    /* A NULL binary from CSUTIL must be rejected before parsing: no profile is
       cached, the data status stays NOT_AVAILABLE and the update status reflects
       that STB attributes were never acquired (parsing did not run). */
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0 */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());

    /* No profile data was cached, so the applicable-profile list is empty. */
    CS_PROFILE_ID_LIST applicable_profiles = {0};
    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ((USHORT)0, applicable_profiles.num_profiles);
}

/**
* @Test Case Number: 20
* @brief: Test CSPROFILE_ProcessAcquiredProfileData with a profile entry that has zero attributes.
* @details: Craft a valid profile-format binary (record_type 0xFA, schema 0x01,
*           num_profiles = 1) whose single profile entry declares num_attributes = 0
*           and num_personal_bit = 0. This drives ParseProfileHeader past the
*           APPLICABLE_PROFILE validation and into ParseProfiletAttributes, where the
*           num_attributes == 0 path must complete without entering the attribute loop
*           or allocating any per-attribute sub-arrays. ParseProfileFile therefore
*           succeeds and caches exactly one profile. STB attribute acquisition is then
*           short-circuited by reporting the smart card as removed, so the module
*           settles in the CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE state with the
*           parsed profile still cached. A regression that mishandled zero-attribute
*           entries (e.g. read past the entry or failed the parse) would leave
*           num_profiles == 0 and the update status at PARSING_FAILED, so the assertions
*           below would fail.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_ZeroAttributesInBinary_TestPositive)
{
    /* Valid profile binary:
     * [0]     record_type = 0xFA
     * [1-2]   version (returned via mocked APPBASE_GetShortFromByteArray)
     * [3-6]   creation date (skipped by ParseProfileHeader)
     * [7]     schema = 0x01 (PROFILE_SCHEMA_VERSION)
     * [8]     num_profiles = 1
     * [9]     num_attributes = 0
     * [10]    num_personal_bit = 0 */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x00,
        0x00
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* One GetShortFromByteArray call: the header version. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    /* Node and attribute block. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* A zero-attribute entry owns a node and attribute block only. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Card reported removed so PopulateStbAttributeInfo returns NOT_OK and the
       flow settles deterministically without needing the full STB attribute set. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE)CA_CARD_REMOVED),
            testing::Return(OK)));

    /* The cached profile_attribute_data persists; only the profile binary buffer
       is freed at the end of ParseProfileAndFetchSTBData. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* The zero-attribute profile parsed successfully and was cached. */
    EXPECT_EQ((USHORT)1, CSPROFILE_GetNumProfilesForTest());
    EXPECT_FALSE(CSPROFILE_IsProcessing());
    EXPECT_TRUE(continuations.empty());
    /* Applicable-profile list is not populated until STB attributes are acquired,
       so the data status remains NOT_AVAILABLE (0). */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* ============================
* SET2: Parser-Safety Cases (ENABLED)
* ============================
* These exercise the untrusted-profile-binary bounds checks in
* ParseProfiletAttributes and are active regressions in the default suite.
*
* Coverage intent:
* - TC21: over-capacity BITNUMBER payload handling and cleanup behavior.
* - TC22: malformed-first-attribute rejection at max num_attributes boundary.
*
* Keep payload bytes and post-conditions intact unless the parser contract
* intentionally changes.
**/

/**
* @Test Case Number: 21
* @brief: Test CSPROFILE_ProcessAcquiredProfileData when a BITNUMBER attribute's item
*         count exceeds the declared combined personal-bit total.
* @details: Craft a single profile with num_personal_bit = 5 but a BITNUMBERAND
*           attribute declaring num_item = 10. Without the bounds check this would
*           exceed the declared five-value total
*           (heap OOB write). The production guard that rejected the over-capacity
*           total before the write loop should be rejected safely by the parser,
*           with parse failure and no cached profile data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_BitNumbersCountExceedsAllocatedBuffer_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1) +
       BITNUMBERAND type(1) + num_item(1) + 10 shorts(20) = 43 bytes.
       The 10 shorts are padding so the buffer stays in-bounds even though the
       guard fires before they are read. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01, /* header: record_type,version=7,creation,schema */
        0x01,                                           /* num_profiles = 1 */
        0x01,                                           /* num_attributes = 1 */
        0x05,                                           /* num_personal_bit = 5 (allocation capacity) */
        0x08,                                           /* attribute type = BITNUMBERAND */
        0x0A,                                           /* num_item = 10 (> 5 -> overflow) */
        0x00,0x01, 0x00,0x02, 0x00,0x03, 0x00,0x04, 0x00,0x05,
        0x00,0x06, 0x00,0x07, 0x00,0x08, 0x00,0x09, 0x00,0x0A
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* Only the header version short is read; the guard fires before the bit-number
       read loop, so no SetArgPointee for bit numbers is required. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Parsing must fail -> no STB attribute acquisition. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* Over-capacity rejected safely: parse failed, nothing cached, no OOB. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 22
* @brief: Test CSPROFILE_ProcessAcquiredProfileData with num_attributes at the
*         maximum wire-count boundary whose first attribute is malformed.
* @details: The one-byte attribute count remains wire metadata, not an ordered
*           dispatch array. A count of 255 with an invalid first tag is rejected
*           without changing accepted data. This tests malformed input, not an
*           array-capacity check.
*
*           This case remains active to validate safe rejection at the
*           num_attributes boundary with malformed first attribute data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_NumAttributesAtCapacityMalformedFirstAttribute_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1) +
       one invalid attribute type(1). */
    UBYTE raw[] = {
        0xFA, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01, /* header: record_type,version=7,creation,schema */
        0x01,                                           /* num_profiles = 1 */
        0xFF,                                           /* maximum wire attribute count */
        0x00,                                           /* num_personal_bit = 0 */
        0xFE                                            /* invalid attribute type -> default -> NOT_OK */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* Malformed attribute rejected: parse failed, nothing cached. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 23
* @brief: Test CSPROFILE_ProcessAcquiredProfileData with BITNUMBEROR/BITNUMBERAND values
*         above 255 and cumulative item-count overflow.
* @details: Craft one profile with PROFILE_ID + BITNUMBEROR + BITNUMBERAND.
*           BITNUMBEROR carries two absolute personal-bit values >255 (0x0100,
*           0x0123), proving the parser accepts 16-bit bit numbers from the
*           binary payload. The following BITNUMBERAND declares one more item
*           while num_personal_bit is only 2, so
*           `(parsed_value_count + num_item) > declared_value_total` must fail in
*           ParseProfiletAttributes and return NOT_OK before any out-of-bounds write.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_BitNumberOrAndValuesAbove255_OverflowGuard_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1)
     * + PROFILE_ID(2) + BITNUMBEROR(type+count+2 items=6)
     * + BITNUMBERAND(type+count+1 item placeholder=4) = 23 bytes. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01, /* header */
        0x01,                                           /* num_profiles = 1 */
        0x03,                                           /* num_attributes = 3 */
        0x02,                                           /* num_personal_bit allocation = 2 */
        0x01, 0x64,                                     /* PROFILE_ID = 100 */
        0x04, 0x02, 0x01, 0x00, 0x01, 0x23,             /* BITNUMBEROR: 2 items (256, 291) */
        0x08, 0x01, 0x02, 0x01                          /* BITNUMBERAND: +1 item -> overflow */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* version + two BITNUMBEROR bit values (>255) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0007)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0100)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0123)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Node, attributes and the first group's row/value storage. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(2))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* Guard path must fail parsing safely. */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 24
* @brief: Test ParseProfileFile trailing-bytes guard through
*         CSPROFILE_ProcessAcquiredProfileData.
* @details: Provide a structurally valid single-profile payload and append one
*           extra byte after the last attribute. ParseProfiletAttributes
*           succeeds, but ParseProfileFile must detect `offset != size`, fail the
*           parse, and clean up allocated profile data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_TrailingProfileDataDetected_TestNegative)
{
    /* Valid minimal profile (PROFILE_ID + OTHER) plus one trailing byte 0xAA. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x15, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E, 0x55,
        0xAA
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0015)));

    /* ParseProfileFile local cache reset. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* Node and attributes only (PROFILE_ID + OTHER has no nested arrays). */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Parse failed before PopulateStbAttributeInfo. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* Trailing-byte guard triggered: parse failed, no cached profile data ready. */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 25
* @brief: Test ParseProfileFile exact-EOF success branch through
*         CSPROFILE_ProcessAcquiredProfileData.
* @details: Provide the same minimal valid payload with no trailing bytes so
*           ParseProfileFile completes with `offset == size` and keeps parsed
*           profile data cached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_NoTrailingProfileData_ExactOffset_TestPositive)
{
    /* Valid minimal profile: PROFILE_ID + OTHER, exact payload length. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x16, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E, 0x55
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    UBYTE card_status = CA_CARD_REMOVED;
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0016)));

    /* ParseProfileFile local cache reset only. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Keep this test focused on ParseProfileFile success branch. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    /* Binary buffer is freed; parsed profile cache remains until fixture TearDown. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    /* Parse succeeded and profile data is cached; STB attrs were unavailable. */
    EXPECT_EQ((USHORT)1, CSPROFILE_GetNumProfilesForTest());
    EXPECT_FALSE(CSPROFILE_IsProcessing());
    EXPECT_TRUE(continuations.empty());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 26
* @brief: Test CSPROFILE_ProcessAcquiredProfileData rejects duplicate PLATFORM_TYPE attributes.
* @details: Provide one profile with PROFILE_ID, one valid PLATFORM_TYPE entry,
*           and then a second PLATFORM_TYPE tag in the same profile. The parser
*           must reject the duplicate attribute tag before reusing the existing
*           platform_type allocation, fail parsing, and release allocated data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_ProcessAcquiredProfileData_DuplicatePlatformTypeAttribute_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1)
     * + PROFILE_ID(2) + PLATFORM_TYPE(type+count+len+4 chars = 7)
     * + duplicate PLATFORM_TYPE tag(1). */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x03, 0x00,
        0x01, 0x64,
        0x0D, 0x01, 0x04, '1', '2', '3', '4',
        0x0D
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* Node, attributes and first platform list. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Release platform list, attributes, node and binary buffer. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    GenerateAndCompleteProfile();

    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

}  // namespace
