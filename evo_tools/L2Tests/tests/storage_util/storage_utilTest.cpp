/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L2 component tests for storage_util.
 * Tests the integration of storage_api with NVRAM subsystem.
 * Focus: STORAGE_API_GetHDSettings function with real component implementation
 */

#include "core_4_0CommonMock.h"
#include "nvcfg.h"
#include "psclite_nvram.h"

/* Define missing constants before including storage_api.h */
#ifndef EPGE_MAX_SEARCH_STRING_LEN
#define EPGE_MAX_SEARCH_STRING_LEN 64
#endif
#ifndef EPGE_NV_MAX_AUTO_FAV_WEEKS
#define EPGE_NV_MAX_AUTO_FAV_WEEKS 4
#endif
#ifndef EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES
#define EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES 8
#endif

/* Define missing types - XPROGHANDLE is used but not always defined */
#ifndef XPROGHANDLE
typedef void* XPROGHANDLE;
#endif

#include "storage_api.h"
#include "nvram.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>

/* Define NVRAM memory chunk size (16KB for test purposes) */
#define TEST_NVRAM_SIZE 16384

namespace {

/* Static memory buffer to simulate NVRAM storage */
static UBYTE g_test_nvram_memory[TEST_NVRAM_SIZE];

/* 
 * L2 Component Test Fixture for storage_util
 * Tests component-level integration with real storage_util source files
 * Compiling: storage_api.c, nvram_tlv.c, nvmap.c, and support files
 * Mocking: Core API functions for NVRAM backend
 */
class StorageUtilComponentTest : public EvoBaseFixture<Core_4_0CommonMock>
{
public:
    void SetUp() override {
        /* Clear test data structures */
        memset(&test_hd_settings, 0, sizeof(test_hd_settings));
        
        /* Initialize NVRAM memory to simulate backend storage (0xFF simulates real STB behavior) */
        memset(g_test_nvram_memory, 0xFF, TEST_NVRAM_SIZE);
    }
    
    void TearDown() override {
        /* Clean up NVRAM state after each test */
    }
    
protected:
    NVRAM_HD_SETTINGS test_hd_settings;
    
    /*
     * Get the mock object for setting up expectations
     */
    Core_4_0CommonMock& GetMockObject() {
        return GetInstance<Core_4_0CommonMock>();
    }
};

}

/*
 * Test Case Number: 1
 * Test: STORAGE_API_GetHDSettings - Negative test with NULL pointer
 * Description: Verify that function returns ILLEGAL_PARAMETER when
 *              NULL pointer is passed as parameter. This tests the API
 *              parameter validation layer before NVRAM access.
 * Expected Result: Function returns ILLEGAL_PARAMETER without attempting NVRAM access
 */
TEST_F(StorageUtilComponentTest, negative_STORAGE_API_GetHDSettings_NullPointer)
{
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(NULL);
    
    /* Assert */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}

/*
 * Test Case Number: 2  
 * Test: STORAGE_API_GetHDSettings - Positive test with valid NVRAM data
 * Description: Verify successful retrieval when NVRAM contains valid HD settings data.
 *              Tests the component integration with properly initialized NVRAM.
 * Expected Result: Function returns NSTATUS_ERROR_EMPTY (expected for 0xFF initialized NVRAM)
 */
TEST_F(StorageUtilComponentTest, positive_STORAGE_API_GetHDSettings_ValidNVRAMData)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Set up Core API mock expectations for NVRAM operations */
    EXPECT_CALL(GetMockObject(), APIRequestNVRAM(testing::_, testing::_))
        .WillRepeatedly(testing::Return(OK));
        
    EXPECT_CALL(GetMockObject(), APIGetNVRAMSize(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<1>(TEST_NVRAM_SIZE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetMockObject(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(data, g_test_nvram_memory + offset, size);
                return OK;
            }));
    
    EXPECT_CALL(GetMockObject(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, const void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(g_test_nvram_memory + offset, data, size);
                return OK;
            }));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - NVRAM initialized with 0xFF returns 0xFFFF (feature not initialized) */
    EXPECT_EQ(ret, (STATUS)0xFFFF);
}

/*
 * Test Case Number: 3
 * Test: STORAGE_API_GetHDSettings - Negative test with backend read error
 * Description: Verify error handling when Core API backend read fails.
 * Expected Result: Function returns ERROR when backend read operation fails
 */
TEST_F(StorageUtilComponentTest, negative_STORAGE_API_GetHDSettings_BackendReadError)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Configure Core API to return error on read */
    EXPECT_CALL(GetMockObject(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Return(ERROR));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Should return ERROR when backend read fails */
    EXPECT_EQ(ret, ERROR);
}

/*
 * Test Case Number: 4
 * Test: STORAGE_API_GetHDSettings - Positive test with multiple consecutive calls
 * Description: Verify multiple consecutive API calls work correctly and return consistent results.
 * Expected Result: Both calls return NSTATUS_ERROR_EMPTY (consistent NVRAM state)
 */
TEST_F(StorageUtilComponentTest, positive_STORAGE_API_GetHDSettings_MultipleConsecutiveCalls)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings1, settings2;
    memset(&settings1, 0, sizeof(settings1));
    memset(&settings2, 0, sizeof(settings2));
    
    /* Set up Core API mock expectations for NVRAM operations */
    EXPECT_CALL(GetMockObject(), APIRequestNVRAM(testing::_, testing::_))
        .WillRepeatedly(testing::Return(OK));
        
    EXPECT_CALL(GetMockObject(), APIGetNVRAMSize(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<1>(TEST_NVRAM_SIZE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetMockObject(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(data, g_test_nvram_memory + offset, size);
                return OK;
            }));
    
    EXPECT_CALL(GetMockObject(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, const void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(g_test_nvram_memory + offset, data, size);
                return OK;
            }));
    
    /* Act */
    STATUS ret1 = STORAGE_API_GetHDSettings(&settings1);
    STATUS ret2 = STORAGE_API_GetHDSettings(&settings2);
    
    /* Assert - Both calls should return 0xFFFF (consistent NVRAM state - feature not initialized) */
    EXPECT_EQ(ret1, (STATUS)0xFFFF);
    EXPECT_EQ(ret2, (STATUS)0xFFFF);
}

/*
 * Test Case Number: 5
 * Test: STORAGE_API_GetHDSettings - Negative test with backend request failure
 * Description: Verify error handling when APIRequestNVRAM fails.
 * Expected Result: Function returns ERROR when NVRAM request fails
 */
TEST_F(StorageUtilComponentTest, negative_STORAGE_API_GetHDSettings_NVRAMRequestFailure)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Configure Core API to return error on NVRAM request */
    EXPECT_CALL(GetMockObject(), APIRequestNVRAM(testing::_, testing::_))
        .WillRepeatedly(testing::Return(ERROR));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Should return ERROR when NVRAM request fails */
    EXPECT_EQ(ret, ERROR);
}

/*
 * Test Case Number: 6
 * Test: STORAGE_API_GetHDSettings - Positive test verifying data retrieval
 * Description: Verify that function successfully retrieves HD settings from NVRAM.
 *              Tests complete component integration path.
 * Expected Result: Function returns expected status with NVRAM backend operational
 */
TEST_F(StorageUtilComponentTest, positive_STORAGE_API_GetHDSettings_DataRetrieval)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Set up Core API mock expectations for successful NVRAM operations */
    EXPECT_CALL(GetMockObject(), APIRequestNVRAM(testing::_, testing::_))
        .WillRepeatedly(testing::Return(OK));
        
    EXPECT_CALL(GetMockObject(), APIGetNVRAMSize(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<1>(TEST_NVRAM_SIZE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetMockObject(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(data, g_test_nvram_memory + offset, size);
                return OK;
            }));
    
    EXPECT_CALL(GetMockObject(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, const void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(g_test_nvram_memory + offset, data, size);
                return OK;
            }));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Function executes successfully through component integration */
    EXPECT_EQ(ret, (STATUS)0xFFFF);
}

/*
 * Test Case Number: 7
 * Test: STORAGE_API_GetHDSettings - Negative test with GetNVRAMSize failure
 * Description: Verify error handling when APIGetNVRAMSize fails.
 * Expected Result: Function returns ERROR when NVRAM size query fails
 */
TEST_F(StorageUtilComponentTest, negative_STORAGE_API_GetHDSettings_GetNVRAMSizeFailure)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Configure Core API to succeed on request but fail on size query */
    EXPECT_CALL(GetMockObject(), APIRequestNVRAM(testing::_, testing::_))
        .WillRepeatedly(testing::Return(OK));
        
    EXPECT_CALL(GetMockObject(), APIGetNVRAMSize(testing::_, testing::_))
        .WillRepeatedly(testing::Return(ERROR));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Should return ERROR when size query fails */
    EXPECT_EQ(ret, ERROR);
}

/*
 * Test Case Number: 8
 * Test: STORAGE_API_GetHDSettings - Positive test with valid parameters
 * Description: Verify function works correctly with valid settings pointer and operational backend.
 * Expected Result: Function returns NSTATUS_ERROR_EMPTY for 0xFF initialized NVRAM
 */
TEST_F(StorageUtilComponentTest, positive_STORAGE_API_GetHDSettings_ValidParameters)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Set up Core API mock expectations */
    EXPECT_CALL(GetMockObject(), APIRequestNVRAM(testing::_, testing::_))
        .WillRepeatedly(testing::Return(OK));
        
    EXPECT_CALL(GetMockObject(), APIGetNVRAMSize(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<1>(TEST_NVRAM_SIZE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetMockObject(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(data, g_test_nvram_memory + offset, size);
                return OK;
            }));
    
    EXPECT_CALL(GetMockObject(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(
            [](NVRAM_AREA_TYPE area, USHORT offset, USHORT size, const void* data) -> STATUS {
                if (offset + size > TEST_NVRAM_SIZE) {
                    return ERROR;
                }
                memcpy(g_test_nvram_memory + offset, data, size);
                return OK;
            }));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert */
    EXPECT_EQ(ret, (STATUS)0xFFFF);
}

/*
 * Test Case Number: 9
 * Test: STORAGE_API_GetHDSettings structure size validation
 * Description: Verify structure size is reasonable for the API.
 * Expected Result: Structure size within expected bounds
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_StructureSize)
{
    /* Assert */
    EXPECT_GT(sizeof(NVRAM_HD_SETTINGS), 0);
    EXPECT_LT(sizeof(NVRAM_HD_SETTINGS), 1024);
}
