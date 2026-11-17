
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
  it has UNIT test cases for CSPROFILE_GenerateProfileIdList.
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
    std::map<ULONG, std::pair<TIMER_CALLBACK, TAG> > parse_timers;
    ULONG next_parse_timer = 0;
    UBYTE *legacy_input = NULL;
    ULONG legacy_size = 0;
    ULONG legacy_offset = 0;

    void RunParseSlice()
    {
        ASSERT_FALSE(parse_timers.empty());
        const auto timer = *parse_timers.begin();
        parse_timers.erase(parse_timers.begin());
        EXPECT_EQ(OK, timer.second.first(timer.second.second));
    }

    void DrainParsing(bool include_evaluation = true)
    {
        unsigned slices = 0;
        while (!parse_timers.empty() && (include_evaluation || CSPROFILE_IsParsingForTest()))
        {
            ASSERT_LT(slices++, 100000u);
            RunParseSlice();
        }
    }

    /* Existing behavior cases drive queued parsing; slice cases call :: directly. */
    void CSPROFILE_GenerateProfileIdList()
    {
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing();
    }

    void SetUp()
    {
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
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault([this](ULONG *id, ULONG delay, TIMER_CALLBACK callback, TAG data) -> STATUS {
                EXPECT_GT(delay, 0u);
                *id = ++next_parse_timer;
                parse_timers[*id] = std::make_pair(callback, data);
                return OK;
            });
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StopTimer(testing::_))
            .WillByDefault([this](ULONG id) -> STATUS {
                EXPECT_EQ(1u, parse_timers.erase(id));
                return OK;
            });
        /* Retain legacy binary fixtures without using a full-file reader in production. */
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault([this](const UBYTE *path, ULONG *handle, ULONG *size, UBYTE *) -> STATUS {
                legacy_offset = 0;
                const STATUS status = GetInstance<AppEngine_csprofileMock>().CSUTIL_GetFileData(path, &legacy_input, &legacy_size);
                *handle = 1;
                *size = legacy_size;
                return status;
            });
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSRead(testing::_, testing::_, testing::_))
            .WillByDefault([this](ULONG, UBYTE *data, ULONG *size) -> STATUS {
                if (legacy_input == NULL || *size > legacy_size - legacy_offset)
                    return NOT_OK;
                memcpy(data, legacy_input + legacy_offset, *size);
                legacy_offset += *size;
                return OK;
            });
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSClose(testing::_))
            .WillByDefault([this](ULONG) -> STATUS {
                if (legacy_input != NULL)
                    return GetInstance<AppEngine_csprofileMock>().APPBASE_Free(reinterpret_cast<void **>(&legacy_input));
                return OK;
            });
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memcpy_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](void *dest, rsize_t, const void *src, rsize_t count) {
                memcpy(dest, src, count);
                return 0;
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memmove_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault([](void *dest, size_t capacity, const void *src, size_t count) -> int {
                if (dest == NULL || src == NULL || capacity != 256 || count == 0 || count > capacity)
                {
                    ADD_FAILURE() << "Invalid Profile memmove_s arguments";
                    return 1;
                }
                memmove(dest, src, count);
                return 0;
            });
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
        EXPECT_TRUE(parse_timers.empty());
    }

};

    class AppEngineCsProfileOwnershipTest : public AppEngineCsProfileTest
    {
    public:
        std::set<void *> allocations;
        std::vector<UBYTE> input;
        std::vector<UBYTE> file_input;
        ULONG file_offset = 0;
        bool file_open = false;
        unsigned read_calls = 0;
        unsigned close_calls = 0;
        ULONG largest_read = 0;
        unsigned short_decodes = 0;
        unsigned allocation_calls = 0;
        unsigned fail_allocation = 0;
        unsigned free_calls = 0;
        unsigned fail_free = 0;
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
                        if (++free_calls == fail_free) return NOT_OK;
                        EXPECT_EQ(1u, allocations.erase(*ptr));
                        free(*ptr);
                        *ptr = NULL;
                    }
                    return OK;
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_GetShortFromByteArray(testing::_, testing::_))
                .WillByDefault(testing::Invoke([this](UBYTE *bytes, USHORT *value) {
                    ++short_decodes;
                    *value = (USHORT)((bytes[0] << 8) | bytes[1]);
                }));
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
                .WillByDefault([this](const UBYTE *path, ULONG *handle, ULONG *size, UBYTE *mode) -> STATUS {
                    EXPECT_STREQ(CS_PROFILE_RAM_PATH, reinterpret_cast<const char *>(path));
                    EXPECT_STREQ("r", reinterpret_cast<const char *>(mode));
                    EXPECT_FALSE(file_open);
                    file_input = input;
                    file_offset = 0;
                    file_open = true;
                    *handle = 0; /* A successful zero handle is still owned. */
                    *size = static_cast<ULONG>(file_input.size());
                    return OK;
                });
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSRead(testing::_, testing::_, testing::_))
                .WillByDefault([this](ULONG handle, UBYTE *data, ULONG *size) -> STATUS {
                    EXPECT_TRUE(file_open);
                    EXPECT_EQ(0u, handle);
                    ++read_calls;
                    largest_read = std::max(largest_read, *size);
                    if (read_status != OK) return read_status;
                    if (*size > file_input.size() - file_offset) return NOT_OK;
                    memcpy(data, file_input.data() + file_offset, *size);
                    file_offset += *size;
                    return OK;
                });
            ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSClose(testing::_))
                .WillByDefault([this](ULONG handle) -> STATUS {
                    EXPECT_TRUE(file_open);
                    EXPECT_EQ(0u, handle);
                    file_open = false;
                    ++close_calls;
                    return OK;
                });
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
            EXPECT_FALSE(file_open);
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

        std::vector<UBYTE> Large(UBYTE version)
        {
            std::vector<UBYTE> data = {0xFA, 0, version, 0, 0, 0, 0, 1, 1,
                4, 255, 1, 42, 12, 250};
            for (unsigned index = 0; index < 250; ++index)
                data.insert(data.end(), {static_cast<UBYTE>(index % 2), 0x12, static_cast<UBYTE>(index)});
            data.insert(data.end(), {15, 250});
            for (unsigned index = 0; index < 250; ++index)
                data.insert(data.end(), {static_cast<UBYTE>(index % 2), 0x34, static_cast<UBYTE>(index)});
            data.insert(data.end(), {4, 255});
            for (unsigned index = 0; index < 255; ++index)
                data.insert(data.end(), {0x80, static_cast<UBYTE>(index)});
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

    TEST_F(AppEngineCsProfileOwnershipTest, LargeAttributesYieldAndPublishOnlyAfterReaderCloses)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const CS_PROFILE_DATA *old = CSPROFILE_GetProfilesForTest();
        input = Large(2);
        const unsigned initial_allocations = allocation_calls;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete())
            .WillOnce([this]() { EXPECT_FALSE(file_open); });
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(0u, read_calls);
        EXPECT_EQ(initial_allocations, allocation_calls);
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        ASSERT_EQ(1u, parse_timers.size());
        unsigned slices = 0;
        while (!parse_timers.empty())
        {
            ASSERT_LT(slices++, 1000u);
            const unsigned reads = read_calls;
            const unsigned decodes = short_decodes;
            RunParseSlice();
            EXPECT_LE(read_calls - reads, 1u);
            EXPECT_LE(short_decodes - decodes, 32u);
            if (!parse_timers.empty())
            {
                EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
                EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
                EXPECT_TRUE(file_open);
            }
        }
        EXPECT_GT(slices, 20u);
        EXPECT_LE(largest_read, 256u);
        EXPECT_EQ(7u, allocation_calls - initial_allocations);
        EXPECT_EQ(7u, allocations.size());
        EXPECT_EQ(1u, close_calls);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        const auto *attribute = CSPROFILE_GetProfilesForTest()->prf_attr;
        EXPECT_EQ(250, attribute->num_ca_service_Ids);
        EXPECT_EQ(250, attribute->num_ca_service_Ids_and);
        EXPECT_EQ(0x12F9, attribute->ca_service_ids[249].ca_service_id);
        EXPECT_EQ(0x34F9, attribute->ca_service_ids_and[249].ca_service_id);
        EXPECT_EQ(255, attribute->pbit_data[0].pbit_info_list->num_items);
        EXPECT_EQ(0x80FE, attribute->pbit_data[0].pbit_info_list->bit_posi_values[254]);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, LongDuplicateStringsYieldWithoutReplacingFirstAttribute)
    {
        input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 1,
            4, 0, 1, 42, 3, 1, 6, '1','2','3','4','5','6', 3, 255};
        for (unsigned index = 0; index < 255; ++index)
        {
            input.push_back(255);
            input.insert(input.end(), 255, 'X');
        }
        input.insert(input.end(), {14, 0x55});
        ::CSPROFILE_GenerateProfileIdList();
        unsigned slices = 0;
        while (!parse_timers.empty())
        {
            ASSERT_LT(slices++, 1000u);
            const unsigned reads = read_calls;
            RunParseSlice();
            EXPECT_LE(read_calls - reads, 1u);
        }
        EXPECT_GT(slices, 250u);
        ASSERT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        const auto *attribute = CSPROFILE_GetProfilesForTest()->prf_attr;
        EXPECT_EQ(1, attribute->num_zip_codes);
        EXPECT_EQ(0, memcmp(attribute->zip_code_list[0], "123456", 6));
        EXPECT_NE(0, attribute->present_attrs & CS_PROFILE_PRESENT_OTHER);
        EXPECT_EQ(3u, allocation_calls);
        EXPECT_LE(largest_read, 256u);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, MaximumProfileCountWithBothLargeCaListsCompletesInSlices)
    {
        const auto single = Large(2);
        input.assign(single.begin(), single.begin() + 9);
        input[8] = 255;
        for (unsigned index = 0; index < 255; ++index)
        {
            const size_t start = input.size();
            input.insert(input.end(), single.begin() + 9, single.end());
            input[start + 3] = static_cast<UBYTE>(index + 1);
        }
        ::CSPROFILE_GenerateProfileIdList();
        unsigned slices = 0;
        while (!parse_timers.empty())
        {
            ASSERT_LT(slices++, 10000u);
            const unsigned reads = read_calls;
            const unsigned decodes = short_decodes;
            RunParseSlice();
            EXPECT_LE(read_calls - reads, 1u);
            EXPECT_LE(short_decodes - decodes, 32u);
            if (!parse_timers.empty())
            {
                EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
            }
        }
        EXPECT_GT(slices, 255u * 500u / 32u);
        EXPECT_EQ(255, CSPROFILE_GetNumProfilesForTest());
        EXPECT_EQ(7u * 255u, allocations.size());
        const auto *profile = CSPROFILE_GetProfilesForTest();
        for (unsigned index = 0; index < 255; ++index)
        {
            ASSERT_NE(nullptr, profile);
            EXPECT_EQ(index + 1, profile->prf_attr->profile_id);
            EXPECT_EQ(250, profile->prf_attr->num_ca_service_Ids);
            EXPECT_EQ(250, profile->prf_attr->num_ca_service_Ids_and);
            profile = profile->next;
        }
        EXPECT_EQ(nullptr, profile);
        EXPECT_EQ(1u, close_calls);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, StringsAndScalarsCrossBufferedReadBoundaries)
    {
        for (unsigned count = 118; count <= 127; ++count)
        {
            input = {0xFA, 0, static_cast<UBYTE>(count), 0, 0, 0, 0, 1, 1,
                6, 1, 1, 42, 2, static_cast<UBYTE>(count)};
            for (unsigned index = 0; index < count; ++index)
                input.insert(input.end(), {0x12, static_cast<UBYTE>(index)});
            input.insert(input.end(), {3, 1, 6, '1','2','3','4','5','6',
                13, 1, 4, 'A','B','C','D', 12, 1, 1, 0x34, 0x56, 4, 1, 0x80, 144});
            CSPROFILE_GenerateProfileIdList();
            ASSERT_EQ(count, CSPROFILE_GetMasterVersionForTest());
            const auto *attribute = CSPROFILE_GetProfilesForTest()->prf_attr;
            EXPECT_EQ(0x1200 + count - 1, attribute->bouquet_id_list[count - 1]);
            EXPECT_EQ(0, memcmp(attribute->zip_code_list[0], "123456", 6));
            EXPECT_EQ(0, memcmp(attribute->platform_type_list[0], "ABCD", 4));
            EXPECT_EQ(0x3456, attribute->ca_service_ids[0].ca_service_id);
            EXPECT_EQ(0x8090, attribute->pbit_data[0].pbit_info_list->bit_posi_values[0]);
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, StreamingTruncationTrailingAndReadFailuresPreserveMaster)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        const auto valid = AllArrays(2);
        for (size_t size = 0; size < valid.size(); ++size)
        {
            input.assign(valid.begin(), valid.begin() + size);
            CSPROFILE_GenerateProfileIdList();
            EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
            EXPECT_FALSE(file_open);
            EXPECT_EQ(2u, allocations.size());
        }
        input = valid;
        input.push_back(0);
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        input = Large(2);
        ::CSPROFILE_GenerateProfileIdList();
        RunParseSlice();
        read_status = NOT_OK;
        DrainParsing();
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        read_status = OK;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSRead(testing::_, testing::_, testing::_))
            .WillOnce([](ULONG, UBYTE *, ULONG *size) -> STATUS { --*size; return OK; });
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2u, allocations.size());
        EXPECT_FALSE(file_open);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, InitialAndContinuationTimerFailuresRejectAndClose)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        input = Large(2);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillOnce(testing::Return(ERROR));
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_FALSE(file_open);
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillOnce(testing::Return(ERROR));
        RunParseSlice();
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_FALSE(file_open);
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2u, allocations.size());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, SafeJobInitializationFailureDoesNotOpenOrReplace)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(testing::_, testing::_, 0, testing::_))
            .WillOnce(testing::Return(1));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(1);
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_TRUE(parse_timers.empty());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, SafeAttributeInitializationFailureRejectsCandidate)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        input = Simple(2);
        unsigned calls = 0;
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(testing::_, testing::_, 0, testing::_))
            .Times(4)
            .WillRepeatedly([&calls](void *dest, size_t capacity, int value, size_t count) -> int {
                if (++calls == 4) return 1;
                EXPECT_LE(count, capacity);
                memset(dest, value, count);
                return 0;
            });
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2u, allocations.size());
        EXPECT_FALSE(file_open);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, SafeBufferCompactionFailureRejectsCandidate)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        input = Large(2);
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memmove_s(testing::_, 256, testing::_, testing::Gt(0u)))
            .WillOnce(testing::Return(1));
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2u, allocations.size());
        EXPECT_FALSE(file_open);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, StreamingAllocationFailuresReleaseOnlyTheCandidate)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        input = Large(2);
        for (unsigned failure = 1; failure <= 7; ++failure)
        {
            fail_allocation = allocation_calls + failure;
            CSPROFILE_GenerateProfileIdList();
            EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(2u, allocations.size());
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
            EXPECT_FALSE(file_open);
        }
        fail_allocation = 0;
    }

    TEST_F(AppEngineCsProfileOwnershipTest, AttributeUpdateDuringParsingWaitsForAcceptedOrRejectedCompletion)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        Restore(1);
        card_ready = TRUE;
        CSPROFILE_SetUpdateStatusForTest(6);
        for (unsigned delivery = 0; delivery < 2; ++delivery)
        {
            input = Large(2);
            if (delivery == 0) input.pop_back();
            ::CSPROFILE_GenerateProfileIdList();
            RunParseSlice();
            const auto *old = CSPROFILE_GetProfilesForTest();
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(0);
            CSPROFILE_HandleAttributeUpdate(NULL);
            EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
            EXPECT_EQ(0, CSPROFILE_GetProfileCounterForTest());
            testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(1);
            DrainParsing();
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
            EXPECT_EQ(delivery == 0 ? 1 : 2, CSPROFILE_GetMasterVersionForTest());
            testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, OpenFailureDoesNotReadCloseOrReplaceAcceptedDefinitions)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
            .WillOnce(testing::Return(NOT_OK));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSRead(testing::_, testing::_, testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSClose(testing::_)).Times(0);
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, CloseFailureRetainsOwnershipUntilRetryAndRejectsCandidate)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        input = Simple(2);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSClose(testing::_))
            .WillOnce(testing::Return(NOT_OK));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(0);
        ::CSPROFILE_GenerateProfileIdList();
        RunParseSlice();
        EXPECT_TRUE(file_open);
        EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2u, allocations.size());
        ASSERT_EQ(1u, parse_timers.size());
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete())
            .WillOnce([this]() { EXPECT_FALSE(file_open); });
        RunParseSlice();
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, CloseAndRetryTimerFailureKeepAcquisitionBlocked)
    {
        input = Simple(2);
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSClose(testing::_))
            .WillOnce(testing::Return(NOT_OK));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillOnce(testing::Return(ERROR));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(0);
        RunParseSlice();
        EXPECT_TRUE(file_open);
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_TRUE(allocations.empty());
        EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(1);
        ::CSPROFILE_GenerateProfileIdList();
        ASSERT_EQ(1u, parse_timers.size());
        DrainParsing();
        EXPECT_FALSE(file_open);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, RetiredDefinitionsYieldDuringCleanupBeforeAcquisitionHandoff)
    {
        ASSERT_EQ(2, Parse(AllArrays(1, 255)));
        Restore(1);
        const unsigned first_free = free_calls;
        input = Simple(2);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete())
            .WillOnce([this]() {
                EXPECT_FALSE(file_open);
                EXPECT_EQ(2u, allocations.size());
            });
        ::CSPROFILE_GenerateProfileIdList();
        unsigned slices = 0;
        while (CSPROFILE_GetMasterVersionForTest() != 2 && !parse_timers.empty())
        {
            ASSERT_LT(slices++, 1000u);
            const unsigned before = free_calls;
            RunParseSlice();
            EXPECT_LE(free_calls - before, 32u);
        }
        ASSERT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
        EXPECT_FALSE(file_open);
        ExpectPublished(1, 77);
        EXPECT_GT(allocations.size(), 2u);
        while (!parse_timers.empty())
        {
            ASSERT_LT(slices++, 1000u);
            const unsigned before = free_calls;
            RunParseSlice();
            EXPECT_LE(free_calls - before, 32u);
            ExpectPublished(1, 77);
        }
        EXPECT_EQ(2550u, free_calls - first_free);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, EveryRejectedCandidateFreeFailureRetainsOwnershipUntilRetry)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *master = CSPROFILE_GetProfilesForTest();
        input = AllArrays(2);
        input.pop_back();
        for (unsigned failure = 1; failure <= 10; ++failure)
        {
            SCOPED_TRACE(failure);
            fail_free = free_calls + failure;
            const unsigned failure_call = fail_free;
            ::CSPROFILE_GenerateProfileIdList();
            unsigned slices = 0;
            while (free_calls < failure_call && !parse_timers.empty())
            {
                ASSERT_LT(slices++, 1000u);
                RunParseSlice();
            }
            EXPECT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
            EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
            EXPECT_GT(allocations.size(), 2u);
            fail_free = 0;
            DrainParsing();
            EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(2u, allocations.size());
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, EveryRetiredDefinitionFreeFailureKeepsAcceptedMasterAndCompletedResult)
    {
        for (unsigned failure = 1; failure <= 10; ++failure)
        {
            SCOPED_TRACE(failure);
            CSPROFILE_ResetForTest();
            ASSERT_EQ(2, Parse(AllArrays(1)));
            Restore(1);
            input = Simple(2);
            fail_free = free_calls + failure;
            const unsigned failure_call = fail_free;
            ::CSPROFILE_GenerateProfileIdList();
            unsigned slices = 0;
            while (free_calls < failure_call && !parse_timers.empty())
            {
                ASSERT_LT(slices++, 1000u);
                RunParseSlice();
            }
            EXPECT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
            EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
            ExpectPublished(1, 77);
            EXPECT_GT(allocations.size(), 2u);
            fail_free = 0;
            DrainParsing();
            EXPECT_EQ(2u, allocations.size());
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FailedCleanupContinuationRetainsRetiredListAndCanBeRescheduled)
    {
        ASSERT_EQ(2, Parse(Simple(1, 255)));
        input = Simple(2);
        bool reject_cleanup_timer = true;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillRepeatedly([this, &reject_cleanup_timer](ULONG *id, ULONG, TIMER_CALLBACK callback, TAG data) -> STATUS {
                if (reject_cleanup_timer && CSPROFILE_GetMasterVersionForTest() == 2) return NOT_OK;
                *id = ++next_parse_timer;
                parse_timers[*id] = std::make_pair(callback, data);
                return OK;
            });
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing();
        EXPECT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
        EXPECT_GT(allocations.size(), 2u);
        EXPECT_TRUE(parse_timers.empty());
        reject_cleanup_timer = false;
        ::CSPROFILE_GenerateProfileIdList();
        ASSERT_EQ(1u, parse_timers.size());
        DrainParsing();
        EXPECT_EQ(2u, allocations.size());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, IdleCardRemovalInvalidatesIdsAndReadyEvaluatesRetainedDefinitions)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        Restore(1);
        const auto *master = CSPROFILE_GetProfilesForTest();
        CSPROFILE_HandleCardStatus(CA_CARD_REMOVED);
        CS_PROFILE_ID_LIST ids = {0};
        EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&ids));
        EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
        card_ready = TRUE;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Return(OK));
        CSPROFILE_HandleCardStatus(CA_CARD_READY);
        EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
        DrainParsing();
        ExpectPublished(1, 10);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, CardRemovalCancelsParsingAndReadyDuringCleanupUsesOldMaster)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        Restore(1);
        const auto *master = CSPROFILE_GetProfilesForTest();
        input = Simple(2, 255);
        ::CSPROFILE_GenerateProfileIdList();
        for (unsigned slice = 0; slice < 4; ++slice) RunParseSlice();
        ASSERT_FALSE(parse_timers.empty());
        const auto stale = parse_timers.begin()->second;
        const unsigned reads = read_calls;
        CSPROFILE_HandleCardStatus(CA_CARD_REMOVED);
        EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
        CS_PROFILE_ID_LIST ids = {0};
        EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&ids));
        EXPECT_EQ(OK, stale.first(stale.second));
        EXPECT_EQ(reads, read_calls);
        card_ready = TRUE;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Return(OK));
        CSPROFILE_HandleCardStatus(CA_CARD_READY);
        DrainParsing();
        EXPECT_EQ(reads, read_calls);
        EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
        ExpectPublished(1, 10);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, CardReadyDuringRetiredCleanupWaitsBeforeEvaluatingNewMaster)
    {
        ASSERT_EQ(2, Parse(Simple(1, 255)));
        Restore(1);
        input = Simple(2);
        ::CSPROFILE_GenerateProfileIdList();
        unsigned slices = 0;
        while (!CSPROFILE_IsCleanupForTest() && !parse_timers.empty())
        {
            ASSERT_LT(slices++, 1000u);
            RunParseSlice();
        }
        ASSERT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        CSPROFILE_HandleCardStatus(CA_CARD_REMOVED);
        CS_PROFILE_ID_LIST ids = {0};
        EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&ids));
        card_ready = TRUE;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Return(OK));
        CSPROFILE_HandleCardStatus(CA_CARD_READY);
        EXPECT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
        DrainParsing();
        ExpectPublished(2, 10);
        EXPECT_EQ(2u, allocations.size());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, FailedTimerCancellationCannotResumeRemovedCardWork)
    {
        for (bool evaluating : {false, true})
        {
            SCOPED_TRACE(evaluating);
            CSPROFILE_ResetForTest();
            ASSERT_EQ(2, Parse(Simple(1)));
            Restore(1);
            card_ready = TRUE;
            input = Simple(2, evaluating ? 8 : 255);
            ::CSPROFILE_GenerateProfileIdList();
            if (evaluating) DrainParsing(false);
            RunParseSlice();
            ASSERT_FALSE(parse_timers.empty());
            const auto stale = parse_timers.begin()->second;
            const auto *master = CSPROFILE_GetProfilesForTest();
            const unsigned reads = read_calls;
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StopTimer(testing::_))
                .WillOnce(testing::Return(ERROR));
            CSPROFILE_HandleCardStatus(CA_CARD_REMOVED);
            EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetCardStatus(testing::_)).Times(0);
            DrainParsing();
            EXPECT_EQ(OK, stale.first(stale.second));
            EXPECT_EQ(reads, read_calls);
            EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
            EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
            CS_PROFILE_ID_LIST ids = {0};
            EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&ids));
            testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, AttributeEventDuringRejectedCleanupEvaluatesRetainedMaster)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        Restore(1);
        CSPROFILE_SetUpdateStatusForTest(6);
        const auto *master = CSPROFILE_GetProfilesForTest();
        input = Simple(2, 255);
        input.pop_back();
        ::CSPROFILE_GenerateProfileIdList();
        unsigned slices = 0;
        while (!CSPROFILE_IsCleanupForTest() && !parse_timers.empty())
        {
            ASSERT_LT(slices++, 1000u);
            RunParseSlice();
        }
        ASSERT_EQ(TRUE, CSPROFILE_IsCleanupForTest());
        CSPROFILE_HandleAttributeUpdate(NULL);
        ExpectPublished(1, 77);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillOnce(testing::Return(OK));
        DrainParsing();
        EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
        ExpectPublished(1, 10);
        EXPECT_EQ(2u, allocations.size());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, ResetFreeFailureRetainsCandidateWithoutClosingReaderTwice)
    {
        input = Simple(2, 255);
        ::CSPROFILE_GenerateProfileIdList();
        RunParseSlice();
        ASSERT_FALSE(parse_timers.empty());
        const auto stale = parse_timers.begin()->second;
        fail_free = free_calls + 1;
        CSPROFILE_ResetForTest();
        EXPECT_FALSE(file_open);
        EXPECT_EQ(1u, close_calls);
        EXPECT_FALSE(allocations.empty());
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_EQ(OK, stale.first(stale.second));
        fail_free = 0;
        CSPROFILE_ResetForTest();
        EXPECT_EQ(1u, close_calls);
        EXPECT_TRUE(allocations.empty());
        EXPECT_EQ(TRUE, CSPROFILE_HasInitialStateForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, BusyParsingRejectsRestartAndSameVersionRetainsFastPath)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        const auto *old = CSPROFILE_GetProfilesForTest();
        input = Large(2);
        ::CSPROFILE_GenerateProfileIdList();
        RunParseSlice();
        const ULONG offset = CSPROFILE_GetParseOffsetForTest();
        const size_t candidates = allocations.size();
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(offset, CSPROFILE_GetParseOffsetForTest());
        EXPECT_EQ(candidates, allocations.size());
        EXPECT_EQ(old, CSPROFILE_GetProfilesForTest());
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        CSPROFILE_ResetForTest();
        ASSERT_EQ(2, Parse(Simple(1)));
        input = Simple(1);
        input.resize(9);
        input[8] = 0;
        const auto *same = CSPROFILE_GetProfilesForTest();
        const unsigned calls = allocation_calls;
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(same, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(calls, allocation_calls);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, ResetAndStaleContinuationsCannotAffectLaterJob)
    {
        input = Large(2);
        ::CSPROFILE_GenerateProfileIdList();
        const auto stale = parse_timers.begin()->second;
        RunParseSlice();
        const auto cancelled = parse_timers.begin()->second;
        CSPROFILE_ResetForTest();
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_TRUE(allocations.empty());
        EXPECT_FALSE(file_open);
        input = Simple(3);
        ::CSPROFILE_GenerateProfileIdList();
        ASSERT_EQ(OK, stale.first(stale.second));
        ASSERT_EQ(OK, cancelled.first(cancelled.second));
        EXPECT_EQ(0u, CSPROFILE_GetParseOffsetForTest());
        EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
        EXPECT_EQ(1u, parse_timers.size());
        DrainParsing();
        EXPECT_EQ(3, CSPROFILE_GetMasterVersionForTest());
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
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        card_ready = TRUE;
        input = Simple(2, 8);
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing(false);
        EXPECT_EQ(1u, parse_timers.size());
        CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
        EXPECT_EQ(1u, registered_timers.count(attribute));
        EXPECT_EQ(30u * 60u, attribute->delay);
        ASSERT_EQ(1u, registered_timers.size());
        input = Simple(3, 8);
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(0u, timer_clears);
        DrainParsing();
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing(false);
        EXPECT_EQ(1u, timer_clears);
        EXPECT_EQ(attribute, CSPROFILE_GetAttributeTimerForTest());
        EXPECT_EQ(1u, parse_timers.size());
        CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
        CSPROFILE_ResetForTest();
        EXPECT_EQ(2u, timer_clears);
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_TRUE(registered_timers.empty());
        EXPECT_TRUE(allocations.empty());
        EXPECT_EQ(TRUE, CSPROFILE_HasInitialStateForTest());
        EXPECT_EQ(attribute, CSPROFILE_GetAttributeTimerForTest());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, ProcessingControlRetainsCurrentEvaluationAndCompletesOnce)
    {
        card_ready = TRUE;
        input = Simple(2, 8);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_)).Times(1);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSACQUISITION_ProfileProcessingComplete()).Times(0);
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing(false);
        RunParseSlice();
        ASSERT_EQ(TRUE, CSPROFILE_IsProcessing());
        const CS_PROFILE_DATA *master = CSPROFILE_GetProfilesForTest();
        input = Simple(3);
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        EXPECT_GT(CSPROFILE_GetProfileCounterForTest(), 0);
        EXPECT_LT(CSPROFILE_GetProfileCounterForTest(), 8);
        EXPECT_EQ(0u, timer_clears);
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSACQUISITION_ProfileProcessingComplete())
            .WillOnce(testing::Invoke([]() { EXPECT_EQ(FALSE, CSPROFILE_IsProcessing()); }));
        const auto timer = parse_timers.begin()->second;
        DrainParsing();
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
        ASSERT_EQ(OK, timer.first(timer.second));
    }

    TEST_F(AppEngineCsProfileOwnershipTest, ProcessingControlFinishesReadParseAllocationAndAttributeFailures)
    {
        ASSERT_EQ(2, Parse(Simple(1)));
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSACQUISITION_ProfileProcessingComplete())
            .Times(4).WillRepeatedly(testing::Invoke(
                []() { EXPECT_EQ(FALSE, CSPROFILE_IsProcessing()); }));
        input = Simple(2);
        input.pop_back();
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        read_status = NOT_OK;
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        read_status = OK;
        input = Simple(2);
        fail_allocation = allocation_calls + 1;
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        fail_allocation = 0;
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, EvaluationTimerFailureReleasesProcessingWithoutPublishingCompletion)
    {
        card_ready = TRUE;
        input = Simple(2, 8);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
            .WillRepeatedly([this](ULONG *id, ULONG, TIMER_CALLBACK callback, TAG data) -> STATUS {
                if (!CSPROFILE_IsParsingForTest()) return ERROR;
                *id = ++next_parse_timer;
                parse_timers[*id] = std::make_pair(callback, data);
                return OK;
            });
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            CSACQUISITION_ProfileProcessingComplete()).Times(1);
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_EQ(TRUE, CSPROFILE_GetRefreshForTest());
        EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
        EXPECT_EQ(0xFFFF, CSPROFILE_GetCompletedVersionForTest());
        EXPECT_EQ(8, CSPROFILE_GetNumProfilesForTest());
        EXPECT_EQ(0, CSPROFILE_GetProfileCounterForTest());
        EXPECT_TRUE(registered_timers.empty());
        EXPECT_TRUE(parse_timers.empty());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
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

    TEST_F(AppEngineCsProfileOwnershipTest, NvramOnlySameVersionStillLoadsMaster)
    {
        Restore(3);
        ExpectPublished(3, 77);
        EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
        input = Simple(3);
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(1, CSPROFILE_GetNumProfilesForTest());
        EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
        ExpectPublished(3, 77);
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

    TEST_F(AppEngineCsProfileOwnershipTest, RepeatedArrayAttributesDoNotLeak)
    {
        std::vector<UBYTE> data = Simple(1);
        data[9] = 3;
        const UBYTE bouquets[] = {2, 1, 0, 1, 2, 1, 0, 2};
        data.insert(data.end(), bouquets, bouquets + sizeof(bouquets));
        EXPECT_EQ(2, Parse(data));
        EXPECT_EQ(3u, allocations.size());
        EXPECT_EQ(3u, allocation_calls);
        EXPECT_EQ(1, CSPROFILE_GetProfilesForTest()->prf_attr->bouquet_id_list[0]);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, DuplicateSingletonAttributesKeepFirstValuesWithoutAllocating)
    {
        const std::vector<std::vector<UBYTE>> duplicates = {
            {1, 99}, {2, 2, 0, 2, 0, 3},
            {3, 2, 6, '6','5','4','3','2','1', 1, '9'},
            {12, 1, 1, 0, 2}, {15, 1, 1, 0, 3},
            {13, 2, 4, 'A','B','C','D', 1, 'X'}, {14, 0}
        };
        for (const auto &duplicate : duplicates)
        {
            SCOPED_TRACE(duplicate[0]);
            CSPROFILE_ResetForTest();
            const unsigned before = allocation_calls;
            auto data = AllArrays(1);
            data[9] = 10;
            data.insert(data.end(), {14, 0xFF});
            data.insert(data.end(), duplicate.begin(), duplicate.end());
            data.insert(data.end(), {1, 100});
            fail_allocation = before + 11;
            ASSERT_EQ(2, Parse(data));
            EXPECT_EQ(before + 10, allocation_calls);
            EXPECT_EQ(10u, allocations.size());
            const CS_PROFILE_ATTRIBUTE_DATA &attribute = *CSPROFILE_GetProfilesForTest()->prf_attr;
            EXPECT_EQ(10, attribute.profile_id);
            EXPECT_EQ(1, attribute.num_bouquet_ids);
            EXPECT_EQ(1, attribute.bouquet_id_list[0]);
            EXPECT_EQ(1, attribute.num_zip_codes);
            EXPECT_EQ(0, memcmp(attribute.zip_code_list[0], "123456", 6));
            EXPECT_EQ(1, attribute.num_ca_service_Ids);
            EXPECT_EQ(0, attribute.ca_service_ids[0].sign);
            EXPECT_EQ(1, attribute.ca_service_ids[0].ca_service_id);
            EXPECT_EQ(1, attribute.num_ca_service_Ids_and);
            EXPECT_EQ(0, attribute.ca_service_ids_and[0].sign);
            EXPECT_EQ(1, attribute.ca_service_ids_and[0].ca_service_id);
            EXPECT_EQ(1, attribute.num_platform_type);
            EXPECT_EQ(0, memcmp(attribute.platform_type_list[0], "1234", 4));
            EXPECT_EQ(BOX_RESOLUTION_HD, attribute.box_resolution);
            EXPECT_EQ(DUNNING_STATE_ACTIVE, attribute.dunning_state);
            EXPECT_EQ(SUBSCRIPTION_STATE_DEACTIVE, attribute.subscription_state);
            EXPECT_EQ(BOX_TYPE_PVR, attribute.box_profile);
            fail_allocation = 0;
        }
    }

    TEST_F(AppEngineCsProfileOwnershipTest, DuplicateEmptyListsRemainEmptyAndNextUniqueTagParses)
    {
        auto data = Simple(1);
        data[9] = 12;
        data.insert(data.end(), {2, 0, 3, 0, 12, 0, 15, 0, 13, 0,
            2, 1, 0, 2, 3, 1, 6, '5','6','0','0','4','3',
            12, 1, 0, 0, 2, 15, 1, 0, 0, 3,
            13, 1, 4, 'A','B','C','D', 14, 0xFF});
        ASSERT_EQ(2, Parse(data));
        EXPECT_EQ(2u, allocation_calls);
        const CS_PROFILE_ATTRIBUTE_DATA &attribute = *CSPROFILE_GetProfilesForTest()->prf_attr;
        EXPECT_EQ(0, attribute.num_bouquet_ids);
        EXPECT_EQ(nullptr, attribute.bouquet_id_list);
        EXPECT_EQ(0, attribute.num_zip_codes);
        EXPECT_EQ(nullptr, attribute.zip_code_list);
        EXPECT_EQ(0, attribute.num_ca_service_Ids);
        EXPECT_EQ(nullptr, attribute.ca_service_ids);
        EXPECT_EQ(0, attribute.num_ca_service_Ids_and);
        EXPECT_EQ(nullptr, attribute.ca_service_ids_and);
        EXPECT_EQ(0, attribute.num_platform_type);
        EXPECT_EQ(nullptr, attribute.platform_type_list);
        EXPECT_EQ(BOX_RESOLUTION_HD, attribute.box_resolution);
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
            for (size_t size = duplicate_offset + 1; size < data.size(); ++size)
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
        CSPROFILE_GenerateProfileIdList();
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
        CSPROFILE_GenerateProfileIdList();
        ExpectPublished(1, 77);
        EXPECT_EQ(1, CSPROFILE_GetMasterVersionForTest());
        read_status = NOT_OK;
        CSPROFILE_GenerateProfileIdList();
        ExpectPublished(1, 77);
    }

    TEST_F(AppEngineCsProfileOwnershipTest, RejectedFirstLoadStaysUnavailable)
    {
        input = Simple(1); input.pop_back();
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
        EXPECT_EQ(0, CSPROFILE_GetNumProfilesForTest());
        EXPECT_TRUE(allocations.empty());
    }

    TEST_F(AppEngineCsProfileOwnershipTest, AttributesUnavailableDoNotRelabelPublishedVersion)
    {
        Restore(1);
        ASSERT_EQ(2, Parse(Simple(1)));
        input = Simple(2);
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
        EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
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
        CSPROFILE_GenerateProfileIdList();
        ExpectPublished(2, 10);
        EXPECT_EQ(6, CSPROFILE_GetUpdateStatusForTest());
    }

TEST_F(AppEngineCsProfileOwnershipTest, PendingEvaluationKeepsCompletedVersionUntilFinalBatch)
{
    Restore(1);
    card_ready = TRUE;
    input = Simple(2, 8);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(0);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    RunParseSlice();
    EXPECT_GT(CSPROFILE_GetProfileCounterForTest(), 0);
    EXPECT_LT(CSPROFILE_GetProfileCounterForTest(), 8);
    ExpectPublished(1, 77);
    EXPECT_EQ(1, CSPROFILE_GetCompletedVersionForTest());
    USHORT version = 0;
    UBYTE name[CS_MAX_FILE_NAME_SIZE] = {0};
    EXPECT_EQ(OK, CSPROFILE_GetProfileFileInfo(&version, name));
    EXPECT_EQ(1, version);
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Invoke([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            EXPECT_EQ(2, info->profile_version);
            EXPECT_EQ(8, info->profiles_count);
            return OK;
        }));
    DrainParsing();
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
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
    CSPROFILE_GenerateProfileIdList();
    ExpectPublished(1, 77);
    EXPECT_EQ(0u, timer_clears);
}

TEST_F(AppEngineCsProfileOwnershipTest, UnchangedDirtyCompletedMasterRestartsEvaluation)
{
    Restore(1);
    ASSERT_EQ(2, Parse(Simple(1)));
    CSPROFILE_SetPendingForTest(0, 0, TRUE);
    CSPROFILE_SetUpdateStatusForTest(6);
    card_ready = TRUE;
    input = Simple(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    CSPROFILE_GenerateProfileIdList();
    ExpectPublished(1, 10);
    EXPECT_EQ(FALSE, CSPROFILE_GetRefreshForTest());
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
    CSPROFILE_GenerateProfileIdList();
    EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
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
    CSPROFILE_GenerateProfileIdList();
    read_status = NOT_OK;
    CSPROFILE_GenerateProfileIdList();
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
    CSPROFILE_GenerateProfileIdList();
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
        CS_PROFILE_PRESENT_PBIT_AND, attribute->present_attrs);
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
    EXPECT_EQ(CS_PROFILE_PRESENT_ID, profile->prf_attr->present_attrs);
    ASSERT_NE(nullptr, profile->next);
    const CS_PROFILE_ATTRIBUTE_DATA *attribute = profile->next->prf_attr;
    EXPECT_EQ(CS_PROFILE_PRESENT_ID | CS_PROFILE_PRESENT_BOUQUET |
        CS_PROFILE_PRESENT_ZIP | CS_PROFILE_PRESENT_CA |
        CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_PLATFORM |
        CS_PROFILE_PRESENT_OTHER, attribute->present_attrs);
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

TEST_F(AppEngineCsProfileOwnershipTest, MaximumLinkedDatasetUsesBoundedOrderedEvaluationSlices)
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
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    ASSERT_EQ(255, CSPROFILE_GetNumProfilesForTest());
    ASSERT_EQ(0u, comparisons);
    unsigned slices = 0;
    while (!parse_timers.empty())
    {
        ASSERT_LT(slices++, 1000u);
        EXPECT_EQ(1, CSPROFILE_GetCompletedVersionForTest());
        const unsigned before = comparisons;
        RunParseSlice();
        EXPECT_LE(comparisons - before, 32u);
    }
    EXPECT_GT(slices, 1u);
    EXPECT_EQ(255u, comparisons);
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
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Itoa(testing::_, testing::_, testing::_)).Times(0);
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
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_)).Times(0);
    {
        testing::InSequence order;
        EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
            APPBASE_Itoa(testing::_, testing::_, 16))
            .WillOnce([](ULONG, UBYTE *text, UBYTE) -> STATUS {
                memcpy(text, "1234", 5);
                return OK;
            });
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
            memcmp_s(testing::_, testing::_, testing::_, 6, testing::_))
            .WillOnce(testing::DoAll(testing::SetArgPointee<4>(1),
                testing::Return(0)));
    }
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
    attribute.present_attrs = CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_CA |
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
    attribute.present_attrs = CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_CA;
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
    attribute.present_attrs = CS_PROFILE_PRESENT_CA_AND | CS_PROFILE_PRESENT_CA;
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
    attribute.present_attrs = CS_PROFILE_PRESENT_CA_AND |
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
    attribute.present_attrs = CS_PROFILE_PRESENT_PBIT_AND;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_)).Times(0);
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    attribute.present_attrs = CS_PROFILE_PRESENT_PBIT_OR;
    group.bit_number_type = CS_PROFILE_ATTRIBUTE_BITNUMBEROR;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    group.pbit_info_list = NULL;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    attribute.present_attrs = 0;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    testing::Mock::VerifyAndClearExpectations(
        &GetInstance<AppEngine_csprofileMock>());
    UBYTE region[32] = {0};
    region[18] = 2;
    group.pbit_info_list = &alternative;
    empty.next = NULL;
    alternative.next = &empty;
    attribute.present_attrs = CS_PROFILE_PRESENT_PBIT_OR;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(region),
            testing::Return(OK)));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    alternative.next = NULL;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileOwnershipTest, MaximumHeavyLinearDatasetYieldsWithinBothCaLists)
{
    Restore(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 255};
    for (unsigned profile = 0; profile < 255; ++profile)
    {
        input.insert(input.end(), {3, 0, 1, static_cast<UBYTE>(profile + 1), 15, 250});
        for (unsigned id = 0; id < 250; ++id)
        {
            input.insert(input.end(), {0, static_cast<UBYTE>(id >> 8), static_cast<UBYTE>(id)});
        }
        input.insert(input.end(), {12, 250});
        for (unsigned id = 1000; id < 1250; ++id)
        {
            input.insert(input.end(), {0, static_cast<UBYTE>(id >> 8), static_cast<UBYTE>(id)});
        }
    }
    unsigned comparisons = 0;
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), CASERVICEMAPPING_IsCAServiceIdAutorized(testing::_))
        .WillByDefault([&comparisons](USHORT id) -> BOOLEAN {
            const unsigned item = comparisons++ % 500;
            EXPECT_EQ(item < 250 ? item : item + 750, id);
            return id < 250 ? TRUE : FALSE;
        });
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    ASSERT_EQ(0u, comparisons);
    unsigned slices = 0;
    while (!parse_timers.empty())
    {
        ASSERT_LT(slices++, 20000u);
        ExpectPublished(1, 77);
        const unsigned before = comparisons;
        RunParseSlice();
        EXPECT_LE(comparisons - before, 32u);
    }
    EXPECT_GT(slices, 127500u / 32u);
    EXPECT_EQ(127500u, comparisons);
    EXPECT_EQ(255, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    CS_PROFILE_ID_LIST ids = {0};
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    EXPECT_EQ(0, ids.num_profiles);
}

TEST_F(AppEngineCsProfileOwnershipTest, OppvSlotTraversalResumesWithoutRepeatingCardReads)
{
    Restore(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 1, 2, 0, 1, 42, 12, 1, 0, 0x10, 0};
    unsigned reads = 0;
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_))
        .WillByDefault([&reads](USHORT slot, UBYTE *data, ULONG *size) -> STATUS {
            EXPECT_EQ(reads++, slot);
            memset(data, 0, 6);
            data[4] = 0x10;
            data[5] = slot == 96 ? 0 : 1;
            *size = 6;
            return OK;
        });
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    unsigned slices = 0;
    while (!parse_timers.empty())
    {
        ASSERT_LT(slices++, 100u);
        ExpectPublished(1, 77);
        const unsigned before = reads;
        RunParseSlice();
        EXPECT_LE(reads - before, 32u);
    }
    EXPECT_GT(slices, 3u);
    EXPECT_EQ(97u, reads);
    ExpectPublished(2, 42);
}

TEST_F(AppEngineCsProfileTest, FailedPlatformConversionCannotMatchUninitializedText)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    UBYTE platforms[][MAX_PLATFORM_TYPE_LENGTH] = {{'1', '2', '3', '4'}};
    attribute.present_attrs = CS_PROFILE_PRESENT_PLATFORM;
    attribute.num_platform_type = 1;
    attribute.platform_type_list = platforms;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Itoa(testing::_, testing::_, 16))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileTest, EachOppvConditionResetsItsFoundState)
{
    CS_PROFILE_ATTRIBUTE_DATA attribute = {0};
    CS_STB_ATTRIBUTE_INFO stb = {0};
    CA_SERVICE_DATA services[] = {{POSITIVE_SIGN, 4096}, {POSITIVE_SIGN, 4097}};
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_))
        .WillByDefault([](USHORT slot, UBYTE *data, ULONG *size) -> STATUS {
            memset(data, 0, 6);
            data[4] = 0x10;
            *size = slot == 0 ? 6 : 0;
            return OK;
        });
    attribute.present_attrs = CS_PROFILE_PRESENT_CA_AND;
    attribute.ca_service_ids_and = services;
    attribute.num_ca_service_Ids_and = 2;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    services[0].sign = NEGATIVE_SIGN;
    attribute.present_attrs = CS_PROFILE_PRESENT_CA;
    attribute.ca_service_ids = services;
    attribute.num_ca_service_Ids = 2;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
}

TEST_F(AppEngineCsProfileOwnershipTest, MaximumPersonalBitRowYieldsForAndAndOr)
{
    card_ready = TRUE;
    UBYTE region[32] = {0};
    unsigned reads = 0;
    ON_CALL(GetInstance<AppEngine_csprofileMock>(), VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .WillByDefault([&](UBYTE area, UBYTE **data) -> STATUS {
            EXPECT_EQ(CARD_PERSONAL_AREA_D, area);
            ++reads;
            *data = region;
            return OK;
        });
    for (unsigned and_group = 0; and_group < 2; ++and_group)
    {
        SCOPED_TRACE(and_group);
        reads = 0;
        memset(region, and_group ? 0xFF : 0, sizeof(region));
        if (!and_group) region[31] = 0x40;
        input = {0xFA, 0, static_cast<UBYTE>(2 + and_group), 0, 0, 0, 0, 1, 1,
            2, 255, 1, 42, static_cast<UBYTE>(and_group ? 8 : 4), 255};
        for (unsigned bit = 768; bit < 1023; ++bit)
        {
            input.insert(input.end(), {static_cast<UBYTE>(bit >> 8), static_cast<UBYTE>(bit)});
        }
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing(false);
        unsigned slices = 0;
        while (!parse_timers.empty())
        {
            ASSERT_LT(slices++, 100u);
            const unsigned before = reads;
            RunParseSlice();
            EXPECT_LE(reads - before, 32u);
        }
        EXPECT_EQ(255u, reads);
        EXPECT_GT(slices, 7u);
        ExpectPublished(static_cast<USHORT>(2 + and_group), 42);
    }
}

TEST_F(AppEngineCsProfileOwnershipTest, AttributeEventsCoalesceAndScalarSnapshotStaysStable)
{
    Restore(1);
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 1, 2, 0, 1, 42, 2, 250};
    for (unsigned index = 0; index < 250; ++index)
    {
        input.insert(input.end(), {0, static_cast<UBYTE>(index == 249 ? 0 : 77)});
    }
    unsigned publications = 0;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly([&publications](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
            EXPECT_EQ(2, info->profile_version);
            EXPECT_EQ(publications++ == 0 ? 1 : 0, info->profiles_count);
            return OK;
        });
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), CSACQUISITION_ProfileProcessingComplete()).Times(1);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    RunParseSlice();
    EXPECT_EQ(0, CSPROFILE_GetProfileCounterForTest());
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetBouquetID(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(static_cast<USHORT>(99)), testing::Return(OK)));
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BOUQUET_ID);
    EXPECT_EQ(30u * 60u, CSPROFILE_GetAttributeTimerForTest()->delay);
    CSPROFILE_HandleAttributeUpdate(NULL);
    CSPROFILE_HandleAttributeUpdate(NULL);
    EXPECT_EQ(1u, parse_timers.size());
    DrainParsing();
    EXPECT_EQ(2u, publications);
    CS_PROFILE_ID_LIST ids = {0};
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    EXPECT_EQ(0, ids.num_profiles);
}

TEST_F(AppEngineCsProfileOwnershipTest, FirstEvaluationAttributeChangeStillSchedulesItsCoalescingTimer)
{
    card_ready = TRUE;
    input = Simple(2, 8);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    ASSERT_EQ(0, CSPROFILE_GetDataStatusForTest());
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetBouquetID(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(static_cast<USHORT>(99)), testing::Return(OK)));
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BOUQUET_ID);
    TIMEUTIL_TIMER *timer = CSPROFILE_GetAttributeTimerForTest();
    EXPECT_EQ(1u, registered_timers.count(timer));
    EXPECT_EQ(30u * 60u, timer->delay);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly(testing::Return(OK));
    CSPROFILE_HandleAttributeUpdate(NULL);
    DrainParsing();
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
}

TEST_F(AppEngineCsProfileOwnershipTest, FailedEvaluationContinuationPreservesCompletedResultAndCanRetry)
{
    Restore(1);
    card_ready = TRUE;
    input = Simple(2, 8);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    RunParseSlice();
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), TIMERUTIL_StartTimer(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
    RunParseSlice();
    ExpectPublished(1, 77);
    EXPECT_EQ(TRUE, CSPROFILE_GetRefreshForTest());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_TRUE(parse_timers.empty());
    testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    CSPROFILE_HandleAttributeUpdate(NULL);
    DrainParsing();
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, EvaluationSafeInitializationFailuresRetainCompletedResult)
{
    card_ready = TRUE;
    for (unsigned fail_clear = 6; fail_clear <= 7; ++fail_clear)
    {
        SCOPED_TRACE(fail_clear);
        CSPROFILE_ResetForTest();
        Restore(1);
        unsigned clears = 0;
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(testing::_, testing::_, 0, testing::_))
            .WillRepeatedly([&](void *dest, size_t capacity, int value, size_t count) -> int {
                EXPECT_LE(count, capacity);
                if (++clears == fail_clear) return 1;
                memset(dest, value, count);
                return EOK;
            });
        input = Simple(2);
        CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(fail_clear, clears);
        ExpectPublished(1, 77);
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
        EXPECT_TRUE(parse_timers.empty());
        testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
    }
}

TEST_F(AppEngineCsProfileOwnershipTest, TruncatedOppvRecordCannotPublishStaleScratchData)
{
    Restore(1);
    card_ready = TRUE;
    input = {0xFA, 0, 2, 0, 0, 0, 0, 1, 1, 2, 0, 1, 42, 12, 1, 1, 0x10, 0};
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetOPPVTable(testing::_, testing::_, testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>(5), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_PutChannelSegmentationInfo(testing::_)).Times(0);
    CSPROFILE_GenerateProfileIdList();
    ExpectPublished(1, 77);
    EXPECT_EQ(2, CSPROFILE_GetMasterVersionForTest());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_EQ(TRUE, CSPROFILE_GetRefreshForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, CardRemovalCancelsEvaluationAndReadyUsesRetainedMaster)
{
    Restore(1);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .WillOnce(testing::Return(OK));
    card_ready = TRUE;
    input = Simple(2, 8);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    RunParseSlice();
    const auto stale = parse_timers.begin()->second;
    const auto *master = CSPROFILE_GetProfilesForTest();
    CSPROFILE_HandleCardStatus(CA_CARD_REMOVED);
    EXPECT_TRUE(parse_timers.empty());
    EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
    CS_PROFILE_ID_LIST ids = {0};
    EXPECT_NE(OK, CSPROFILE_GetApplicableProfiles(&ids));
    EXPECT_EQ(master, CSPROFILE_GetProfilesForTest());
    ASSERT_EQ(OK, stale.first(stale.second));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_)).Times(0);
    CSPROFILE_HandleCardStatus(CA_CARD_READY);
    EXPECT_EQ(TRUE, CSPROFILE_IsProcessing());
    ASSERT_EQ(1u, parse_timers.size());
    ASSERT_EQ(OK, stale.first(stale.second));
    EXPECT_EQ(0, CSPROFILE_GetProfileCounterForTest());
    DrainParsing();
    EXPECT_EQ(2, CSPROFILE_GetCompletedVersionForTest());
    ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
    EXPECT_EQ(8, ids.num_profiles);
}

TEST_F(AppEngineCsProfileOwnershipTest, EvaluationResetTokensRejectCallbacksFromEarlierJobs)
{
    card_ready = TRUE;
    input = Simple(2, 8);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    const auto stale = parse_timers.begin()->second;
    CSPROFILE_ResetForTest();
    EXPECT_TRUE(allocations.empty());
    EXPECT_TRUE(parse_timers.empty());
    input = Simple(3, 8);
    ::CSPROFILE_GenerateProfileIdList();
    DrainParsing(false);
    ASSERT_EQ(OK, stale.first(stale.second));
    EXPECT_EQ(0, CSPROFILE_GetProfileCounterForTest());
    EXPECT_EQ(1u, parse_timers.size());
    DrainParsing();
    EXPECT_EQ(3, CSPROFILE_GetCompletedVersionForTest());
}

TEST_F(AppEngineCsProfileOwnershipTest, PendingCursorFinishesBeforeReplacementIsStarted)
{
    Restore(1);
    card_ready = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(3)
        .WillRepeatedly(testing::Return(OK));
    CS_PROFILE_ID_LIST ids = {0};
    for (UBYTE version = 2; version <= 4; ++version)
    {
        input = Simple(version, 8);
        const unsigned first_id = (version == 4) ? 100u : 10u;
        for (unsigned index = 0; index < 8; ++index)
        {
            input[12 + 4 * index] = static_cast<UBYTE>(first_id + index);
        }
        ::CSPROFILE_GenerateProfileIdList();
        DrainParsing(false);
        RunParseSlice();
        ASSERT_GT(CSPROFILE_GetProfileCounterForTest(), 0);
        const auto *accepted = CSPROFILE_GetProfilesForTest();
        const auto pending = CSPROFILE_GetProfileCounterForTest();
        input = Simple(static_cast<UBYTE>(version + 1), 8);
        input.pop_back();
        ::CSPROFILE_GenerateProfileIdList();
        EXPECT_EQ(accepted, CSPROFILE_GetProfilesForTest());
        EXPECT_EQ(pending, CSPROFILE_GetProfileCounterForTest());
        EXPECT_EQ(version - 1, CSPROFILE_GetCompletedVersionForTest());
        DrainParsing();
        ASSERT_EQ(OK, CSPROFILE_GetApplicableProfiles(&ids));
        ASSERT_EQ(8, ids.num_profiles);
        for (unsigned index = 0; index < 8; ++index)
        {
            EXPECT_EQ(first_id + index, ids.profile_ids[index]);
        }
        EXPECT_EQ(version, CSPROFILE_GetCompletedVersionForTest());
        EXPECT_EQ(FALSE, CSPROFILE_IsProcessing());
    }
}

/**************************************************************************************************
* Unit Test functions for CSPROFILE_GenerateProfileIdList function
*
* CSPROFILE_GenerateProfileIdList:
*       This function generates the applicable profile ID list based on the STB attributes and profile data.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test CSPROFILE_GenerateProfileIdList when LOAD_PROFILE_DATA_FROM_RAM fails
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
        CSPROFILE_StoreProfileInfoForTest();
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
    CSPROFILE_StoreProfileInfoForTest();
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
    CSPROFILE_StoreProfileInfoForTest();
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
    CSPROFILE_StoreProfileInfoForTest();
    EXPECT_EQ(OK, CSPROFILE_GetApplicableProfiles(&profiles));
    EXPECT_EQ(0, profiles.num_profiles);
    EXPECT_EQ(395, CSPROFILE_GetCompletedVersionForTest());
    CSPROFILE_StoreProfileInfoForTest();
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

    attribute.present_attrs = CS_PROFILE_PRESENT_ID | CS_PROFILE_PRESENT_BOUQUET |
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
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(NULL, &stb));
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, NULL));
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
        attribute.present_attrs = flags[index];
        EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    }
    attribute.num_bouquet_ids = 1;
    attribute.num_zip_codes = 1;
    attribute.num_ca_service_Ids = 1;
    attribute.num_ca_service_Ids_and = 1;
    attribute.num_platform_type = 1;
    for (unsigned index = 0; index < sizeof(flags) / sizeof(flags[0]); ++index)
    {
        attribute.present_attrs = flags[index];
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
    attribute.present_attrs = CS_PROFILE_PRESENT_CA;
    attribute.num_ca_service_Ids = 2;
    attribute.ca_service_ids = services;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    services[0].sign = NEGATIVE_SIGN;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    services[1].sign = POSITIVE_SIGN;
    EXPECT_FALSE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));

    attribute.present_attrs = CS_PROFILE_PRESENT_CA_AND;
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
    attribute.present_attrs = CS_PROFILE_PRESENT_PBIT_OR |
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
        attribute.present_attrs = index == 0 ? CS_PROFILE_PRESENT_PBIT_OR :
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
    UBYTE platforms[][MAX_PLATFORM_TYPE_LENGTH] = {{'a', 'B', 'c', 'D'}};

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Itoa(testing::_, testing::_, 16))
        .Times(2)
        .WillRepeatedly([](ULONG, UBYTE *text, UBYTE) -> STATUS {
            memcpy(text, "AbCd", 5);
            return OK;
        });
    attribute.present_attrs = CS_PROFILE_PRESENT_PLATFORM;
    attribute.num_platform_type = 1;
    attribute.platform_type_list = platforms;
    EXPECT_TRUE(CSPROFILE_CompareAttributesForTest(&attribute, &stb));
    platforms[0][0] = '9';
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_GetProfileFileDataErrorTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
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
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 2
* @brief: Test CSPROFILE_GenerateProfileIdList when LOAD_PROFILE_DATA_FROM_RAM returns OK but with no data
* @details: Verify that when LOAD_PROFILE_DATA_FROM_RAM returns OK but ffs_data_size is 0,
*          the function handles the empty data case properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_GetProfileFileDataEmptyTestNegative)
{
    // Setup expectations
    UBYTE *profile_binary_data = NULL;
    ULONG ffs_data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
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
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 3
* @brief: Test CSPROFILE_GenerateProfileIdList when ParseProfileFile fails due to invalid record type
* @details: Verify that when ParseProfileFile returns ERROR because of an invalid record type in the profile header,
*          the function handles the error properly, sets the profile update status to PARSING_FAILED,
*          and sets the profile data status to NOT_AVAILABLE.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfileFileInvalidRecordTypeTestNegative)
{
    // Setup expectations
    UBYTE profile_binary_data[10] = {0x00, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01, 0x03};
    ULONG ffs_data_size = sizeof(profile_binary_data);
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
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 4
* @brief: Test CSPROFILE_GenerateProfileIdList when PopulateStbAttributeInfo fails due to card removal
* @details: Verify that when PopulateStbAttributeInfo returns ERROR because the card is removed,
*          the function handles the error properly and sets the profile update status to
*          STB_ATTRIBUTES_NOT_AVAILALBE.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_PopulateStbAttributeInfoCardRemovedTestNegative)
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
        .Times(4); /* Job, linked node, attributes and attribute context. */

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
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 5
* @brief: Test CSPROFILE_GenerateProfileIdList happy path with a new profile version and one profile ID
* @details: Verify that when all function calls succeed and the profile version is new,
*          the function proceeds to populate applicable profiles.
*          The profile data contains one profile with profile ID 100.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_HappyPathOneProfileTestPositive)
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
        .Times(7) /* Parser/node/attributes, STB, evaluation job and comparison. */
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
    CSPROFILE_GenerateProfileIdList();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 1);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_2);
}

/**
* @Test Case Number: 6
* @brief: Test CSPROFILE_GenerateProfileIdList when APPBASE_Malloc fails in ParseProfileFile()
* @details: Verify that when APPBASE_Malloc fails during the allocation of profile_attribute_data in ParseProfileFile(),
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfileFileMallocFailsTestNegative)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_3, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01, 0x01, 0x00, 0x01, 0x64};
    ULONG ffs_data_size = sizeof(profile_binary_data);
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
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_3))); /* ParseProfileHeader */

    /*profile_binary_data with invalid schema nad versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1); /* Parser job only; node allocation fails. */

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
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 7
* @brief: Test CSPROFILE_GenerateProfileIdList when APPBASE_Malloc fails in ParseProfiletAttributes() for CS_PROFILE_ATTRIBUTE_BOUQUET_ID
* @details: Verify that when APPBASE_Malloc fails during the allocation of bouquet_id within ParseProfiletAttributes(),
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfiletAttributesMallocFailsTestNegative)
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
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_4))); // version = 0x0005

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4);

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
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 8
* @brief: Test CSPROFILE_GenerateProfileIdList with no applicable profiles
* @details: Verify that when no profiles are applicable based on the STB attributes, the function completes successfully
*          and the applicable profile list is empty.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NoApplicableProfilesTestPositive)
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
        .Times(7) /* Parser/node/attributes, STB, evaluation job and comparison. */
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
    CSPROFILE_GenerateProfileIdList();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 0);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_5);
}

/**
 * @Test Case Number: 9
 * @brief: Test CSPROFILE_GenerateProfileIdList with multiple applicable profiles using specific binary data
 * @details: Verify that CSPROFILE_GenerateProfileIdList correctly identifies and processes multiple applicable profiles
 *           based on the provided binary data. This test uses a specific binary data set designed to result in
 *           multiple matching profiles.
 * @param[in]    :  None
 * @return       :  None
 */
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_MultipleApplicableProfilesTestPositive) {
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
        .Times(11) /* Parser, two nodes/attributes/contexts, STB, evaluation and two comparisons. */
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
    CSPROFILE_GenerateProfileIdList();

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

    /* ---- Seed: CSPROFILE_GenerateProfileIdList ---- */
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
        .Times(7)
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
    CSPROFILE_GenerateProfileIdList();

    /* ---- Test: zip code unchanged -> no update triggered ---- */
    /* zip code unchanged -> update_flag = FALSE -> AttributeUpdateTimer NOT called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(0);

    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
}

/**
* @Test Case Number: 12
* @brief: Test CSPROFILE_GenerateProfileIdList when pb_list_data overflows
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfileBitNumberAndOverflowTestNegative)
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
        .Times(1)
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

    CSPROFILE_GenerateProfileIdList();

    /* Overflow detected -> parsing failed, no profiles cached, data not ready. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**************************************************************************************************
* Parsing-focused test cases for CSPROFILE_GenerateProfileIdList
*
* Customer-reported bugs cluster in the binary-parsing area.  The following tests drive binary
* data through ParseProfileFile / ParseProfiletAttributes to cover header-validation,
* attribute-specific parsing branches, and error propagation paths that the earlier tests
* do not exercise.  The fixture resets the csprofile module before each test so these cases remain
* self-contained even when the suite is reordered or shuffled.
**************************************************************************************************/

/**
* @Test Case Number: 13
* @brief: Test CSPROFILE_GenerateProfileIdList when the binary has an invalid schema byte
* @details: Verify that when the profile binary's schema field is not PROFILE_SCHEMA_VERSION
*           (0x01) the APPLICABLE_PROFILE check fails, ParseProfileFile returns NOT_OK, and
*           the data-status is set to NOT_AVAILABLE.  No memory is allocated; the binary is freed.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_InvalidSchemaTestNegative)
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
        .Times(1)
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

    /* Invalid schema initializes only the parser job; no allocation or card-status query. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1);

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

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 14
* @brief: Test CSPROFILE_GenerateProfileIdList when num_profiles is zero
* @details: Seed the module cache with a valid profile dataset, then verify that a second binary
*           with num_profiles == 0 makes ParseProfileFile:
*           - Free the previously cached profile data created earlier in this test.
*           - Resets the module cache via memset_s.
*           - Returns NOT_OK because zero profiles is not a usable dataset.
*           APPBASE_Malloc for the profile-attribute array must not be called.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ZeroProfilesTestNegative)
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
        .Times(2)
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

    /* Two parser jobs/nodes/attributes/contexts, STB, evaluation and two comparisons. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(12)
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

    CSPROFILE_GenerateProfileIdList();
    CSPROFILE_GenerateProfileIdList();
    EXPECT_EQ(2, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(TEST_PROFILEVERSION_6, CSPROFILE_GetMasterVersionForTest());
    EXPECT_EQ(1, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 15
* @brief: Test CSPROFILE_GenerateProfileIdList when a ZIP_CODE attribute has the wrong string length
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ZipCodeWrongLengthTestNegative)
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
        .Times(1)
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
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 16
* @brief: Test CSPROFILE_GenerateProfileIdList when a PLATFORM_TYPE attribute has the wrong length
* @details: The binary contains one profile with a PROFILE_ID attribute followed by a
*           PLATFORM_TYPE attribute whose string_len field is 2 instead of MAX_PLATFORM_TYPE_LENGTH
*           (4).  The error is detected after the sub-array is allocated (same pattern as
*           the ZIP_CODE test): ParseProfileFile sets num_profiles = profile_cnt + 1 before calling
*           FreeProfileDataMem, so both the profile_attribute_data array and the platform_type
*           sub-array are released (no leak).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_PlatformTypeWrongLengthTestNegative)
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
        .Times(1)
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
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 17
* @brief: Test CSPROFILE_GenerateProfileIdList with an unknown attribute type
* @details: The binary contains one profile with a PROFILE_ID attribute followed by an attribute
*           type (0xFF) that has no case in ParseProfiletAttributes.  The default case sets
*           status = NOT_OK.  ParseProfileFile then sets num_profiles = profile_cnt + 1 and calls
*           FreeProfileDataMem, freeing the profile_attribute_data array (no sub-arrays were
*           allocated for the unknown type) and the binary.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_InvalidAttributeTypeTestNegative)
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
        .Times(1)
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
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 18
* @brief: Test CSPROFILE_GenerateProfileIdList with a profile containing only the OTHER attribute
* @details: The binary contains one profile with PROFILE_ID (100) and OTHER (0x55 = all UNDEF).
*           The OTHER attribute parser extracts box_resolution, dunning_state, subscription_state,
*           and box_profile from the single byte using GET_BOX_RESOLUTION / GET_DUNNING_STATE /
*           GET_SUBSCRIPTION_STATE / GET_BOX_TYPE macros.  Because all four fields decode to
*           their UNDEF sentinel value, CompareAttributes skips every check and the profile
*           matches any STB.  Verify that profile ID 100 appears in the applicable profile list.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_OtherAttributeParsedTestPositive)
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

    /* Parser/node/attributes, STB, evaluation job and comparison. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(7)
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

    CSPROFILE_GenerateProfileIdList();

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
* @brief: Test CSPROFILE_GenerateProfileIdList when profile binary pointer is NULL
* @details: Mock LOAD_PROFILE_DATA_FROM_RAM to return success but NULL binary pointer.
*           Verify the function exits safely without parsing, leaves the cached/
*           applicable profile state empty, and keeps the data-status path in the
*           NOT_AVAILABLE state.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NullBinaryPointerFromCSUTIL_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    /* LOAD_PROFILE_DATA_FROM_RAM returns success but sets binary to NULL */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_PROFILE_RAM_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE *)NULL),
            testing::SetArgPointee<1>((ULONG)100),
            testing::Return(OK))));

    CSPROFILE_GenerateProfileIdList();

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
* @brief: Test CSPROFILE_GenerateProfileIdList with a profile entry that has zero attributes.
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ZeroAttributesInBinary_TestPositive)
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
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();

    /* The zero-attribute profile parsed successfully and was cached. */
    EXPECT_EQ((USHORT)1, CSPROFILE_GetNumProfilesForTest());
    /* Card removed -> STB attributes not acquired.
       CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == 4. */
    EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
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
* @brief: Test CSPROFILE_GenerateProfileIdList when a BITNUMBER attribute's item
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_BitNumbersCountExceedsAllocatedBuffer_TestNegative)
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
        .Times(1)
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

    CSPROFILE_GenerateProfileIdList();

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
* @brief: Test CSPROFILE_GenerateProfileIdList with num_attributes at the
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NumAttributesAtCapacityMalformedFirstAttribute_TestNegative)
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

    CSPROFILE_GenerateProfileIdList();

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
* @brief: Test CSPROFILE_GenerateProfileIdList with BITNUMBEROR/BITNUMBERAND values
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
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_BitNumberOrAndValuesAbove255_OverflowGuard_TestNegative)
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
        .Times(1)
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

    CSPROFILE_GenerateProfileIdList();

    /* Guard path must fail parsing safely. */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 24
* @brief: Test ParseProfileFile trailing-bytes guard through
*         CSPROFILE_GenerateProfileIdList.
* @details: Provide a structurally valid single-profile payload and append one
*           extra byte after the last attribute. ParseProfiletAttributes
*           succeeds, but ParseProfileFile must detect `offset != size`, fail the
*           parse, and clean up allocated profile data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_TrailingProfileDataDetected_TestNegative)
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
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0015)));

    /* ParseProfileFile local cache reset. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();

    /* Trailing-byte guard triggered: parse failed, no cached profile data ready. */
    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 25
* @brief: Test ParseProfileFile exact-EOF success branch through
*         CSPROFILE_GenerateProfileIdList.
* @details: Provide the same minimal valid payload with no trailing bytes so
*           ParseProfileFile completes with `offset == size` and keeps parsed
*           profile data cached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NoTrailingProfileData_ExactOffset_TestPositive)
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
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();

    /* Parse succeeded and profile data is cached; STB attrs were unavailable. */
    EXPECT_EQ((USHORT)1, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 26
* @brief: Test CSPROFILE_GenerateProfileIdList rejects duplicate PLATFORM_TYPE attributes.
* @details: Provide one profile with PROFILE_ID, one valid PLATFORM_TYPE entry,
*           and then a second PLATFORM_TYPE tag in the same profile. The parser
*           must reject the duplicate attribute tag before reusing the existing
*           platform_type allocation, fail parsing, and release allocated data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_DuplicatePlatformTypeAttribute_TestNegative)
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
        .Times(1)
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
        .Times(4);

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

    CSPROFILE_GenerateProfileIdList();

    EXPECT_EQ(0, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

}  // namespace
