/*
 * Copyright (c) Synamedia Limited 2024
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
 * apisvmTest.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 22-01-2025
 *
 * @brief This file contains the Test case implementation for core_4_0/servmon/code/apisvm.c file.
  it has UNIT test cases for ActionSelectComponent and EnableComponent functions.
 */

#include <gtest/gtest.h>
#include <regex> // For regex validation

#include "apisvmMock.h"
#include "compctrlMock.h"

namespace {

class ApiSvmMocks
    : public ::testing::NiceMock<Core_4_0_Servmon_CompctrlMock>
     ,public ::testing::NiceMock<Core_4_0_Servmon_ApisvmMock>
{
};


class Core_4_0_Servmon_ApisvmTest : public EvoBaseFixture<ApiSvmMocks>
{
    public:
        void SetUp(){}
        void TearDown(){}
};
}

/**************************************************************************************************
* Unit Test functions for apisvm.c of servmon in core_4_0 evolution middleware component.
* apisvm:
*           Handles the control of Audio, Video and subtitle component.
*
*           @return Whether the request succeeded or failed to the caller.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @breif : APICurrentServiceStatus function validation
*	   To test function returning ILLEGAL_PARAMETER for *service = NULL input parameter.
* @param[in]    :  service, status, xconnection
* @return       :  ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentServiceStatus_ILLEGAL_PARAM_Test_Negative1)
{
    SERVICE_REF *service=NULL;
    SERVICE_STATUS status;
    XCONNECTION xconnection;

    EXPECT_EQ(ILLEGAL_PARAMETER, APICurrentServiceStatus(service, &status, xconnection));
}

/**
* @Test Case Number: 2
* @breif : APICurrentServiceStatus function validation
*	   To test function returning ILLEGAL_PARAMETER for *status = NULL input parameter.
* @param[in]    :  service, status, xconnection
* @return       :  ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentServiceStatus_ILLEGAL_PARAM_Test_Negative2)
{
    SERVICE_REF service;
    SERVICE_STATUS *status=NULL;
    XCONNECTION xconnection;

    EXPECT_EQ(ILLEGAL_PARAMETER, APICurrentServiceStatus(&service, status, xconnection));
}

/**
* @Test Case Number: 3
* @breif : APICurrentServiceStatus function validation
*	   To test function returning ILLEGAL_PARAMETER for *status = NULL input parameter.
* @param[in]    :  service, status, xconnection
* @return       :  ILLEGAL_PARAMETER
*/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentServiceStatus_Test_Positive)
{
    SERVICE_REF service;
    SERVICE_STATUS status;
    XCONNECTION xconnection;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetCurrentServiceRef(_, _)).Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetCurrentServiceStatus(_, _)).Times(1).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetLock()).Times(1).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCFreeLock()).Times(1).WillOnce(Return(OK));

    EXPECT_EQ(OK, APICurrentServiceStatus(&service, &status, xconnection));
}
/**
* @Test Case Number: 4
* @brief : APICurrentComponentStatus function validation
*          To test function returning ILLEGAL_PARAMETER for *service = NULL input parameter.
* @param[in]    :  service, component_type, component_status, xconnection
* @return       :  ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentComponentStatus_ILLEGAL_PARAM_Test_Negative1)
{
     SERVICE_REF *service = NULL;
     COMPONENT_TYPE component_type = CT_VIDEO;
     COMPONENT_STATUS component_status;
     XCONNECTION xconnection;

     EXPECT_EQ(ILLEGAL_PARAMETER, APICurrentComponentStatus(service, component_type, &component_status, xconnection));
}

/**
* @Test Case Number: 5
* @brief : APICurrentComponentStatus function validation
*          To test function returning ILLEGAL_PARAMETER for *component_status = NULL input parameter.
* @param[in]    :  service, component_type, component_status, xconnection
* @return       :  ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentComponentStatus_ILLEGAL_PARAM_Test_Negative2)
{
     SERVICE_REF service;
     COMPONENT_TYPE component_type = CT_VIDEO;
     COMPONENT_STATUS *component_status = NULL;
     XCONNECTION xconnection;

     EXPECT_EQ(ILLEGAL_PARAMETER, APICurrentComponentStatus(&service, component_type, component_status, xconnection));
}

/**
* @Test Case Number: 6
* @brief : APICurrentComponentStatus function validation
*          To test function returning OK for valid input parameters.
* @param[in]    :  service, component_type, component_status, xconnection
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentComponentStatus_OK_Test_Positive)
{
     SERVICE_REF service;
     COMPONENT_TYPE component_type = CT_VIDEO;
     COMPONENT_STATUS component_status;
     XCONNECTION xconnection;

     EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetComponentStatus(component_type, xconnection, &component_status)).Times(1).WillOnce(Return(OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetCurrentServiceRef(xconnection, &service)).Times(1).WillOnce(Return(OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetLock()).Times(1).WillOnce(Return(OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCFreeLock()).Times(1).WillOnce(Return(OK));

     EXPECT_EQ(OK, APICurrentComponentStatus(&service, component_type, &component_status, xconnection));
}
/**
* @Test Case Number: 7
* @brief : APICurrentComponentStatus function validation
*          To test function returning ERROR when XCGetCurrentServiceRef returns NOT_OK.
* @param[in]    :  service, component_type, component_status, xconnection
* @return       :  ERROR
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentComponentStatus_XCGetCurrentServiceRef_NOT_OK_Test_Negative)
{
     SERVICE_REF service;
     COMPONENT_TYPE component_type = CT_VIDEO;
     COMPONENT_STATUS component_status;
     XCONNECTION xconnection;

     EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetComponentStatus(component_type, xconnection, &component_status)).Times(1).WillOnce(Return(OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetCurrentServiceRef(xconnection, &service)).Times(1).WillOnce(Return(NOT_OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetLock()).Times(1).WillOnce(Return(OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCFreeLock()).Times(1).WillOnce(Return(OK));

     EXPECT_EQ(ERROR, APICurrentComponentStatus(&service, component_type, &component_status, xconnection));
}

/**
* @Test Case Number: 8
* @brief : APICurrentComponentStatus function validation
*          To test function returning ERROR when XCGetComponentStatus returns NOT_OK.
* @param[in]    :  service, component_type, component_status, xconnection
* @return       :  ERROR
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APICurrentComponentStatus_XCGetComponentStatus_NOT_OK_Test_Negative)
{
     SERVICE_REF service;
     COMPONENT_TYPE component_type = CT_VIDEO;
     COMPONENT_STATUS component_status;
     XCONNECTION xconnection;

     EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetComponentStatus(component_type, xconnection, &component_status)).Times(1).WillOnce(Return(NOT_OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), XCGetCurrentServiceRef(xconnection, &service)).Times(0);
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetLock()).Times(1).WillOnce(Return(OK));
     EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCFreeLock()).Times(1).WillOnce(Return(OK));

     EXPECT_EQ(ERROR, APICurrentComponentStatus(&service, component_type, &component_status, xconnection));
}

/**
* @Test Case Number: 9
* @brief : InvokeIPHandlersOnManualTune function validation
*          To test function returning ERROR when stream_type is invalid.
* @param[in]    :  delivery_data
* @return       :  ERROR
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, InvokeIPHandlersOnManualTune_InvalidStreamType_Test_Negative)
{
     DELIVERY_DESC delivery_data;
     delivery_data.network.ip.stream_type = IP_STREAM_TYPE_INVALID;

     EXPECT_EQ(ERROR, InvokeIPHandlersOnManualTune(&delivery_data));
}

/**
* @Test Case Number: 10
* @brief : InvokeIPHandlersOnManualTune function validation
*          To test function returning ERROR when ActionCMDCDataHandler returns ERROR.
* @param[in]    :  delivery_data
* @return       :  ERROR
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, InvokeIPHandlersOnManualTune_CMDC_DATA_HandlerError_Test_Negative)
{
     DELIVERY_DESC delivery_data;
     delivery_data.network.ip.stream_type = IP_STREAM_TYPE_CMDC_DATA;

     EXPECT_EQ(ERROR, InvokeIPHandlersOnManualTune(&delivery_data));
}

/**
* @Test Case Number: 11
* @brief : InvokeIPHandlersOnManualTune function validation
*          To test function returning ERROR when ActionSIDataHandler returns ERROR.
* @param[in]    :  delivery_data
* @return       :  ERROR
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, InvokeIPHandlersOnManualTune_SI_DATA_HandlerError_Test_Negative)
{
     DELIVERY_DESC delivery_data;
     delivery_data.network.ip.stream_type = IP_STREAM_TYPE_SI_DATA;

     EXPECT_EQ(ERROR, InvokeIPHandlersOnManualTune(&delivery_data));
}

/**
* @Test Case Number: 12
* @brief : InvokeIPHandlersOnManualTune function validation
*          To test function returning ERROR when ActionOIGDataHandler returns ERROR.
* @param[in]    :  delivery_data
* @return       :  ERROR
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, InvokeIPHandlersOnManualTune_OIG_DATA_HandlerError_Test_Negative)
{
     DELIVERY_DESC delivery_data;
     delivery_data.network.ip.stream_type = IP_STREAM_TYPE_OIG_DATA;

     EXPECT_EQ(ERROR, InvokeIPHandlersOnManualTune(&delivery_data));
}

/**
* @Test Case Number: 13
* @brief : APIGetDecodingComponentsInfo function validation
*          To test function returning ILLEGAL_PARAMETER for xconnection = XCONNECTION_INVALID.
* @param[in]    :  xconnection, pdec_info
* @return       :  ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APIGetDecodingComponentsInfo_InvalidXConnection_Test_Negative)
{
    XCONNECTION xconnection = XCONNECTION_INVALID;
    DECODING_COMP_INFO dec_info;

    STATUS status = APIGetDecodingComponentsInfo(xconnection, &dec_info);

    EXPECT_EQ(status, ILLEGAL_PARAMETER);
}

/**
* @Test Case Number: 14
* @brief : APIGetDecodingComponentsInfo function validation
*          To test function returning ILLEGAL_PARAMETER for pdec_info = NULL.
* @param[in]    :  xconnection, pdec_info
* @return       :  ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APIGetDecodingComponentsInfo_NullDecInfo_Test_Negative)
{
    XCONNECTION xconnection = 1;
    DECODING_COMP_INFO *dec_info = NULL;

    STATUS status = APIGetDecodingComponentsInfo(xconnection, dec_info);

    EXPECT_EQ(status, ILLEGAL_PARAMETER);
}

/**
* @Test Case Number: 15
* @brief : APIGetDecodingComponentsInfo function validation
*          To test function returning NOT_OK when XCGetCoreConnection returns NOT_OK.
* @param[in]    :  xconnection, pdec_info
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APIGetDecodingComponentsInfo_XCGetCoreConnection_Test_Negative)
{
    XCONNECTION xconnection = 1;
    DECODING_COMP_INFO dec_info;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetCoreConnection(xconnection, testing::_))
        .WillOnce(testing::Return(NOT_OK));

    STATUS status = APIGetDecodingComponentsInfo(xconnection, &dec_info);

    EXPECT_EQ(status, NOT_OK);
}

/**
* @Test Case Number: 16
* @brief : APIGetDecodingComponentsInfo function validation
*          To test function returning NOT_OK when XCGetDecoderConsumer returns NULL.
* @param[in]    :  xconnection, pdec_info
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APIGetDecodingComponentsInfo_XCGetDecoderConsumer_Test_Negative)
{
    XCONNECTION xconnection = 1;
    DECODING_COMP_INFO dec_info;
    CORE_CONNECTION core_connection;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetCoreConnection(xconnection, testing::_))
        .WillOnce(DoAll(testing::SetArgPointee<1>(&core_connection), testing::Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetDecoderConsumer(testing::_))
        .Times(1).WillOnce(Return(nullptr));

    STATUS status = APIGetDecodingComponentsInfo(xconnection, &dec_info);

    EXPECT_EQ(status, NOT_OK);
}

