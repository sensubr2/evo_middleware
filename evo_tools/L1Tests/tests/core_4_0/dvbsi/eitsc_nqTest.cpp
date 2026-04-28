/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include <gtest/gtest.h>
#include <memory>
#include <cstring>

#include "eitsc_nqMock.h"
#include "apisienq.h"

/*
 * Forward declarations for functions that are defined in eitsc_nq.c but
 * whose headers pull in incompatible dependency chains in the test build.
 * All types used below are already visible via eitsc_nqMock.h / apisienq.h.
 */
#ifdef __cplusplus
extern "C" {
#endif

/* From si_nq.h */
STATUS DVBSI_SchEventDescription(const DVB_EVENT_REF *dvb_event_ref,
        NDS_TIME *date_time, UBYTE *event_description,
        UBYTE *max_size, BOOLEAN time_search);
STATUS DVBSI_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref,
        NDS_TIME *date_time, UBYTE *event_description,
        USHORT *max_size, BOOLEAN time_search);

/* From eitevent.h */
STATUS RepeatInfo(UBYTE *extended_info, UBYTE *num_repeat_info,
        EVENT_REPEAT_INFO *event_repeat_info);
STATUS RecordReplayAccessInfo(UBYTE *extended_info,
        UBYTE *access_info, UBYTE num_bytes);
void SeriesInfo(UBYTE *extended_info, CRID_INFO *crid_info);

/* From cal_common.h – pure arithmetic helpers */
ULONG LimitServiceCount(ULONG required_num_of_services,
        ULONG num_of_services_in_resp);
ULONG LimitEventCount(ULONG required_num_of_events,
        ULONG num_of_events_in_resp);

/* DVBSI_SchEventServiceGroup is the internal implementation called by
 * APISchEventServiceGroup.  It is declared in the compilation unit but
 * not exposed via any header that can be included here without pulling in
 * an incompatible dependency chain. */
STATUS DVBSI_SchEventServiceGroup(SERVICE_REF *service_reference,
        UBYTE present_following, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events, BOOLEAN use_on_demand_requests);

/* ProcessSchGetEventInfoByEventIdCache uses TIME_STAMP (= uint32_t).
 * Declared with the underlying type to avoid pulling in rtc.h. */
STATUS ProcessSchGetEventInfoByEventIdCache(
        DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info,
        BOOLEAN monitor_type,
        unsigned int event_start_time,
        ULONG event_duration);

/* ProcessSchGetEventInfoForEventIdList is declared in si_nq.h but that
 * header pulls in incompatible types. */
STATUS ProcessSchGetEventInfoForEventIdList(
        USHORT *event_id_list, USHORT *num_events,
        SERVICE_REF *service_ref, USHORT max_length,
        GENRE_SCH_GRID_LIST *event_info_grid_list);

#ifdef __cplusplus
}
#endif

namespace {

class EitscNqMocks : public ::testing::NiceMock<Core_4_0_Dvbsi_EitscNqMock>
{
};

class Core_4_0_Dvbsi_EitscNqTest : public EvoBaseFixture<EitscNqMocks>
{
protected:
    DVB_EVENT_REF event_ref_ {};
    GENRE_SCH_GRID_EVENT event_info_ {};
    std::unique_ptr<UBYTE[]> event_name_;
    static constexpr UBYTE kEventNameMaxSize = 32U;
    static constexpr USHORT kExtMaxSize = 256U;

    void SetUp() override
    {
        event_ref_.service_id = 100U;
        event_ref_.transport_stream_id = 101U;
        event_ref_.original_network_id = 102U;
        event_ref_.event_id = 103U;
        event_name_ = std::make_unique<UBYTE[]>(kEventNameMaxSize);
        memset(event_name_.get(), 0xAB, kEventNameMaxSize);
        event_info_.event_name = event_name_.get();
    }
};

} // namespace

/* =========================================================================
 * Tests for APISchGetEventInfoByEventId (original 4 tests)
 * ========================================================================*/

/**
* @Test Case Number: 1

* @brief: Validate APISchGetEventInfoByEventId on successful event lookup.
* @details: Verifies the API returns OK when the schedule table can be opened
*           and event information is found in normal EIT data.
* @param[in]    : Valid DVB_EVENT_REF, event buffer and max size.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_ReturnsOkWhenEventFound_TestPositive)
{
#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetEventByEventId(::testing::_, &event_info_,
            event_ref_.event_id, kEventNameMaxSize))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_, ::testing::_,
            ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK, APISchGetEventInfoByEventId(
        &event_ref_, &event_info_, kEventNameMaxSize));
#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_EQ(0, event_info_.event_name[0]);
#endif
}

/**
* @Test Case Number: 2

* @brief: Validate APISchGetEventInfoByEventId when event lookup fails.
* @details: Verifies the API returns NOT_OK when event lookup fails in the
*           only available sub-table and no additional sub-table is found.
* @param[in]    : Valid DVB_EVENT_REF, event buffer and max size.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_ReturnsNotOkWhenEventNotFound_TestNegative)
{
#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetEventByEventId(::testing::_, &event_info_,
            event_ref_.event_id, kEventNameMaxSize))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateNextEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_, ::testing::_,
            ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
#endif
    EXPECT_EQ(NOT_OK,
        APISchGetEventInfoByEventId(&event_ref_, &event_info_,
            kEventNameMaxSize));
}

/**
* @Test Case Number: 3
* @brief: Validate APISchGetEventInfoByEventId parameter validation path.
* @details: Verifies the API returns NOT_OK when event_info is NULL and
*           does not attempt database operations.
* @param[in]    : Valid DVB_EVENT_REF and NULL event_info.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_ReturnsNotOkWhenEventInfoIsNull_TestNegative)
{
    EXPECT_EQ(NOT_OK,
        APISchGetEventInfoByEventId(&event_ref_, nullptr,
            kEventNameMaxSize));
}

/* =========================================================================
 * Tests for APIRetrieveExtendedEventInfo
 * ========================================================================*/

/**
* @Test Case Number: 4

* @brief: APIRetrieveExtendedEventInfo returns ILLEGAL_FEATURE without flag.
* @details: Without DVB_EXTENDED_INFO_SUPPORT, the function returns
*           ILLEGAL_FEATURE irrespective of the provided parameters,
*           whether called with valid pointers or all-null pointers.
* @param[in]    : Valid DVB_EVENT_REF and desc buffer; then all nulls.
* @return       : ILLEGAL_FEATURE
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIRetrieveExtendedEventInfo_ReturnsIllegalFeature_TestNegative)
{
    UBYTE desc[64] = {0};
    USHORT max_sz = 64U;

    EXPECT_EQ(ILLEGAL_FEATURE,
        APIRetrieveExtendedEventInfo(&event_ref_, nullptr,
            desc, &max_sz, FALSE));

    EXPECT_EQ(ILLEGAL_FEATURE,
        APIRetrieveExtendedEventInfo(nullptr, nullptr,
            nullptr, nullptr, FALSE));
}

/* =========================================================================
 * Tests for APISchEventExtendedInfo
 * ========================================================================*/

/**
* @Test Case Number: 5

* @brief: APISchEventExtendedInfo returns ILLEGAL_FEATURE without flag.
* @details: Without DVB_EXTENDED_INFO_SUPPORT, the function unconditionally
*           returns ILLEGAL_FEATURE, whether called with valid pointers or
*           all-null pointers.
* @param[in]    : Valid DVB_EVENT_REF and desc buffer; then all nulls.
* @return       : ILLEGAL_FEATURE
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchEventExtendedInfo_ReturnsIllegalFeature_TestNegative)
{
    UBYTE desc[64] = {0};
    USHORT max_sz = 64U;

    EXPECT_EQ(ILLEGAL_FEATURE,
        APISchEventExtendedInfo(&event_ref_, nullptr,
            desc, &max_sz, FALSE));

    EXPECT_EQ(ILLEGAL_FEATURE,
        APISchEventExtendedInfo(nullptr, nullptr,
            nullptr, nullptr, FALSE));
}

/* =========================================================================
 * Tests for APIGetExtendedEventInfo (parameter validation)
 * ========================================================================*/

/**
* @Test Case Number: 6

* @brief: APIGetExtendedEventInfo returns INVALID_PARAMETER for any null pointer.
* @details: Verifies the API validates each pointer argument and returns
*           INVALID_PARAMETER without accessing the database when either
*           service_reference or event_info is NULL.
* @param[in]    : NULL service_reference; then NULL event_info.
* @return       : INVALID_PARAMETER
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetExtendedEventInfo_ReturnsInvalidParamWhenNullParam_TestNegative)
{
    EXTENDED_EVENT_INFO ext_info {};
    UBYTE synopsis[64] = {0};
    ext_info.event_synopsis = synopsis;
    ext_info.event_synopsis_length = 0U;
    ext_info.event_title = nullptr;
    ext_info.event_title_length = 0U;

    EXPECT_EQ(INVALID_PARAMETER,
        APIGetExtendedEventInfo(nullptr, event_ref_.event_id,
            &ext_info));

    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;

    EXPECT_EQ(INVALID_PARAMETER,
        APIGetExtendedEventInfo(&service_ref,
            event_ref_.event_id, nullptr));
}

/* =========================================================================
 * Tests for APIGetEventRepeatInfo (parameter validation)
 * ========================================================================*/

/**
* @Test Case Number: 7

* @brief: APIGetEventRepeatInfo returns INVALID_PARAMETER for any null pointer.
* @details: Verifies that when any of event_reference, num_repeat_info, or
*           event_repeat_info is NULL the API immediately returns
*           INVALID_PARAMETER without querying the database.
* @param[in]    : NULL event_reference; then NULL num_repeat_info; then NULL event_repeat_info.
* @return       : INVALID_PARAMETER
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetEventRepeatInfo_ReturnsInvalidParamWhenNullParam_TestNegative)
{
    UBYTE num_repeat = 0U;
    EVENT_REPEAT_INFO repeat_info {};

    EXPECT_EQ(INVALID_PARAMETER,
        APIGetEventRepeatInfo(nullptr, &num_repeat, &repeat_info));

    EXPECT_EQ(INVALID_PARAMETER,
        APIGetEventRepeatInfo(&event_ref_, nullptr, &repeat_info));

    EXPECT_EQ(INVALID_PARAMETER,
        APIGetEventRepeatInfo(&event_ref_, &num_repeat, nullptr));
}

/* =========================================================================
 * Tests for APISignupResSetJITWindow
 * ========================================================================*/

/**
* @Test Case Number: 8

* @brief: APISignupResSetJITWindow propagates return value from SetJITWindow.
* @details: Verifies that the API delegates to SetJITWindow and correctly
*           propagates both OK (on success) and NOT_OK (on failure) from the
*           underlying call.
* @param[in]    : Valid jit_search_window value (3600); then zero value.
* @return       : OK; then NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISignupResSetJITWindow_PropagatesReturnValue_TestPositive)
{
    const ULONG kWindow = 3600UL;
    const ULONG kWindowFail = 0UL;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        SetJITWindow(kWindow))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        SetJITWindow(kWindowFail))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(OK, APISignupResSetJITWindow(kWindow));
    EXPECT_EQ(NOT_OK, APISignupResSetJITWindow(kWindowFail));
}

/* =========================================================================
 * Tests for APISignupResSetQuickSearchInterval
 * ========================================================================*/

/**
* @Test Case Number: 9

* @brief: APISignupResSetQuickSearchInterval propagates return value from delegate.
* @details: Verifies the API delegates to SetQuickSearchInterval and correctly
*           propagates both OK (on success) and NOT_OK (on failure) from the
*           underlying call.
* @param[in]    : Valid search_interval value (30); then zero value.
* @return       : OK; then NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISignupResSetQuickSearchInterval_PropagatesReturnValue_TestPositive)
{
    const ULONG kInterval = 30UL;
    const ULONG kIntervalFail = 0UL;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        SetQuickSearchInterval(kInterval))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        SetQuickSearchInterval(kIntervalFail))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(OK, APISignupResSetQuickSearchInterval(kInterval));
    EXPECT_EQ(NOT_OK, APISignupResSetQuickSearchInterval(kIntervalFail));
}

/* =========================================================================
 * Tests for DVBSI_SchEventDescription (time_search = FALSE)
 * ========================================================================*/

/**
* @Test Case Number: 10

* @brief: DVBSI_SchEventDescription returns ERROR when a required pointer is NULL.
* @details: Verifies that when event_description is NULL or when max_size is
*           NULL the function skips all database calls and returns ERROR
*           (or NOT_OK in the CDB path).
* @param[in]    : NULL event_description with valid max_size; then valid desc
*                 with NULL max_size.
* @return       : ERROR (non-CDB) / NOT_OK (CDB)
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_ReturnsErrorWhenNullParam_TestNegative)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_EQ(static_cast<STATUS>(ERROR),
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            nullptr, &max_sz, FALSE));
    EXPECT_EQ(static_cast<STATUS>(ERROR),
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, nullptr, FALSE));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(2)
        .WillRepeatedly(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            nullptr, &max_sz, FALSE));
    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, nullptr, FALSE));
#endif
}


/**
* @Test Case Number: 11

* @brief: DVBSI_SchEventDescription returns OK when synopsis is found.
* @details: Verifies the full non-time-search success path: table opens,
*           first sub-table is located, normal data is locked, synopsis is
*           retrieved, and the function returns OK.
* @param[in]    : Valid DVB_EVENT_REF, description buffer, non-zero max_size.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_ReturnsOkWhenSynopsisFound_TestPositive)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetSynopsis(::testing::_, ::testing::_, event_ref_.event_id,
            &max_sz, desc))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/* =========================================================================
 * Tests for APISchEventDescription
 * ========================================================================*/

/**
* @Test Case Number: 12

* @brief: APISchEventDescription returns OK when synopsis found.
* @details: Validates that APISchEventDescription correctly delegates to
*           DVBSI_SchEventDescription and returns OK on success.
* @param[in]    : Valid DVB_EVENT_REF, description buffer, non-zero max_size.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchEventDescription_ReturnsOkWhenDescriptionFound_TestPositive)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetSynopsis(::testing::_, ::testing::_, event_ref_.event_id,
            &max_sz, desc))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        APISchEventDescription(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/* =========================================================================
 * ========================================================================*/

/**
* @Test Case Number: 13

* @brief: DVBSI_GetDVBExtendedEventInfo returns NOT_OK for null event ref.
* @details: Verifies the function immediately returns NOT_OK when the
*           dvb_event_ref pointer is NULL.
* @param[in]    : NULL dvb_event_ref, valid description buffer and max_size.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_GetDVBExtendedEventInfo_ReturnsNotOkWhenEventRefIsNull_TestNegative)
{
    UBYTE desc[64] = {0};
    USHORT max_sz = 64U;

    EXPECT_EQ(NOT_OK,
        DVBSI_GetDVBExtendedEventInfo(nullptr, nullptr,
            desc, &max_sz, FALSE));
}

/**
* @Test Case Number: 14

* @brief: DVBSI_GetDVBExtendedEventInfo returns OK when extended info found.
* @details: Verifies the non-time-search success path: table opens, first
*           sub-table is located, normal data locked, GetDVBExtendedInfo
*           succeeds, and function returns OK.
* @param[in]    : Valid DVB_EVENT_REF, description buffer, non-zero max_size.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_GetDVBExtendedEventInfo_ReturnsOkWhenExtInfoFound_TestPositive)
{
    UBYTE desc[64] = {0};
    USHORT max_sz = 64U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetDVBExtendedInfo(::testing::_, ::testing::_,
            event_ref_.event_id, &max_sz, desc))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        DVBSI_GetDVBExtendedEventInfo(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/* =========================================================================
 * Tests for APIGetExtendedEventInfo (positive and negative flow)
 * ========================================================================*/


/**
* @Test Case Number: 15

* @brief: APIGetExtendedEventInfo returns OK when event found in EIT data.
* @details: Verifies the full success flow through ProcessSchGetExtendedEventInfo:
*           OpenTable, LocateFirstEitScSubTable, LockEitSubtableData,
*           GetExtendedEventInfo, UnlockEitSubtableData, CloseTable.
* @param[in]    : Valid SERVICE_REF, event_id, and EXTENDED_EVENT_INFO.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetExtendedEventInfo_ReturnsOkWhenEventFound_TestPositive)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    service_ref.transport_stream_id = event_ref_.transport_stream_id;
    service_ref.original_network_id = event_ref_.original_network_id;

    EXTENDED_EVENT_INFO ext_info {};
    ext_info.event_synopsis = nullptr;
    ext_info.event_synopsis_length = 0U;
    ext_info.event_title = nullptr;
    ext_info.event_title_length = 0U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetExtendedEventInfo(::testing::_, &ext_info,
            event_ref_.event_id))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetExtendedEventInfo(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        APIGetExtendedEventInfo(&service_ref, event_ref_.event_id,
            &ext_info));
}

/* =========================================================================
 * ========================================================================*/

/**
* @Test Case Number: 16

* @brief: APISchGetSeriesCridInfo returns ILLEGAL_FEATURE without SERIES_LINK.
* @details: When SERIES_LINK is not defined at compile time, the underlying
*           ProcessSchSeriesIdentifier returns ILLEGAL_FEATURE unconditionally,
*           regardless of whether crid_info is valid or NULL.
* @param[in]    : Valid DVB_EVENT_REF with valid CRID_INFO; then with NULL crid_info.
* @return       : ILLEGAL_FEATURE
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetSeriesCridInfo_ReturnsIllegalFeature_TestNegative)
{
    CRID_INFO crid_info {};

    EXPECT_EQ(ILLEGAL_FEATURE,
        APISchGetSeriesCridInfo(event_ref_, &crid_info));

    EXPECT_EQ(ILLEGAL_FEATURE,
        APISchGetSeriesCridInfo(event_ref_, nullptr));
}

/* =========================================================================
 * Tests for APIGetEventRepeatInfo (parameter validation and failure)
 * ========================================================================*/

/* =========================================================================
 * ========================================================================*/

/**
* @Test Case Number: 17

* @brief: RepeatInfo returns DATA_NOT_AVAILABLE when no masks are set.
* @details: Verifies that with a zero content_tag (no UPID, SERIES, PUSH,
*           PULL, or REPEAT_INFO masks set) the function returns
*           DATA_NOT_AVAILABLE without calling any external utilities.
* @param[in]    : extended_info with content_tag=0, valid output pointers.
* @return       : DATA_NOT_AVAILABLE
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        RepeatInfo_ReturnsDataNotAvailableWhenNoMasksSet_TestNegative)
{
    UBYTE extended_info[16] = {0};  /* content_tag = 0x00, no masks set */
    UBYTE num_repeat = 0U;
    EVENT_REPEAT_INFO repeat_info {};

    EXPECT_EQ(static_cast<STATUS>(DATA_NOT_AVAILABLE),
        RepeatInfo(extended_info, &num_repeat, &repeat_info));
}

/* =========================================================================
 * Tests for RecordReplayAccessInfo (pure algorithm)
 * ========================================================================*/

/**
* @Test Case Number: 18

* @brief: RecordReplayAccessInfo returns NOT_OK when no record-replay mask.
* @details: Verifies that with a content_tag of 0x00 (RECORD_REPLAY_INFO_MASK
*           not set) the function sets access_info pointer to NULL and returns
*           NOT_OK.
* @param[in]    : extended_info with content_tag=0, valid access_info buffer.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        RecordReplayAccessInfo_ReturnsNotOkWhenNoRecordReplayMask_TestPositive)
{
    UBYTE extended_info[16] = {0};  /* content_tag = 0x00 */
    UBYTE access_info[8] = {0};
    const UBYTE kNumBytes = 8U;

    EXPECT_EQ(NOT_OK,
        RecordReplayAccessInfo(extended_info, access_info, kNumBytes));
}

/* =========================================================================
 * Tests for SeriesInfo (pure algorithm)
 * ========================================================================*/

/**
* @Test Case Number: 19

* @brief: SeriesInfo sets all CRID fields to zero when no masks are set.
* @details: With content_tag=0 (no UPID_MASK or SERIES_MASK) the function
*           performs no external utility calls and zeroes out the CRID fields
*           in the output structure.
* @param[in]    : extended_info with content_tag=0, valid CRID_INFO output.
* @return       : void (output fields verified)
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        SeriesInfo_SetsZeroOutputWhenNoMasksSet_TestPositive)
{
    UBYTE extended_info[16] = {0};  /* content_tag = 0x00 */
    CRID_INFO crid_info {};
    crid_info.series_id = 0xFFFFU;
    crid_info.upid = 0xFFFFFFFFUL;

    SeriesInfo(extended_info, &crid_info);

    EXPECT_EQ(0U, crid_info.series_id);
    EXPECT_EQ(0UL, crid_info.upid);
    EXPECT_EQ(0U, crid_info.series_exp_date);
    EXPECT_EQ(0U, crid_info.upid_exp_date);
}

/* =========================================================================
 * Tests for APISchCheckEvGroup
 * ========================================================================*/

/**
* @Test Case Number: 20

* @brief: APISchCheckEvGroup returns ILLEGAL_PARAMETER for invalid group type.
* @details: Verifies that when group_type is neither P_GROUP nor S_GROUP, the
*           function returns ILLEGAL_PARAMETER without calling any database
*           functions.
* @param[in]    : Valid DVB_EVENT_REF, group_id, and invalid GROUP_TYPE.
* @return       : ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchCheckEvGroup_ReturnsIllegalParamWhenGroupTypeInvalid_TestNegative)
{
    /* Use an invalid group type value that is neither P_GROUP nor S_GROUP */
    EXPECT_EQ(static_cast<STATUS>(ILLEGAL_PARAMETER),
        APISchCheckEvGroup(event_ref_, 42UL,
            static_cast<GROUP_TYPE>(0xFF)));
}


/**
* @Test Case Number: 21

* @brief: APISchCheckEvGroup returns ERROR when ExtractExtendedInfo fails.
* @details: Verifies that when group_type is S_GROUP but the underlying EIT
*           database access fails (OpenTable returns NOT_OK), the function
*           propagates ERROR.
* @param[in]    : Valid DVB_EVENT_REF, group_id, S_GROUP.
* @return       : ERROR
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchCheckEvGroup_ReturnsErrorWhenExtractExtendedInfoFails_TestNegative)
{
#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetExtendedCRIDInfo(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
#endif
    EXPECT_EQ(static_cast<STATUS>(ERROR),
        APISchCheckEvGroup(event_ref_, 1UL, S_GROUP));
}

/* =========================================================================
 * Tests for LimitEventCount
 * Flags context: no compile-time flags govern this pure arithmetic helper.
 * ========================================================================*/

/**
* @Test Case Number: 22

* @brief: LimitEventCount returns actual count when it is below required.
* @details: When the actual event count is within the requested limit the
*           function returns it unchanged.
* @param[in]    : required=20, actual=4.
* @return       : 4
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        LimitEventCount_ReturnsActualWhenBelowRequired_TestPositive)
{
    EXPECT_EQ(4UL, LimitEventCount(20UL, 4UL));
}

/**
* @Test Case Number: 23

* @brief: LimitEventCount returns required count when actual exceeds it.
* @details: When the actual event count exceeds the required limit the
*           function clamps the return value to the required count.
* @param[in]    : required=2, actual=50.
* @return       : 2
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        LimitEventCount_ReturnsRequiredWhenActualExceeds_TestPositive)
{
    EXPECT_EQ(2UL, LimitEventCount(2UL, 50UL));
}

/* =========================================================================
 * Tests for DVBSI_SchEventServiceGroup
 * Flags context: ENABLE_MHSI_SUPPORT=OFF, STORE_EITSC_ONLY_IN_CDB=OFF,
 *                IP_CMDC_SI_CLIENT=OFF  -> normal in-band EIT path.
 * ========================================================================*/

/**
* @Test Case Number: 24

* @brief: DVBSI_SchEventServiceGroup returns NOT_OK when max_size>0 and
*         event_name is NULL (status never reaches OK before while loop).
* @details: With ENABLE_MHSI_SUPPORT and STORE_EITSC_ONLY_IN_CDB disabled,
*           when max_size > 0 and all grid_event entries have event_name=NULL
*           the initialisation loop never sets status=OK, so the while loop
*           is never entered and the function returns NOT_OK directly.
* @param[in]    : Valid service_ref, grid_event with event_name=NULL, max_size=4.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventServiceGroup_ReturnsNotOkWhenEventNameNullAndMaxSizePositive_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    GENRE_SCH_GRID_EVENT grid_event {};
    grid_event.event_name = nullptr;   /* NULL event_name */
    UBYTE num_events = 1U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(&service_ref, 0U, 4U,
            &grid_event, &num_events, FALSE));
    /* num_events is set to total_events_retrieved (=0) */
    EXPECT_EQ(0U, num_events);
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(::testing::_, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(&service_ref, 0U, 4U,
            &grid_event, &num_events, FALSE));
#endif
}

/**
* @Test Case Number: 25

* @brief: DVBSI_SchEventServiceGroup returns NOT_OK when GetInBandEvent fails.
* @details: With max_size=0 the initialisation sets status=OK so the while
*           loop is entered.  OpenTable (via GetInBandEvent) returns NOT_OK,
*           so the loop exits immediately and the function returns NOT_OK.
*           IP_CMDC_SI_CLIENT is disabled so no CAL fallback is attempted.
* @param[in]    : Valid service_ref, grid_event, num_events=1, max_size=0.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventServiceGroup_ReturnsNotOkWhenGetInBandEventFails_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    service_ref.transport_stream_id = event_ref_.transport_stream_id;
    service_ref.original_network_id = event_ref_.original_network_id;
    GENRE_SCH_GRID_EVENT grid_event {};
    UBYTE num_events = 1U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    /* OpenTable is called from inside GetInBandEvent */
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(&service_ref,
            static_cast<UBYTE>(1U),   /* SI_FOLLOWING_EVENT */
            0U,                        /* max_size=0 */
            &grid_event, &num_events, FALSE));
    EXPECT_EQ(0U, num_events);
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(::testing::_, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::DoAll(
            ::testing::SetArgPointee<3>((UBYTE)0U),
            ::testing::Return(NOT_OK)));

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(&service_ref,
            static_cast<UBYTE>(1U),   /* SI_FOLLOWING_EVENT */
            0U,                        /* max_size=0 */
            &grid_event, &num_events, FALSE));
#endif
}

/* =========================================================================
 * Flags context: same as DVBSI_SchEventServiceGroup - pure wrapper.
 * ========================================================================*/

/**
* @Test Case Number: 26

* @brief: APISchEventServiceGroup returns NOT_OK when service_ref is NULL.
* @details: The public API wrapper delegates to DVBSI_SchEventServiceGroup.
*           With a NULL service_reference, the inner guard immediately returns
*           NOT_OK with no database activity.
* @param[in]    : NULL service_reference, valid grid_event, num_events=1.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchEventServiceGroup_ReturnsNotOkWhenServiceRefIsNull_TestPositive)
{
    GENRE_SCH_GRID_EVENT grid_event {};
    UBYTE num_events = 1U;

    EXPECT_EQ(NOT_OK,
        APISchEventServiceGroup(nullptr, 0U, 0U,
            &grid_event, &num_events, FALSE));
}

/* =========================================================================
 * Tests for APISchGetEventInfoByTime
 * Flags context: no OOB, no MHSI, no IP_CMDC_SI_CLIENT.
 * ========================================================================*/

/**
* @Test Case Number: 27

* @brief: APISchGetEventInfoByTime returns NOT_OK when service_ref is NULL.
* @details: APISchGetEventInfoByTime delegates to APISchEventServiceGroup.
*           With a NULL service reference, the inner guard returns NOT_OK
*           without any EIT database access.
* @param[in]    : NULL service_reference, valid grid_event.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByTime_ReturnsNotOkWhenServiceRefIsNull_TestPositive)
{
    GENRE_SCH_GRID_EVENT grid_event {};

    EXPECT_EQ(NOT_OK,
        APISchGetEventInfoByTime(nullptr, 0U, 0U, &grid_event));
}

/**
* @Test Case Number: 28

* @brief: APISchGetEventInfoByTime returns NOT_OK when event_name is NULL
*         and max_size > 0 (status never reaches OK before while loop).
* @details: With ENABLE_MHSI_SUPPORT disabled, max_size > 0, and event_name
*           = NULL, the initialisation loop never sets status=OK.  Therefore
*           the while loop is not entered and NOT_OK is returned.  The check
*           for max_events != 1 is not reached.
* @param[in]    : Valid service_ref, grid_event with event_name=NULL, max_size=8.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByTime_ReturnsNotOkWhenEventNameNullMaxSizePositive_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    GENRE_SCH_GRID_EVENT grid_event {};
    grid_event.event_name = nullptr;

#ifndef STORE_EITSC_ONLY_IN_CDB
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(::testing::_, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
#endif
    EXPECT_EQ(NOT_OK,
        APISchGetEventInfoByTime(&service_ref, 0U, 8U, &grid_event));
}

/* =========================================================================
 * Tests for DVBSI_SchEventDescription - time_search = TRUE path
 * ========================================================================*/

/**
* @Test Case Number: 29

* @brief: DVBSI_SchEventDescription time_search=TRUE returns OK via norm data.
* @details: With ENABLE_MHSI_SUPPORT and STORE_EITSC_ONLY_IN_CDB disabled the
*           time-based search path calls LocateEitSchedSubTable (NORM),
*           LockEitSubtableData, GetSynopsis, then cleans up and returns OK.
* @param[in]    : Valid DVB_EVENT_REF, date_time, description buffer, time_search=TRUE.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_TimeSearchTrueReturnsOkViaNormData_TestPositive)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;
    NDS_TIME date_time {};
    date_time.mjd = 60000U;
    date_time.mutc = 3600UL;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateEitSchedSubTable(::testing::_, ::testing::_,
            date_time.mjd, NORM_EITSC_DATA))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetSynopsis(::testing::_, ::testing::_,
            event_ref_.event_id, &max_sz, desc))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        DVBSI_SchEventDescription(&event_ref_, &date_time,
            desc, &max_sz, TRUE));
}

/* =========================================================================
 * Tests for DVBSI_GetDVBExtendedEventInfo - time_search = TRUE path
 * ========================================================================*/

/**
* @Test Case Number: 30

* @brief: DVBSI_GetDVBExtendedEventInfo time_search=TRUE returns OK when
*         both LocateEitSchedSubTable calls fail (no data found but no error).
* @details: When OpenTable succeeds but LocateEitSchedSubTable returns NOT_OK
*           for both NORM and INTER subtables, the status remains OK (set by
*           OpenTable) because the code does not update status on failed
*           locates in the time_search=TRUE path.  The table is closed
*           and OK is returned.  The description buffer is unchanged.
* @param[in]    : Valid DVB_EVENT_REF, date_time, description buffer, time_search=TRUE.
* @return       : OK (status inherited from successful OpenTable)
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_GetDVBExtendedEventInfo_TimeSearchTrueReturnsOkWhenBothLocatesFail_TestNegative)
{
    UBYTE desc[64] = {0};
    USHORT max_sz = 64U;
    NDS_TIME date_time {};
    date_time.mjd = 60000U;
    date_time.mutc = 3600UL;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateEitSchedSubTable(::testing::_, ::testing::_,
            date_time.mjd, NORM_EITSC_DATA))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateEitSchedSubTable(::testing::_, ::testing::_,
            date_time.mjd, INTER_EITSC_DATA))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    /* status stays OK from OpenTable; description buffer unchanged */
    EXPECT_EQ(OK,
        DVBSI_GetDVBExtendedEventInfo(&event_ref_, &date_time,
            desc, &max_sz, TRUE));
}

/* =========================================================================
 * Intermediate-data path tests
 * Flags context: ENABLE_MHSI_SUPPORT=OFF, STORE_EITSC_ONLY_IN_CDB=OFF,
 *                IP_CMDC_SI_CLIENT=OFF.
 * These tests exercise the fallback path where LockEitSubtableData fails
 * and the function retries with LockEitSubtableInterData.
 * ========================================================================*/

/**
* @Test Case Number: 31

* @brief: DVBSI_SchEventDescription returns OK via intermediate EIT data.
* @details: When LockEitSubtableData fails but LockEitSubtableInterData
*           succeeds, the function retrieves synopsis via GetInterSynopsis
*           and returns OK.
* @param[in]    : Valid DVB_EVENT_REF, description buffer, max_size, time_search=FALSE.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_ReturnsOkViaInterData_TestPositive)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    /* Normal lock fails -> fall through to inter data */
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableInterData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetInterSynopsis(::testing::_, ::testing::_,
            event_ref_.event_id, &max_sz, desc))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableInterData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/**
* @Test Case Number: 32

* @brief: APIGetExtendedEventInfo returns OK via intermediate EIT data.
* @details: When LockEitSubtableData fails, LockEitSubtableInterData succeeds,
*           and GetInterExtendedEventInfo retrieves the data, the function
*           returns OK.  Tests the fallback path inside
*           ProcessSchGetExtendedEventInfo.
* @param[in]    : Valid SERVICE_REF, event_id, and EXTENDED_EVENT_INFO.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetExtendedEventInfo_ReturnsOkViaInterData_TestPositive)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    service_ref.transport_stream_id = event_ref_.transport_stream_id;
    service_ref.original_network_id = event_ref_.original_network_id;

    EXTENDED_EVENT_INFO ext_info {};
    ext_info.event_synopsis = nullptr;
    ext_info.event_synopsis_length = 0U;
    ext_info.event_title = nullptr;
    ext_info.event_title_length = 0U;

#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    /* Normal lock fails */
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableInterData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetInterExtendedEventInfo(::testing::_, &ext_info,
            event_ref_.event_id))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableInterData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetExtendedEventInfo(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        APIGetExtendedEventInfo(&service_ref,
            event_ref_.event_id, &ext_info));
}

/**
* @Test Case Number: 33

* @brief: APISchGetEventInfoByEventId returns OK via intermediate EIT data.
* @details: When LockEitSubtableData fails, LockEitSubtableInterData succeeds,
*           and GetInterEventByEventId finds the event, the function returns OK.
*           Tests the fallback inside ProcessSchGetEventInfoByEventId.
* @param[in]    : Valid DVB_EVENT_REF, event_info, max_size.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_ReturnsOkViaInterData_TestPositive)
{
#ifndef STORE_EITSC_ONLY_IN_CDB
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    /* Normal lock fails */
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableInterData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        GetInterEventByEventId(::testing::_, &event_info_,
            event_ref_.event_id, kEventNameMaxSize))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        UnlockEitSubtableInterData(::testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#else
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_, ::testing::_,
            ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
#endif
    EXPECT_EQ(OK,
        APISchGetEventInfoByEventId(&event_ref_, &event_info_,
            kEventNameMaxSize));
}

/* =========================================================================

/**
* @Test Case Number: 34

* @brief: RepeatInfo returns OK when REPEAT_INFO_MASK is set and data is
*         available.
* @details: When the content_tag byte has the REPEAT_INFO_MASK (0x08) bit set
*           the function extracts the repeat count and repeat-info records,
*           returning OK.
* @param[in]    : extended_info with REPEAT_INFO_MASK set and one repeat record.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        RepeatInfo_ReturnsOkWhenRepeatMaskIsSet_TestPositive)
{
    /* content_tag = 0x08 (REPEAT_INFO_MASK only).
     * Layout: [0]=0x08, [1]=num_repeat=1, [2..13]=one 12-byte repeat record */
    UBYTE extended_info[32] = {0};
    extended_info[0] = 0x08U;          /* REPEAT_INFO_MASK */
    extended_info[1] = 1U;             /* num_repeat = 1   */
    /* Byte offsets 2..13: fill with known data for one repeat record. */
    extended_info[2]  = 0x00U;
    extended_info[3]  = 0x01U;         /* MJD high byte */
    extended_info[4]  = 0x02U;
    extended_info[5]  = 0x03U;         /* start_time bytes */
    extended_info[6]  = 0x00U;
    extended_info[7]  = 0x64U;         /* service_id = 100 */
    extended_info[8]  = 0x00U;
    extended_info[9]  = 0x65U;         /* transport_stream_id = 101 */
    extended_info[10] = 0x00U;
    extended_info[11] = 0x66U;         /* original_network_id = 102 */
    extended_info[12] = 0x0AU;         /* event_genre = 10 */
    extended_info[13] = 0x0BU;         /* event_content = 11 */

    UBYTE num_repeat = 1U;
    EVENT_REPEAT_INFO repeat_info {};

    EXPECT_EQ(OK,
        RepeatInfo(extended_info, &num_repeat, &repeat_info));
    EXPECT_EQ(1U, num_repeat);
}

/**
* @Test Case Number: 35

* @brief: RecordReplayAccessInfo returns OK when RECORD_REPLAY_INFO_MASK set.
* @details: When the content_tag byte has the RECORD_REPLAY_INFO_MASK (0x01)
*           bit set the function copies the record-replay bytes into the
*           access_info buffer and returns OK.
* @param[in]    : extended_info with RECORD_REPLAY_INFO_MASK set.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        RecordReplayAccessInfo_ReturnsOkWhenRecordReplayMaskSet_TestPositive)
{
    /* content_tag = 0x01 (RECORD_REPLAY_INFO_MASK only).
     * No other mask bytes present; the record-replay byte is at offset 1. */
    UBYTE extended_info[4] = {0};
    extended_info[0] = 0x01U;    /* RECORD_REPLAY_INFO_MASK */
    extended_info[1] = 0xABU;    /* the record-replay data byte */

    UBYTE access_info[4] = {0};
    const UBYTE kNumBytes = 1U;

    EXPECT_EQ(OK,
        RecordReplayAccessInfo(extended_info, access_info, kNumBytes));
    EXPECT_EQ(0xABU, access_info[0]);
}

/**
* @Test Case Number: 36

* @brief: SeriesInfo correctly extracts UPID and SERIES fields when both
*         masks are set.
* @details: With UPID_MASK (0x80) and SERIES_MASK (0x40) set in the
*           content_tag byte the function reads the expiry date and ID for
*           each field and populates the CRID_INFO structure.
* @param[in]    : extended_info with UPID_MASK|SERIES_MASK and known bytes.
* @return       : crid_info fields match the encoded data.
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        SeriesInfo_ExtractsUpidAndSeriesWhenBothMasksSet_TestPositive)
{
    /* content_tag = 0xC0 (UPID_MASK | SERIES_MASK).
     * UPID block (bytes 1-6):  exp_date = {0x12, 0x34}, upid = {0,0,0x56,0x78}
     * SERIES block (bytes 7-10): exp_date = {0xAB, 0xCD}, id = {0x00, 0x42}
     */
    UBYTE extended_info[16] = {0};
    extended_info[0]  = 0xC0U;   /* UPID_MASK | SERIES_MASK */
    /* UPID: bytes 1-6 */
    extended_info[1]  = 0x12U;
    extended_info[2]  = 0x34U;   /* upid_exp_date = 0x1234 */
    extended_info[3]  = 0x00U;
    extended_info[4]  = 0x00U;
    extended_info[5]  = 0x56U;
    extended_info[6]  = 0x78U;   /* upid = 0x00005678 */
    /* SERIES: bytes 7-10 */
    extended_info[7]  = 0xABU;
    extended_info[8]  = 0xCDU;   /* series_exp_date = 0xABCD */
    extended_info[9]  = 0x00U;
    extended_info[10] = 0x42U;   /* series_id = 0x0042 = 66 */

    CRID_INFO crid_info {};
    crid_info.upid_exp_date   = 0U;
    crid_info.upid            = 0U;
    crid_info.series_exp_date = 0U;
    crid_info.series_id       = 0U;

    SeriesInfo(extended_info, &crid_info);

    EXPECT_EQ(static_cast<USHORT>(0x1234U), crid_info.upid_exp_date);
    EXPECT_EQ(static_cast<ULONG>(0x00005678UL), crid_info.upid);
    EXPECT_EQ(static_cast<USHORT>(0xABCDU), crid_info.series_exp_date);
    EXPECT_EQ(static_cast<USHORT>(66U), crid_info.series_id);
}

/* =========================================================================
 * Tests for ProcessSchGetEventInfoByEventIdCache
 * Flags context: ENABLE_MHSI_SUPPORT=OFF, STORE_EITSC_ONLY_IN_CDB=OFF,
 *                IP_CMDC_SI_CLIENT=OFF  -> same EIT path as
 *                ProcessSchGetEventInfoByEventId.
 * ========================================================================*/

/* =========================================================================
 * Tests for ProcessSchGetEventInfoForEventIdList
 * ========================================================================*/

/**
* @Test Case Number: 37

* @brief: ProcessSchGetEventInfoForEventIdList returns NOT_OK when
*         num_events pointer is NULL.
* @details: A NULL num_events pointer prevents any iteration and the function
*           returns NOT_OK immediately.
* @param[in]    : NULL num_events.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        ProcessSchGetEventInfoForEventIdList_ReturnsNotOkWhenNumEventsNull_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    USHORT event_ids[1] = {event_ref_.event_id};
    GENRE_SCH_GRID_LIST grid_list {};

    EXPECT_EQ(NOT_OK,
        ProcessSchGetEventInfoForEventIdList(event_ids, nullptr,
            &service_ref, 32U, &grid_list));
}

/* =========================================================================
 * Tests for APISchGridWindowEvents
 * ========================================================================*/

/**
* @Test Case Number: 38

* @brief: APISchGridWindowEvents returns OK when valid params with zero events.
* @details: Verifies that with valid parameters (*request_handle=0, one
*           service requested, no_of_events=0) the function delegates to
*           APISchGridWindowEventsRequest and returns OK because the inner
*           service loop sets status=OK on each iteration entry.
* @param[in]    : valid grid_req, grid_resp with one service and zero events.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGridWindowEvents_ReturnsOkWhenValidParamsZeroEvents_TestPositive)
{
    GRID_EVENT_INFO events[1] {};
    GRID_SERVICE_INFO service {};
    service.p_grid_event = events;

    GRID_WINDOW_RESP resp {};
    resp.grid_resp_serv = &service;
    resp.num_services = 1U;
    resp.no_of_events = 0U;

    GRID_WINDOW_REQ req {};
    TAG request_handle = nullptr;
    UBYTE flags = (UBYTE)GRID_FLAG_IN_BAND | (UBYTE)GRID_FLAG_SYNC;

    EXPECT_EQ(OK, APISchGridWindowEvents(flags, &req,
        &request_handle, &resp));
}

/**
* @Test Case Number: 39

* @brief: APISchGridWindowEvents returns ILLEGAL_PARAMETER for any invalid
*         parameter combination.
* @details: Verifies that NULL request_handle, a bad flag value
*           (GRID_FLAG_BAD_FLAG), NULL grid_resp, or NULL p_grid_event in the
*           first service entry all cause ILLEGAL_PARAMETER to be returned
*           without accessing any database tables.
* @param[in]    : Various invalid parameter combinations as described above.
* @return       : ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGridWindowEvents_ReturnsIllegalParameterWhenInvalidParams_TestNegative)
{
    GRID_WINDOW_RESP resp {};
    GRID_WINDOW_REQ  req  {};
    TAG request_handle = nullptr;

    /* NULL request_handle */
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APISchGridWindowEvents(
            (UBYTE)GRID_FLAG_IN_BAND | (UBYTE)GRID_FLAG_SYNC,
            &req, nullptr, &resp));

    /* Bad flag (GRID_FLAG_BAD_FLAG = 0) */
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APISchGridWindowEvents(
            (UBYTE)GRID_FLAG_BAD_FLAG,
            &req, &request_handle, &resp));

    /* NULL grid_resp */
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APISchGridWindowEvents(
            (UBYTE)GRID_FLAG_IN_BAND | (UBYTE)GRID_FLAG_SYNC,
            &req, &request_handle, nullptr));

    /* NULL p_grid_event in first service entry */
    GRID_SERVICE_INFO service {};
    service.p_grid_event = nullptr;
    GRID_WINDOW_RESP resp2 {};
    resp2.grid_resp_serv = &service;
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APISchGridWindowEvents(
            (UBYTE)GRID_FLAG_IN_BAND | (UBYTE)GRID_FLAG_SYNC,
            &req, &request_handle, &resp2));
}

/* =========================================================================
 * Tests for APIGetRecordReplayAccessInfo
 * ========================================================================*/

/**
* @Test Case Number: 40

* @brief: APIGetRecordReplayAccessInfo returns OK for EIT_PF when
*         APIGetDescriptor succeeds.
* @details: With table_type EIT_PF and a non-NULL service_ref the function
*           calls APIGetDescriptor.  When that call returns OK the function
*           propagates OK to the caller.
* @param[in]    : EIT_PF, non-NULL service_ref in desc_input.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfo_ReturnsOkWhenEitPfDescriptorFound_TestPositive)
{
    UBYTE access_info = 0U;
    DESC_INPUT_DATA desc_input {};
    SERVICE_REF service_ref {};
    service_ref.service_id = 200U;
    desc_input.type.service_ref = &service_ref;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        APIGetDescriptor(::testing::_, EIT_PF, ::testing::_,
            ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APIGetRecordReplayAccessInfo(EIT_PF, desc_input, &access_info));
}

/**
* @Test Case Number: 41

* @brief: APIGetRecordReplayAccessInfo returns NOT_OK when a required pointer
*         is NULL in the EIT_SCHED path.
* @details: When desc_input.type.event_ref is NULL the function short-circuits
*           before opening the table.  When event_ref is valid but access_info
*           is NULL the same NOT_OK result is returned.
* @param[in]    : EIT_SCHED with NULL event_ref; then valid event_ref with
*                 NULL access_info.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfo_ReturnsNotOkWhenNullParams_TestNegative)
{
    DESC_INPUT_DATA desc_input {};
    desc_input.type.event_ref = nullptr;
    UBYTE access_info = 0U;

    /* NULL event_ref */
    EXPECT_EQ(NOT_OK,
        APIGetRecordReplayAccessInfo(EIT_SCHED, desc_input,
            &access_info));

    /* NULL access_info with valid event_ref */
    DVB_EVENT_REF ev_ref {};
    ev_ref.event_id = event_ref_.event_id;
    ev_ref.service_id = event_ref_.service_id;
    desc_input.type.event_ref = &ev_ref;

    EXPECT_EQ(NOT_OK,
        APIGetRecordReplayAccessInfo(EIT_SCHED, desc_input, nullptr));
}

/**
* @Test Case Number: 42
* @brief: APIGetRecordReplayAccessInfo returns NOT_OK for unknown table_type.
* @details: An unsupported table type hits the default switch branch and
*           leaves status as NOT_OK without performing any db operation.
* @param[in]    : TABLE_TYPE value not handled by the switch.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfo_ReturnsNotOkForUnknownTableType_TestNegative)
{
    UBYTE access_info = 0U;
    DESC_INPUT_DATA desc_input {};
    DVB_EVENT_REF ev_ref {};
    desc_input.type.event_ref = &ev_ref;

    /* NIT is not handled, so status stays NOT_OK */
    EXPECT_EQ(NOT_OK,
        APIGetRecordReplayAccessInfo(
            (TABLE_TYPE)NIT, desc_input, &access_info));
}

/* =========================================================================
 * Tests for APIGetRecordReplayAccessInfoEx
 * ========================================================================*/

/**
* @Test Case Number: 43

* @brief: APIGetRecordReplayAccessInfoEx returns OK for EIT_PF when
*         APIGetDescriptor succeeds.
* @details: With EIT_PF and a valid service_ref the function calls
*           APIGetDescriptor with the supplied num_bytes.  When that call
*           returns OK the function propagates OK.
* @param[in]    : EIT_PF, non-NULL service_ref, num_bytes=2.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfoEx_ReturnsOkWhenEitPfDescriptorFound_TestPositive)
{
    UBYTE access_info = 0U;
    DESC_INPUT_DATA desc_input {};
    SERVICE_REF service_ref {};
    service_ref.service_id = 201U;
    desc_input.type.service_ref = &service_ref;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        APIGetDescriptor(::testing::_, EIT_PF, ::testing::_,
            ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APIGetRecordReplayAccessInfoEx(EIT_PF, desc_input,
            &access_info, 2U));
}

/**
* @Test Case Number: 44

* @brief: APIGetRecordReplayAccessInfoEx returns NOT_OK when a required pointer
*         is NULL in the EIT_SCHED path.
* @details: When event_ref is NULL the inner check short-circuits and no table
*           is opened.  When event_ref is valid but access_info is NULL the
*           same NOT_OK result is returned.
* @param[in]    : EIT_SCHED with NULL event_ref; then valid event_ref with
*                 NULL access_info.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfoEx_ReturnsNotOkWhenNullParams_TestNegative)
{
    DESC_INPUT_DATA desc_input {};
    desc_input.type.event_ref = nullptr;
    UBYTE access_info = 0U;

    /* NULL event_ref */
    EXPECT_EQ(NOT_OK,
        APIGetRecordReplayAccessInfoEx(EIT_SCHED, desc_input,
            &access_info, 1U));

    /* NULL access_info with valid event_ref */
    DVB_EVENT_REF ev_ref {};
    ev_ref.event_id = event_ref_.event_id;
    desc_input.type.event_ref = &ev_ref;

    EXPECT_EQ(NOT_OK,
        APIGetRecordReplayAccessInfoEx(EIT_SCHED, desc_input,
            nullptr, 1U));
}

/* =========================================================================
 * Tests for APIGetEventPropertySync
 * ========================================================================*/

/**
* @Test Case Number: 45

* @brief: APIGetEventPropertySync returns ILLEGAL_PARAMETER for any invalid
*         parameter combination.
* @details: Validates that a NULL event_property pointer, a NULL
*           num_properties pointer, or a zero value for *num_properties each
*           cause ILLEGAL_PARAMETER to be returned before any database access.
* @param[in]    : NULL event_property; then NULL num_properties; then
*                 *num_properties == 0.
* @return       : ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetEventPropertySync_ReturnsIllegalParameterWhenInvalidParams_TestNegative)
{
    EVENT_PROPERTY prop {};
    prop.type = CATCH_UP_AVAILABILITY;
    UBYTE num_props = 1U;

    /* NULL event_property */
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APIGetEventPropertySync(event_ref_, nullptr, &num_props));

    /* NULL num_properties */
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APIGetEventPropertySync(event_ref_, &prop, nullptr));

    /* *num_properties == 0 */
    UBYTE zero_props = 0U;
    EXPECT_EQ(ILLEGAL_PARAMETER,
        APIGetEventPropertySync(event_ref_, &prop, &zero_props));
}

/**
* @Test Case Number: 46

* @brief: APIGetEventPropertySync returns NOT_OK when table opens but
*         event data cannot be locked.
* @details: Verifies the path where OpenTable and LocateFirst succeed but
*           both LockEitSubtableData and LockEitSubtableInterData fail,
*           causing LocateNextEitScSubTable to be tried and ultimately
*           returning NOT_OK.
* @param[in]    : valid params, OpenTable OK, LocateFirst OK, Lock fails.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetEventPropertySync_ReturnsNotOkWhenSubtableLockFails_TestPositive)
{
    EVENT_PROPERTY prop {};
    prop.type = CATCH_UP_AVAILABILITY;
    UBYTE num_props = 1U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        OpenTable(::testing::_, EIT_SCHED, ::testing::_,
            XCONNECTION_INVALID))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateFirstEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableData(::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LockEitSubtableInterData(::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        LocateNextEitScSubTable(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CloseTable(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(NOT_OK,
        APIGetEventPropertySync(event_ref_, &prop, &num_props));
    EXPECT_EQ(0U, num_props);
}

/* =========================================================================
 * Tests for APIGetSchEpgInformation
 * Without EPG_INFO_BITS defined the function returns NOT_OK immediately.
 * ========================================================================*/

/**
* @Test Case Number: 47

* @brief: APIGetSchEpgInformation returns NOT_OK when EPG_INFO_BITS is not
*         defined, regardless of whether epg_info buffer is valid or NULL.
* @details: Without the EPG_INFO_BITS compile flag the function logs a
*           warning and immediately returns NOT_OK. This holds whether a
*           valid buffer or a NULL pointer is supplied.
* @param[in]    : valid SERVICE_REF, event_id, valid epg_info buffer;
*                 then valid SERVICE_REF, event_id, NULL epg_info.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetSchEpgInformation_ReturnsNotOkWhenEpgInfoBitsNotDefined_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = 300U;
    UBYTE epg_info[4] = {0U};

    EXPECT_EQ(NOT_OK,
        APIGetSchEpgInformation(service_ref, 1U, epg_info, 4U));

    service_ref.service_id = 301U;
    EXPECT_EQ(NOT_OK,
        APIGetSchEpgInformation(service_ref, 1U, nullptr, 0U));
}

/* =========================================================================
 * STORE_EITSC_ONLY_IN_CDB test cases (Tests 99-122)
 *
 * These tests exercise every public-function code block that is compiled
 * only when STORE_EITSC_ONLY_IN_CDB is defined.  They use the CDB mocks
 * (EitScGetFlashState, CDB_CCI_*) declared in eitsc_nqMock.h.
 *
 * They are compiled only for the Evo_core_4_0_Dvbsi_EitscNq_CDB_Test
 * target that defines STORE_EITSC_ONLY_IN_CDB.
 * ========================================================================*/
#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(CDB_USED)
/* EIT_DATA_NOT_ACCESSIBLE is defined in eitsc.h (0xfffe) but that header
 * cannot be included standalone here due to MEMORY_TAG dependency.
 * Use the numeric value directly, cast to STATUS. */
#ifndef EIT_DATA_NOT_ACCESSIBLE
#define EIT_DATA_NOT_ACCESSIBLE  (0xfffe)
#endif

/* =========================================================================
 * Tests for DVBSI_SchEventServiceGroup (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 48


* @brief: DVBSI_SchEventServiceGroup (CDB path) returns OK when PRESENT event
*         is found and CDB succeeds.
* @details: With STORE_EITSC_ONLY_IN_CDB, EitScGetFlashState is called first;
*           when it returns FLASH_NOT_ACCESSING and CDB_CCI_SchEventServiceGroup returns
*           OK the function returns OK.
* @param[in]    : Valid SERVICE_REF, present_following=0, valid grid_event.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventServiceGroup_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    service_ref.transport_stream_id = event_ref_.transport_stream_id;
    service_ref.original_network_id = event_ref_.original_network_id;
    GENRE_SCH_GRID_EVENT grid_event {};
    UBYTE num_events = 1U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(&service_ref, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    STATUS result = DVBSI_SchEventServiceGroup(&service_ref,
            0U, 0U, &grid_event, &num_events, FALSE);
    EXPECT_EQ(OK, result);
}

/**
* @Test Case Number: 49


* @brief: DVBSI_SchEventServiceGroup (CDB path) returns NOT_OK when
*         EitScGetFlashState returns FLASH_ACCESSING.
* @details: When the flash is being accessed the function must not attempt
*           any database query; status stays NOT_OK.
* @param[in]    : Valid SERVICE_REF; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventServiceGroup_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative)
{
    SERVICE_REF service_ref {};
    GENRE_SCH_GRID_EVENT grid_event {};
    UBYTE num_events = 1U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(::testing::_, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(&service_ref, 0U, 0U,
            &grid_event, &num_events, FALSE));
}

/**
* @Test Case Number: 50


* @brief: DVBSI_SchEventServiceGroup (CDB path) returns NOT_OK when
*         service_reference is NULL.
* @details: The null guard runs before the CDB call; NULL service_reference
*           causes the condition to be FALSE so status stays NOT_OK.
* @param[in]    : NULL service_reference, valid grid_event.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventServiceGroup_CDB_ReturnsNotOkWhenServiceRefNull_TestNegative)
{
    GENRE_SCH_GRID_EVENT grid_event {};
    UBYTE num_events = 1U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(::testing::_, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(nullptr, 0U, 0U,
            &grid_event, &num_events, FALSE));
}

/**
* @Test Case Number: 51


* @brief: DVBSI_SchEventServiceGroup (CDB path) returns NOT_OK when
*         CDB_CCI_SchEventServiceGroup returns NOT_OK.
* @details: When flash is accessible and inputs are valid but the CDB call
*           itself fails the function propagates NOT_OK.
* @param[in]    : Valid params; CDB_CCI_SchEventServiceGroup returns NOT_OK.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventServiceGroup_CDB_ReturnsNotOkWhenCdbFails_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    GENRE_SCH_GRID_EVENT grid_event {};
    UBYTE num_events = 1U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventServiceGroup(::testing::_, ::testing::_,
            ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventServiceGroup(&service_ref, 0U, 0U,
            &grid_event, &num_events, FALSE));
}

/* =========================================================================
 * Tests for DVBSI_SchEventDescription (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 52


* @brief: DVBSI_SchEventDescription (CDB path) returns OK when flash is
*         accessible and CDB_CCI_SchEventDescription succeeds.
* @details: EitScGetFlashState returns FLASH_NOT_ACCESSING; with valid non-NULL
*           event_description and max_size, CDB_CCI_SchEventDescription is
*           called and returns OK.
* @param[in]    : Valid DVB_EVENT_REF, desc buffer, max_size.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(&event_ref_, desc, &max_sz))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/**
* @Test Case Number: 53


* @brief: DVBSI_SchEventDescription (CDB path) returns NOT_OK when flash
*         is being accessed.
* @details: When EitScGetFlashState returns FLASH_ACCESSING, the function
*           must not call CDB_CCI_SchEventDescription; status stays NOT_OK.
* @param[in]    : Valid params; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/**
* @Test Case Number: 54


* @brief: DVBSI_SchEventDescription (CDB path) returns NOT_OK when
*         event_description is NULL.
* @details: With a NULL event_description pointer the inner guard fires and
*           CDB_CCI_SchEventDescription is never called.
* @param[in]    : NULL event_description.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_CDB_ReturnsNotOkWhenDescNull_TestNegative)
{
    UBYTE max_sz = 32U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            nullptr, &max_sz, FALSE));
}

/**
* @Test Case Number: 55


* @brief: DVBSI_SchEventDescription (CDB path) returns NOT_OK when
*         CDB_CCI_SchEventDescription itself returns NOT_OK.
* @details: Flash is accessible and inputs are valid, but the CDB function
*           reports failure.  The status from the CDB call is returned.
* @param[in]    : Valid params; CDB_CCI_SchEventDescription returns NOT_OK.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        DVBSI_SchEventDescription_CDB_ReturnsNotOkWhenCdbFails_TestNegative)
{
    UBYTE desc[32] = {0};
    UBYTE max_sz = 32U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchEventDescription(&event_ref_, desc, &max_sz))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        DVBSI_SchEventDescription(&event_ref_, nullptr,
            desc, &max_sz, FALSE));
}

/* =========================================================================
 * Tests for APISchGetEventInfoByEventId via ProcessSchGetEventInfoByEventId
 * (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 56


* @brief: APISchGetEventInfoByEventId (CDB path) returns OK when flash
*         is accessible and CDB succeeds.
* @details: With STORE_EITSC_ONLY_IN_CDB, ProcessSchGetEventInfoByEventId
*           calls EitScGetFlashState then CDB_CCI_SchGetEventInfoForEventIdList.
*           When both succeed the function returns OK.
* @param[in]    : Valid DVB_EVENT_REF, event_info; CDB returns OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_,
            ::testing::_, ::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APISchGetEventInfoByEventId(&event_ref_, &event_info_,
            kEventNameMaxSize));
}

/**
* @Test Case Number: 57


* @brief: APISchGetEventInfoByEventId (CDB path) returns
*         EIT_DATA_NOT_ACCESSIBLE when flash is being accessed.
* @details: When EitScGetFlashState returns FLASH_ACCESSING the function
*           returns EIT_DATA_NOT_ACCESSIBLE without calling any CDB function.
* @param[in]    : Valid params; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : EIT_DATA_NOT_ACCESSIBLE
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_CDB_ReturnsNotAccessibleWhenFlash_TestNegative)
{
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_,
            ::testing::_, ::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(static_cast<STATUS>(EIT_DATA_NOT_ACCESSIBLE),
        APISchGetEventInfoByEventId(&event_ref_, &event_info_,
            kEventNameMaxSize));
}

/**
* @Test Case Number: 58


* @brief: APISchGetEventInfoByEventId (CDB path) returns NOT_OK when
*         CDB_CCI_SchGetEventInfoForEventIdList returns NOT_OK.
* @details: Flash is accessible but the CDB query fails.  The NOT_OK status
*           is propagated back to the caller.
* @param[in]    : Valid params; CDB_CCI_SchGetEventInfoForEventIdList NOT_OK.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGetEventInfoByEventId_CDB_ReturnsNotOkWhenCdbFails_TestNegative)
{
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_,
            ::testing::_, ::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        APISchGetEventInfoByEventId(&event_ref_, &event_info_,
            kEventNameMaxSize));
}

/* =========================================================================
 * Tests for ProcessSchGetEventInfoByEventIdCache (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 59


* @brief: ProcessSchGetEventInfoByEventIdCache (CDB path) returns OK when
*         flash is accessible and CDB succeeds.
* @details: With STORE_EITSC_ONLY_IN_CDB the function calls
*           EitScGetFlashState then CDB_CCI_SchGetEventInfoForEventIdList.
*           Both succeed → returns OK.
* @param[in]    : Valid DVB_EVENT_REF, event_info; CDB returns OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        ProcessSchGetEventInfoByEventIdCache_CDB_ReturnsOkWhenCdbOk_TestPositive)
{
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_,
            ::testing::_, ::testing::_, ::testing::_,
            ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        ProcessSchGetEventInfoByEventIdCache(&event_ref_,
            &event_info_, (BOOLEAN)FALSE, 0U, 0UL));
}

/**
* @Test Case Number: 60


* @brief: ProcessSchGetEventInfoByEventIdCache (CDB path) returns
*         EIT_DATA_NOT_ACCESSIBLE when flash is being accessed.
* @details: EitScGetFlashState returns FLASH_ACCESSING → the else branch sets
*           status to EIT_DATA_NOT_ACCESSIBLE and returns immediately.
* @param[in]    : Valid params; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : EIT_DATA_NOT_ACCESSIBLE
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        ProcessSchGetEventInfoByEventIdCache_CDB_NotAccessWhenFlash_TestNegative)
{
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_,
            ::testing::_, ::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(static_cast<STATUS>(EIT_DATA_NOT_ACCESSIBLE),
        ProcessSchGetEventInfoByEventIdCache(&event_ref_,
            &event_info_, (BOOLEAN)FALSE, 0U, 0UL));
}

/* =========================================================================
 * Tests for ProcessSchGetEventInfoForEventIdList (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 61


* @brief: ProcessSchGetEventInfoForEventIdList (CDB path) returns OK when
*         flash is accessible and CDB succeeds.
* @details: All pointer guards pass, EitScGetFlashState returns FLASH_NOT_ACCESSING,
*           CDB_CCI_SchGetEventInfoForEventIdList returns OK.
* @param[in]    : Valid params; CDB returns OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        ProcessSchGetEventInfoForEventIdList_CDB_ReturnsOkWhenCdbOk_TestPositive)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    USHORT event_ids[1] = {event_ref_.event_id};
    USHORT num_events = 1U;
    GENRE_SCH_GRID_LIST grid_list {};

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(event_ids,
            &num_events, &service_ref, ::testing::_, 32U))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        ProcessSchGetEventInfoForEventIdList(event_ids,
            &num_events, &service_ref, 32U, &grid_list));
}

/**
* @Test Case Number: 62


* @brief: ProcessSchGetEventInfoForEventIdList (CDB path) returns NOT_OK
*         when flash is being accessed.
* @details: EitScGetFlashState returns FLASH_ACCESSING → CDB is not called,
*           status stays NOT_OK.
* @param[in]    : Valid params; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        ProcessSchGetEventInfoForEventIdList_CDB_NotOkWhenFlashAccess_TestNegative)
{
    SERVICE_REF service_ref {};
    USHORT event_ids[1] = {event_ref_.event_id};
    USHORT num_events = 1U;
    GENRE_SCH_GRID_LIST grid_list {};

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventInfoForEventIdList(::testing::_,
            ::testing::_, ::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        ProcessSchGetEventInfoForEventIdList(event_ids,
            &num_events, &service_ref, 32U, &grid_list));
}

/* =========================================================================
 * Tests for APIGetExtendedEventInfo via ProcessSchGetExtendedEventInfo
 * (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 63


* @brief: APIGetExtendedEventInfo (CDB path) returns OK when flash is
*         accessible and CDB_CCI_GetExtendedEventInfo succeeds.
* @details: EitScGetFlashState returns FLASH_NOT_ACCESSING; service_reference and
*           event_info are non-NULL.  CDB_CCI_GetExtendedEventInfo returns OK.
* @param[in]    : Valid SERVICE_REF, event_id, event_info; CDB returns OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetExtendedEventInfo_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    service_ref.transport_stream_id = event_ref_.transport_stream_id;
    service_ref.original_network_id = event_ref_.original_network_id;

    EXTENDED_EVENT_INFO ext_info {};
    ext_info.event_synopsis = nullptr;
    ext_info.event_synopsis_length = 0U;
    ext_info.event_title = nullptr;
    ext_info.event_title_length = 0U;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetExtendedEventInfo(&service_ref,
            event_ref_.event_id, &ext_info))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APIGetExtendedEventInfo(&service_ref,
            event_ref_.event_id, &ext_info));
}

/**
* @Test Case Number: 64


* @brief: APIGetExtendedEventInfo (CDB path) returns NOT_OK when flash
*         is being accessed.
* @details: EitScGetFlashState returns FLASH_ACCESSING → CDB is not called,
*           status stays NOT_OK inside ProcessSchGetExtendedEventInfo.
* @param[in]    : Valid params; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetExtendedEventInfo_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    EXTENDED_EVENT_INFO ext_info {};

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetExtendedEventInfo(::testing::_, ::testing::_,
            ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        APIGetExtendedEventInfo(&service_ref,
            event_ref_.event_id, &ext_info));
}

/* =========================================================================
 * Tests for APIGetEventRepeatInfo via ProcessSchEventRepeatInfo (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 65


* @brief: APIGetEventRepeatInfo (CDB path) returns OK when flash is
*         accessible and CDB_CCI_GetEventRepeatInfo succeeds.
* @details: EitScGetFlashState returns FLASH_NOT_ACCESSING; event_repeat_info is
*           non-NULL.  CDB_CCI_GetEventRepeatInfo returns OK.
* @param[in]    : Valid DVB_EVENT_REF, repeat_info; CDB returns OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetEventRepeatInfo_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    UBYTE num_repeat = 1U;
    EVENT_REPEAT_INFO repeat_info {};

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetEventRepeatInfo(&event_ref_, &repeat_info))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APIGetEventRepeatInfo(&event_ref_, &num_repeat,
            &repeat_info));
}

/**
* @Test Case Number: 66


* @brief: APIGetEventRepeatInfo (CDB path) returns NOT_OK when flash is
*         being accessed.
* @details: EitScGetFlashState returns FLASH_ACCESSING → status stays NOT_OK
*           and CDB_CCI_GetEventRepeatInfo is not called.
* @param[in]    : Valid params; EitScGetFlashState returns FLASH_ACCESSING.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetEventRepeatInfo_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative)
{
    UBYTE num_repeat = 1U;
    EVENT_REPEAT_INFO repeat_info {};

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetEventRepeatInfo(::testing::_, ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        APIGetEventRepeatInfo(&event_ref_, &num_repeat,
            &repeat_info));
}

/* =========================================================================
 * Tests for APIGetRecordReplayAccessInfo EIT_SCHED path
 * via ProcessSchEventRecordReplayAccessInfo (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 67


* @brief: APIGetRecordReplayAccessInfo EIT_SCHED (CDB path) returns OK
*         when flash is accessible and CDB succeeds.
* @details: EitScGetFlashState returns FLASH_NOT_ACCESSING; event_ref and access_info
*           are non-NULL.  CDB_CCI_SchGetEventRecordReplayAccessInfo returns OK.
* @param[in]    : EIT_SCHED, valid event_ref, valid access_info; CDB OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfo_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    UBYTE access_info = 0U;
    DESC_INPUT_DATA desc_input {};
    DVB_EVENT_REF ev_ref {};
    ev_ref.event_id = event_ref_.event_id;
    ev_ref.service_id = event_ref_.service_id;
    ev_ref.transport_stream_id = event_ref_.transport_stream_id;
    ev_ref.original_network_id = event_ref_.original_network_id;
    desc_input.type.event_ref = &ev_ref;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventRecordReplayAccessInfo(&ev_ref,
            &access_info, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APIGetRecordReplayAccessInfo(EIT_SCHED, desc_input,
            &access_info));
}

/**
* @Test Case Number: 68


* @brief: APIGetRecordReplayAccessInfo EIT_SCHED (CDB path) returns NOT_OK
*         when flash is being accessed.
* @details: EitScGetFlashState returns FLASH_ACCESSING → status stays NOT_OK
*           and the CDB function is not called.
* @param[in]    : EIT_SCHED, valid params; EitScGetFlashState FLASH_ACCESSING.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetRecordReplayAccessInfo_CDB_ReturnsNotOkWhenFlash_TestNegative)
{
    UBYTE access_info = 0U;
    DESC_INPUT_DATA desc_input {};
    DVB_EVENT_REF ev_ref {};
    ev_ref.event_id = event_ref_.event_id;
    desc_input.type.event_ref = &ev_ref;

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(FLASH_ACCESSING));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_SchGetEventRecordReplayAccessInfo(::testing::_,
            ::testing::_, ::testing::_))
        .Times(0);

    EXPECT_EQ(NOT_OK,
        APIGetRecordReplayAccessInfo(EIT_SCHED, desc_input,
            &access_info));
}

/* =========================================================================
 * Tests for APISchGridWindowEventsRequest via ProcessGridWindowInBandEvents
 * (CDB path)
 * ========================================================================*/

/**
* @Test Case Number: 69


* @brief: APISchGridWindowEventsRequest (CDB path) returns OK when
*         CDB_CCI_GetGridWindowInBandEvents succeeds.
* @details: With STORE_EITSC_ONLY_IN_CDB, ProcessGridWindowInBandEvents
*           directly calls CDB_CCI_GetGridWindowInBandEvents (no flash check).
*           When it returns OK the function returns OK.
* @param[in]    : Valid grid_req, grid_resp; CDB returns OK.
* @return       : OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGridWindowEventsRequest_CDB_ReturnsOkWhenCdbSucceeds_TestPositive)
{
    GRID_EVENT_INFO events[1] {};
    GRID_SERVICE_INFO service {};
    service.p_grid_event = events;

    GRID_WINDOW_RESP resp {};
    resp.grid_resp_serv = &service;
    resp.num_services = 1U;
    resp.no_of_events = 0U;

    GRID_WINDOW_REQ req {};
    TAG request_handle = nullptr;
    UBYTE flags = static_cast<UBYTE>(GRID_FLAG_IN_BAND)
                | static_cast<UBYTE>(GRID_FLAG_SYNC);

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetGridWindowInBandEvents(flags, &req, &resp))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_EQ(OK,
        APISchGridWindowEventsRequest(flags, &req,
            &request_handle, &resp));
}

/**
* @Test Case Number: 70


* @brief: APISchGridWindowEventsRequest (CDB path) returns NOT_OK when
*         CDB_CCI_GetGridWindowInBandEvents returns NOT_OK.
* @details: The CDB function is called directly (no flash state check) and
*           its failure status is propagated back through the call chain.
* @param[in]    : Valid grid_req, grid_resp; CDB returns NOT_OK.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APISchGridWindowEventsRequest_CDB_ReturnsNotOkWhenCdbFails_TestNegative)
{
    GRID_EVENT_INFO events[1] {};
    GRID_SERVICE_INFO service {};
    service.p_grid_event = events;

    GRID_WINDOW_RESP resp {};
    resp.grid_resp_serv = &service;
    resp.num_services = 1U;
    resp.no_of_events = 0U;

    GRID_WINDOW_REQ req {};
    TAG request_handle = nullptr;
    UBYTE flags = static_cast<UBYTE>(GRID_FLAG_IN_BAND)
                | static_cast<UBYTE>(GRID_FLAG_SYNC);

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetGridWindowInBandEvents(flags, &req, &resp))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        APISchGridWindowEventsRequest(flags, &req,
            &request_handle, &resp));
}

/**
* @Test Case Number: 71


* @brief: APIGetExtendedEventInfo (CDB path) returns NOT_OK when
*         CDB_CCI_GetExtendedEventInfo itself returns NOT_OK.
* @details: Flash is accessible and inputs are valid, but the CDB function
*           reports failure.  The NOT_OK status is propagated to the caller.
* @param[in]    : Valid SERVICE_REF, event_id, event_info; CDB returns NOT_OK.
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Dvbsi_EitscNqTest,
        APIGetExtendedEventInfo_CDB_ReturnsNotOkWhenCdbFails_TestNegative)
{
    SERVICE_REF service_ref {};
    service_ref.service_id = event_ref_.service_id;
    EXTENDED_EVENT_INFO ext_info {};

    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        EitScGetFlashState())
        .Times(1)
        .WillOnce(::testing::Return(
            static_cast<EITSC_FLASH_ACCESS>(FLASH_NOT_ACCESSING)));
    EXPECT_CALL(GetInstance<Core_4_0_Dvbsi_EitscNqMock>(),
        CDB_CCI_GetExtendedEventInfo(&service_ref,
            event_ref_.event_id, &ext_info))
        .Times(1)
        .WillOnce(::testing::Return(NOT_OK));

    EXPECT_EQ(NOT_OK,
        APIGetExtendedEventInfo(&service_ref,
            event_ref_.event_id, &ext_info));
}

#endif /* STORE_EITSC_ONLY_IN_CDB && CDB_USED */
