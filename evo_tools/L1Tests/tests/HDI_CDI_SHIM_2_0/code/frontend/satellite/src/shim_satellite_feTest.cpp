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
* shim_satellite_feTest.cpp
* ============================
*
* @Author - CoPilot
* @Created date - 13-10-2025
*
* @brief This file contains the Test case implementation for /HDI_CDI_SHIM_2_0/code/frontend/satellite/src/shim_satellite_fe.c
* file it has UNIT test cases for SHIMRestartSatTunerDevices function.
*/

#include "shim_satellite_feMock.h"
#define TEST_FD_VALUE                    100

#ifdef __cplusplus
extern "C" {
#endif

/* Below defines are needed as these are defined in other source files and used by 
    shim_satellite_fe.c */
OS_EVENT *g_SHIM_tuner_sem;
OS_EVENT *g_SHIM_tuner_sync_sem;
int gtunerWriteFifoFd = 0;
bool isgenie = FALSE;
unsigned long gTotalSatTuners = SHIM_MAX_SATELLITE_TUNERS;
unsigned long gTotalTuners = SHIM_MAX_SATELLITE_TUNERS;
SHIM_RF_FRONTEND gTunerInfo[SHIM_MAX_SATELLITE_TUNERS] = {0};
extern SHIM_SATELLITE_FE_STATUS gSATFE;

#ifdef __cplusplus
}
#endif

namespace {
class HDI_CDI_SHIM_2_0_Shim_Satellite_feMocks : public ::testing::NiceMock<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>
{
public:
    HDI_CDI_SHIM_2_0_Shim_Satellite_feMocks() {}
    ~HDI_CDI_SHIM_2_0_Shim_Satellite_feMocks() {}
};

class HDI_CDI_SHIM_2_0_Shim_Satellite_feTest : public EvoBaseFixture<HDI_CDI_SHIM_2_0_Shim_Satellite_feMocks>
{
    public:
        HDI_CDI_SHIM_2_0_Shim_Satellite_feTest() {}
        ~HDI_CDI_SHIM_2_0_Shim_Satellite_feTest() {}
        void SetUp()
        {
            /* Initialize tuner info */
            for (int i = 0; i < gTotalTuners; i++)
            {
                gTunerInfo[i].fd = -1;
                gTunerInfo[i].satFeIndex = i;
            }

            /* Initialize satellite frontend structure */
            for (int i = 0; i < gTotalTuners; i++)
            {
                gSATFE.TunerDevice[i].fd = -1;
                gSATFE.TunerDevice[i].lock_requested = false;
                gSATFE.TunerDevice[i].lock_status = SAT_FRONT_END_NOT_LOCKED;
                gSATFE.TunerDevice[i].ConfiguredMode = 0;
                gSATFE.TunerDevice[i].mode = 0;
            }            
        }
        void TearDown(){}
};
}

/***************************************************************************************************
 * Unit Test functions for SHIMRestartSatTunerDevices functions.
 *
 * SHIMRestartSatTunerDevices:
 *       Function to close all satellite tuner devices and open it to support either single RF 
 *       inlet mode or normal mode
 **************************************************************************************************/

/***************************************************************************************************
 * Unit Test functions for SHIMRestartSatTunerDevices function.
 *
 * SHIMRestartSatTunerDevices:
 *       Function to close all satellite tuner devices and open them to support either 
 *       single RF inlet mode or normal mode. This includes:
 *       - Resetting LNB devices
 *       - Closing existing tuner file descriptors
 *       - Opening tuner devices with retry logic
 *       - Determining and configuring tuner modes (DVB-S/DVB-S2)
 **************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test SHIMRestartSatTunerDevices success scenario with DVB-S2 tuners
* @details: Verify that SHIMRestartSatTunerDevices correctly configures DVB-S2 tuners.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_Satellite_feTest, SHIMRestartSatTunerDevicesSuccessTestDVBS2Positive)
{
    /* Expect SHIMRestartLnbDevices to be called first */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        SHIMRestartLnbDevices())
        .Times(1);

    /* Expect tuner open operations (no existing FDs to close) */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::_, O_RDWR))
        .Times(2)
        .WillRepeatedly(testing::Return(TEST_FD_VALUE));

    /* Expect IOCTL calls to get DVB-S2 tuner modes */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_IOCTL(TEST_FD_VALUE, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<2>(TUNER_MODE_SAT_DVB_S2),
            testing::Return(0)));

    /* Invoke the function under test */
    EXPECT_EQ(OK, SHIMRestartSatTunerDevices());

    /* Verify DVB-S2 configuration */
    EXPECT_EQ(gSATFE.TunerDevice[0].ConfiguredMode, TUNER_MODE_SAT_DVB_S2);
    EXPECT_EQ(gSATFE.TunerDevice[1].ConfiguredMode, TUNER_MODE_SAT_DVB_S2);
}

/**
* @Test Case Number: 2
* @brief: Test SHIMRestartSatTunerDevices with tuner close failure
* @details: Verify that SHIMRestartSatTunerDevices handles failure when closing existing tuners.
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_Satellite_feTest, SHIMRestartSatTunerDevicesCloseFailureTestNegative)
{
    /* Setup: Initialize tuner with existing file descriptor */
    gTunerInfo[0].fd = 50;

    /* Expect SHIMRestartLnbDevices to be called first */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        SHIMRestartLnbDevices())
        .Times(1);

    /* Simulate tuner close failure */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_CLOSE(50))
        .Times(1)
        .WillOnce(testing::Return(-1));

    /* Invoke the function under test */
    EXPECT_EQ(NOT_OK, SHIMRestartSatTunerDevices());
}

/**
* @Test Case Number: 3
* @brief: Test SHIMRestartSatTunerDevices with tuner open failure (non-EBUSY)
* @details: Verify that SHIMRestartSatTunerDevices handles failure when opening tuners
*           with error other than EBUSY.
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_Satellite_feTest, SHIMRestartSatTunerDevicesOpenFailureTestNegative)
{
    /* Setup: Initialize tuners with existing file descriptors */
    gTunerInfo[0].fd = 50;

    /* Expect SHIMRestartLnbDevices to be called first */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        SHIMRestartLnbDevices())
        .Times(1);

    /* Expect tuner close operations for existing file descriptors */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_CLOSE(50))
        .Times(1)
        .WillOnce(testing::Return(0));

    /* Simulate tuner open failure (non-EBUSY error) */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::_, O_RDWR))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::InvokeWithoutArgs([]() { errno = ENOENT; }),
            testing::Return(-1)));

    /* Invoke the function under test */
    EXPECT_EQ(NOT_OK, SHIMRestartSatTunerDevices());
}

/**
* @Test Case Number: 4
* @brief: Test SHIMRestartSatTunerDevices with tuner open EBUSY retry success
* @details: Verify that SHIMRestartSatTunerDevices correctly retries when EBUSY error occurs
*           and succeeds on retry.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_Satellite_feTest, SHIMRestartSatTunerDevicesEBusyRetrySuccessTestPositive)
{
    /* Expect SHIMRestartLnbDevices to be called first */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        SHIMRestartLnbDevices())
        .Times(1);

    /* Expect delay function to be called during retry */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        OSTimeDly(TUNER_OPEN_RETRY_DELAY))
        .Times(1);

    /* Simulate first open failure with EBUSY, then success */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::StrEq("/dev/nds/tuner0"), O_RDWR))
        .Times(TUNER_OPEN_MAX_RETRIES)
        .WillOnce(testing::DoAll(
            testing::InvokeWithoutArgs([]() { errno = EBUSY; }),
            testing::Return(-1)))
        .WillOnce(testing::Return(TEST_FD_VALUE));

    /* For second tuner - immediate success */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::StrEq("/dev/nds/tuner1"), O_RDWR))
        .Times(1)
        .WillOnce(testing::Return(TEST_FD_VALUE + 1));

    /* Expect IOCTL calls to get tuner modes */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_IOCTL(testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<2>(TUNER_MODE_SAT_DVB_S),
            testing::Return(0)));

    /* Invoke the function under test */
    EXPECT_EQ(OK, SHIMRestartSatTunerDevices());
    /* Verify tuner info is properly set */
    EXPECT_EQ(gTunerInfo[0].fd, TEST_FD_VALUE);
    EXPECT_EQ(gTunerInfo[1].fd, TEST_FD_VALUE + 1);
    EXPECT_EQ(gSATFE.TunerDevice[0].fd, TEST_FD_VALUE);
    EXPECT_EQ(gSATFE.TunerDevice[1].fd, TEST_FD_VALUE + 1);
    EXPECT_EQ(gSATFE.TunerDevice[0].ConfiguredMode, TUNER_MODE_SAT_DVB_S);
    EXPECT_EQ(gSATFE.TunerDevice[1].ConfiguredMode, TUNER_MODE_SAT_DVB_S);

}

/**
* @Test Case Number: 5
* @brief: Test SHIMRestartSatTunerDevices success scenario with DVB-S tuners
* @details: Verify that SHIMRestartSatTunerDevices correctly restarts tuner devices
*           when all operations succeed and tuners support DVB-S2 mode.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_Satellite_feTest, SHIMRestartSatTunerDevicesSuccessTestDVBSPositive)
{
    /* Expect SHIMRestartLnbDevices to be called first */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        SHIMRestartLnbDevices())
        .Times(1);

    /* Expect tuner open operations */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::StrEq("/dev/nds/tuner0"), O_RDWR))
        .Times(1)
        .WillOnce(testing::Return(TEST_FD_VALUE));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::StrEq("/dev/nds/tuner1"), O_RDWR))
        .Times(1)
        .WillOnce(testing::Return(TEST_FD_VALUE + 1));

    /* Expect IOCTL calls to get tuner modes */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_IOCTL(testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<2>(TUNER_MODE_SAT_DVB_S2),
            testing::Return(0)));

    /* Invoke the function under test */
    EXPECT_EQ(OK, SHIMRestartSatTunerDevices());

    /* Verify tuner info is properly set */
    EXPECT_EQ(gTunerInfo[0].fd, TEST_FD_VALUE);
    EXPECT_EQ(gTunerInfo[1].fd, TEST_FD_VALUE + 1);
    EXPECT_EQ(gSATFE.TunerDevice[0].fd, TEST_FD_VALUE);
    EXPECT_EQ(gSATFE.TunerDevice[1].fd, TEST_FD_VALUE + 1);
    EXPECT_EQ(gSATFE.TunerDevice[0].ConfiguredMode, TUNER_MODE_SAT_DVB_S2);
    EXPECT_EQ(gSATFE.TunerDevice[1].ConfiguredMode, TUNER_MODE_SAT_DVB_S2);
}

/**
* @Test Case Number: 6
* @brief: Test SHIMRestartSatTunerDevices with IOCTL failure
* @details: Verify that SHIMRestartSatTunerDevices handles failure when getting tuner modes
*           and continues with next tuner.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_Satellite_feTest, SHIMRestartSatTunerDevicesIoctlFailureTestPositive)
{
    /* Setup: Initialize tuners with existing file descriptors */
    gTunerInfo[0].fd = 50;
    gTunerInfo[1].fd = 51;

    /* Expect SHIMRestartLnbDevices to be called first */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        SHIMRestartLnbDevices())
        .Times(1);

    /* Expect tuner close operations for existing file descriptors */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_CLOSE(50))
        .Times(1)
        .WillOnce(testing::Return(0));
    
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_CLOSE(51))
        .Times(1)
        .WillOnce(testing::Return(0));

    /* Expect tuner open operations */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_OPEN(testing::_, O_RDWR))
        .Times(2)
        .WillOnce(testing::Return(TEST_FD_VALUE))
        .WillOnce(testing::Return(TEST_FD_VALUE + 1));

    /* First tuner IOCTL fails, second succeeds */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_IOCTL(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(-1))  /* First call fails */
        .WillOnce(testing::DoAll(       /* Second call succeeds */
            testing::SetArgPointee<2>(TUNER_MODE_SAT_DVB_S),
            testing::Return(0)));

    /* Expect close for the failed tuner */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>(),
        TUNER_CLOSE(TEST_FD_VALUE))
        .Times(1)
        .WillOnce(testing::Return(0));

    /* Invoke the function under test */
    EXPECT_EQ(OK, SHIMRestartSatTunerDevices());

    /* Verify only second tuner is configured */
    EXPECT_EQ(gTunerInfo[0].fd, -1);  /* First tuner should remain uninitialized */
    EXPECT_EQ(gTunerInfo[1].fd, TEST_FD_VALUE + 1);  /* Second tuner should be set */
}
