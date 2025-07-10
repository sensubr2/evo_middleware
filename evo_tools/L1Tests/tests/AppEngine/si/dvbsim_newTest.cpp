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
 * dvbsim_newTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-07
 *
 * @brief This file contains the Test case implementation for AppEngine/code/si/dvbsim_new.c file.
 * It has UNIT test cases for DVBSIM_Handler with AP_EV_SDBM_BAT_UPDATE_AVAILABLE event.
 */

#include "dvbsimMock.h"
#include "commercialiconMock.h" // For AppEngine_commercialiconMock

namespace {
class AppEngineDvbsimNewMocks : public ::testing::NiceMock<AppEngine_dvbsimMock>,
    public ::testing::NiceMock<AppEngine_commercialiconMock>
{
public:
    AppEngineDvbsimNewMocks() {}
    ~AppEngineDvbsimNewMocks() {}
};

class AppEngineDvbsimNewTest : public EvoBaseFixture<AppEngineDvbsimNewMocks>
{
    public:
        void SetUp() override
        {

        }
        
        void TearDown() override {}

    protected:
        // Test payload structures for BAT update scenarios
        PL_APP_NEW_BAT_SUB_TABLE test_bat_payload;
        
        // Helper function to setup common mock expectations for ProcessNewBAT
        void SetupCommonBATMockExpectations(BOOLEAN is_bat_changed);
};

void AppEngineDvbsimNewTest::SetupCommonBATMockExpectations(BOOLEAN is_bat_changed)
{
    UBYTE commercial_property_value = false;
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_MonitorSITableLoadStatusWhileScanning())
    .Times(1)
    .WillOnce(testing::Return(0));

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), NetworkSearch_IsSearchStarted())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    // Mock expectations for VIDEOGUARD_GetBouquetID (from dvbsimMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), VIDEOGUARD_GetBouquetID(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(0x1234),
            testing::Return(OK)));
    
    // Mock expectations for DBS_API_GetNITAuthorizationStatus (from dvbsim_newMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), DBS_API_GetNITAuthorizationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(DBS_UNAUTHORIZE_NIT_TABLE_STATUS{DBS_AUTHORIZED_SI_TABLE, {0, 0}}),
            testing::Return(DP_API_STATUS_OK)));
    
    // Mock expectations for CLIENT_IsSignedNITEnable (from dvbsimMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_IsSignedNITEnable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));
    
    // Mock expectations for DBS_API_SetSITableLoadStatus (from dvbsim_newMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), DBS_API_SetSITableLoadStatus((uint32_t)BAT, (bool)true))
        .Times(1)
        .WillOnce(testing::Return(DP_API_STATUS_OK));

    // Mock expectations for CLIENT_IsPostProcessingRequiredForCableScan (from dvbsimMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_IsPostProcessingRequiredForCableScan())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));
    
    if (is_bat_changed == TRUE)
    {
        // Mock expectations when BAT is changed
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), PROFILE_InitialiseUserInfo((BOOLEAN)TRUE, SERVICE_CACHE_TYPE_MASK_BROADCASTER))
            .Times(1)
            .WillOnce(testing::Return());
        
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_BROADCASTER_UPDATE))
            .Times(1)
            .WillOnce(testing::Return(OK));
        
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), ONSIM_IsOtherNetworkServicesSupported())
            .Times(1)
            .WillOnce(testing::Return((BOOLEAN)TRUE));
        
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), ONSIM_NewBatReceived())
            .Times(1)
            .WillOnce(testing::Return(OK));
    }

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_PerformSGDAfterManualTune())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    // Mock expectations for SI monitoring (from dvbsimMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_IsSIMonitoringEnabled())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), ENGAPITransportStreamGetFrontEndTypes(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return(OK));

    /* Call of COMMERCIAL_ICON_ProcessNewBAT is indirectly verified by checking for its dependency */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(commercial_property_value),
        testing::Return(OK)));
    
    }

} // anonymous namespace

/**************************************************************************************************
* Unit Test functions for DVBSIM_Handler function with AP_EV_SDBM_BAT_UPDATE_AVAILABLE event
*
* DVBSIM_Handler:
*       This function handles SI database events including BAT updates.
*       When AP_EV_SDBM_BAT_UPDATE_AVAILABLE event is received, it calls ProcessNewBAT internally.
**************************************************************************************************/

/**
* @test Case Number: 1
* @brief: Test DVBSIM_Handler with AP_EV_SDBM_BAT_UPDATE_AVAILABLE event and NULL payload.
* @details: Verify that the function returns STATUS_CONTINUE but does not process the BAT when payload is NULL.
* @param[in] event AP_EV_SDBM_BAT_UPDATE_AVAILABLE event.
* @param[in] payload NULL pointer passed as payload.
* @return STATUS - Expected to return STATUS_CONTINUE.
**/
TEST_F(AppEngineDvbsimNewTest, negative_DVBSIM_Handler_BATUpdateAvailable_NullPayload_ReturnsStatusContinue)
{
    ULONG event = AP_EV_SDBM_BAT_UPDATE_AVAILABLE;
    void* payload = NULL;
    STATUS result = ERROR;

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), NetworkSearch_IsSearchStarted())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_MonitorSITableLoadStatusWhileScanning())
    .Times(1)
    .WillOnce(testing::Return(0));

    // Mock expectations for VIDEOGUARD_GetBouquetID (from dvbsimMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(0x1234),
            testing::Return(OK)));

    // Action: Call DVBSIM_Handler with NULL payload
    result = DVBSIM_Handler(event, payload);
    
    // Assertions: Function should return STATUS_CONTINUE but not process the BAT
    EXPECT_EQ(STATUS_CONTINUE, result);
}

/**
* @test Case Number: 2
* @brief: Test DVBSIM_Handler with AP_EV_SDBM_BAT_UPDATE_AVAILABLE event and is_bat_changed = FALSE.
* @details: Verify that the function processes BAT update correctly when is_bat_changed is FALSE.
*          Even when is_bat_changed is FALSE, it should trigger COMMERCIAL_ICON_ProcessNewBAT.
* @param[in] event AP_EV_SDBM_BAT_UPDATE_AVAILABLE event.
* @param[in] payload Valid PL_APP_NEW_BAT_SUB_TABLE with is_bat_changed = FALSE.
* @return STATUS - Expected to return STATUS_CONTINUE.
**/

TEST_F(AppEngineDvbsimNewTest, positive_DVBSIM_Handler_BATUpdateAvailable_BATUnchanged_ReturnsStatusContinue)
{
    ULONG event = AP_EV_SDBM_BAT_UPDATE_AVAILABLE;
    void* payload = &test_bat_payload;
    STATUS result = ERROR;

    // Initialize test payload structure
    memset(&test_bat_payload, 0, sizeof(test_bat_payload));

    // Setup BAT payload for unchanged case
    test_bat_payload.bouquet_id = 0x1234;
    test_bat_payload.is_bat_changed = (BOOLEAN)FALSE;
    test_bat_payload.list_size = 10;
    test_bat_payload.waiting_for_sync = (BOOLEAN)FALSE;

    // Setup mock expectations for BAT unchanged scenario
    SetupCommonBATMockExpectations((BOOLEAN)FALSE);
    
    // Mock expectations for service list notification - should not happen when BAT unchanged
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), TRANSPORTSTREAM_IsManualTuneCalledByEPG())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));
    
    // Action: Call DVBSIM_Handler with BAT unchanged payload
    result = DVBSIM_Handler(event, payload);
    
    // Assertions: Function should return STATUS_CONTINUE and process BAT update without change notifications
    EXPECT_EQ(STATUS_CONTINUE, result);
}

/**
* @test Case Number: 3
* @brief: Test DVBSIM_Handler with AP_EV_SDBM_BAT_UPDATE_AVAILABLE event and is_bat_changed = TRUE.
* @details: Verify that the function processes BAT update correctly when is_bat_changed is TRUE.
*          when is_bat_changed is TRUE also, it should trigger COMMERCIAL_ICON_ProcessNewBAT.
* @param[in] event AP_EV_SDBM_BAT_UPDATE_AVAILABLE event.
* @param[in] payload Valid PL_APP_NEW_BAT_SUB_TABLE with is_bat_changed = TRUE.
* @return STATUS - Expected to return STATUS_CONTINUE.
**/
TEST_F(AppEngineDvbsimNewTest, positive_DVBSIM_Handler_BATUpdateAvailable_BATChanged_ReturnsStatusContinue)
{
    ULONG event = AP_EV_SDBM_BAT_UPDATE_AVAILABLE;
    void* payload = &test_bat_payload;
    STATUS result = ERROR;

    memset(&test_bat_payload, 0, sizeof(test_bat_payload));

    // Setup BAT payload for changed case
    test_bat_payload.bouquet_id = 0x1234;
    test_bat_payload.is_bat_changed = (BOOLEAN)TRUE;
    test_bat_payload.list_size = 10;
    test_bat_payload.waiting_for_sync = (BOOLEAN)FALSE;

    // Setup mock expectations for BAT changed scenario
    SetupCommonBATMockExpectations((BOOLEAN)TRUE);
   
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_GetTableMaskForServiceListUpdation())
        .Times(1)
        .WillOnce(testing::Return(SI_EVENT_MASK_NIT | SI_EVENT_MASK_BAT));
   
    // Action: Call DVBSIM_Handler with BAT changed payload
    result = DVBSIM_Handler(event, payload);
    
    // Assertions: Function should return STATUS_CONTINUE and process BAT update
    EXPECT_EQ(STATUS_CONTINUE, result);
}

/**
* @test Case Number: 4
* @brief: Test DVBSIM_Handler with invalid event type.
* @details: Verify that the function returns STATUS_CONTINUE but does not process BAT when event is not 
*          AP_EV_SDBM_BAT_UPDATE_AVAILABLE.
* @param[in] event Invalid event type (not AP_EV_SDBM_BAT_UPDATE_AVAILABLE).
* @param[in] payload Valid PL_APP_NEW_BAT_SUB_TABLE.
* @return STATUS - Expected to return STATUS_CONTINUE.
**/
TEST_F(AppEngineDvbsimNewTest, negative_DVBSIM_Handler_InvalidEvent_ReturnsStatusContinue)
{
    ULONG event = 0xFFFFFFFF; // Invalid event
    void* payload = &test_bat_payload;
    STATUS result = ERROR;

    memset(&test_bat_payload, 0, sizeof(test_bat_payload));

    // Setup BAT payload for changed case
    test_bat_payload.bouquet_id = 0x1234;
    test_bat_payload.is_bat_changed = (BOOLEAN)TRUE;
    test_bat_payload.list_size = 10;
    test_bat_payload.waiting_for_sync = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), NetworkSearch_IsSearchStarted())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), CLIENT_MonitorSITableLoadStatusWhileScanning())
        .Times(1)
        .WillOnce(testing::Return(0));

    // Mock expectations for VIDEOGUARD_GetBouquetID (from dvbsimMock.h)
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(0x1234),
            testing::Return(OK)));

    // Action: Call DVBSIM_Handler with invalid event
    result = DVBSIM_Handler(event, payload);
    
    // Assertions: Function should return STATUS_CONTINUE but not process BAT
    EXPECT_EQ(STATUS_CONTINUE, result);
}
