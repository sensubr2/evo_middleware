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
 * service_apiTest.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 11-04-2025
 *
 * @brief This file contains the Test case implementation for \data_provider\db\service\service_api.c src file.
  it has UNIT test cases for "DBS_API_GetEPGServiceInfoByLocator" function.
 */

#include <gtest/gtest.h>
#include <regex>
#include "service_apiMock.h"

namespace {

class DataProviderService_apiMock : public::testing::NiceMock<dp_service_apiMock>
{
    public:
       DataProviderService_apiMock() {}
       ~DataProviderService_apiMock() {}
};
}
class DataProviderService_apiTest : public EvoBaseFixture<DataProviderService_apiMock>
{
    public:
       void SetUp(){}
       void TearDown(){}
};
/**************************************************************************************************
 * Unit Test functions for service_api.c in data_provider evolution middleware component.
 * DBS_API_GetEPGServiceInfoByLocator:
 *           Retrieves EPG service information based on the provided service locator.
 *           @return SYSTEM_STATUS indicating success or failure.
 **************************************************************************************************/
/**
 * @Test Case Number: 1
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when all inputs are valid and DBUTIL_GetServiceInfoByLocator returns OK.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_ValidInputsTestPositive) {
    LOCATOR service_locator = {};
    EPG_SERVICE_INFO serv_info = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index = 0;

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, &serv_index))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(DP_API_STATUS_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, &serv_index));
}

/**
 * @Test Case Number: 2
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when service_locator is NULL but other inputs are valid.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_NOT_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_NullServiceLocatorTestNegative) {
    EPG_SERVICE_INFO serv_info = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index = 0;

    EXPECT_EQ(DP_API_STATUS_NOT_OK, DBS_API_GetEPGServiceInfoByLocator(nullptr, &serv_info, &ex_dvb_serv_info, &serv_index));
}

/**
 * @Test Case Number: 3
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when serv_info is NULL but other inputs are valid.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_NOT_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_NullServInfoTestNegative) {
    LOCATOR service_locator = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index = 0;

    EXPECT_EQ(DP_API_STATUS_NOT_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator, nullptr, &ex_dvb_serv_info, &serv_index));
}

/**
 * @Test Case Number: 4
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when DBUTIL_GetServiceInfoByLocator returns ERROR.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_NOT_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_DBUTILReturnsErrorTestNegative) {
    LOCATOR service_locator = {};
    EPG_SERVICE_INFO serv_info = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index = 0;

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, &serv_index))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(DP_API_STATUS_NOT_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, &serv_index));
}

/**
 * @Test Case Number: 5
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when DBUTIL_GetServiceInfoByLocator returns OK and populates the output parameters with valid data.
 * @param[in]    : service_locator = valid pointer, serv_info = valid pointer, ex_dvb_serv_info = valid pointer, serv_index = valid pointer.
 * @return       : DP_API_STATUS_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_ValidDataTestPositive) {

    /* Initialize LOCATOR */
    LOCATOR service_locator = {};
    service_locator.loc_type = 1;
    service_locator.origin_type = ORIGIN_TYPE_HOME_NETWORK;
    service_locator.content_identifier[0] = 0x10;
    service_locator.content_identifier[1] = 0x00;
    service_locator.content_identifier[2] = 0x00;
    service_locator.content_identifier[3] = 0x00;

    EPG_SERVICE_INFO serv_info = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index = 0;

    /* Initialize expected values for EPG_SERVICE_INFO */
    EPG_SERVICE_INFO expected_serv_info = {};
    expected_serv_info.serv_locator = service_locator;
    expected_serv_info.pseudo_ch = 123;
    expected_serv_info.actual_channel_num = 456;
    expected_serv_info.serv_type = DELIVERY_TYPE_SATELLITE;
    expected_serv_info.serv_user_info = 0x04;

    /* Initialize service_genre */
    expected_serv_info.service_genre.genre_list[0] = 0x01;
    expected_serv_info.service_genre.genre_list_size = 1;
    expected_serv_info.service_genre.exclude = FALSE;
    expected_serv_info.service_genre.match_all = FALSE;

    /* Initialize hybrid_serv_info */
    expected_serv_info.hybrid_serv_info.delivery_type = DELIVERY_TYPE_SATELLITE;
    expected_serv_info.hybrid_serv_info.delivery_sub_type = 0x01;
    expected_serv_info.hybrid_serv_info.delivery_sub_type_mode = 0x01;
    expected_serv_info.hybrid_serv_info.delivery_type_mask = 0xFF;
    expected_serv_info.hybrid_serv_info.alternate_index = 0;

    /* Initialize expected values for EXTENDED_DVB_SERVICE_INFO */
    EXTENDED_DVB_SERVICE_INFO expected_ex_dvb_serv_info = {};
    const char expected_title[] = "Tomorrow Never Dies";
    const char expected_provider[] = "Metro Goldwyn Mayer";

    expected_ex_dvb_serv_info.title = (UBYTE *)expected_title;
    expected_ex_dvb_serv_info.title_length = sizeof(expected_title) - 1;
    expected_ex_dvb_serv_info.provider = (UBYTE *)expected_provider;
    expected_ex_dvb_serv_info.provider_length = sizeof(expected_provider) - 1;

    USHORT expected_serv_index = 789;

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(testing::SetArgPointee<1>(expected_serv_info),
                        testing::SetArgPointee<2>(expected_ex_dvb_serv_info),
                        testing::SetArgPointee<3>(expected_serv_index),
                        testing::Return(OK)));

    EXPECT_EQ(DP_API_STATUS_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, &serv_index));

    /* Validate LOCATOR */
    EXPECT_EQ(service_locator.loc_type, expected_serv_info.serv_locator.loc_type);
    EXPECT_EQ(service_locator.origin_type, expected_serv_info.serv_locator.origin_type);
    EXPECT_EQ(service_locator.content_identifier[0], expected_serv_info.serv_locator.content_identifier[0]);
    EXPECT_EQ(service_locator.content_identifier[1], expected_serv_info.serv_locator.content_identifier[1]);
    EXPECT_EQ(service_locator.content_identifier[2], expected_serv_info.serv_locator.content_identifier[2]);
    EXPECT_EQ(service_locator.content_identifier[3], expected_serv_info.serv_locator.content_identifier[3]);

    /* Validate EPG_SERVICE_INFO */
    EXPECT_EQ(serv_info.pseudo_ch, expected_serv_info.pseudo_ch);
    EXPECT_EQ(serv_info.actual_channel_num, expected_serv_info.actual_channel_num);
    EXPECT_EQ(serv_info.serv_type, expected_serv_info.serv_type);
    EXPECT_EQ(serv_info.serv_user_info, expected_serv_info.serv_user_info);
    EXPECT_EQ(serv_info.service_genre.genre_list[0], expected_serv_info.service_genre.genre_list[0]);
    EXPECT_EQ(serv_info.service_genre.genre_list_size, expected_serv_info.service_genre.genre_list_size);
    EXPECT_EQ(serv_info.service_genre.exclude, expected_serv_info.service_genre.exclude);
    EXPECT_EQ(serv_info.service_genre.match_all, expected_serv_info.service_genre.match_all);
    EXPECT_EQ(serv_info.hybrid_serv_info.delivery_type, expected_serv_info.hybrid_serv_info.delivery_type);
    EXPECT_EQ(serv_info.hybrid_serv_info.delivery_sub_type, expected_serv_info.hybrid_serv_info.delivery_sub_type);
    EXPECT_EQ(serv_info.hybrid_serv_info.delivery_sub_type_mode, expected_serv_info.hybrid_serv_info.delivery_sub_type_mode);
    EXPECT_EQ(serv_info.hybrid_serv_info.delivery_type_mask, expected_serv_info.hybrid_serv_info.delivery_type_mask);
    EXPECT_EQ(serv_info.hybrid_serv_info.alternate_index, expected_serv_info.hybrid_serv_info.alternate_index);

    /* Validate EXTENDED_DVB_SERVICE_INFO */
    EXPECT_EQ(ex_dvb_serv_info.title_length, expected_ex_dvb_serv_info.title_length);
    EXPECT_EQ(ex_dvb_serv_info.provider_length, expected_ex_dvb_serv_info.provider_length);

    /* Validate service index */
    EXPECT_EQ(serv_index, expected_serv_index);
}

/**
 * @Test Case Number: 6
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when ex_dvb_serv_info is NULL but other inputs are valid.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_NullExDvbServInfoTestPositive) {
    LOCATOR service_locator = {};
    EPG_SERVICE_INFO serv_info = {};
    USHORT serv_index = 0;

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator, &serv_info, nullptr, &serv_index))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(DP_API_STATUS_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator, &serv_info, nullptr, &serv_index));
}

/**
 * @Test Case Number: 7
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when serv_index is NULL but other inputs are valid.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_NullServIndexTestPositive) {
    LOCATOR service_locator = {};
    EPG_SERVICE_INFO serv_info = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, nullptr))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(DP_API_STATUS_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator, &serv_info, &ex_dvb_serv_info, nullptr));
}

/**
 * @Test Case Number: 8
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when all inputs are NULL.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_NOT_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_AllInputsNullTestNegative) {
    EXPECT_EQ(DP_API_STATUS_NOT_OK, DBS_API_GetEPGServiceInfoByLocator(nullptr, nullptr, nullptr, nullptr));
}

/**
 * @Test Case Number: 9
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when DBUTIL_GetServiceInfoByLocator is called multiple times with different inputs.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK based on the mocked behavior.
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_MultipleCallsTestMixed) {
    LOCATOR service_locator1 = {};
    LOCATOR service_locator2 = {};
    EPG_SERVICE_INFO serv_info1 = {};
    EPG_SERVICE_INFO serv_info2 = {};
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index1 = 0;
    USHORT serv_index2 = 0;

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator1, &serv_info1, &ex_dvb_serv_info, &serv_index1))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<dp_service_apiMock>(),
         DBUTIL_GetServiceInfoByLocator(&service_locator2, &serv_info2, &ex_dvb_serv_info, &serv_index2))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(DP_API_STATUS_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator1, &serv_info1, &ex_dvb_serv_info, &serv_index1));
    EXPECT_EQ(DP_API_STATUS_NOT_OK, DBS_API_GetEPGServiceInfoByLocator(&service_locator2, &serv_info2, &ex_dvb_serv_info, &serv_index2));
}

/**
 * @Test Case Number: 10
 * @brief : DBS_API_GetEPGServiceInfoByLocator function validation.
 *          Test when both service_locator and serv_info are NULL but other inputs are valid.
 * @param[in]    : LOCATOR*, EPG_SERVICE_INFO*, EXTENDED_DVB_SERVICE_INFO*, USHORT*
 * @return       : DP_API_STATUS_NOT_OK
 */
TEST_F(DataProviderService_apiTest, DBS_API_GetEPGServiceInfoByLocator_BothInputsNullTestNegative) {
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info = {};
    USHORT serv_index = 0;

    EXPECT_EQ(DP_API_STATUS_NOT_OK, DBS_API_GetEPGServiceInfoByLocator(nullptr, nullptr, &ex_dvb_serv_info, &serv_index));
}