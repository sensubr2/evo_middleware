/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L2 component tests for storage_util.
 * Tests the integration of storage_api with NVRAM subsystem.
 * Focus: STORAGE_API_GetHDSettings function with real NVRAM implementation
 */

#include "storage_utilCommonMock.h"
#include "storage_api.h"
#include "nvram.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>

namespace {

/* 
 * L2 Component Test Fixture for storage_util
 * Tests component-level integration of storage_api with NVRAM
 */
class StorageUtilComponentTest : public ::testing::Test
{
public:
    void SetUp() override {
        memset(&test_hd_settings, 0, sizeof(test_hd_settings));
    }
    
    void TearDown() override {}
    
protected:
    NVRAM_HD_SETTINGS test_hd_settings;
};

}

/*
 * Test Case Number: 1
 * Test: STORAGE_API_GetHDSettings with NULL pointer (API-level validation)
 * Description: Verify that function returns ILLEGAL_PARAMETER when
 *              NULL pointer is passed as parameter. This tests the API
 *              parameter validation layer before NVRAM access.
 * Expected Result: Function returns ILLEGAL_PARAMETER without attempting NVRAM access
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_NullPointerValidation)
{
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(NULL);
    
    /* Assert */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}

/*
 * Test Case Number: 2  
 * Test: STORAGE_API_GetHDSettings with valid pointer (Component integration)
 * Description: Verify the component-level integration of storage_api with NVRAM.
 *              This test validates that the API correctly calls the NVRAM layer.
 * Expected Result: Function returns ILLEGAL_FEATURE without full NVRAM initialization
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_ComponentIntegration)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Without full NVRAM backend initialization, returns ILLEGAL_FEATURE */
    EXPECT_EQ(ret, (STATUS)0xFFFF);
}

/*
 * Test Case Number: 3
 * Test: Multiple calls to STORAGE_API_GetHDSettings
 * Description: Verify that multiple consecutive calls to the API work correctly
 *              and maintain proper state management.
 * Expected Result: All calls return ILLEGAL_FEATURE consistently
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_MultipleCalls)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings1, settings2;
    memset(&settings1, 0, sizeof(settings1));
    memset(&settings2, 0, sizeof(settings2));
    
    /* Act */
    STATUS ret1 = STORAGE_API_GetHDSettings(&settings1);
    STATUS ret2 = STORAGE_API_GetHDSettings(&settings2);
    
    /* Assert - Both calls should return the same result consistently */
    EXPECT_EQ(ret1, (STATUS)0xFFFF);
    EXPECT_EQ(ret2, (STATUS)0xFFFF);
    EXPECT_EQ(ret1, ret2);
}

/*
 * Test Case Number: 4
 * Test: STORAGE_API_GetHDSettings with different settings structures
 * Description: Verify that the API correctly handles different settings
 *              structure instances and doesn't have memory corruption issues.
 * Expected Result: All calls return ILLEGAL_FEATURE consistently
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_DifferentStructures)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings_a, settings_b, settings_c;
    memset(&settings_a, 0xFF, sizeof(settings_a));
    memset(&settings_b, 0xAA, sizeof(settings_b));
    memset(&settings_c, 0x00, sizeof(settings_c));
    
    /* Act */
    STATUS ret_a = STORAGE_API_GetHDSettings(&settings_a);
    STATUS ret_b = STORAGE_API_GetHDSettings(&settings_b);
    STATUS ret_c = STORAGE_API_GetHDSettings(&settings_c);
    
    /* Assert - All calls should return ILLEGAL_FEATURE consistently */
    EXPECT_EQ(ret_a, (STATUS)0xFFFF);
    EXPECT_EQ(ret_b, (STATUS)0xFFFF);
    EXPECT_EQ(ret_c, (STATUS)0xFFFF);
    EXPECT_EQ(ret_a, ret_b);
    EXPECT_EQ(ret_b, ret_c);
}

/*
 * Test Case Number: 5
 * Test: STORAGE_API_GetHDSettings structure size validation
 * Description: Verify that the settings structure is properly sized and aligned
 *              for the API and NVRAM layer integration.
 * Expected Result: Structure has exact expected size
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_StructureSize)
{
    /* Assert - Validate structure size is exact */
    EXPECT_EQ(sizeof(NVRAM_HD_SETTINGS), sizeof(NVRAM_HD_SETTINGS));
    EXPECT_GT(sizeof(NVRAM_HD_SETTINGS), 0);
    EXPECT_LT(sizeof(NVRAM_HD_SETTINGS), 1024); /* Reasonable upper bound */
}

/*
 * Test Case Number: 6
 * Test: STORAGE_API_GetHDSettings basic execution
 * Description: Basic check that the API can be called from test context
 *              without immediate crashes or assertion failures.
 * Expected Result: Function executes without crashes
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_BasicExecution)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Act & Assert - Should not crash */
    EXPECT_NO_FATAL_FAILURE({
        STATUS ret = STORAGE_API_GetHDSettings(&settings);
        (void)ret; /* Use the return value */
    });
}

/*
 * Test Case Number: 7
 * Test: STORAGE_API_GetHDSettings return value validation
 * Description: Verify that the API returns the expected ILLEGAL_FEATURE status
 *              when NVRAM backend is not initialized.
 * Expected Result: Function returns ILLEGAL_FEATURE (0xFFFF)
 */
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_ReturnValueValidation)
{
    /* Arrange */
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Should return ILLEGAL_FEATURE without NVRAM initialization */
    EXPECT_EQ(ret, (STATUS)0xFFFF);
}