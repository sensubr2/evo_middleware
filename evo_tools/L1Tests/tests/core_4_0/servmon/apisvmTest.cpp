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
  it has UNIT test cases for ActionSelectComponent, EnableComponent and APISetDigitalAudioOutputPreference functions.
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

/**
* @Test Case Number: 17
* @brief: APISetDigitalAudioOutputPreference function validation with HDMI output and PCM preference (without AUTO_EDID_SUPPORT)
* @details: To test function returning OK when GetDigitalAudioInterfaceCapab returns TRUE, 
*           audio_output is DIGITAL_AUDIO_HDMI_OUTPUT, and audio_preference is DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF.
*           This test verifies the normal path where AUTO_EDID is disabled and PCM preference is set.
* @param[in]: audio_output = DIGITAL_AUDIO_HDMI_OUTPUT, audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF
* @return: OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_HDMI_PCM_Success_Test_Positive)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = DIGITAL_AUDIO_HDMI_OUTPUT;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info = {};

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_OUTPUT_TYPE output_type, DIGITAL_AUDIO_PORT_INFO *audio_port_info) {
            EXPECT_EQ(output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_NE(audio_port_info, nullptr);
            *audio_port_info = audio_hdmi_info;
        }));

#ifdef ENABLE_AUTO_EDID_SUPPORT
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), IsAutoEdidModeEnabled())
        .Times(1)
        .WillOnce(testing::Return(FALSE));
#endif
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), SetDolbyDigitalEnableStatus(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DOLBYDIGITAL_STATUS dd_status) {
            EXPECT_EQ(dd_status, DD_NOT_PREFERRED);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SetAudioPortInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_PORT_INFO port_info) {
            EXPECT_EQ(port_info.user_pref_format, DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF);
            EXPECT_EQ(port_info.enabled, TRUE);
            EXPECT_EQ(port_info.output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_EQ(port_info.output_inuse, TRUE);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), OSQEasyPost(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev) {
            EXPECT_EQ(payload, nullptr);
            EXPECT_EQ(payload_size, 0);
            EXPECT_EQ(source_id, APP_TASK);
            EXPECT_EQ(dest_id, SVM_TASK);
            EXPECT_EQ(msg_ev, SVM_EV_AC3_PREFERENCE_CHANGE);
            return OS_NO_ERR;
        }));

    EXPECT_EQ(OK, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

/**
* @Test Case Number: 18
* @brief: APISetDigitalAudioOutputPreference function validation with HDMI output and AC3 preference (without AUTO_EDID_SUPPORT)
* @details: To test function returning OK when GetDigitalAudioInterfaceCapab returns TRUE,
*           audio_output is DIGITAL_AUDIO_HDMI_OUTPUT, and audio_preference is DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF.
*           This test verifies AC3 preference is properly set and Dolby Digital is enabled.
* @param[in]: audio_output = DIGITAL_AUDIO_HDMI_OUTPUT, audio_preference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF
* @return: OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_HDMI_AC3_Success_Test_Positive)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = DIGITAL_AUDIO_HDMI_OUTPUT;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info = {};

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_OUTPUT_TYPE output_type, DIGITAL_AUDIO_PORT_INFO *audio_port_info) {
            EXPECT_EQ(output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_NE(audio_port_info, nullptr);
            *audio_port_info = audio_hdmi_info;
        }));

#ifdef ENABLE_AUTO_EDID_SUPPORT
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), IsAutoEdidModeEnabled())
        .Times(1)
        .WillOnce(testing::Return(FALSE));
#endif

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), SetDolbyDigitalEnableStatus(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DOLBYDIGITAL_STATUS dd_status) {
            EXPECT_EQ(dd_status, DD_PREFERRED);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SetAudioPortInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_PORT_INFO port_info) {
            EXPECT_EQ(port_info.user_pref_format, DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF);
            EXPECT_EQ(port_info.enabled, TRUE);
            EXPECT_EQ(port_info.output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_EQ(port_info.output_inuse, TRUE);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), OSQEasyPost(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev) {
            EXPECT_EQ(payload, nullptr);
            EXPECT_EQ(payload_size, 0);
            EXPECT_EQ(source_id, APP_TASK);
            EXPECT_EQ(dest_id, SVM_TASK);
            EXPECT_EQ(msg_ev, SVM_EV_AC3_PREFERENCE_CHANGE);
            return OS_NO_ERR;
        }));

    EXPECT_EQ(OK, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

/**
* @Test Case Number: 19
* @brief: APISetDigitalAudioOutputPreference function validation with HDMI output and AC3 Plus preference (without AUTO_EDID_SUPPORT)
* @details: To test function returning OK when GetDigitalAudioInterfaceCapab returns TRUE,
*           audio_output is DIGITAL_AUDIO_HDMI_OUTPUT, and audio_preference is DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF.
*           This test verifies AC3 Plus preference is properly set and Dolby Digital is enabled.
* @param[in]: audio_output = DIGITAL_AUDIO_HDMI_OUTPUT, audio_preference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF
* @return: OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_HDMI_AC3Plus_Success_Test_Positive)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = DIGITAL_AUDIO_HDMI_OUTPUT;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info = {};

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_OUTPUT_TYPE output_type, DIGITAL_AUDIO_PORT_INFO *audio_port_info) {
            EXPECT_EQ(output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_NE(audio_port_info, nullptr);
            *audio_port_info = audio_hdmi_info;
        }));

#ifdef ENABLE_AUTO_EDID_SUPPORT
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), IsAutoEdidModeEnabled())
        .Times(1)
        .WillOnce(testing::Return(FALSE));
#endif

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), SetDolbyDigitalEnableStatus(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DOLBYDIGITAL_STATUS dd_status) {
            EXPECT_EQ(dd_status, DD_PREFERRED);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SetAudioPortInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_PORT_INFO port_info) {
            EXPECT_EQ(port_info.user_pref_format, DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF);
            EXPECT_EQ(port_info.enabled, TRUE);
            EXPECT_EQ(port_info.output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_EQ(port_info.output_inuse, TRUE);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), OSQEasyPost(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev) {
            EXPECT_EQ(payload, nullptr);
            EXPECT_EQ(payload_size, 0);
            EXPECT_EQ(source_id, APP_TASK);
            EXPECT_EQ(dest_id, SVM_TASK);
            EXPECT_EQ(msg_ev, SVM_EV_AC3_PREFERENCE_CHANGE);
            return OS_NO_ERR;
        }));

    EXPECT_EQ(OK, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

#ifdef ENABLE_AUTO_EDID_SUPPORT
/**
* @Test Case Number: 20
* @brief: APISetDigitalAudioOutputPreference function validation with HDMI output and PCM preference (with AUTO_EDID_SUPPORT enabled)
* @details: To test function returning OK when GetDigitalAudioInterfaceCapab returns TRUE, IsAutoEdidModeEnabled returns TRUE,
*           audio_output is DIGITAL_AUDIO_HDMI_OUTPUT, and audio_preference is DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF.
*           This test verifies the AUTO_EDID path where audio preferences are determined by EDID data.
* @param[in]: audio_output = DIGITAL_AUDIO_HDMI_OUTPUT, audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF
* @return: OK
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_HDMI_PCM_AutoEdid_Success_Test_Positive)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = DIGITAL_AUDIO_HDMI_OUTPUT;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info = {};
    DOLBYDIGITAL_STATUS dd_status = DD_NOT_PREFERRED;
    USHORT user_pref_format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_OUTPUT_TYPE output_type, DIGITAL_AUDIO_PORT_INFO *audio_port_info) {
            EXPECT_EQ(output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_NE(audio_port_info, nullptr);
            *audio_port_info = audio_hdmi_info;
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), IsAutoEdidModeEnabled())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), GetEdidAudioPref(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DOLBYDIGITAL_STATUS *dd_status_ptr, USHORT *user_pref_format_ptr) {
            EXPECT_NE(dd_status_ptr, nullptr);
            EXPECT_NE(user_pref_format_ptr, nullptr);
            *dd_status_ptr = dd_status;
            *user_pref_format_ptr = user_pref_format;
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), SetDolbyDigitalEnableStatus(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DOLBYDIGITAL_STATUS status) {
            EXPECT_EQ(status, dd_status);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SetAudioPortInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](DIGITAL_AUDIO_PORT_INFO port_info) {
            EXPECT_EQ(port_info.user_pref_format, user_pref_format);
            EXPECT_EQ(port_info.enabled, TRUE);
            EXPECT_EQ(port_info.output_type, DIGITAL_AUDIO_HDMI_OUTPUT);
            EXPECT_EQ(port_info.output_inuse, TRUE);
        }));

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), OSQEasyPost(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev) {
            EXPECT_EQ(payload, nullptr);
            EXPECT_EQ(payload_size, 0);
            EXPECT_EQ(source_id, APP_TASK);
            EXPECT_EQ(dest_id, SVM_TASK);
            EXPECT_EQ(msg_ev, SVM_EV_AC3_PREFERENCE_CHANGE);
            return OS_NO_ERR;
        }));

    EXPECT_EQ(OK, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}
#endif /* ENABLE_AUTO_EDID_SUPPORT */

/**
* @Test Case Number: 21
* @brief: APISetDigitalAudioOutputPreference function validation with digital audio interface capability disabled
* @details: To test function returning ILLEGAL_FEATURE when GetDigitalAudioInterfaceCapab returns FALSE
*           and audio_output is not DIGITAL_AUDIO_IEC958_OUTPUT.
*           This test verifies the fallback path when digital audio interface is not available.
* @param[in]: audio_output = DIGITAL_AUDIO_HDMI_OUTPUT, audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF
* @return: ILLEGAL_FEATURE
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_HDMI_InterfaceDisabled_Test_Negative)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = DIGITAL_AUDIO_HDMI_OUTPUT;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(FALSE));

    // No other function calls should be made when interface is disabled and output is not IEC958
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), SetDolbyDigitalEnableStatus(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SetAudioPortInfo(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), OSQEasyPost(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(ILLEGAL_FEATURE, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

/**
* @Test Case Number: 22
* @brief: APISetDigitalAudioOutputPreference function validation with invalid audio preference
* @details: To test function returning ILLEGAL_PARAMETER when GetDigitalAudioInterfaceCapab returns TRUE
*           but audio_preference is not one of the valid values (PCM, AC3, AC3_PLUS).
*           This test verifies parameter validation for invalid preference values.
* @param[in]: audio_output = DIGITAL_AUDIO_HDMI_OUTPUT, audio_preference = invalid value (99)
* @return: ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_HDMI_InvalidPreference_Test_Negative)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = DIGITAL_AUDIO_HDMI_OUTPUT;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = (DIGITAL_AUDIO_FORMAT_PREFERNCE)99; // Invalid value

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    // No function calls should be made for invalid preference
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_ApisvmMock>(), SetDolbyDigitalEnableStatus(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SetAudioPortInfo(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), OSQEasyPost(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(ILLEGAL_PARAMETER, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

/**
* @Test Case Number: 23
* @brief: APISetDigitalAudioOutputPreference function validation with invalid audio output type
* @details: To test function returning ILLEGAL_PARAMETER when GetDigitalAudioInterfaceCapab returns TRUE
*           but audio_output is not a valid output type for the given preference.
*           This test verifies parameter validation for invalid output type values.
* @param[in]: audio_output = invalid value (99), audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF
* @return: ILLEGAL_PARAMETER
**/
TEST_F(Core_4_0_Servmon_ApisvmTest, APISetDigitalAudioOutputPreference_InvalidOutput_Test_Negative)
{
    DIGITAL_AUDIO_OUTPUT_TYPE audio_output = (DIGITAL_AUDIO_OUTPUT_TYPE)99; // Invalid value
    DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetDigitalAudioInterfaceCapab())
        .Times(1)
        .WillOnce(testing::Return(TRUE));

    // No function calls should be made for invalid output type

    EXPECT_EQ(ILLEGAL_PARAMETER, APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}
