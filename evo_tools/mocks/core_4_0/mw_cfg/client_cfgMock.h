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

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

// System headers for types and function declarations
#include "system_common.h"   // Basic system types (BOOLEAN, STATUS, etc.)
#include "systemconfig.h"    // System configuration API declarations

#ifdef FEATURE_APPSTORE
/* PAIT transponder list version parsing status enum - local definition to avoid
   header conflicts with acmpaitdata.h function signatures. This enum is needed
   for PAIT_TRNSPONDER_PARSE_STATUS but we declare the functions ourselves with
   void* parameters to avoid including storage_api.h. */
typedef enum _PAIT_TRNSPONDER_PARSE_STATUS
{
    PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS,
    PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH,
    PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA,
    PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME,
    PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER
} PAIT_TRNSPONDER_PARSE_STATUS;

/* PAIT transponder list version info struct - local definition to avoid
   including storage_api.h (which conflicts with the void* STORAGE_API
   declarations in this header). Must match storage_api.h exactly. */
#ifndef STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO_DEFINED
#define STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO_DEFINED
typedef struct _STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO
{
    UBYTE pait_version;
    UBYTE app_major_version;
    UBYTE app_minor_version;
    UBYTE parse_status;
    ULONG last_updated_time;
} STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO;
#endif /* STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO_DEFINED */
#endif /* FEATURE_APPSTORE */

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

typedef enum _LINKAGE_DESC_DATA
{
    LINKAGE_DESC_DATA_HOPPING_TRANSPONDER = 0x01,
    LINKAGE_DESC_DATA_DCSSLNBREPROGRAMSCAN,
    LINKAGE_DESC_DATA_ON_SCREEN_LANGUAGE_ENABLE,
    LINKAGE_DESC_DATA_NO_SIGNAL,
    LINKAGE_DESC_DATA_PERIODICREBOOT,
    LINKAGE_DESC_DATA_FP_MONITOR
}LINKAGE_DESC_DATA;

typedef enum _TABLE_TYPE_LINKAGE_DESC
{
    TABLE_TYPE_BAT = 1,
    TABLE_TYPE_NIT = 2
} TABLE_TYPE_LINKAGE_DESC;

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

// FP Monitor NIT linkage type API
#ifdef ENABLE_FP_MONITORING
STATUS CLIENT_GetFPMonitorNITLinkage(UBYTE *nit_linkage);
#endif /* ENABLE_FP_MONITORING */

// OS synchronization and timing API declarations
OS_EVENT* OSSemCreate(USHORT initial_count);
ULONG OSTimeGet(void);

// Storage subsystem API declarations  
STATUS STORAGE_IsSuperLNBModeActive(BOOLEAN *is_super_lnb_active);
STATUS STORAGE_API_GetNetworkInfo(void* entry, USHORT network_info_index);
STATUS STORAGE_API_GetNetworkConfig(void* network_config);
STATUS STORAGE_API_GetLNBConfig(void* entry, USHORT lnb_index);
STATUS STORAGE_API_GetPAITTransponderListVersionInfo(void *transponder_list_version_info);
STATUS STORAGE_API_PutPAITTransponderListVersionInfo(void *transponder_list_version_info);

// Memory management API declarations
void* APIMalloc(size_t size);
void APIFree(void* ptr);

// NOTE: APIStrnCpy, APICheckForValidIF, and ConvertBCD are declared in system headers
//       and mocked through the existing apisvm mock system to avoid conflicts

/*
 * MhcAcmApiPait declarations (FEATURE_APPSTORE path).
 *
 * Uses void* for the NVRAM_ENTRY_POINT array parameter to avoid pulling in
 * storage_api.h (which would conflict with the void* STORAGE_API declarations
 * already present in this header).  The C mock wrappers in client_cfg.cpp
 * receive the real pointer type from client_cfg.c and pass it through as
 * void*, which is ABI-safe on all supported platforms.
 */
#ifdef FEATURE_APPSTORE
PAIT_TRNSPONDER_PARSE_STATUS MhcAcmApiPaitGetDefaultTuningData(
    BOOLEAN is_super_lnb,
    USHORT  entrypoint_count,
    void   *default_entry_point);

PAIT_TRNSPONDER_PARSE_STATUS MhcAcmApiPaitGetDefaultEntryPointName(
    BOOLEAN is_super_lnb,
    USHORT entrypoint_count,
    UBYTE  *entry_point_names);

STATUS MhcAcmApiPaitGetDefaultEntryPointIndex(
    USHORT *startup_entry_point_index);
#endif /* FEATURE_APPSTORE */

/*
 * Config file reading functions (FEATURE_OPEN_APP_SUPPORT path).
 *
 * These functions read configuration from client.cfg file. In test environment,
 * they return ERROR (NiceMock default), forcing fallback to compile-time arrays.
 */
#ifdef FEATURE_OPEN_APP_SUPPORT
STATUS GetEntryPointNameStringFromClientcfg(
    const char *config_file,
    USHORT entry_point_index,
    UBYTE **name_ptr);

STATUS GetSatTuningParamsFromClientcfg(
    const char *config_file,
    USHORT entry_point_index,
    void *delivery_desc);

STATUS GetDefaultStartupEntryPointIndexsFromClientcfg(
    const char *config_file,
    USHORT *index_ptr);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef __cplusplus
}
#endif

// EvoMockBase framework for C to C++ transitions
#include "EvoMockBase.h"
#include "ciscosafecMock.h"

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
class Core_4_0_mw_cfg_client_cfgMock : public virtual EvoModuleMock, public ciscosafecMock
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
    MOCK_METHOD1(STORAGE_IsSuperLNBModeActive, STATUS(BOOLEAN*));
    MOCK_METHOD2(STORAGE_API_GetNetworkInfo, STATUS(void*, USHORT));
    MOCK_METHOD1(STORAGE_API_GetNetworkConfig, STATUS(void*));
    MOCK_METHOD2(STORAGE_API_GetLNBConfig, STATUS(void*, USHORT));
    MOCK_METHOD1(STORAGE_API_GetPAITTransponderListVersionInfo, STATUS(void*));
    MOCK_METHOD1(STORAGE_API_PutPAITTransponderListVersionInfo, STATUS(void*));
    
    // Memory management mocks
    MOCK_METHOD1(APIMalloc, void*(size_t));
    MOCK_METHOD1(APIFree, void(void*));

#ifdef FEATURE_APPSTORE
    /* MhcAcmApiPait data stubs — use void* for buffer/array params to
     * decouple this header from storage_api.h / NVRAM_ENTRY_POINT types. */
    MOCK_METHOD3(MhcAcmApiPaitGetDefaultTuningData,
                 PAIT_TRNSPONDER_PARSE_STATUS(BOOLEAN, USHORT, void*));
    MOCK_METHOD3(MhcAcmApiPaitGetDefaultEntryPointName,
                 PAIT_TRNSPONDER_PARSE_STATUS(BOOLEAN, USHORT, UBYTE*));
    MOCK_METHOD1(MhcAcmApiPaitGetDefaultEntryPointIndex,
                 STATUS(USHORT*));
#endif /* FEATURE_APPSTORE */

#ifdef FEATURE_OPEN_APP_SUPPORT
    /* Config file reading functions - mock these to return ERROR by default */
    MOCK_METHOD3(GetEntryPointNameStringFromClientcfg,
                 STATUS(const char*, USHORT, UBYTE**));
    MOCK_METHOD3(GetSatTuningParamsFromClientcfg,
                 STATUS(const char*, USHORT, void*));
    MOCK_METHOD2(GetDefaultStartupEntryPointIndexsFromClientcfg,
                 STATUS(const char*, USHORT*));
#endif /* FEATURE_OPEN_APP_SUPPORT */
};

#endif /* CLIENT_CFG_MOCK_HEADER */
