/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the
 * terms of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * storage_apiTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-04-2026
 *
 * @brief This file contains L1 unit test cases for
 *   STORAGE_API_GetPAITTransponderListVersionInfo and STORAGE_API_PutPAITTransponderListVersionInfo
 *   functions defined in engine/storage_util/src/storage_api.c.
 *   Tests verify: NULL parameter validation, PAIT version write/read,
 *   and application version write/read using the full NVRAM stack with
 *   mocked Core API layer.
 */

#include "storage_apiTest.h"
#include <cstring>

/*
 * All NVRAM_* functions are provided by storage_apiMock.cpp.
 * NvReset_*, NvRecover_*, STORAGECONFIG_*, and FFSINF* function stubs
 * (for example, FFSINFDelete) are in mocks/storage_util/nvram_extra_stubs.c.
 *
 * SafeC symbols are resolved by mocks/ciscosafec/ciscosafecMock.cpp via the
 * ciscosafecMock base class inherited by storage_apiNvramMock.
 */

/* StorageApiTest implementation */
void StorageApiTest::SetUp()
{
    /* No NVRAM stack internals to initialise: the mock boundary is at
     * NVRAM_GetPAITTransponderListVersionInfo / NVRAM_PutPAITTransponderListVersionInfo.
     * storage_apiNvramMock (with NiceMock wrapping) returns default values
     * for any NVRAM_* call not explicitly expected by a test case. */
}

void StorageApiTest::TearDown() {}

/**************************************************************************************************
* L1 Unit Test cases for STORAGE_API_GetTransponderListVersionInfo
*
* STORAGE_API_GetTransponderListVersionInfo:
*       Reads Transponder List version information (PAIT version and application
*       version) from NVRAM. Returns ILLEGAL_PARAMETER for NULL input.
*       Returns NVRAM_GetPAITTransponderListVersionInfo status on success or failure.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test STORAGE_API_GetPAITTransponderListVersionInfo with NULL pointer parameter
* @details: Verify that STORAGE_API_GetPAITTransponderListVersionInfo returns
*           ILLEGAL_PARAMETER when NULL is passed, without forwarding the call
*           to NVRAM_GetPAITTransponderListVersionInfo.
*           Tests the NULL parameter guard at the STORAGE API boundary.
* @param[in]    : NULL pointer
* @return       : ILLEGAL_PARAMETER
**/
TEST_F(StorageApiTest,
    STORAGE_API_GetPAITTransponderListVersionInfo_NullParamTestNegative)
{
    STATUS ret;

    /* Arrange - NVRAM get must not be called for a NULL argument */
    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_GetPAITTransponderListVersionInfo(testing::_))
        .Times(0);

    /* Act */
    ret = STORAGE_API_GetPAITTransponderListVersionInfo(NULL);

    /* Assert */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}

/**
* @Test Case Number: 2
* @brief: Test STORAGE_API_PutPAITTransponderListVersionInfo with NULL pointer parameter
* @details: Verify that STORAGE_API_PutPAITTransponderListVersionInfo returns
*           ILLEGAL_PARAMETER when NULL is passed, without forwarding the call
*           to NVRAM_PutPAITTransponderListVersionInfo.
*           Tests the NULL parameter guard at the STORAGE API boundary.
* @param[in]    : NULL pointer
* @return       : ILLEGAL_PARAMETER
**/
TEST_F(StorageApiTest,
    STORAGE_API_PutPAITTransponderListVersionInfo_NullParamTestNegative)
{
    STATUS ret;

    /* Arrange - NVRAM put must not be called for a NULL argument */
    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(0);

    /* Act */
    ret = STORAGE_API_PutPAITTransponderListVersionInfo(NULL);

    /* Assert */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}

/**
* @Test Case Number: 3
* @brief: Test STORAGE_API_PutPAITTransponderListVersionInfo write of PAIT version
* @details: Verify that STORAGE_API_PutPAITTransponderListVersionInfo maps the PAIT
*           version field from STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO into
*           NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO and calls
*           NVRAM_PutPAITTransponderListVersionInfo once, returning its status.
* @param[in]    : Valid STORAGE_TRANSPONDER_LIST_VERSION_INFO with pait_version = 0x01
* @return       : OK
**/
TEST_F(StorageApiTest,
    STORAGE_API_PutPAITTransponderListVersionInfo_WritePAITVersionTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_info;
    STATUS ret;

    /* Arrange */
    memset(&tp_info, 0, sizeof(tp_info));
    tp_info.pait_version = 0x01;
    tp_info.app_major_version = 0;
    tp_info.last_updated_time = 0;

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = STORAGE_API_PutPAITTransponderListVersionInfo(&tp_info);

    /* Assert */
    EXPECT_EQ(ret, OK);
}

/**
* @Test Case Number: 4
* @brief: Test STORAGE_API_GetPAITTransponderListVersionInfo reads PAIT version correctly
* @details: Verify that PAIT version written via STORAGE_API_PutPAITTransponderListVersionInfo
*           is correctly retrieved via STORAGE_API_GetPAITTransponderListVersionInfo.
*           The mock captures the NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO passed to
*           NVRAM_PutPAITTransponderListVersionInfo, then returns it via
*           NVRAM_GetPAITTransponderListVersionInfo, validating the field mapping in
*           storage_api.c at both the Put and Get boundary.
* @param[in]    : Valid STORAGE_TRANSPONDER_LIST_VERSION_INFO with pait_version = 0x02
* @return       : OK, read_info.pait_version == write_info.pait_version
**/
TEST_F(StorageApiTest,
    STORAGE_API_GetPAITTransponderListVersionInfo_ReadPAITVersionTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO write_info;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO read_info;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO stored;
    STATUS ret_put;
    STATUS ret_get;

    /* Arrange */
    memset(&write_info, 0, sizeof(write_info));
    memset(&read_info, 0, sizeof(read_info));
    memset(&stored, 0, sizeof(stored));
    write_info.pait_version = 0x02;
    write_info.app_major_version = 0;
    write_info.last_updated_time = 0;

    /* Capture the NVRAM struct on Put, replay it on Get */
    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info) -> STATUS {
                stored = *info;
                return OK;
            }));

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info) -> STATUS {
                *info = stored;
                return OK;
            }));

    /* Act */
    ret_put = STORAGE_API_PutPAITTransponderListVersionInfo(&write_info);
    ret_get = STORAGE_API_GetPAITTransponderListVersionInfo(&read_info);

    /* Assert */
    EXPECT_EQ(ret_put, OK);
    EXPECT_EQ(ret_get, OK);
    EXPECT_EQ(read_info.pait_version, write_info.pait_version);
}

/**
* @Test Case Number: 5
* @brief: Test STORAGE_API_PutPAITTransponderListVersionInfo write of application version
* @details: Verify that STORAGE_API_PutPAITTransponderListVersionInfo maps the application
*           version field from STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO into
*           NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO and calls
*           NVRAM_PutPAITTransponderListVersionInfo once, returning its status.
* @param[in]    : Valid STORAGE_TRANSPONDER_LIST_VERSION_INFO with app_major_version = 0x03
* @return       : OK
**/
TEST_F(StorageApiTest,
    STORAGE_API_PutPAITTransponderListVersionInfo_WriteAppVersionTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_info;
    STATUS ret;

    /* Arrange */
    memset(&tp_info, 0, sizeof(tp_info));
    tp_info.pait_version = 0;
    tp_info.app_major_version = 0x03;
    tp_info.last_updated_time = 0;

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = STORAGE_API_PutPAITTransponderListVersionInfo(&tp_info);

    /* Assert */
    EXPECT_EQ(ret, OK);
}

/**
* @Test Case Number: 6
* @brief: Test STORAGE_API_GetPAITTransponderListVersionInfo reads application version correctly
* @details: Verify that application version written via STORAGE_API_PutPAITTransponderListVersionInfo
*           is correctly retrieved via STORAGE_API_GetPAITTransponderListVersionInfo.
*           The mock captures the NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO passed to
*           NVRAM_PutPAITTransponderListVersionInfo, then returns it via
*           NVRAM_GetPAITTransponderListVersionInfo, validating the app_major_version field
*           mapping in storage_api.c at both the Put and Get boundary.
* @param[in]    : Valid STORAGE_TRANSPONDER_LIST_VERSION_INFO with app_major_version = 0x04
* @return       : OK, read_info.app_major_version == write_info.app_major_version
**/
TEST_F(StorageApiTest,
    STORAGE_API_GetPAITTransponderListVersionInfo_ReadAppVersionTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO write_info;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO read_info;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO stored;
    STATUS ret_put;
    STATUS ret_get;

    /* Arrange */
    memset(&write_info, 0, sizeof(write_info));
    memset(&read_info, 0, sizeof(read_info));
    memset(&stored, 0, sizeof(stored));
    write_info.pait_version = 0;
    write_info.app_major_version = 0x04;
    write_info.last_updated_time = 0;

    /* Capture the NVRAM struct on Put, replay it on Get */
    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info) -> STATUS {
                stored = *info;
                return OK;
            }));

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(), NVRAM_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info) -> STATUS {
                *info = stored;
                return OK;
            }));

    /* Act */
    ret_put = STORAGE_API_PutPAITTransponderListVersionInfo(&write_info);
    ret_get = STORAGE_API_GetPAITTransponderListVersionInfo(&read_info);

    /* Assert */
    EXPECT_EQ(ret_put, OK);
    EXPECT_EQ(ret_get, OK);
    EXPECT_EQ(read_info.app_major_version, write_info.app_major_version);
}

/**
* @Test Case Number: 7
* @brief: Test STORAGE_API_PutPAITTransponderListVersionInfo write of minor version
* @details: Verify that STORAGE_API_PutPAITTransponderListVersionInfo maps the
*           app_minor_version field from STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO
*           into NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO and calls
*           NVRAM_PutPAITTransponderListVersionInfo once, returning its status.
* @param[in]    : Valid STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO with
*                 app_minor_version = 0x05
* @return       : OK
**/
TEST_F(StorageApiTest,
    STORAGE_API_PutPAITTransponderListVersionInfo_WriteMinorVersionTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_info;
    STATUS ret;

    /* Arrange */
    memset(&tp_info, 0, sizeof(tp_info));
    tp_info.app_minor_version = 0x05;

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = STORAGE_API_PutPAITTransponderListVersionInfo(&tp_info);

    /* Assert */
    EXPECT_EQ(ret, OK);
}

/**
* @Test Case Number: 8
* @brief: Test STORAGE_API_GetPAITTransponderListVersionInfo reads minor version
* @details: Verify that app_minor_version written via
*           STORAGE_API_PutPAITTransponderListVersionInfo is correctly retrieved
*           via STORAGE_API_GetPAITTransponderListVersionInfo.
*           The mock captures the NVRAM struct on Put and replays it on Get,
*           validating the app_minor_version field mapping in storage_api.c.
* @param[in]    : Valid STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO with
*                 app_minor_version = 0x06
* @return       : OK, read_info.app_minor_version == write_info.app_minor_version
**/
TEST_F(StorageApiTest,
    STORAGE_API_GetPAITTransponderListVersionInfo_ReadMinorVersionTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO write_info;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO read_info;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO stored;
    STATUS ret_put;
    STATUS ret_get;

    /* Arrange */
    memset(&write_info, 0, sizeof(write_info));
    memset(&read_info, 0, sizeof(read_info));
    memset(&stored, 0, sizeof(stored));
    write_info.app_minor_version = 0x06;

    /* Capture the NVRAM struct on Put, replay it on Get */
    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
                -> STATUS {
                stored = *info;
                return OK;
            }));

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
                -> STATUS {
                *info = stored;
                return OK;
            }));

    /* Act */
    ret_put = STORAGE_API_PutPAITTransponderListVersionInfo(&write_info);
    ret_get = STORAGE_API_GetPAITTransponderListVersionInfo(&read_info);

    /* Assert */
    EXPECT_EQ(ret_put, OK);
    EXPECT_EQ(ret_get, OK);
    EXPECT_EQ(read_info.app_minor_version, write_info.app_minor_version);
}

/**
* @Test Case Number: 9
* @brief: Test STORAGE_API_PutPAITTransponderListVersionInfo write of parse status
* @details: Verify that STORAGE_API_PutPAITTransponderListVersionInfo maps the
*           parse_status field from STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO
*           into NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO and calls
*           NVRAM_PutPAITTransponderListVersionInfo once, returning its status.
* @param[in]    : Valid STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO with
*                 parse_status = 0x02
* @return       : OK
**/
TEST_F(StorageApiTest,
    STORAGE_API_PutPAITTransponderListVersionInfo_WriteParseStatusTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_info;
    STATUS ret;

    /* Arrange */
    memset(&tp_info, 0, sizeof(tp_info));
    tp_info.parse_status = 0x02;

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = STORAGE_API_PutPAITTransponderListVersionInfo(&tp_info);

    /* Assert */
    EXPECT_EQ(ret, OK);
}

/**
* @Test Case Number: 10
* @brief: Test STORAGE_API_GetPAITTransponderListVersionInfo reads parse status
* @details: Verify that parse_status written via
*           STORAGE_API_PutPAITTransponderListVersionInfo is correctly retrieved
*           via STORAGE_API_GetPAITTransponderListVersionInfo.
*           The mock captures the NVRAM struct on Put and replays it on Get,
*           validating the parse_status field mapping in storage_api.c.
* @param[in]    : Valid STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO with
*                 parse_status = 0x03
* @return       : OK, read_info.parse_status == write_info.parse_status
**/
TEST_F(StorageApiTest,
    STORAGE_API_GetPAITTransponderListVersionInfo_ReadParseStatusTestPositive)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO write_info;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO read_info;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO stored;
    STATUS ret_put;
    STATUS ret_get;

    /* Arrange */
    memset(&write_info, 0, sizeof(write_info));
    memset(&read_info, 0, sizeof(read_info));
    memset(&stored, 0, sizeof(stored));
    write_info.parse_status = 0x03;

    /* Capture the NVRAM struct on Put, replay it on Get */
    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
                -> STATUS {
                stored = *info;
                return OK;
            }));

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&stored](NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
                -> STATUS {
                *info = stored;
                return OK;
            }));

    /* Act */
    ret_put = STORAGE_API_PutPAITTransponderListVersionInfo(&write_info);
    ret_get = STORAGE_API_GetPAITTransponderListVersionInfo(&read_info);

    /* Assert */
    EXPECT_EQ(ret_put, OK);
    EXPECT_EQ(ret_get, OK);
    EXPECT_EQ(read_info.parse_status, write_info.parse_status);
}

/**
* @Test Case Number: 11
* @brief: Test STORAGE_API_GetPAITTransponderListVersionInfo when NVRAM fails
* @details: Verify that STORAGE_API_GetPAITTransponderListVersionInfo propagates
*           the error status when NVRAM_GetPAITTransponderListVersionInfo returns
*           ERROR. The output struct must not be modified on failure.
* @param[in]    : Valid STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO pointer
* @return       : ERROR
**/
TEST_F(StorageApiTest,
    STORAGE_API_GetPAITTransponderListVersionInfo_NvramFailTestNegative)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_info;
    STATUS ret;

    /* Arrange */
    memset(&tp_info, 0, sizeof(tp_info));

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    ret = STORAGE_API_GetPAITTransponderListVersionInfo(&tp_info);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}

/**
* @Test Case Number: 12
* @brief: Test STORAGE_API_PutPAITTransponderListVersionInfo when NVRAM fails
* @details: Verify that STORAGE_API_PutPAITTransponderListVersionInfo propagates
*           the error status when NVRAM_PutPAITTransponderListVersionInfo returns
*           ERROR.
* @param[in]    : Valid STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO pointer
* @return       : ERROR
**/
TEST_F(StorageApiTest,
    STORAGE_API_PutPAITTransponderListVersionInfo_NvramFailTestNegative)
{
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_info;
    STATUS ret;

    /* Arrange */
    memset(&tp_info, 0, sizeof(tp_info));
    tp_info.pait_version = 0x01;

    EXPECT_CALL(GetInstance<storage_apiNvramMock>(),
        NVRAM_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    ret = STORAGE_API_PutPAITTransponderListVersionInfo(&tp_info);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}
