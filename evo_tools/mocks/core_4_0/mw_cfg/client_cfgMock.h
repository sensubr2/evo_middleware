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
 * client_cfgMock.h  
 * ============================
 *
 * @Author -
 * @Created date -
 *
 * @brief Mock Class header file for GoogleTest L1 unit tests targeting client_cfg.c
 *        This file provides Google Mock definitions for external API dependencies 
 *        required by client configuration functions. Uses EvoMockBase pattern to
 *        handle C to C++ call transitions through GetInstance<> template mechanism.
 *
 * @details Provides mocking capabilities for:
 *          - System configuration APIs (SYSTEMCONFIG_*)
 *          - OS synchronization APIs (OSSemCreate, OSTimeGet)  
 *          - Storage APIs (STORAGE_*)
 *          - Memory management APIs (APIMalloc, APIFree)
 *          - String utility functions
 */

#ifndef CLIENT_CFG_MOCK_HEADER
#define CLIENT_CFG_MOCK_HEADER

// Google Test and Mock framework headers
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Standard C++ library headers  
#include <iostream>
#include <cstddef>
#include <cstring>

// Import mock headers for dependent modules (order matters for type definitions)
#include "compctrlMock.h"    // Component control mock definitions
#include "apisvmMock.h"      // System-level API mocks (provides SYSTEM_STATUS, etc.)

// Standard ANSI C headers
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// System headers for types and function declarations
#include "system_common.h"   // Basic system types (BOOLEAN, STATUS, etc.)
#include "systemconfig.h"    // System configuration API declarations

// Client configuration file name constant
#ifndef CLIENT_CONFIG_FILE_NAME
#define CLIENT_CONFIG_FILE_NAME "client.cfg"
#endif

// Enable HDMI CEC support for testing (fallback if not set via CMake)
#ifndef ENABLE_HDMI_CEC_SUPPORT
#define ENABLE_HDMI_CEC_SUPPORT
#endif

/* CEC Enable configuration structure - mirrors client_cfg.h definition */
typedef struct _HDMI_CEC_CONFIG
{
    BOOLEAN hdmi_cec_enable;                /* Master CEC on/off */
    BOOLEAN hdmi_cec_on_bootup_enable;      /* Send active-source on boot-up */
    BOOLEAN hdmi_cec_one_touch_play_enable; /* Enable One-Touch Play */
} HDMI_CEC_CONFIG;

#ifndef CLIENT_HDMI_CEC_DEFAULT_CONFIG
/* Default values - if absent, CLIENT_GetHdmiCecConfig() returns ERROR */
#define CLIENT_HDMI_CEC_DEFAULT_CONFIG { FALSE, FALSE, FALSE }
#endif /* CLIENT_HDMI_CEC_DEFAULT_CONFIG */

// SYSTEMCONFIG functions are declared in systemconfig.h (included above)
// Avoid redeclaring them here to prevent signature conflicts

//==============================================================================
// FUNCTION DECLARATIONS
//==============================================================================

// Primary function under test
BOOLEAN CLIENT_IsTransientSignalLockStatusEnabled(void);

// HDMI CEC configuration API
STATUS CLIENT_GetHdmiCecConfig(HDMI_CEC_CONFIG *cec_config);

// OS synchronization and timing API declarations
OS_EVENT* OSSemCreate(USHORT initial_count);
ULONG OSTimeGet(void);

// Storage subsystem API declarations  
BOOLEAN STORAGE_IsSuperLNBModeActive(void);
STATUS STORAGE_API_GetNetworkInfo(void* entry, USHORT network_info_index);
STATUS STORAGE_API_GetNetworkConfig(void* network_config);
STATUS STORAGE_API_GetLNBConfig(void* entry, USHORT lnb_index);

// Memory management API declarations
void* APIMalloc(size_t size);
void APIFree(void* ptr);
STATUS smemzero_s(void* dest, size_t dest_size);

// String utility API declarations
STATUS strcpy_s(char* dest, size_t dest_size, const char* src);

// NOTE: APIStrnCpy, APICheckForValidIF, and ConvertBCD are declared in system headers
//       and mocked through the existing apisvm mock system to avoid conflicts

#ifdef __cplusplus
}
#endif

// EvoMockBase framework for C to C++ transitions
#include "EvoMockBase.h"

using namespace ::testing;

//==============================================================================
// MOCK CLASS DEFINITION
//==============================================================================

/**
 * @class Core_4_0_mw_cfg_client_cfgMock
 * @brief Google Mock class for client configuration module dependencies
 *
 * This mock class provides controlled behavior for external API dependencies
 * required by client_cfg.c functions. Inherits from EvoModuleMock to support
 * the C to C++ transition pattern used throughout the Evo middleware framework.
 *
 * @details The mock provides expectations for:
 *          - System configuration file operations (SYSTEMCONFIG_*)
 *          - OS primitives (semaphores, timing)
 *          - Storage subsystem queries
 *          - Memory allocation and string operations
 *
 * @usage   Use GetInstance<Core_4_0_mw_cfg_client_cfgMock>() in test setup
 *          to establish mock expectations before calling functions under test.
 */
class Core_4_0_mw_cfg_client_cfgMock : public EvoModuleMock
{
public:
    virtual ~Core_4_0_mw_cfg_client_cfgMock(){}

    //==========================================================================
    // MOCK METHOD DEFINITIONS
    //==========================================================================
    
    // OS synchronization and timing mocks
    MOCK_METHOD0(OSSemCreate, OS_EVENT*(void));
    MOCK_METHOD0(OSTimeGet, ULONG(void));
    
    // System configuration API mocks (updated signatures from systemconfig.h)
    MOCK_METHOD0(SYSTEMCONFIG_Init, SYSTEM_STATUS(void));
    MOCK_METHOD2(SYSTEMCONFIG_OpenFile, SYSTEM_STATUS(const char*, SYSTEMCONFIG_HANDLE*));
    MOCK_METHOD1(SYSTEMCONFIG_CloseFile, SYSTEM_STATUS(SYSTEMCONFIG_HANDLE));
    MOCK_METHOD4(SYSTEMCONFIG_GetIntegerValue, SYSTEM_STATUS(SYSTEMCONFIG_HANDLE, const char*, const char*, uint32_t*));
    MOCK_METHOD5(SYSTEMCONFIG_GetStringValue, SYSTEM_STATUS(SYSTEMCONFIG_HANDLE, const char*, const char*, uint32_t*, char*));
    MOCK_METHOD4(SYSTEMCONFIG_GetBooleanValue, SYSTEM_STATUS(SYSTEMCONFIG_HANDLE, const char*, const char*, bool*));
    
    // Storage subsystem API mocks
    MOCK_METHOD0(STORAGE_IsSuperLNBModeActive, BOOLEAN(void));
    MOCK_METHOD2(STORAGE_API_GetNetworkInfo, STATUS(void*, USHORT));
    MOCK_METHOD1(STORAGE_API_GetNetworkConfig, STATUS(void*));
    MOCK_METHOD2(STORAGE_API_GetLNBConfig, STATUS(void*, USHORT));
    
    // Memory management and utility mocks
    MOCK_METHOD1(APIMalloc, void*(size_t));
    MOCK_METHOD1(APIFree, void(void*));
    MOCK_METHOD2(smemzero_s, STATUS(void*, size_t));
    MOCK_METHOD3(strcpy_s, STATUS(char*, size_t, const char*));
};

#endif /* CLIENT_CFG_MOCK_HEADER */

