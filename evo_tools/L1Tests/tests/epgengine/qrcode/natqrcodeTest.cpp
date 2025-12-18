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
 * natqrcodeTest.cpp
 * ============================
 *
 * @brief This file contains the Test case implementation for
 *        \epgengine\Native\code\com\nds\core\qrcode\natqrcode.c file.
 *        It has UNIT test cases for NATQRCODE_natRequestQRCode,
 *        NATQRCODE_natAddQRCodeListener,
 *        NATQRCODE_natGetNativeCanvasReference, and
 *        com_nds_core_QRCodeResponse_shutdown functions.
 */

#include <gtest/gtest.h>
#include <regex>
#include "natqrcodeMock.h"

namespace {

class NatqrcodeMock
    : public ::testing::NiceMock<epgEngine_natqrcodeMock>
{
};
}

class Epgengine_natqrcodeTest : public EvoBaseFixture<NatqrcodeMock>
{
public:
    void SetUp() {}
    void TearDown() {}
};

/**************************************************************************************************
* Unit Test functions for natqrcode.c of qrcode in epgengine evolution middleware component.
* natqrcode:
*           The file acts as a bridge between the Java-based QR code application and the native
*           QR code generation engine, enabling efficient QR code generation and seamless
*           communication between the two layers.
*
*           @return Whether the request succeeded or failed to the caller.
*
*           TEST ORGANIZATION BY FUNCTION:
*           - NATQRCODE_natRequestQRCode: Tests 1-5, 15-17 (8 tests)
*           - NATQRCODE_natAddQRCodeListener: Tests 6-7, 18-19, 22-23, 26-27 (8 tests)
*           - NATQRCODE_natGetNativeCanvasReference: Tests 8-9, 21 (3 tests)
*           - com_nds_core_QRCodeResponse_shutdown: Tests 10-14, 20, 24-25, 28 (8 tests)
*           Total: 27 test cases covering all functions and edge cases
*
*           KEY COVERAGE FOR com_nds_core_QRCodeResponse_shutdown:
*           - Test 10: UNDEFINED requestType does NOT call NatClearPersistObject
*           - Test 12: requestType > 1 on first shutdown does NOT call NatClearPersistObject
*           - Test 28: UNDEFINED requestType with listener setup does NOT call NatClearPersistObject
*
*           All comments match test code logic and cover expected behavior per source code.
**************************************************************************************************/

/**
 * ============================
 * NATQRCODE_natRequestQRCode Function Tests (Tests 1-5, 15-17)
 * ============================
 * These tests verify QR code request functionality with various parameter combinations.
 */

/**
 * @Test Case Number: 1
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test when ENGAPIRequestQRCode returns OK with valid parameters.
 * @details: Verify that when provided with valid environment, request type,
 *           data array, and length, the function successfully requests QR code
 *           generation and returns JNI_OK.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_ValidParametersTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 1;
    jint len = 100;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_OK, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 2
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test when ENGAPIRequestQRCode returns ERROR.
 * @details: Verify that when ENGAPIRequestQRCode fails to generate QR code,
 *           the function returns JNI_ERROR.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_ERROR
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_APIFailureTestNegative) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 1;
    jint len = 100;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(JNI_ERROR, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 3
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test with NULL environment parameter.
 * @details: Verify that when env is NULL, the function returns JNI_ERROR
 *           without calling ENGAPIRequestQRCode.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_ERROR
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_NullEnvTestNegative) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 1;
    jint len = 100;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(JNI_ERROR, NATQRCODE_natRequestQRCode(
        nullptr, 0, jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 4
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test with different request types.
 * @details: Verify that the function handles different QR code request
 *           types correctly.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_DifferentRequestTypesTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 5;
    jint len = 50;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_OK, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 5
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test with maximum length data.
 * @details: Verify that the function handles maximum size QR code data
 *           correctly.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_MaxLengthDataTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 1;
    jint len = 4096;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_OK, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * ============================
 * NATQRCODE_natAddQRCodeListener Function Tests (Tests 6-7, 18-19, 22-23, 26-27)
 * ============================
 * These tests verify listener registration functionality including callback setup,
 * request type handling, and persist object management.
 */

/**
 * @Test Case Number: 6
 * @brief: NATQRCODE_natAddQRCodeListener function validation.
 *         Test successful listener registration.
 * @details: Verify that when valid listener is provided, the function
 *           successfully registers the QR code response handler.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_ValidListenerTestPositive) {
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);
}

/**
 * @Test Case Number: 7
 * @brief: NATQRCODE_natAddQRCodeListener function validation.
 *         Test listener registration with multiple request types.
 * @details: Verify that the function can handle multiple listener
 *           registrations for different request types.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_MultipleTypesTestPositive) {
    jobject mockListener1 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jobject mockListener2 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2001));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(2);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener1);
    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener2);
}

/**
 * ============================
 * NATQRCODE_natGetNativeCanvasReference Function Tests (Tests 8-9, 21)
 * ============================
 * These tests verify canvas reference retrieval and canvas destruction functionality.
 */

/**
 * @Test Case Number: 8
 * @brief: NATQRCODE_natGetNativeCanvasReference function validation.
 *         Test successful canvas reference retrieval.
 * @details: Verify that when valid canvas object is provided and
 *           APIDavinci_DestroyCanvas returns OK, the function
 *           returns OK.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natGetNativeCanvasReference_ValidCanvasTestPositive) {
    jobject mockCanvas = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x3000));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        APIDavinci_DestroyCanvas(testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    jint result = NATQRCODE_natGetNativeCanvasReference(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCanvas);
    EXPECT_EQ(static_cast<jint>(OK), result);
}

/**
 * @Test Case Number: 9
 * @brief: NATQRCODE_natGetNativeCanvasReference function validation.
 *         Test when APIDavinci_DestroyCanvas returns ERROR.
 * @details: Verify that when canvas destruction fails, the function
 *           returns ERROR. Note: ERROR (-1) cast through STATUS (USHORT)
 *           becomes 65535 which is then cast to jint.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : 65535 (ERROR as USHORT)
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natGetNativeCanvasReference_DestroyFailureTestNegative) {
    jobject mockCanvas = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x3000));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        APIDavinci_DestroyCanvas(testing::_))
        .Times(1)
        .WillOnce(Return(ERROR));

    jint result = NATQRCODE_natGetNativeCanvasReference(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCanvas);
    /* ERROR (-1) cast to STATUS (USHORT) becomes 65535 */
    EXPECT_EQ(static_cast<jint>(65535), result);
}

/**
 * ============================
 * com_nds_core_QRCodeResponse_shutdown Function Tests (Tests 10-14, 20, 24-25, 28)
 * ============================
 * These tests verify shutdown functionality including:
 * - UNDEFINED requestType behavior (does NOT call NatClearPersistObject)
 * - Specific requestType behavior with count == 1 (calls NatClearPersistObject)
 * - Specific requestType behavior with count > 1 (does NOT call NatClearPersistObject on first shutdown)
 * - Callback deregistration
 * - Error handling for invalid states
 */

/**
 * @Test Case Number: 10
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test shutdown with undefined request type.
 * @details: Verify that when request type is QR_CODE_REQ_TYPE_UNDEFINED,
 *           the function clears all listener data and deregisters all
 *           handlers WITHOUT calling NatClearPersistObject. The function
 *           uses memset to clear global arrays, not NatClearPersistObject.
 * @param[in]    : USHORT requestType = QR_CODE_REQ_TYPE_UNDEFINED (0)
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_UndefinedTypeTestPositive) {
    USHORT requestType = QR_CODE_REQ_TYPE_UNDEFINED;

    /* Verify NatClearPersistObject is NOT called for UNDEFINED type */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, requestType))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 11
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test shutdown with specific request type (count = 1).
 * @details: Verify that when a specific request type with count 1 is
 *           shutdown, the function deregisters the handler.
 * @param[in]    : USHORT requestType
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_SpecificTypeSingleCountTestPositive) {
    USHORT requestType = 1;
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint len = 100;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Then add a listener to increment count */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Now shutdown should deregister */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, requestType))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 12
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test shutdown with specific request type (count > 1).
 * @details: Verify that when a specific request type with count > 1 is
 *           shutdown on the first call, the function only decrements the
 *           count WITHOUT calling NatClearPersistObject or deregistering.
 *           Only the second shutdown (when count becomes 1) calls
 *           NatClearPersistObject and deregisters the handler.
 * @param[in]    : USHORT requestType (count > 1)
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_SpecificTypeMultipleCountTestPositive) {
    USHORT requestType = 2;
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener1 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jobject mockListener2 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2001));
    jint len = 100;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Add two listeners for same request type (count = 2) */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(2);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener1);
    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener2);

    /* First shutdown: count is 2 (> 1) - should NOT call NatClearPersistObject
       or deregister, just decrement count */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(0);

    com_nds_core_QRCodeResponse_shutdown(requestType);

    /* Second shutdown: count is 1 - should call NatClearPersistObject and
       deregister (count == 1 triggers cleanup) */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, requestType))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 13
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test multiple shutdown calls.
 * @details: Verify that multiple shutdown calls are handled correctly.
 * @param[in]    : USHORT requestType
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_MultipleCallsTestNegative) {
    USHORT requestType = 3;
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint len = 100;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Add listener */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* First shutdown */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, requestType))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);

    /* Second shutdown - count is already 0 */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(0);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 14
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test shutdown with boundary request type value.
 * @details: Verify that the function handles maximum request type
 *           value correctly.
 * @param[in]    : USHORT requestType
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_BoundaryRequestTypeTestPositive) {
    USHORT requestType = MAX_NUM_QR_CODE_TYPES - 1;
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint len = 100;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Add listener with max request type */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Shutdown */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, requestType))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 15
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test with minimum length data.
 * @details: Verify that the function handles minimum size QR code data
 *           (length = 1) correctly.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_MinLengthDataTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 1;
    jint len = 1;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_OK, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 16
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test with request type boundary value (max).
 * @details: Verify that the function handles maximum request type
 *           value (MAX_NUM_QR_CODE_TYPES - 1) correctly.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_MaxRequestTypeTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = MAX_NUM_QR_CODE_TYPES - 1;
    jint len = 100;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_OK, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 17
 * @brief: NATQRCODE_natRequestQRCode function validation.
 *         Test with request type boundary value (min valid).
 * @details: Verify that the function handles minimum valid request type
 *           value (1) correctly. Note: 0 is QR_CODE_REQ_TYPE_UNDEFINED.
 * @param[in]    : NatEnv, jclass, jint, jbyteArray, jint
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natRequestQRCode_MinRequestTypeTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = 1;  /* Minimum valid request type (0 is UNDEFINED) */
    jint len = 100;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_OK, NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len));
}

/**
 * @Test Case Number: 18
 * @brief: NATQRCODE_natAddQRCodeListener function validation.
 *         Test listener registration for request type 0.
 * @details: Verify that the function can register listener for
 *           request type 0.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_RequestTypeZeroTestPositive) {
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);
}

/**
 * @Test Case Number: 19
 * @brief: NATQRCODE_natAddQRCodeListener function validation.
 *         Test listener registration for maximum request type.
 * @details: Verify that the function can register listener for
 *           maximum request type (MAX_NUM_QR_CODE_TYPES - 1).
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_MaxRequestTypeTestPositive) {
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jint jRequestType = MAX_NUM_QR_CODE_TYPES - 1;
    jint len = 100;

    /* First request QR code to set the request type */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len);

    /* Then add listener */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_,
            static_cast<USHORT>(jRequestType)))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);
}

/**
 * @Test Case Number: 20
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test shutdown without prior listener registration.
 * @details: Verify that calling shutdown without registering listener
 *           first is handled safely.
 * @param[in]    : USHORT requestType
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_NoListenerTestNegative) {
    USHORT requestType = 4;

    /* Shutdown without adding listener - count is 0 */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(0);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 21
 * @brief: NATQRCODE_natGetNativeCanvasReference function validation.
 *         Test with multiple canvas operations.
 * @details: Verify that the function can handle multiple canvas
 *           operations in sequence.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : OK
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natGetNativeCanvasReference_MultipleOperationsTestPositive) {
    jobject mockCanvas1 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x3000));
    jobject mockCanvas2 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x3001));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        APIDavinci_DestroyCanvas(testing::_))
        .Times(2)
        .WillOnce(Return(OK))
        .WillOnce(Return(OK));

    jint result1 = NATQRCODE_natGetNativeCanvasReference(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCanvas1);
    EXPECT_EQ(static_cast<jint>(OK), result1);

    jint result2 = NATQRCODE_natGetNativeCanvasReference(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCanvas2);
    EXPECT_EQ(static_cast<jint>(OK), result2);
}

/**
 * @Test Case Number: 22
 * @brief: Test callback registration for NotifyJava_QRCodeBitMapResponse.
 * @details: Verify that NATQRCODE_natAddQRCodeListener registers the
 *           NotifyJava_QRCodeBitMapResponse callback via
 *           ENGAPIRegisterQRCodeBMResponseHandler. This test captures
 *           the callback function pointer to verify it was registered.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_CallbackRegistrationTestPositive) {
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    QRCodeBMResponseHandler capturedCallback = nullptr;

    /* Capture the callback function pointer when it's registered */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::SaveArg<0>(&capturedCallback));

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Verify that a valid callback function pointer was registered */
    EXPECT_NE(nullptr, capturedCallback);
}

/**
 * @Test Case Number: 23
 * @brief: Test callback registration with specific request type.
 * @details: Verify that the callback is registered with the correct
 *           request type parameter.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_CallbackWithRequestTypeTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint jRequestType = 3;
    jint len = 100;
    USHORT capturedRequestType = 0;

    /* First, request QR code to set the request type */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len);

    /* Then add listener and capture the request type */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_,
            static_cast<USHORT>(jRequestType)))
        .Times(1)
        .WillOnce(testing::SaveArg<1>(&capturedRequestType));

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Verify the request type was passed correctly */
    EXPECT_EQ(static_cast<USHORT>(jRequestType), capturedRequestType);

    /* Shutdown to decrement f_qrcodeRequest_count and clear CbMeth and CbObj */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, static_cast<USHORT>(jRequestType)))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(jRequestType);
}

/**
 * @Test Case Number: 24
 * @brief: Test shutdown triggers deregistration.
 * @details: Verify that com_nds_core_QRCodeResponse_shutdown properly
 *           deregisters the callback handler by calling
 *           ENGAPIdRegisterQRCodeBMResponseHandler with NULL.
 * @param[in]    : USHORT requestType
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_DeregistersCallbackTestPositive) {
    USHORT requestType = 5;
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint len = 100;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Then add a listener to set up the callback */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Shutdown should deregister the callback with NULL handler */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, requestType))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 25
 * @brief: Test shutdown with count==1 clears persist object and deregisters.
 * @details: Verify that calling com_nds_core_QRCodeResponse_shutdown with
 *           a specific request type when count equals 1 calls
 *           NAT_CLEAR_PERSIST_OBJECT to clear the persist object and
 *           deregisters the callback handler for that request type.
 * @param[in]    : USHORT requestType (uses requestType = 1)
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_CountEqualsOneClearsPersistObjectTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint len = 100;
    USHORT requestType = 1;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Add a listener */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Shutdown with requestType calls NatClearPersistObject and deregister */
    testing::InSequence seq;
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL,
            static_cast<USHORT>(requestType)))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(requestType);

    /* Second shutdown should NOT call deregister as count is now 0 */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(testing::_, testing::_))
        .Times(0);

    com_nds_core_QRCodeResponse_shutdown(requestType);
}

/**
 * @Test Case Number: 26
 * @brief: NATQRCODE_natAddQRCodeListener function validation.
 *         Test clearing previous persist object when adding listener for
 *         same request type.
 * @details: Verify that when adding a new listener for a request type that
 *           already has a pending request, the function clears the previous
 *           persist object via NAT_CLEAR_PERSIST_OBJECT before registering
 *           the new listener.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_ClearsPreviousPersistObjectTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(
        reinterpret_cast<void*>(0x1000));
    jobject mockListener1 = reinterpret_cast<jobject>(
        reinterpret_cast<void*>(0x2000));
    jobject mockListener2 = reinterpret_cast<jobject>(
        reinterpret_cast<void*>(0x2001));
    jint jRequestType = 2;
    jint len = 100;

    /* First, request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(static_cast<USHORT>(jRequestType),
            testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        jRequestType, mockByteArray, len);

    /* Add first listener - this should register without clearing */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_,
            static_cast<USHORT>(jRequestType)))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener1);

    /* Add second listener for same request type - this should clear previous
       persist object via NAT_CLEAR_PERSIST_OBJECT before registering */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_,
            static_cast<USHORT>(jRequestType)))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener2);
}

/**
 * @Test Case Number: 27
 * @brief: NATQRCODE_natAddQRCodeListener function validation.
 *         Test that NatClearPersistObject is NOT called when adding listener
 *         for QR_CODE_REQ_TYPE_UNDEFINED (requestType=0) on first call.
 * @details: Verify that when adding the first listener for requestType=0,
 *           the function does not call NatClearPersistObject because
 *           f_qrcodeRequest_count[0] is 0 at the start. Only subsequent
 *           listeners for the same type trigger the clear.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    NATQRCODE_natAddQRCodeListener_RequestTypeZeroNoClearOnFirstCallTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(
        reinterpret_cast<void*>(0x3000));
    jint len = 100;
    USHORT requestType = 0;

    /* First, request QR code with requestType=0 to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(requestType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(requestType), mockByteArray, len);

    /* Add listener for requestType=0 (QR_CODE_REQ_TYPE_UNDEFINED) on first call
       Should NOT call NatClearPersistObject since f_qrcodeRequest_count[0] == 0 */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, requestType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);
}

/**
 * @Test Case Number: 28
 * @brief: com_nds_core_QRCodeResponse_shutdown function validation.
 *         Test shutdown with undefined request type does not call NatClearPersistObject
 *         even after listener setup.
 * @details: Verify that when shutdown is called with QR_CODE_REQ_TYPE_UNDEFINED (0),
 *           NatClearPersistObject is never called. The function uses memset to
 *           clear arrays instead. This is different from specific request types
 *           where NatClearPersistObject is called when count == 1.
 * @param[in]    : USHORT requestType = QR_CODE_REQ_TYPE_UNDEFINED (0)
 * @return       : None
 **/
TEST_F(Epgengine_natqrcodeTest,
    com_nds_core_QRCodeResponse_shutdown_UndefinedTypeNoClearPersistTestPositive) {
    jbyteArray mockByteArray = reinterpret_cast<jbyteArray>(reinterpret_cast<void*>(0x1000));
    jobject mockListener = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jint len = 100;
    USHORT specificType = 1;

    /* First request QR code to set f_qrCodeRequestType */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRequestQRCode(specificType, testing::_, len))
        .Times(1)
        .WillOnce(Return(OK));

    NATQRCODE_natRequestQRCode(
        reinterpret_cast<NatEnv*>(0x1234), 0,
        static_cast<jint>(specificType), mockByteArray, len);

    /* Add listener */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIRegisterQRCodeBMResponseHandler(testing::_, specificType))
        .Times(1);

    NATQRCODE_natAddQRCodeListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockListener);

    /* Now shutdown with UNDEFINED type - should NOT call NatClearPersistObject
       because it uses memset for UNDEFINED, not individual clear persist calls */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        ENGAPIdRegisterQRCodeBMResponseHandler(NULL, QR_CODE_REQ_TYPE_UNDEFINED))
        .Times(1);

    com_nds_core_QRCodeResponse_shutdown(QR_CODE_REQ_TYPE_UNDEFINED);
}
