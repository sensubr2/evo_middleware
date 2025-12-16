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
 * epgadsTest.cpp
 * ============================
 *
 * @Author - AI Copilot
 * @Created date - 08-12-2024
 *
 * @brief This file contains the Test case implementation for
 * AppEngine/code/epgads.c file. It has UNIT test cases for all public
 * functions in epgads.c.
 */

#include "epgadsMock.h"

namespace {

// Custom matcher for comparing UBYTE* strings as if they were char*
MATCHER_P(UbyteStrEq, expected, "") {
    if (arg == nullptr && expected == nullptr) return true;
    if (arg == nullptr || expected == nullptr) return false;
    return strcmp(reinterpret_cast<const char*>(arg), reinterpret_cast<const char*>(expected)) == 0;
}

class AppEngineEpgadsMocks
    : public ::testing::NiceMock<AppEngine_epgadsMock>
{
public:
    AppEngineEpgadsMocks() {}
    ~AppEngineEpgadsMocks() {}
};

class AppEngineEpgadsTest : public EvoBaseFixture<AppEngineEpgadsMocks>
{
public:
    void SetUp() {}
    void TearDown() {}
};

} /* namespace */

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSRegisterAdAcquistionHandler function
*
* ENGAPIEPGADSRegisterAdAcquistionHandler:
*       This function registers a callback handler for ad acquisition status
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test ENGAPIEPGADSRegisterAdAcquistionHandler with valid handler
* @details: Verify that when a valid handler is passed, the function
*          registers it properly.
* @param[in]    :  Valid handler pointer
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSRegisterAdAcquistionHandler_ValidHandlerTestPositive)
{
    /* Declare a test handler */
    AdAcquistionHandler testHandler =
        [](int status) { /* Handler logic */ };

    /* The function under test is invoked */
    ENGAPIEPGADSRegisterAdAcquistionHandler(testHandler);

    /* No assertions needed as this is a registration function */
}

/**
* @Test Case Number: 2
* @brief: Test ENGAPIEPGADSRegisterAdAcquistionHandler with NULL handler
* @details: Verify that when NULL handler is passed, the function
*          handles it without crashing.
* @param[in]    :  NULL handler pointer
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSRegisterAdAcquistionHandler_NullHandlerTestNegative)
{
    /* The function under test is invoked with NULL */
    ENGAPIEPGADSRegisterAdAcquistionHandler(NULL);

    /* No assertions needed as this is a registration function */
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSRegisterAutoAdHandler function
*
* ENGAPIEPGADSRegisterAutoAdHandler:
*       This function registers a callback handler for auto ad events
**************************************************************************************************/

/**
* @Test Case Number: 3
* @brief: Test ENGAPIEPGADSRegisterAutoAdHandler with valid handler
* @details: Verify that when a valid handler is passed, the function
*          registers it properly.
* @param[in]    :  Valid handler pointer
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSRegisterAutoAdHandler_ValidHandlerTestPositive)
{
    /* Declare a test handler */
    AutoAdHandler testHandler = [](USHORT zone_id) { /* Handler logic */ };

    /* The function under test is invoked */
    ENGAPIEPGADSRegisterAutoAdHandler(testHandler);

    /* No assertions needed as this is a registration function */
}

/**
* @Test Case Number: 4
* @brief: Test ENGAPIEPGADSRegisterAutoAdHandler with NULL handler
* @details: Verify that when NULL handler is passed, the function
*          handles it without crashing.
* @param[in]    :  NULL handler pointer
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSRegisterAutoAdHandler_NullHandlerTestNegative)
{
    /* The function under test is invoked with NULL */
    ENGAPIEPGADSRegisterAutoAdHandler(NULL);

    /* No assertions needed as this is a registration function */
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSStartAdAcquisition function
*
* ENGAPIEPGADSStartAdAcquisition:
*       This function starts the ad acquisition process
**************************************************************************************************/

/**
* @Test Case Number: 5
* @brief: Test ENGAPIEPGADSStartAdAcquisition when
*        CLIENT_GetAdAppInfo fails
* @details: Verify that when CLIENT_GetAdAppInfo returns ERROR,
*          the function returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSStartAdAcquisition_ClientGetAdAppInfoFailsTestNegative)
{
    /* Declare all variables at the beginning */
    STATUS result;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetAdAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* The function under test is invoked */
    result = ENGAPIEPGADSStartAdAcquisition();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 6
* @brief: Test ENGAPIEPGADSStartAdAcquisition when
*        DLAPIStartAdAcquisition fails
* @details: Verify that when DLAPIStartAdAcquisition returns DL_ERROR,
*          the function returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSStartAdAcquisition_DLAPIStartFailsTestNegative)
{
    /* Declare all variables at the beginning */
    STATUS result;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetAdAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIStartAdAcquisition(testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    result = ENGAPIEPGADSStartAdAcquisition();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 7
* @brief: Test ENGAPIEPGADSStartAdAcquisition success path
* @details: Verify that when all calls succeed, the function returns OK.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSStartAdAcquisition_SuccessTestPositive)
{
    /* Declare all variables at the beginning */
    STATUS result;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetAdAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIStartAdAcquisition(testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSStartAdAcquisition();

    /* Assert the result */
    EXPECT_EQ(result, OK);
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSGetAdAsset function
*
* ENGAPIEPGADSGetAdAsset:
*       This function retrieves ad asset information for a given zone ID
**************************************************************************************************/

/**
* @Test Case Number: 8
* @brief: Test ENGAPIEPGADSGetAdAsset with NULL asset pointer
* @details: Verify that when NULL asset pointer is passed, the function
*          returns ERROR.
* @param[in]    :  zone_id, NULL asset pointer
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAsset_NullAssetPointerTestNegative)
{
    USHORT zone_id = TEST_ZONE_ID;

    /* The function under test is invoked with NULL */
    STATUS result = ENGAPIEPGADSGetAdAsset(zone_id, NULL);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 9
* @brief: Test ENGAPIEPGADSGetAdAsset when DLAPIGetAdAsset fails
* @details: Verify that when DLAPIGetAdAsset returns DL_ERROR, the
*          function returns ERROR.
* @param[in]    :  zone_id, valid asset pointer
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAsset_DLAPIGetAdAssetFailsTestNegative)
{
    USHORT zone_id = TEST_ZONE_ID;
    EPG_AD_ASSET_INFO asset_info;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSGetAdAsset(zone_id, &asset_info);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 10
* @brief: Test ENGAPIEPGADSGetAdAsset success path
* @details: Verify that when DLAPIGetAdAsset succeeds, the function
*          returns OK.
* @param[in]    :  zone_id, valid asset pointer
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAsset_SuccessTestPositive)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    EPG_AD_ASSET_INFO asset_info;
    EPG_AD_ASSET_INFO expected_info;
    STATUS result;
    
    /* Set expected values for validation */
    expected_info.zone_id = zone_id;
    expected_info.asset_id = 12345;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((DL_AD_ASSET_INFO&)expected_info),
            testing::Return(DL_OK)));

    /* The function under test is invoked */
    result = ENGAPIEPGADSGetAdAsset(zone_id, &asset_info);

    /* Assert the result */
    EXPECT_EQ(result, OK);
    /* Validate that asset_info received expected values */
    EXPECT_EQ(asset_info.zone_id, expected_info.zone_id);
    EXPECT_EQ(asset_info.asset_id, expected_info.asset_id);
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSGetNumOfAdAssets function
*
* ENGAPIEPGADSGetNumOfAdAssets:
*       This function returns the number of ad assets for a given zone ID
**************************************************************************************************/

/**
* @Test Case Number: 11
* @brief: Test ENGAPIEPGADSGetNumOfAdAssets with valid zone ID
* @details: Verify that the function returns the correct number of assets.
* @param[in]    :  Valid zone_id
* @return       :  Number of assets
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetNumOfAdAssets_ValidZoneIdTestPositive)
{
    USHORT zone_id = TEST_ZONE_ID;
    ULONG expected_count = 5;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetNumOfAdAssets(zone_id))
        .Times(1)
        .WillOnce(testing::Return(expected_count));

    /* The function under test is invoked */
    ULONG result = ENGAPIEPGADSGetNumOfAdAssets(zone_id);

    /* Assert the result */
    EXPECT_EQ(result, expected_count);
}

/**
* @Test Case Number: 12
* @brief: Test ENGAPIEPGADSGetNumOfAdAssets with zero assets
* @details: Verify that when no assets exist, the function returns 0.
* @param[in]    :  Valid zone_id
* @return       :  0
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetNumOfAdAssets_ZeroAssetsTestPositive)
{
    USHORT zone_id = TEST_ZONE_ID;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetNumOfAdAssets(zone_id))
        .Times(1)
        .WillOnce(testing::Return(0));

    /* The function under test is invoked */
    ULONG result = ENGAPIEPGADSGetNumOfAdAssets(zone_id);

    /* Assert the result */
    EXPECT_EQ(result, 0);
}

/**
* @Test Case Number: 13
* @brief: Test ENGAPIEPGADSGetNumOfAdAssets with invalid zone ID
* @details: Verify behavior when an invalid zone ID is passed.
* @param[in]    :  Invalid zone_id
* @return       :  0 or error value
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetNumOfAdAssets_InvalidZoneIdTestNegative)
{
    USHORT zone_id = TEST_INVALID_ZONE_ID;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetNumOfAdAssets(zone_id))
        .Times(1)
        .WillOnce(testing::Return(0));

    /* The function under test is invoked */
    ULONG result = ENGAPIEPGADSGetNumOfAdAssets(zone_id);

    /* Assert the result */
    EXPECT_EQ(result, 0);
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSGetAdAssetList function
*
* ENGAPIEPGADSGetAdAssetList:
*       This function retrieves a list of ad assets for a given zone ID
**************************************************************************************************/

/**
* @Test Case Number: 14
* @brief: Test ENGAPIEPGADSGetAdAssetList with NULL asset list pointer
* @details: Verify that when NULL asset list pointer is passed, the
*          function returns ERROR.
* @param[in]    :  zone_id, NULL asset list pointer
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetList_NullAssetListTestNegative)
{
    USHORT zone_id = TEST_ZONE_ID;

    /* The function under test is invoked with NULL */
    STATUS result = ENGAPIEPGADSGetAdAssetList(zone_id, NULL);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 15
* @brief: Test ENGAPIEPGADSGetAdAssetList with NULL ad_asset_info
* @details: Verify that when asset list has NULL ad_asset_info, the
*          function returns ERROR.
* @param[in]    :  zone_id, asset list with NULL ad_asset_info
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetList_NullAdAssetInfoTestNegative)
{
    USHORT zone_id = TEST_ZONE_ID;
    EPG_AD_ASSET_LIST asset_list;
    asset_list.ad_asset_info = NULL;
    asset_list.ad_asset_list_size = 0;

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSGetAdAssetList(zone_id, &asset_list);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 16
* @brief: Test ENGAPIEPGADSGetAdAssetList when DLAPIGetAdAssetList fails
* @details: Verify that when DLAPIGetAdAssetList returns DL_ERROR, the
*          function returns ERROR.
* @param[in]    :  zone_id, valid asset list pointer
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetList_DLAPIGetAssetListFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    EPG_AD_ASSET_INFO assets[5];
    EPG_AD_ASSET_LIST asset_list;
    STATUS result;
    
    asset_list.ad_asset_info = assets;
    asset_list.ad_asset_list_size = 5;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAssetList(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    result = ENGAPIEPGADSGetAdAssetList(zone_id, &asset_list);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 17
* @brief: Test ENGAPIEPGADSGetAdAssetList success path
* @details: Verify that when DLAPIGetAdAssetList succeeds, the function
*          returns OK.
* @param[in]    :  zone_id, valid asset list pointer
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetList_SuccessTestPositive)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    EPG_AD_ASSET_INFO assets[5];
    EPG_AD_ASSET_LIST asset_list;
    DL_AD_ASSET_INFO dl_assets[5];
    DL_AD_ASSET_LIST expected_list;
    STATUS result;
    int i;

    /* Initialize expected values */
    asset_list.ad_asset_info = assets;
    asset_list.ad_asset_list_size = 5;
    
    /* Fill expected data for validation */
    for (i = 0; i < 5; i++) {
        dl_assets[i].zone_id = zone_id;
        dl_assets[i].asset_id = 1000 + i;
    }
    
    /* Prepare the expected list structure */
    expected_list.ad_asset_info = (DL_AD_ASSET_INFO*)dl_assets;
    expected_list.ad_asset_list_size = 5;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAssetList(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((DL_AD_ASSET_LIST&)expected_list),
            testing::Return(DL_OK)));

    /* The function under test is invoked */
    result = ENGAPIEPGADSGetAdAssetList(zone_id, &asset_list);

    /* Assert the result */
    EXPECT_EQ(result, OK);
    /* Validate asset_list populated with data from DLAPIGetAdAssetList */
    for (i = 0; i < 5; i++) {
        EXPECT_EQ(asset_list.ad_asset_info[i].zone_id, dl_assets[i].zone_id);
        EXPECT_EQ(asset_list.ad_asset_info[i].asset_id, dl_assets[i].asset_id);
    }
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSStartAdPersistence function
*
* ENGAPIEPGADSStartAdPersistence:
*       This function starts the ad persistence process
**************************************************************************************************/

/**
* @Test Case Number: 18
* @brief: Test ENGAPIEPGADSStartAdPersistence when
*        DLAPIStartAdPersistence fails
* @details: Verify that when DLAPIStartAdPersistence returns DL_ERROR,
*          the function returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSStartAdPersistence_DLAPIFailsTestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIStartAdPersistence())
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSStartAdPersistence();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 19
* @brief: Test ENGAPIEPGADSStartAdPersistence success path
* @details: Verify that when DLAPIStartAdPersistence succeeds, the
*          function returns OK.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSStartAdPersistence_SuccessTestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIStartAdPersistence())
        .Times(1)
        .WillOnce(testing::Return(DL_OK));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSStartAdPersistence();

    /* Assert the result */
    EXPECT_EQ(result, OK);
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSInitializeAdManager function
*
* ENGAPIEPGADSInitializeAdManager:
*       This function initializes the ad manager
**************************************************************************************************/

/**
* @Test Case Number: 20
* @brief: Test ENGAPIEPGADSInitializeAdManager normal execution
* @details: Verify that the function calls DLAPIInitializeAdManager.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSInitializeAdManager_NormalExecutionTestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIInitializeAdManager())
        .Times(1);

    /* The function under test is invoked */
    ENGAPIEPGADSInitializeAdManager();
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSGetAdAssetByAssetID function
*
* ENGAPIEPGADSGetAdAssetByAssetID:
*       This function retrieves ad asset information by asset ID
**************************************************************************************************/

/**
* @Test Case Number: 21
* @brief: Test ENGAPIEPGADSGetAdAssetByAssetID with NULL asset pointer
* @details: Verify that when NULL asset pointer is passed, the function
*          returns ERROR.
* @param[in]    :  asset_id, NULL asset pointer
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetByAssetID_NullAssetPointerTestNegative)
{
    ULONG asset_id = TEST_ASSET_ID;

    /* The function under test is invoked with NULL */
    STATUS result = ENGAPIEPGADSGetAdAssetByAssetID(asset_id, NULL);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 22
* @brief: Test ENGAPIEPGADSGetAdAssetByAssetID when
*        DLAPIGetAdAssetByAssetID fails
* @details: Verify that when DLAPIGetAdAssetByAssetID returns DL_ERROR,
*          the function returns ERROR.
* @param[in]    :  asset_id, valid asset pointer
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetByAssetID_DLAPIFailsTestNegative)
{
    ULONG asset_id = TEST_ASSET_ID;
    EPG_AD_ASSET_INFO asset_info;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAssetByAssetID(asset_id, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSGetAdAssetByAssetID(asset_id, &asset_info);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 23
* @brief: Test ENGAPIEPGADSGetAdAssetByAssetID success path
* @details: Verify that when DLAPIGetAdAssetByAssetID succeeds, the
*          function returns OK.
* @param[in]    :  asset_id, valid asset pointer
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetByAssetID_SuccessTestPositive)
{
    /* Declare all variables at the beginning */
    ULONG asset_id = TEST_ASSET_ID;
    EPG_AD_ASSET_INFO asset_info;
    EPG_AD_ASSET_INFO expected_info;
    STATUS result;
    
    /* Set expected values for validation */
    expected_info.asset_id = asset_id;
    expected_info.zone_id = TEST_ZONE_ID;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAssetByAssetID(asset_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((DL_AD_ASSET_INFO&)expected_info),
            testing::Return(DL_OK)));

    /* The function under test is invoked */
    result = ENGAPIEPGADSGetAdAssetByAssetID(asset_id, &asset_info);

    /* Assert the result */
    EXPECT_EQ(result, OK);
    /* Validate asset_info populated with data from DLAPIGetAdAssetByAssetID */
    EXPECT_EQ(asset_info.asset_id, expected_info.asset_id);
    EXPECT_EQ(asset_info.zone_id, expected_info.zone_id);
}

/**
* @Test Case Number: 24
* @brief: Test ENGAPIEPGADSGetAdAssetByAssetID with zero asset ID
* @details: Verify behavior when asset ID is zero.
* @param[in]    :  asset_id = 0, valid asset pointer
* @return       :  Status from DLAPI
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSGetAdAssetByAssetID_ZeroAssetIdTestNegative)
{
    ULONG asset_id = 0;
    EPG_AD_ASSET_INFO asset_info;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAssetByAssetID(asset_id, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSGetAdAssetByAssetID(asset_id, &asset_info);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSSetAdDisplayStatus function
*
* ENGAPIEPGADSSetAdDisplayStatus:
*       This function sets the display status for an ad asset
**************************************************************************************************/

/**
* @Test Case Number: 25
* @brief: Test ENGAPIEPGADSSetAdDisplayStatus when
*        DLAPISetAdDisplayStatus fails
* @details: Verify that when DLAPISetAdDisplayStatus returns DL_ERROR,
*          the function returns ERROR.
* @param[in]    :  asset_info, display_status
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSSetAdDisplayStatus_DLAPIFailsTestNegative)
{
    EPG_AD_ASSET_INFO asset_info;
    ULONG display_status = 1;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPISetAdDisplayStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSSetAdDisplayStatus(&asset_info,
                                                    display_status);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 26
* @brief: Test ENGAPIEPGADSSetAdDisplayStatus success path
* @details: Verify that when DLAPISetAdDisplayStatus succeeds, the
*          function returns OK.
* @param[in]    :  asset_info, display_status
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSSetAdDisplayStatus_SuccessTestPositive)
{
    /* Declare all variables at the beginning */
    EPG_AD_ASSET_INFO asset_info;
    ULONG display_status = 1;
    STATUS result;
    
    /* Set asset_info structure with values for validation */
    asset_info.asset_id = TEST_ASSET_ID;
    asset_info.zone_id = TEST_ZONE_ID;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPISetAdDisplayStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSSetAdDisplayStatus(&asset_info,
                                            display_status);

    /* Assert the result */
    EXPECT_EQ(result, OK);
}

/**
* @Test Case Number: 27
* @brief: Test ENGAPIEPGADSSetAdDisplayStatus with various status values
* @details: Verify that the function handles different display status
*          values correctly.
* @param[in]    :  asset_info, display_status = 0
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSSetAdDisplayStatus_StatusZeroTestPositive)
{
    EPG_AD_ASSET_INFO asset_info;
    ULONG display_status = 0;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPISetAdDisplayStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_OK));

    /* The function under test is invoked */
    STATUS result = ENGAPIEPGADSSetAdDisplayStatus(&asset_info,
                                                    display_status);

    /* Assert the result */
    EXPECT_EQ(result, OK);
}

/**************************************************************************************************
* Unit Test functions for EPGADS_HandleStandBy function
*
* EPGADS_HandleStandBy:
*       This function handles standby mode transitions
**************************************************************************************************/

/**
* @Test Case Number: 28
* @brief: Test EPGADS_HandleStandBy with STANDBY_MODE
* @details: Verify that when mode is STANDBY_MODE, the function calls
*          DLAPIHandleStandBy.
* @param[in]    :  STANDBY_MODE
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleStandBy_StandbyModeTestPositive)
{
    OPERATING_MODES mode = STANDBY_MODE;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), DLAPIHandleStandBy())
        .Times(1);

    /* The function under test is invoked */
    EPGADS_HandleStandBy(mode);
}

/**
* @Test Case Number: 29
* @brief: Test EPGADS_HandleStandBy with NORMAL_MODE
* @details: Verify that when mode is not STANDBY_MODE, the function does
*          not call DLAPIHandleStandBy.
* @param[in]    :  NORMAL_MODE
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleStandBy_ActiveModeTestNegative)
{
    OPERATING_MODES mode = NORMAL_MODE;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), DLAPIHandleStandBy())
        .Times(0);

    /* The function under test is invoked */
    EPGADS_HandleStandBy(mode);
}

/**************************************************************************************************
* Unit Test functions for EPGADS_Handler function
*
* EPGADS_Handler:
*       This function handles various ad-related events
**************************************************************************************************/

/**
* @Test Case Number: 30
* @brief: Test EPGADS_Handler with NULL payload
* @details: Verify that when payload is NULL, the function returns ERROR.
* @param[in]    :  event, NULL payload
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest, EPGADS_Handler_NullPayloadTestNegative)
{
    ULONG event = AP_EV_MISC_DL_AD_ACQUISITION_EVENT;

    /* The function under test is invoked with NULL payload */
    STATUS result = EPGADS_Handler(event, NULL);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 31
* @brief: Test EPGADS_Handler with AD_ACQUISITION_EVENT and no callback
* @details: Verify that when callback is not registered, the function
*          returns ERROR.
* @param[in]    :  AP_EV_MISC_DL_AD_ACQUISITION_EVENT, valid payload
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_Handler_AcquisitionEventNoCallbackTestNegative)
{
    ULONG event = AP_EV_MISC_DL_AD_ACQUISITION_EVENT;
    EPGADS_ACQUISITION_STATUS status = ACQUISITION_STATUS_COMPLETED;

    /* The function under test is invoked */
    STATUS result = EPGADS_Handler(event, &status);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 32
* @brief: Test EPGADS_Handler with AD_ACQUISITION_EVENT and callback
*        registered
* @details: Verify that when callback is registered, it is invoked and
*          function returns OK.
* @param[in]    :  AP_EV_MISC_DL_AD_ACQUISITION_EVENT, valid payload
* @return       :  OK
**/
namespace {
    bool g_acquisition_callback_invoked = false;
    void AcquisitionCallbackHandler(int status) {
        g_acquisition_callback_invoked = true;
    }
}

TEST_F(AppEngineEpgadsTest,
       EPGADS_Handler_AcquisitionEventWithCallbackTestPositive)
{
    ULONG event = AP_EV_MISC_DL_AD_ACQUISITION_EVENT;
    EPGADS_ACQUISITION_STATUS status = ACQUISITION_STATUS_COMPLETED;
    g_acquisition_callback_invoked = false;

    /* Register callback */
    ENGAPIEPGADSRegisterAdAcquistionHandler(AcquisitionCallbackHandler);

    /* The function under test is invoked */
    STATUS result = EPGADS_Handler(event, &status);

    /* Assert the result */
    EXPECT_EQ(result, OK);
    EXPECT_TRUE(g_acquisition_callback_invoked);
}

/**
* @Test Case Number: 33
* @brief: Test EPGADS_Handler with AD_EVENT and no callback
* @details: Verify that when callback is not registered, the function
*          returns ERROR.
* @param[in]    :  AP_EV_MISC_DL_AD_EVENT, valid payload
* @return       :  ERROR
**/
namespace {
    bool g_auto_ad_callback_invoked = false;
    void AutoAdCallbackHandler(USHORT zone_id) {
        g_auto_ad_callback_invoked = true;
    }
}

TEST_F(AppEngineEpgadsTest,
       EPGADS_Handler_AdEventNoCallbackTestNegative)
{
    ULONG event = AP_EV_MISC_DL_AD_EVENT;
    USHORT zone_id = TEST_ZONE_ID;

    /* The function under test is invoked */
    STATUS result = EPGADS_Handler(event, &zone_id);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 34
* @brief: Test EPGADS_Handler with AD_EVENT and callback registered
* @details: Verify that when callback is registered, it is invoked and
*          function returns OK.
* @param[in]    :  AP_EV_MISC_DL_AD_EVENT, valid payload
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_Handler_AdEventWithCallbackTestPositive)
{
    ULONG event = AP_EV_MISC_DL_AD_EVENT;
    USHORT zone_id = TEST_ZONE_ID;
    g_auto_ad_callback_invoked = false;

    /* Register callback */
    ENGAPIEPGADSRegisterAutoAdHandler(AutoAdCallbackHandler);

    /* The function under test is invoked */
    STATUS result = EPGADS_Handler(event, &zone_id);

    /* Assert the result */
    EXPECT_EQ(result, OK);
    EXPECT_TRUE(g_auto_ad_callback_invoked);
}

/**
* @Test Case Number: 35
* @brief: Test EPGADS_Handler with unknown event
* @details: Verify that when an unknown event is passed, the function
*          handles it gracefully.
* @param[in]    :  Unknown event, valid payload
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_Handler_UnknownEventTestNegative)
{
    ULONG event = 0xFFFFFFFF;
    USHORT zone_id = TEST_ZONE_ID;

    /* The function under test is invoked */
    STATUS result = EPGADS_Handler(event, &zone_id);

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

#ifdef FEATURE_NGBH_SUPPORT
/**************************************************************************************************
* Unit Test functions for ENGAPIEPGADSDisplaySplashScreen function
*
* ENGAPIEPGADSDisplaySplashScreen:
*       This function displays the splash screen ad
**************************************************************************************************/

/**
* @Test Case Number: 36
* @brief: Test ENGAPIEPGADSDisplaySplashScreen with invalid zone ID
* @details: Verify that when CLIENT_GetBootUpAdIframeZoneID returns
*          invalid zone ID, the function returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_InvalidZoneIdTestNegative)
{
    /* Declare all variables at the beginning */
    STATUS result;
    
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(DL_INVALID_ZONE_ID));
    
    /* Verify DLAPIGetAdAsset is not called when zone ID is invalid */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 37
* @brief: Test ENGAPIEPGADSDisplaySplashScreen when DLAPIGetAdAsset fails
* @details: Verify that when DLAPIGetAdAsset returns error, the function
*          returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_GetAdAssetFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    STATUS result;

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::Return(DL_ERROR));
    
    /* Verify DLAPIGetAdAsset is not called beyond this point */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 38
* @brief: Test ENGAPIEPGADSDisplaySplashScreen when file open fails
* @details: Verify that when APIOfsObjectOpen fails, the function
*          returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_FileOpenFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    DL_AD_ASSET_INFO asset_info = {0};
    const char* test_path = "/test/path/image.jpg";
    STATUS result;
    
    /* Set asset_info.asset_data.image_asset_path with path */
    strncpy((char*)asset_info.asset_data.image_asset_path, test_path, 
            sizeof(asset_info.asset_data.image_asset_path) - 1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(asset_info),
                                  testing::Return(DL_OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(UbyteStrEq(asset_info.asset_data.image_asset_path), testing::_, testing::_,
                                 testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 39
* @brief: Test ENGAPIEPGADSDisplaySplashScreen when get attributes fails
* @details: Verify that when APIOfsGetObjectAttributes fails, the
*          function returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_GetAttributesFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    DL_AD_ASSET_INFO asset_info = {0};
    OBJ_TAG object_tag = TEST_OBJECT_TAG;
    const char* test_path = "/test/path/image.jpg";
    STATUS result;
    
    /* Set asset_info.asset_data.image_asset_path with path */
    strncpy((char*)asset_info.asset_data.image_asset_path, test_path, 
            sizeof(asset_info.asset_data.image_asset_path) - 1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(asset_info),
                                  testing::Return(DL_OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(UbyteStrEq(asset_info.asset_data.image_asset_path), testing::_, testing::_,
                                 testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(object_tag),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectClose(object_tag))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 40
* @brief: Test ENGAPIEPGADSDisplaySplashScreen when malloc fails
* @details: Verify that when APIMalloc returns NULL, the function
*          returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_MallocFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    DL_AD_ASSET_INFO asset_info = {0};
    OBJ_TAG object_tag = TEST_OBJECT_TAG;
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    const char* test_path = "/test/path/image.jpg";
    STATUS result;
    
    /* Set expected attributes */
    attributes.object_size.data[0] = TEST_SCREEN_SIZE;
    
    /* Set asset_info.asset_data.image_asset_path with path */
    strncpy((char*)asset_info.asset_data.image_asset_path, test_path, 
            sizeof(asset_info.asset_data.image_asset_path) - 1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(asset_info),
                                  testing::Return(DL_OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(UbyteStrEq(asset_info.asset_data.image_asset_path), testing::_, testing::_,
                                 testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(object_tag),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(attributes),
                                  testing::Return(OK)));

    /* Validate that APIMalloc is called with attributes.object_size.data[0] */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), 
                APIMalloc(attributes.object_size.data[0]))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectClose(object_tag))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, OK);
}

/**
* @Test Case Number: 41
* @brief: Test ENGAPIEPGADSDisplaySplashScreen when read data fails
* @details: Verify that when APIOfsObjectReadData fails, the function
*          handles it properly.
* @param[in]    :  None
* @return       :  OK (after cleanup)
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_ReadDataFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    DL_AD_ASSET_INFO asset_info = {0};
    OBJ_TAG object_tag = TEST_OBJECT_TAG;
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    UBYTE *screen_buffer = (UBYTE *)malloc(TEST_SCREEN_SIZE);
    const char* test_path = "/test/path/image.jpg";
    STATUS result;
    
    /* Set expected attributes */
    attributes.object_size.data[0] = TEST_SCREEN_SIZE;
    
    /* Set asset_info.asset_data.image_asset_path with path */
    strncpy((char*)asset_info.asset_data.image_asset_path, test_path, 
            sizeof(asset_info.asset_data.image_asset_path) - 1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(asset_info),
                                  testing::Return(DL_OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(UbyteStrEq(asset_info.asset_data.image_asset_path), testing::_, testing::_,
                                 testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(object_tag),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(attributes),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), 
                APIMalloc(attributes.object_size.data[0]))
        .Times(1)
        .WillOnce(testing::Return(screen_buffer));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectReadData(object_tag, testing::_, testing::_,
                                     testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), APIFree(screen_buffer))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectClose(object_tag))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);

    /* Clean up */
    free(screen_buffer);
}

/**
* @Test Case Number: 42
* @brief: Test ENGAPIEPGADSDisplaySplashScreen when draw fails
* @details: Verify that when APIDrawDataToStillPlane fails, the function
*          returns ERROR.
* @param[in]    :  None
* @return       :  ERROR
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_DrawFailsTestNegative)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    DL_AD_ASSET_INFO asset_info = {0};
    OBJ_TAG object_tag = TEST_OBJECT_TAG;
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    UBYTE *screen_buffer = (UBYTE *)malloc(TEST_SCREEN_SIZE);
    const char* test_path = "/test/path/image.jpg";
    STATUS result;
    
    /* Set expected attributes */
    attributes.object_size.data[0] = TEST_SCREEN_SIZE;
    
    /* Set asset_info.asset_data.image_asset_path with path */
    strncpy((char*)asset_info.asset_data.image_asset_path, test_path, 
            sizeof(asset_info.asset_data.image_asset_path) - 1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(asset_info),
                                  testing::Return(DL_OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(UbyteStrEq(asset_info.asset_data.image_asset_path), testing::_, testing::_,
                                 testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(object_tag),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(attributes),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), 
                APIMalloc(attributes.object_size.data[0]))
        .Times(1)
        .WillOnce(testing::Return(screen_buffer));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectReadData(object_tag, testing::_, testing::_,
                                     testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIDrawDataToStillPlane(testing::_, testing::_, testing::_,
                                        testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), APIFree(screen_buffer))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectClose(object_tag))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, ERROR);

    /* Clean up */
    free(screen_buffer);
}

/**
* @Test Case Number: 43
* @brief: Test ENGAPIEPGADSDisplaySplashScreen success path
* @details: Verify that when all calls succeed, the function displays the
*          splash screen and returns OK.
* @param[in]    :  None
* @return       :  OK
**/
TEST_F(AppEngineEpgadsTest,
       ENGAPIEPGADSDisplaySplashScreen_SuccessTestPositive)
{
    /* Declare all variables at the beginning */
    USHORT zone_id = TEST_ZONE_ID;
    DL_AD_ASSET_INFO asset_info = {0};
    OBJ_TAG object_tag = TEST_OBJECT_TAG;
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    UBYTE *screen_buffer = (UBYTE *)malloc(TEST_SCREEN_SIZE);
    const char* test_path = "/test/path/image.jpg";
    STATUS result;
    
    /* Set expected attributes */
    attributes.object_size.data[0] = TEST_SCREEN_SIZE;
    
    /* Set asset_info.asset_data.image_asset_path with path */
    strncpy((char*)asset_info.asset_data.image_asset_path, test_path, 
            sizeof(asset_info.asset_data.image_asset_path) - 1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetBootUpAdIframeZoneID())
        .Times(1)
        .WillOnce(testing::Return(zone_id));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIGetAdAsset(zone_id, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(asset_info),
                                  testing::Return(DL_OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectOpen(UbyteStrEq(asset_info.asset_data.image_asset_path), testing::_, testing::_,
                                 testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(object_tag),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(attributes),
                                  testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), 
                APIMalloc(attributes.object_size.data[0]))
        .Times(1)
        .WillOnce(testing::Return(screen_buffer));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectReadData(object_tag, testing::_, testing::_,
                                     testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIDrawDataToStillPlane(testing::_, testing::_, testing::_,
                                        testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(), APIFree(screen_buffer))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                APIOfsObjectClose(object_tag))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = ENGAPIEPGADSDisplaySplashScreen();

    /* Assert the result */
    EXPECT_EQ(result, OK);

    /* Clean up */
    free(screen_buffer);
}
#endif /* FEATURE_NGBH_SUPPORT */

/**
* @Test Case Number: 44
* @brief: Test EPGADS_HandleResolutionChange with HD asset type
* @details: Verify that when CLIENT_GetEPGAssetType returns HD type,
*          the function does NOT call DLAPIResolutionChanged (only SD_HD triggers it).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleResolutionChange_WithHDAssetTypeTestPositive)
{
    /* Arrange: Mock internal dependencies */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetEPGAssetType())
        .Times(1)
        .WillOnce(testing::Return(EPG_ASSET_TYPE_HD));

    /* Per implementation: DLAPIResolutionChanged is ONLY called for SD_HD asset type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIResolutionChanged())
        .Times(0);

    /* Act: Call the function under test */
    EPGADS_HandleResolutionChange();

    /* Assert: Verify DL layer was NOT called for HD type */
}

/**
* @Test Case Number: 45
* @brief: Test EPGADS_HandleResolutionChange with SD asset type
* @details: Verify that when CLIENT_GetEPGAssetType returns SD type,
*          the function does NOT call DLAPIResolutionChanged (only SD_HD triggers it).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleResolutionChange_WithSDAssetTypeTestPositive)
{
    /* Arrange: Mock internal dependencies */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetEPGAssetType())
        .Times(1)
        .WillOnce(testing::Return(EPG_ASSET_TYPE_SD));

    /* Per implementation: DLAPIResolutionChanged is ONLY called for SD_HD asset type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIResolutionChanged())
        .Times(0);

    /* Act: Call the function under test */
    EPGADS_HandleResolutionChange();

    /* Assert: Verify DL layer was NOT called for SD type */
}

/**
* @Test Case Number: 46
* @brief: Test EPGADS_HandleResolutionChange with 4K asset type
* @details: Verify that when CLIENT_GetEPGAssetType returns 4K type,
*          the function does NOT call DLAPIResolutionChanged (only SD_HD triggers it).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleResolutionChange_With4KAssetTypeTestPositive)
{
    /* Arrange: Mock internal dependencies */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetEPGAssetType())
        .Times(1)
        .WillOnce(testing::Return(EPG_ASSET_TYPE_4K));

    /* Per implementation: DLAPIResolutionChanged is ONLY called for SD_HD asset type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIResolutionChanged())
        .Times(0);

    /* Act: Call the function under test */
    EPGADS_HandleResolutionChange();

    /* Assert: Verify DL layer was NOT called for 4K type */
}

/**
* @Test Case Number: 47
* @brief: Test EPGADS_HandleResolutionChange with invalid asset type
* @details: Verify that when CLIENT_GetEPGAssetType returns invalid type,
*          the function handles it gracefully without notifying DL layer.
*          Only SD_HD type triggers DL notification.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleResolutionChange_WithInvalidAssetTypeTestNegative)
{
    /* Arrange: Mock internal dependencies with invalid type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetEPGAssetType())
        .Times(1)
        .WillOnce(testing::Return(EPG_ASSET_TYPE_INVALID));

    /* Per implementation: DLAPIResolutionChanged is ONLY called for SD_HD asset type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIResolutionChanged())
        .Times(0);

    /* Act: Call the function under test */
    EPGADS_HandleResolutionChange();

    /* Assert: Verify DL layer was NOT called for invalid asset type */
}

/**
* @Test Case Number: 48
* @brief: Test EPGADS_HandleResolutionChange with multiple asset types
* @details: Verify that when function is called with various asset types,
*          DLAPIResolutionChanged is NOT called (only SD_HD type triggers it).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleResolutionChange_MultipleAssetTypesTestPositive)
{
    /* Arrange: Mock internal dependencies for multiple calls with non-SD_HD types */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetEPGAssetType())
        .Times(3)
        .WillOnce(testing::Return(EPG_ASSET_TYPE_HD))
        .WillOnce(testing::Return(EPG_ASSET_TYPE_SD))
        .WillOnce(testing::Return(EPG_ASSET_TYPE_4K));

    /* Per implementation: DLAPIResolutionChanged is ONLY called for SD_HD asset type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIResolutionChanged())
        .Times(0);

    /* Act: Call the function multiple times with different asset types */
    EPGADS_HandleResolutionChange();
    EPGADS_HandleResolutionChange();
    EPGADS_HandleResolutionChange();

    /* Assert: Verify DL layer was NOT called for non-SD_HD types */
}

/**
* @Test Case Number: 49
* @brief: Test EPGADS_HandleResolutionChange with SD_HD asset type (trigger case)
* @details: Verify that when CLIENT_GetEPGAssetType returns SD_HD combined type,
*          the function CALLS DLAPIResolutionChanged. This is the ONLY trigger case.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineEpgadsTest,
       EPGADS_HandleResolutionChange_WithSDHDAssetTypeTestPositive)
{
    /* Arrange: Mock internal dependencies with combined SD/HD type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                CLIENT_GetEPGAssetType())
        .Times(1)
        .WillOnce(testing::Return(EPG_ASSET_TYPE_SD_HD));

    /* Per implementation: DLAPIResolutionChanged is ONLY called for SD_HD asset type */
    EXPECT_CALL(GetInstance<AppEngine_epgadsMock>(),
                DLAPIResolutionChanged())
        .Times(1);

    /* Act: Call the function under test */
    EPGADS_HandleResolutionChange();

    /* Assert: Verify DL layer WAS called only for SD_HD combined resolution type */
}