/*****************************************************************************
*  Copyright (c) 2025       : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : qt_plugins
*  File Name            : ott_bundle_infoTest.cpp
*  Author               : Rohan Alli
*  Originated           : 2025-04-24
*
*  Description          : Test cases for ott_bundle_info.cpp
*
******************************************************************************/

#include "qtsystem_pluginMock.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>

using namespace stbsystem;
using namespace ::testing;


// Refactored class name: OttBundleInfoMocks
class Qt_PluginsOttBundleInfoMocks : public ::testing::NiceMock<Qt_PluginsSystemPlatformApiMock>
{
public:
    Qt_PluginsOttBundleInfoMocks() {}
    ~Qt_PluginsOttBundleInfoMocks() {}
};

// Refactored class name: OttBundleInfoTest
class QT_PluginsOttBundleInfoTest : public EvoBaseFixture<Qt_PluginsOttBundleInfoMocks>
{
public:
   void SetUp() override
   {
        // Create OttBundleInfo instance
        ottBundleInfo = new OttBundleInfo();
        // Initialize common variables
        appName = "TestApp";
        isAllowed = true;
        reason = ePlatformOttAppDenialReason_None;
   }
   void TearDown() override
   {
       // Clean up OttBundleInfo instance
       delete ottBundleInfo;
       ottBundleInfo = nullptr;
   }
protected:
    OttBundleInfo* ottBundleInfo = nullptr;
    QString appName;
    bool isAllowed;
    ePlatformOttAppDenialReason reason;
};


/**************************************************************************************************
* This file contains the Test case implementation of ott_bundle_info.c file of qt_plugins Evoconnect
* middleware component. It has test cases for IsAppLaunchAllowed and ReportAppLaunchFailureEvent functions
**************************************************************************************************/

/**
 * @Test Case Number: 1
 * @brief : isAppLaunchAllowed function validation
 *   To test isAppLaunchAllowed function for successful retrieval of app launch status.
 * @param[in]    :  QString
 * @return       :  QVariantMap
 **/
TEST_F(QT_PluginsOttBundleInfoTest, IsAppLaunchAllowedAppDenialReasonSuccessTestPositive)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_isAppLaunchAllowed(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(SetArgPointee<0>(isAllowed), SetArgPointee<1>(reason),
            Invoke([&](bool*, ePlatformOttAppDenialReason*, const char* appNamePtr) {
                EXPECT_STREQ(appName.toLocal8Bit().data(), appNamePtr); }),
        testing::Return (ePlatformSystem_OK)));

    // Act
    QVariantMap result = ottBundleInfo->isAppLaunchAllowed(appName);

    // Assert
    ASSERT_EQ(result[APP_IS_ALLOWED].toBool(), isAllowed);
    ASSERT_EQ(result[APP_DENIAL_REASON].toString(), "");
}

/*
 * @Test Case Number: 2
 * @brief : isAppLaunchAllowed function validation
 *   To test isAppLaunchAllowed function when PLATFORM_isAppLaunchAllowed returns an error.
 * @param[in]    :  QString
 * @return       :  QVariantMap
 **/
TEST_F(QT_PluginsOttBundleInfoTest, IsAppLaunchAllowedErrorTestNegative)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_isAppLaunchAllowed(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(Invoke([&](bool*, ePlatformOttAppDenialReason*, const char* appNamePtr) {
            EXPECT_STREQ(appName.toLocal8Bit().data(), appNamePtr); }),
        testing::Return(ePlatformSystem_Error)));

    // Act
    QVariantMap result = ottBundleInfo->isAppLaunchAllowed(appName);

    // Assert
    ASSERT_TRUE(result.isEmpty());
}

/**
 * @Test Case Number: 3
 * @brief : isAppLaunchAllowed function validation
 *   To test isAppLaunchAllowed function with different denial reasons.
 * @param[in]    :  QString
 * @return       :  QVariantMap
 **/
TEST_F(QT_PluginsOttBundleInfoTest, IsAppLaunchAllowed_DifferentDenialReasonsTestPositive)
{
    // Arrange
    isAllowed = false;
    std::map<ePlatformOttAppDenialReason, QString> denialReasonsMap = {
        {ePlatformOttAppDenialReason_Unauthorized, APP_DENIAL_REASON_UNAUTHORIZED},
        {ePlatformOttAppDenialReason_NonCompatible, APP_DENIAL_REASON_NON_COMPATIBLE},
        {ePlatformOttAppDenialReason_ProvisionNotReady, APP_DENIAL_REASON_PROV_NOT_READY},
        {ePlatformOttAppDenialReason_AppNotAvailable, APP_DENIAL_REASON_APP_NOT_AVAILABLE},
        {ePlatformOttAppDenialReason_CaMsgCardNotInsert, APP_DENIAL_REASON_CA_MSG_INSERT_CARD},
        {ePlatformOttAppDenialReason_CaMsgCardInvalid, APP_DENIAL_REASON_CA_MSG_CARD_INVALID},
        {ePlatformOttAppDenialReason_CaMsgCardBlackedOut, APP_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT},
        {ePlatformOttAppDenialReason_CaMsgCardNotAuthorized, APP_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED},
        {ePlatformOttAppDenialReason_CaMsgSecurityProblem, APP_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM},
        {ePlatformOttAppDenialReason_CaMsgWrongViewingCard, APP_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD},
        {ePlatformOttAppDenialReason_CaMsgUseNewCard, APP_DENIAL_REASON_CA_MSG_USE_NEW_CARD},
        {ePlatformOttAppDenialReason_CaMsgSpecial, APP_DENIAL_REASON_CA_MSG_SPECIAL},
        {ePlatformOttAppDenialReason_CaMsgWrongCardType, APP_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE},
        {ePlatformOttAppDenialReason_CommercialSTB, APP_DENIAL_REASON_COMMERCIAL_MODE},
        {ePlatformOttAppDenialReason_PartialDisconnect, APP_DENIAL_REASON_PARTIAL_DISCONNECT},
        {ePlatformOttAppDenialReason_SoftwareUpdateRequired, APP_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED},
        {ePlatformOttAppDenialReason_AppNotAvailableSoftwareUpdateRequired, APP_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED},
        {ePlatformOttAppDenialReason_InvalidSystemTime, APP_DENIAL_REASON_INVALID_SYSTEM_TIME},
        {ePlatformOttAppDenialReason_Unknown, APP_DENIAL_REASON_UNKNOWN}
    };

    for (const auto& pair : denialReasonsMap) {
        EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
            PLATFORM_isAppLaunchAllowed(testing::_, testing::_, testing::_)) // Changed mock class
            .Times(1)
            .WillOnce(testing::DoAll(SetArgPointee<0>(isAllowed), SetArgPointee<1>(pair.first),
                Invoke([&](bool*, ePlatformOttAppDenialReason*, const char* appNamePtr) {
                    EXPECT_STREQ(appName.toLocal8Bit().data(), appNamePtr); }),
            testing::Return (ePlatformSystem_OK)));

        // Act
        QVariantMap result = ottBundleInfo->isAppLaunchAllowed(appName);

        // Assert
        ASSERT_EQ(result[APP_IS_ALLOWED].toBool(), isAllowed);
        ASSERT_EQ(result[APP_DENIAL_REASON].toString(), pair.second);
        //reset reason to default
        reason = ePlatformOttAppDenialReason_None;
    }
}

/**
 * @Test Case Number: 4
 * @brief : isAppLaunchAllowed function validation
 *   To test isAppLaunchAllowed function with empty app name.
 * @param[in]    :  QString
 * @return       :  QVariantMap
 **/
TEST_F(QT_PluginsOttBundleInfoTest, IsAppLaunchAllowed_EmptyAppNameTestNegative)
{
    // Arrange
    QString appName = "";
    isAllowed = false;
    reason = ePlatformOttAppDenialReason_Unknown;
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_isAppLaunchAllowed(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(SetArgPointee<0>(isAllowed), SetArgPointee<1>(reason),
            Invoke([&](bool*, ePlatformOttAppDenialReason*, const char* appNamePtr) {
                EXPECT_STREQ(appName.toLocal8Bit().data(), appNamePtr); }),
        testing::Return( ePlatformSystem_OK)));

    // Act
    QVariantMap result = ottBundleInfo->isAppLaunchAllowed(appName);

    // Assert
    ASSERT_EQ(result[APP_IS_ALLOWED].toBool(), isAllowed);
    ASSERT_EQ(result[APP_DENIAL_REASON].toString(), APP_DENIAL_REASON_UNKNOWN);
}


/**
 * @Test Case Number: 5
 * @brief : reportAppLaunchFailureEvent function validation
 *   To test reportAppLaunchFailureEvent function with valid event details.
 * @param[in]    :  QString
 * @return       :  none
 **/
TEST_F(QT_PluginsOttBundleInfoTest, ReportAppLaunchFailureEvent_ValidEventDetailsTestPositive)
{
    // Arrange
    QString eventDetails = "App launch failed due to network issue";

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_sendApplaunchFailureEvent(testing::_))
        .Times(1);

    // Act
    ottBundleInfo->reportAppLaunchFailureEvent(eventDetails);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

/**
 * @Test Case Number: 6
 * @brief : reportAppLaunchFailureEvent function validation
 *   To test reportAppLaunchFailureEvent function with empty event details.
 * @param[in]    :  QString
 * @return       :  none
 **/
TEST_F(QT_PluginsOttBundleInfoTest, ReportAppLaunchFailureEvent_EmptyEventDetailsTestPositive)
{
    // Arrange
    QString eventDetails = "";

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_sendApplaunchFailureEvent(testing::_))
        .Times(1);

    // Act
    ottBundleInfo->reportAppLaunchFailureEvent(eventDetails);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

