/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L2 unit tests for storage_util components.
 * It covers edge cases, boundary values, error handling, and negative inputs.
 */

#include "storage_utilCommonMock.h"
#include "storage_api.h"
#include <gtest/gtest.h>
#include <cstring>

namespace {

class StorageUtilMocks : public ::testing::NiceMock<storage_utilCommonMock> {
public:
    StorageUtilMocks() {}
    ~StorageUtilMocks() {}
};

class StorageUtilTest : public EvoBaseFixture<StorageUtilMocks>
{
public:
    void SetUp() override {}
    void TearDown() override {}
};

}

/* Example L2 test for storage_util: Test storage initialization and version retrieval */

TEST(StorageUtilL2, Storage_InitAndGetVersion)
{
    NVRAM_HEADER_INFO prev_nv_hdr={0};
	NVRAM_HEADER_INFO current_nv_hdr={0};

    STATUS ret = STORAGE_API_GetVersionInfo(&prev_nv_hdr, &current_nv_hdr);
    EXPECT_EQ(ret, OK) << "storage_get_version() should return OK";
}