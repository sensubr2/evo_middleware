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
 * owrparserTest.cpp
 * ============================
 *
 * @Author - Gemini Code Assist
 * @Created date - [30/05/2025]
 *
 * @brief This file contains the Test case implementation for AppEngine/code/recommendations/code/owrparser.c file.
 * It has UNIT test cases for OWRPARSER_GetMostViewedGenre.
 */

#include "owrparserMock.h" // For AppEngine_OwrParserMock and C function prototypes
#include "csprofileMock.h"      // For AppEngine_csprofileMock
#include "commercialiconMock.h" // For AppEngine_commercialiconMock
#include "dvbsimMock.h"         // For AppEngine_dvbsimMock
#include "ciscosafecMock.h"     // For ciscosafecMock


namespace {

class AppEngineOwrParserMocks
    : public ::testing::NiceMock<AppEngine_OwrParserMock>,
      public ::testing::NiceMock<AppEngine_commercialiconMock>,
      public ::testing::NiceMock<AppEngine_dvbsimMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<ciscosafecMock>
{
public:
    AppEngineOwrParserMocks() {}
    ~AppEngineOwrParserMocks() {}
};

class AppEngineOwrParserTest : public EvoBaseFixture<AppEngineOwrParserMocks>
{
public:
    SE_SERVICE_GENRE_RECORD* m_mock_se_genre_list_buffer;
    static const ULONG MOCK_BUFFER_SIZE = OWR_MAX_MVG_GENRE_COMBINATION * sizeof(SE_SERVICE_GENRE_RECORD);

    AppEngineOwrParserTest() : m_mock_se_genre_list_buffer(nullptr) {}

    void SetUp() override {
        // Allocate a buffer that APIMalloc can return
        m_mock_se_genre_list_buffer = (SE_SERVICE_GENRE_RECORD*)malloc(MOCK_BUFFER_SIZE);
        // Ensure it's cleared for predictable test behavior if needed by APPBASE_MemSet mock
        if (m_mock_se_genre_list_buffer) {
            memset(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE);
        }
    }

    void TearDown() override {
        if (m_mock_se_genre_list_buffer) {
            free(m_mock_se_genre_list_buffer);
            m_mock_se_genre_list_buffer = nullptr;
        }
    }

    // Helper to populate mock SE_SERVICE_GENRE_RECORD data
    void PopulateSeGenreListData(SE_SERVICE_GENRE_RECORD* buffer, USHORT num_to_populate, const std::vector<std::pair<UBYTE, UBYTE>>& data) {
        for (USHORT i = 0; i < num_to_populate && i < data.size(); ++i) {
            buffer[i].srv_genres[0] = data[i].first;
            buffer[i].srv_genres[1] = data[i].second;
            // buffer[i].rank, buffer[i].confidence_level can be set if relevant
        }
    }
};

} // namespace

/**************************************************************************************************
* Unit Test functions for OWRPARSER_GetMostViewedGenre function
*
* OWRPARSER_GetMostViewedGenre:
*       This function retrieves a list of most viewed genres based on specified criteria.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test OWRPARSER_GetMostViewedGenre when APIMalloc fails
* @details: Verify that if APIMalloc returns NULL, the function returns ERROR
*           and does not proceed with other API calls like SEQUERYAPI_GetList or APIFree.
* @param[in]    : genre_value (example: 10), include_filter_genre_value (example: TRUE)
* @param[inout] : genre_count (example: 5), mvg_genre_list (buffer)
* @return       : Expected status ERROR.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_APIMallocFailsTestNegative)
{
    UBYTE genre_value = 10;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[2] = {0}; // Output buffer
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS expected_status = ERROR;
    STATUS actual_status = ERROR;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(nullptr));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(testing::_, testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(testing::_))
        .Times(0);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
}

/**
* @Test Case Number: 2
* @brief: Test OWRPARSER_GetMostViewedGenre when SEQUERYAPI_GetList fails
* @details: Verify that if SEQUERYAPI_GetList returns an error, the function returns that error status,
*           frees the allocated memory, and updates genre_count_in_out to 0.
* @param[in]    : genre_value (example: 10), include_filter_genre_value (example: TRUE)
* @param[inout] : genre_count (example: 5), mvg_genre_list (buffer)
* @return       : Expected status from SEQUERYAPI_GetList (e.g., ERROR). genre_count_in_out becomes 0.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_SEQUERYAPIGetListFailsTestNegative)
{
    UBYTE genre_value = 112;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[2] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS sequery_fail_status = ERROR; // Example failure status
    STATUS actual_status = ERROR;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, 0, testing::_, m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(0), // num_items returned
            Return(sequery_fail_status)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, sequery_fail_status);
    EXPECT_EQ(genre_count_in_out, 0); // Should be set to 0 as per code logic on SEQUERYAPI_GetList failure path
}

/**
* @Test Case Number: 3
* @brief: Test OWRPARSER_GetMostViewedGenre when SEQUERYAPI_GetList returns OK but with zero items
* @details: Verify that if SEQUERYAPI_GetList returns OK but num_items is 0,
*           the function returns OK, genre_count_in_out becomes 0, and memory is freed.
* @param[in]    : genre_value (example: 10), include_filter_genre_value (example: TRUE)
* @param[inout] : genre_count (example: 5), mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out becomes 0.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_SEQUERYAPIGetListReturnsZeroItemsTestPositive)
{
    UBYTE genre_value = 10;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[2] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, 0, testing::_, m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(0), // num_items = 0
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 0);
}

/**
* @Test Case Number: 4
* @brief: Test OWRPARSER_GetMostViewedGenre with include_filter_genre_value = TRUE, finds matching sub-genres
* @details: SEQUERYAPI_GetList returns items, some of which match the main genre_value.
*           The function should populate mvg_list_buffer with the sub-genres of matching items.
* @param[in]    : genre_value = 20, include_filter_genre_value = TRUE
* @param[inout] : genre_count = 3, mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 2. mvg_list_buffer = {31, 32}.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_IncludeFilterTrue_MatchingSubGenresTestPositive)
{
    UBYTE genre_value_filter = 20;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[2] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;
    USHORT num_se_items = 0;

    std::vector<std::pair<UBYTE, UBYTE>> se_data = {
        {genre_value_filter, 31}, // Match
        {15, 35},                 // No match
        {genre_value_filter, 32}  // Match
    };

    num_se_items = static_cast<USHORT>(se_data.size());
    PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(
            testing::Pointee(testing::AllOf(
                testing::Field(&SE_LIST_PARAM::list_type, MOST_VIEWED_SERVICE_GENRE_HIERARCHY),
                testing::Field(&SE_LIST_PARAM::sort_order, DESCENDING),
                testing::Field(&SE_LIST_PARAM::sort_type, SE_LIST_SORT_TYPE_RANK),
                testing::Field(&SE_LIST_PARAM::filter, NON_RADIO_CHANNELS))),
            0, // start_index
            testing::_, // num_items (out)
            m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(num_se_items), // num_items returned by SEQUERYAPI_GetList
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 2); // Should find 2 matching sub-genres
    EXPECT_EQ(mvg_list_buffer[0], 31);
    EXPECT_EQ(mvg_list_buffer[1], 32);
}

/**
* @Test Case Number: 5
* @brief: Test OWRPARSER_GetMostViewedGenre with include_filter_genre_value = FALSE, finds unique non-matching main genres
* @details: SEQUERYAPI_GetList returns items. The function should populate mvg_list_buffer
*           with unique main genres that do not match genre_value_filter.
* @param[in]    : genre_value_filter = 20, include_filter_genre_value = FALSE
* @param[inout] : genre_count = 3, mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 2. mvg_list_buffer = {25, 28}.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_IncludeFilterFalse_UniqueNonMatchingMainGenresTestPositive)
{
    UBYTE genre_value_filter = 20;
    UBYTE include_filter = FALSE;
    UBYTE mvg_list_buffer[2] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;
    USHORT num_se_items = 0;

    std::vector<std::pair<UBYTE, UBYTE>> se_data = {
        {15, 35},                 // Non-match, add 15
        {genre_value_filter, 31}, // Match, skip
        {8, 38}                  // Non-match, add 8
    };

    num_se_items = static_cast<USHORT>(se_data.size());

    PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, 0, testing::_, m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(num_se_items),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 2); // Should find 2 unique non-matching main genres
    EXPECT_EQ(mvg_list_buffer[0], 15);
    EXPECT_EQ(mvg_list_buffer[1], 8);
}

/**
* @Test Case Number: 6
* @brief: Test OWRPARSER_GetMostViewedGenre preserves returned category order
*         for equal-rank genres.
* @details: SEQUERYAPI_GetList returns MOST_VIEWED_SERVICE_GENRE items in the
*           sequence produced by StatEngine for equal-rank genres. The parser
*           must preserve that order instead of reordering by genre value.
* @param[in]    : genre_value_filter = 30, include_filter_genre_value = FALSE
* @param[inout] : genre_count = 2, mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 2.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_IncludeFilterFalse_PreservesEqualRankGenreSequenceTestPositive)
{
   UBYTE genre_value_filter = 30;
   UBYTE include_filter = FALSE;
   UBYTE mvg_list_buffer[2] = {0};
   UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
   STATUS expected_status = OK;
   STATUS actual_status = ERROR;
   USHORT num_se_items = 0;

   std::vector<std::pair<UBYTE, UBYTE>> se_data = {
       {20, 0}, // First equal-rank genre returned by StatEngine
       {10, 0}  // Second equal-rank genre has lower value but must stay second
   };

   num_se_items = static_cast<USHORT>(se_data.size());

   PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

   EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
       .Times(1)
       .WillOnce(Return(m_mock_se_genre_list_buffer));
   EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
       .Times(1)
       .WillOnce(Return(OK));

   EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(
           testing::Pointee(testing::AllOf(
               testing::Field(&SE_LIST_PARAM::list_type, MOST_VIEWED_SERVICE_GENRE),
               testing::Field(&SE_LIST_PARAM::sort_order, DESCENDING),
               testing::Field(&SE_LIST_PARAM::sort_type, SE_LIST_SORT_TYPE_RANK),
               testing::Field(&SE_LIST_PARAM::filter, NON_RADIO_CHANNELS))),
           0,
           testing::_,
           m_mock_se_genre_list_buffer))
       .Times(1)
       .WillOnce(testing::DoAll(
           testing::SetArgPointee<2>(num_se_items),
           Return(OK)));

   EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
       .Times(1);

   actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

   EXPECT_EQ(actual_status, expected_status);
   EXPECT_EQ(genre_count_in_out, 2);
   EXPECT_EQ(mvg_list_buffer[0], 20);
   EXPECT_EQ(mvg_list_buffer[1], 10);
}

/**
* @Test Case Number: 7
* @brief: Test OWRPARSER_GetMostViewedGenre preserves returned sub-genre order
*         for equal-rank hierarchy items.
* @details: SEQUERYAPI_GetList returns MOST_VIEWED_SERVICE_GENRE_HIERARCHY items
*           in StatEngine watch order for equal-rank entries. The parser must
*           preserve that sub-genre order without re-sorting by sub-genre value.
* @param[in]    : genre_value_filter = 20, include_filter_genre_value = TRUE
* @param[inout] : genre_count = 2, mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 2.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_IncludeFilterTrue_PreservesEqualRankSubGenreSequenceTestPositive)
{
    UBYTE genre_value_filter = 20;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[2] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;
    USHORT num_se_items = 0;

    std::vector<std::pair<UBYTE, UBYTE>> se_data = {
        {20, 40}, // First equal-rank hierarchy item in watch order
        {20, 30}  // Second equal-rank hierarchy item must remain second
    };

    num_se_items = static_cast<USHORT>(se_data.size());

    PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(
            testing::Pointee(testing::AllOf(
                testing::Field(&SE_LIST_PARAM::list_type, MOST_VIEWED_SERVICE_GENRE_HIERARCHY),
                testing::Field(&SE_LIST_PARAM::sort_order, DESCENDING),
                testing::Field(&SE_LIST_PARAM::sort_type, SE_LIST_SORT_TYPE_RANK),
                testing::Field(&SE_LIST_PARAM::filter, NON_RADIO_CHANNELS))),
            0,
            testing::_,
            m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(num_se_items),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 2);
    EXPECT_EQ(mvg_list_buffer[0], 40);
    EXPECT_EQ(mvg_list_buffer[1], 30);
}

/**
* @Test Case Number: 8
* @brief: Test OWRPARSER_GetMostViewedGenre where input genre_count limits the output
* @details: SEQUERYAPI_GetList returns many matching items, but the input genre_count_in_out is small,
*           limiting the number of genres written to mvg_list_buffer.
* @param[in]    : genre_value_filter = 20, include_filter_genre_value = TRUE
* @param[inout] : genre_count = 1 (limits output), mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 1. mvg_list_buffer = {31}.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_InputGenreCountLimitsOutputTestPositive)
{
    UBYTE genre_value_filter = 20;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[1] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer); // Input limit
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;
    USHORT num_se_items = 0;

    std::vector<std::pair<UBYTE, UBYTE>> se_data = {
        {genre_value_filter+1, 31}, // Match
        {genre_value_filter, 32}, // Match
        {genre_value_filter, 33}  // Match
    };

    num_se_items = static_cast<USHORT>(se_data.size());

    PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, 0, testing::_, m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(num_se_items),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 1); // Limited by input
    EXPECT_EQ(mvg_list_buffer[0], 31);
}

/**
* @Test Case Number: 9
* @brief: Test OWRPARSER_GetMostViewedGenre where num_items from SEQUERYAPI_GetList limits the output
* @details: Input genre_count_in_out is large, but SEQUERYAPI_GetList returns fewer items.
* @param[in]    : genre_value_filter = 20, include_filter_genre_value = TRUE
* @param[inout] : genre_count = 5 (large), mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 1. mvg_list_buffer = {31}.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_SeListNumItemsLimitsOutputTestPositive)
{
    UBYTE genre_value_filter = 20;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[5] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer); // Large input
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;
    USHORT num_se_items = 0; // SEQUERYAPI_GetList returns only 1 item

    std::vector<std::pair<UBYTE, UBYTE>> se_data = {
        {genre_value_filter, 31} // Match
    };

    num_se_items = static_cast<USHORT>(se_data.size());

    PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, 0, testing::_, m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(num_se_items),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 1); // Limited by SEQUERYAPI_GetList num_items
    EXPECT_EQ(mvg_list_buffer[0], 31);
}

/**
* @Test Case Number: 10
* @brief: Test OWRPARSER_GetMostViewedGenre with include_filter_genre_value = TRUE, but no items match genre_value_filter
* @details: SEQUERYAPI_GetList returns items, but none of them match the main genre_value_filter.
* @param[in]    : genre_value_filter = 20, include_filter_genre_value = TRUE
* @param[inout] : genre_count = 3, mvg_genre_list (buffer)
* @return       : Expected status OK. genre_count_in_out = 0.
**/
TEST_F(AppEngineOwrParserTest, OWRPARSER_GetMostViewedGenre_IncludeFilterTrue_NoMatchingMainGenresTestPositive)
{
    UBYTE genre_value_filter = 30;
    UBYTE include_filter = TRUE;
    UBYTE mvg_list_buffer[2] = {0};
    UBYTE genre_count_in_out = sizeof(mvg_list_buffer);
    STATUS expected_status = OK;
    STATUS actual_status = ERROR;
    USHORT num_se_items = 0;

    std::vector<std::pair<UBYTE, UBYTE>> se_data = {
        {25, 35}, // No match
        {28, 38}  // No match
    };

    num_se_items = static_cast<USHORT>(se_data.size());

    PopulateSeGenreListData(m_mock_se_genre_list_buffer, num_se_items, se_data);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(m_mock_se_genre_list_buffer));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), APPBASE_MemSet(m_mock_se_genre_list_buffer, 0, MOCK_BUFFER_SIZE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, 0, testing::_, m_mock_se_genre_list_buffer))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(num_se_items),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(m_mock_se_genre_list_buffer))
        .Times(1);

    actual_status = OWRPARSER_GetMostViewedGenre(genre_value_filter, include_filter, &genre_count_in_out, mvg_list_buffer);

    EXPECT_EQ(actual_status, expected_status);
    EXPECT_EQ(genre_count_in_out, 0); // No matching items found
}

TEST_F(AppEngineOwrParserTest, OWRPARSER_ProcessSwimlaneManifest_ExcludeUnsupportedServiceMaskFromMvcList)
{
    static UBYTE mock_manifest[] = "{}";
    char diagnostics_buffer[128] = {0};
    SE_SERVICE_RECORD mvc_service_list[OWR_MAX_MVC_SERVICES] = {};
    const SERVICE_TYPE service_type = static_cast<SERVICE_TYPE>(1);
    const SERVICE_TYPE_MASK service_mask = SERV_TYPE_MASK_HEVC_DIGITAL_TV;
    const ULONG supported_service_mask = SERV_TYPE_MASK_DIGITAL_RADIO;
    STATUS actual_status = ERROR;
    std::vector<SE_SERVICE_GENRE_RECORD> mvg_genre_vec(OWR_MAX_MVG_SERVICES);

    mvc_service_list[0].serv_ref.service_id = 100;
    mvc_service_list[0].serv_ref.transport_stream_id = 200;
    mvc_service_list[0].serv_ref.original_network_id = 300;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([&mvc_service_list](SE_LIST_PARAM*, USHORT, USHORT* num_items, void* memory) -> STATUS {
            memcpy(memory, mvc_service_list, sizeof(SE_SERVICE_RECORD));
            *num_items = 1;
            return OK;
        }))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>(static_cast<USHORT>(0)), Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>(static_cast<USHORT>(0)), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SDBMAdapter_GetHandle())
        .Times(1)
        .WillOnce(Return((SDBM_CLIENT_HANDLE)0));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SDBM_API_IsServiceRefIsInDb(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(static_cast<BOOLEAN>(TRUE)),
            testing::SetArgPointee<3>(static_cast<USHORT>(0)),
            Return(OK)));

#ifdef EVOC_TARGET_ENABLED
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), ENGAPIDvbSimGetServiceType(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(service_type),
            Return(OK)));
#else
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_GetDvbServiceInfoByLocator(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([service_type](DVB_SERVICE_INFO *serv_info, LOCATOR *locator, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type) -> STATUS {
            (void)locator;
            (void)db_type;
            *serv_info = {};
            serv_info->serv_type = service_type;
            *is_sdt_info_available = static_cast<BOOLEAN>(TRUE);
            return OK;
        }));
#endif

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_ServTypeMaskFromServType(service_type))
        .Times(1)
        .WillOnce(Return(service_mask));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), CLIENT_GetOWRDVBServiceFilterMask(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(supported_service_mask),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(Return(mvg_genre_vec.data()));

    actual_status = OWRPARSER_ProcessSwimlaneManifest(mock_manifest, sizeof(mock_manifest));
    EXPECT_EQ(actual_status, OK);

    OWRPARSER_GetDiagnosticsData(reinterpret_cast<UBYTE*>(diagnostics_buffer), sizeof(diagnostics_buffer));
    EXPECT_EQ(diagnostics_buffer[0], '0');
    EXPECT_EQ(strstr(diagnostics_buffer, "-100"), nullptr);
}

TEST_F(AppEngineOwrParserTest, OWRPARSER_ProcessSwimlaneManifest_IncludeSupportedServiceMaskInMvcList)
{
    static UBYTE mock_manifest[] = "{}";
    char diagnostics_buffer[128] = {0};
    SE_SERVICE_RECORD mvc_service_list[OWR_MAX_MVC_SERVICES] = {};
    const SERVICE_TYPE service_type = static_cast<SERVICE_TYPE>(1);
    const SERVICE_TYPE_MASK service_mask = SERV_TYPE_MASK_DIGITAL_RADIO;
    const ULONG supported_service_mask = SERV_TYPE_MASK_DIGITAL_RADIO;
    STATUS actual_status = ERROR;
    std::vector<SE_SERVICE_GENRE_RECORD> mvg_genre_vec(OWR_MAX_MVG_SERVICES);

    mvc_service_list[0].serv_ref.service_id = 100;
    mvc_service_list[0].serv_ref.transport_stream_id = 200;
    mvc_service_list[0].serv_ref.original_network_id = 300;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SEQUERYAPI_GetList(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([&mvc_service_list](SE_LIST_PARAM*, USHORT, USHORT* num_items, void* memory) -> STATUS {
            memcpy(memory, mvc_service_list, sizeof(SE_SERVICE_RECORD));
            *num_items = 1;
            return OK;
        }))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>(static_cast<USHORT>(0)), Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>(static_cast<USHORT>(0)), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SDBMAdapter_GetHandle())
        .Times(1)
        .WillOnce(Return((SDBM_CLIENT_HANDLE)0));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SDBM_API_IsServiceRefIsInDb(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(static_cast<BOOLEAN>(TRUE)),
            testing::SetArgPointee<3>(static_cast<USHORT>(0)),
            Return(OK)));

#ifdef EVOC_TARGET_ENABLED
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), ENGAPIDvbSimGetServiceType(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(service_type),
            Return(OK)));
#else
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_GetDvbServiceInfoByLocator(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([service_type](DVB_SERVICE_INFO *serv_info, LOCATOR *locator, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type) -> STATUS {
            (void)locator;
            (void)db_type;
            *serv_info = {};
            serv_info->serv_type = service_type;
            *is_sdt_info_available = static_cast<BOOLEAN>(TRUE);
            return OK;
        }));
#endif

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_ServTypeMaskFromServType(service_type))
        .Times(1)
        .WillOnce(Return(service_mask));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), CLIENT_GetOWRDVBServiceFilterMask(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(supported_service_mask),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(Return(mvg_genre_vec.data()));

    actual_status = OWRPARSER_ProcessSwimlaneManifest(mock_manifest, sizeof(mock_manifest));
    EXPECT_EQ(actual_status, OK);

    OWRPARSER_GetDiagnosticsData(reinterpret_cast<UBYTE*>(diagnostics_buffer), sizeof(diagnostics_buffer));
    EXPECT_EQ(diagnostics_buffer[0], '1');
    EXPECT_NE(strstr(diagnostics_buffer, "-100"), nullptr);
}
