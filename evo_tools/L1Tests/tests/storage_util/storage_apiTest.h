/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L1 unit test definitions for the storage_util
 * STORAGE_API_GetPAITTransponderListVersionInfo and STORAGE_API_PutPAITTransponderListVersionInfo
 * functions. Header file for storage_apiTest.cpp.
 */

#ifndef STORAGE_API_TEST_H
#define STORAGE_API_TEST_H

#include "storage_apiMock.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Combined mock for storage_util L1 tests.
 * storage_apiNvramMock provides MOCK_METHODs for all NVRAM_* functions,
 * including NVRAM_GetTransponderListVersionInfo and
 * NVRAM_PutTransponderListVersionInfo used by the functions under test.
 * SafeC functions are also included in storage_apiNvramMock.
 */
class StorageApiMocks : public NiceMock<storage_apiNvramMock>
{
public:
    virtual ~StorageApiMocks() {}
};

/*
 * L1 Unit Test Fixture for STORAGE_API_GetTransponderListVersionInfo and
 * STORAGE_API_PutTransponderListVersionInfo.
 * SOURCE: storage_api.c only. Mock boundary raised to the
 * NVRAM_Get/PutTransponderListVersionInfo level.
 * NiceMock suppresses warnings for NVRAM_* calls from other functions in the
 * same TU that are compiled but not exercised by these tests.
 */
class StorageApiTest
    : public EvoBaseFixture<StorageApiMocks>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    storage_apiNvramMock& GetMockObject();
};

#endif /* STORAGE_API_TEST_H */
