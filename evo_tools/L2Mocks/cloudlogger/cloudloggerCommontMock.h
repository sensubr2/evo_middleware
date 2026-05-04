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
 * cloudloggerCommontMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for cloud_logger_client.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef CLOUD_LOGGER_MOCK_HEADER
#define CLOUD_LOGGER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "cloud_logger_client.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class cloudloggerCommontMock
 * @brief Mock class for all public APIs in cloud_logger_client.h
 */
class cloudloggerCommontMock : public EvoModuleMock
{
public:
    virtual ~cloudloggerCommontMock(){}

    // Mock APIs for cloud_logger_client.h public functions
    MOCK_METHOD(int, CloudloggerClient_setup, (), ());
    MOCK_METHOD(void, CloudloggerClient_destroy, (), ());
    MOCK_METHOD(void, CloudloggerClient_get_system_info, (char* process_name, bool meminfo, bool last_key_pressed, bool notify_CL_logController), ());
    MOCK_METHOD(int, CloudloggerClient_persist_logs, (), ());
    MOCK_METHOD(int, CloudloggerClient_notify_logController, (char* process_name, char* trigger_reason, char *payload, size_t payload_len), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_fifoCreate, (char* fifoPath), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_fifoDestroy, (char* fifoPath), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_openFifo, (char* fifoPath, CL_Client_FileMode mode, int *fifoFD), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_closeFifo, (int fifoFD), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_writeFifoData, (char* data, int fifoFD), ());
    MOCK_METHOD(bool, CloudloggerClient_readFifoData, (int fifoFD, char* readBuf, int* bytes_read), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_notifyEMM_toLogController, (unsigned char* paylod), ());
    MOCK_METHOD(bool, CloudloggerClient_isLoggingEnabled, (), ());
    MOCK_METHOD(CL_Client_Status, CloudloggerClient_GetLastEMMDetails, (bool *is_valid, unsigned long int *time_stamp), ());
};

#endif /* CLOUD_LOGGER_MOCK_HEADER */