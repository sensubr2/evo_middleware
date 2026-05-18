/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "sdbm_batdbMock.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Return;
using ::testing::SetArgPointee;

namespace {

class SdbmBatdbMocks : public ::testing::NiceMock<SdbmBatdbMock>
{
};

static constexpr UBYTE kServiceTypeHevcDigitalTv = 0x1FU;
static constexpr USHORT kOriginalNetworkId = 1U;
static constexpr USHORT kTransportStreamId = 1U;
static constexpr USHORT kServiceIdHevcNotAllowed = 1001U;
static constexpr USHORT kServiceIdHevcAllowed = 1002U;

class SdbmBatdbTest : public EvoBaseFixture<SdbmBatdbMocks>
{
protected:
    SERVICE_REF BuildServiceRef(USHORT service_id) const
    {
        SERVICE_REF service_ref{};
        service_ref.original_network_id = kOriginalNetworkId;
        service_ref.transport_stream_id = kTransportStreamId;
        service_ref.service_id = service_id;
        return service_ref;
    }
};

}  // namespace

/**
 * @Test Case Number: 1
 * @brief: Verify HEVC EIT schedule is skipped when HEVC is not allowed.
 * @details: The service list has one HEVC channel and CLIENT reports both 4K
 *           and HD HEVC as not allowed. EIT enable API must not be called.
 * @param[in]: One HEVC service in BAT test data.
 * @return: SDBMBATDB_EnableAllEITScheduleInfo returns OK.
 **/
TEST_F(SdbmBatdbTest,
    SDBMBATDB_EnableAllEITScheduleInfo_HEVCNotAllowed_TestNegative)
{
    const SERVICE_REF service_ref = BuildServiceRef(kServiceIdHevcNotAllowed);
    SDBMBATDB_TestSetBatService(&service_ref, kServiceTypeHevcDigitalTv);

    EXPECT_CALL(GetInstance<SdbmBatdbMock>(), APICommenceScheduleOrder())
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(),
        CLIENT_IsEITEnabledForThirdPartyServicesInBouquet())
        .Times(1)
        .WillOnce(Return(TRUE));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(),
        CLIENT_IsHEVCServiceAllowed(_, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE),
            SetArgPointee<1>(FALSE),
            Return(OK)));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(), APIEnableEitService(_, _))
        .Times(0);
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(), APIFinishScheduleOrder())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(SDBMBATDB_EnableAllEITScheduleInfo(), OK);
}

/**
 * @Test Case Number: 2
 * @brief: Verify HEVC EIT schedule is enabled when HEVC is allowed.
 * @details: The service list has one HEVC channel and CLIENT reports HEVC 4K
 *           is allowed. EIT enable API must be called for EIT_SCHED table.
 * @param[in]: One HEVC service in BAT test data.
 * @return: SDBMBATDB_EnableAllEITScheduleInfo returns OK.
 **/
TEST_F(SdbmBatdbTest,
    SDBMBATDB_EnableAllEITScheduleInfo_HEVCAllowed_TestPositive)
{
    const SERVICE_REF service_ref = BuildServiceRef(kServiceIdHevcAllowed);
    SDBMBATDB_TestSetBatService(&service_ref, kServiceTypeHevcDigitalTv);

    EXPECT_CALL(GetInstance<SdbmBatdbMock>(), APICommenceScheduleOrder())
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(),
        CLIENT_IsEITEnabledForThirdPartyServicesInBouquet())
        .Times(1)
        .WillOnce(Return(TRUE));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(),
        CLIENT_IsHEVCServiceAllowed(_, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE),
            SetArgPointee<1>(FALSE),
            Return(OK)));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(), APIEnableEitService(_, EIT_SCHED))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<SdbmBatdbMock>(), APIFinishScheduleOrder())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(SDBMBATDB_EnableAllEITScheduleInfo(), OK);
}
