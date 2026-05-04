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
 * cloudloggerCommontMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for cloud_logger_client.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "cloudloggerCommontMock.h"

extern "C" {

/* Mock Function Implementation */
int CloudloggerClient_setup(void)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_setup());
}

void CloudloggerClient_destroy(void)
{
    GetInstance<cloudloggerCommontMock>().CloudloggerClient_destroy();
}

void CloudloggerClient_get_system_info(char* process_name, bool meminfo, bool last_key_pressed, bool notify_CL_logController)
{
    GetInstance<cloudloggerCommontMock>().CloudloggerClient_get_system_info(process_name, meminfo, last_key_pressed, notify_CL_logController);
}

int CloudloggerClient_persist_logs(void)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_persist_logs());
}

int CloudloggerClient_notify_logController(char* process_name, char* trigger_reason, char *payload, size_t payload_len)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_notify_logController(process_name, trigger_reason, payload, payload_len));
}

CL_Client_Status CloudloggerClient_fifoCreate(char* fifoPath)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_fifoCreate(fifoPath));
}

CL_Client_Status CloudloggerClient_fifoDestroy(char* fifoPath)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_fifoDestroy(fifoPath));
}

CL_Client_Status CloudloggerClient_openFifo(char* fifoPath, CL_Client_FileMode mode, int *fifoFD)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_openFifo(fifoPath, mode, fifoFD));
}

CL_Client_Status CloudloggerClient_closeFifo(int fifoFD)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_closeFifo(fifoFD));
}

CL_Client_Status CloudloggerClient_writeFifoData(char* data, int fifoFD)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_writeFifoData(data, fifoFD));
}

bool CloudloggerClient_readFifoData(int fifoFD, char* readBuf, int* bytes_read)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_readFifoData(fifoFD, readBuf, bytes_read));
}

CL_Client_Status CloudloggerClient_notifyEMM_toLogController(unsigned char* paylod)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_notifyEMM_toLogController(paylod));
}

bool CloudloggerClient_isLoggingEnabled(void)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_isLoggingEnabled());
}

CL_Client_Status CloudloggerClient_GetLastEMMDetails(bool *is_valid, unsigned long int *time_stamp)
{
    return (GetInstance<cloudloggerCommontMock>().CloudloggerClient_GetLastEMMDetails(is_valid, time_stamp));
}

}