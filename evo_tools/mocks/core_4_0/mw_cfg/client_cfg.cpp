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
 * client_cfg.cpp
 * ============================
 *
 * @Author -
 * @Created date -
 *
 * @brief Mock implementation file for GoogleTest L1 unit tests targeting client_cfg.c
 *        This file provides C wrapper functions that bridge external API calls to 
 *        Google Mock expectations through the EvoMockBase GetInstance<> mechanism.
 *
 * @details Implements mock wrappers for:
 *          - System configuration APIs (SYSTEMCONFIG_*)
 *          - OS synchronization APIs (OSSemCreate, OSTimeGet)  
 *          - Storage APIs (STORAGE_*)
 *          - Memory management APIs (APIMalloc, APIFree)
 *          - String utility functions
 *          - Additional system APIs (APIStrnCpy, ConvertBCD, APICheckForValidIF)
 */

// Include mock headers for client_cfg module and dependent system APIs
#include "client_cfgMock.h"   // Client configuration mock class definitions
#include "apisvmMock.h"       // System-level API mock class definitions

#include <string.h>           // For strlen, strcpy, strncpy, memset
#include <stddef.h>           // For size_t

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_lib.h"         // Safec library types and declarations
#endif

#ifdef __cplusplus
extern "C" {
#endif

//==============================================================================
// MOCK FUNCTION IMPLEMENTATIONS
//==============================================================================

//==============================================================================
// OS SYNCHRONIZATION AND TIMING API MOCKS
//==============================================================================

/**
 * @brief Mock wrapper for OS semaphore creation
 * @param initial_count Initial semaphore count value
 * @return Mock OS_EVENT pointer via GetInstance mechanism
 */
OS_EVENT* OSSemCreate(USHORT initial_count)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().OSSemCreate();
}

/**
 * @brief Mock wrapper for OS time retrieval
 * @return Mock time value via GetInstance mechanism
 */
ULONG OSTimeGet(void)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().OSTimeGet();
}

//==============================================================================
// SYSTEM CONFIGURATION API MOCKS
//==============================================================================

/**
 * @brief Mock wrapper for system configuration initialization
 * @return Mock SYSTEM_STATUS via GetInstance mechanism
 */
SYSTEM_STATUS SYSTEMCONFIG_Init(void)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().SYSTEMCONFIG_Init();
}

/**
 * @brief Mock wrapper for opening system configuration file
 * @param filename Configuration file path
 * @param config_handle Pointer to receive configuration handle
 * @return Mock SYSTEM_STATUS via GetInstance mechanism
 */
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char*filename, SYSTEMCONFIG_HANDLE*config_handle)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().SYSTEMCONFIG_OpenFile(filename, config_handle);
}

/**
 * @brief Mock wrapper for closing system configuration file
 * @param handle Configuration file handle to close
 * @return Mock SYSTEM_STATUS via GetInstance mechanism
 */
SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().SYSTEMCONFIG_CloseFile(handle);
}

/**
 * @brief Mock wrapper for retrieving integer value from configuration
 * @param handle Configuration file handle
 * @param section Configuration section name
 * @param key Configuration key name
 * @param value Pointer to receive integer value
 * @return Mock SYSTEM_STATUS via GetInstance mechanism
 */
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue(SYSTEMCONFIG_HANDLE handle, const char* section, const char* key, uint32_t* value)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().SYSTEMCONFIG_GetIntegerValue(handle, section, key, value);
}

/**
 * @brief Mock wrapper for retrieving string value from configuration
 * @param handle Configuration file handle
 * @param section Configuration section name
 * @param key Configuration key name
 * @param buffer_size Pointer to buffer size (in/out parameter)
 * @param buffer Buffer to receive string value
 * @return Mock SYSTEM_STATUS via GetInstance mechanism
 */
SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(SYSTEMCONFIG_HANDLE handle, const char* section, const char* key, uint32_t* buffer_size, char* buffer)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().SYSTEMCONFIG_GetStringValue(handle, section, key, buffer_size, buffer);
}

/**
 * @brief Mock wrapper for retrieving boolean value from configuration
 * @param handle Configuration file handle
 * @param section Configuration section name
 * @param keyword Configuration key name
 * @param value Pointer to receive boolean value
 * @return Mock SYSTEM_STATUS via GetInstance mechanism
 */
SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue( SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, bool *value)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().SYSTEMCONFIG_GetBooleanValue(handle, section, keyword, value);
}

//==============================================================================
// STORAGE SUBSYSTEM API MOCKS
//==============================================================================

/**
 * @brief Mock wrapper for checking if Super LNB mode is active
 * @param is_super_lnb_active Output parameter for SuperLNB mode status
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS STORAGE_IsSuperLNBModeActive(BOOLEAN *is_super_lnb_active)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().STORAGE_IsSuperLNBModeActive(is_super_lnb_active);
}

/**
 * @brief Mock wrapper for retrieving network information
 * @param entry Pointer to network info structure
 * @param network_info_index Index of network info to retrieve
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS STORAGE_API_GetNetworkInfo(void* entry, USHORT network_info_index)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().STORAGE_API_GetNetworkInfo(entry, network_info_index);
}

/**
 * @brief Mock wrapper for retrieving network configuration
 * @param network_config Pointer to network configuration structure
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS STORAGE_API_GetNetworkConfig(void* network_config)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().STORAGE_API_GetNetworkConfig(network_config);
}

/**
 * @brief Mock wrapper for retrieving LNB configuration
 * @param entry Pointer to LNB configuration structure
 * @param lnb_index Index of LNB configuration to retrieve
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS STORAGE_API_GetLNBConfig(void* entry, USHORT lnb_index)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().STORAGE_API_GetLNBConfig(entry, lnb_index);
}

//==============================================================================
// MEMORY MANAGEMENT AND UTILITY API MOCKS
//==============================================================================

/**
 * @brief Mock wrapper for memory allocation
 * @param size Number of bytes to allocate
 * @return Mock pointer via GetInstance mechanism
 */
void* APIMalloc(size_t size)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().APIMalloc(size);
}

/**
 * @brief Mock wrapper for memory deallocation
 * @param ptr Pointer to memory to free
 */
void APIFree(void* ptr)
{
    GetInstance<Core_4_0_mw_cfg_client_cfgMock>().APIFree(ptr);
}


//==============================================================================
// MhcAcmApiPait DATA API MOCKS (FEATURE_APPSTORE)
//==============================================================================

#ifdef FEATURE_APPSTORE

/**
 * @brief Mock wrapper for reading default tuning data from PAIT.xml.
 *
 * The real function takes an NVRAM_ENTRY_POINT* output array; we pass it
 * through as void* to avoid including storage_api.h (which would conflict
 * with the existing void* STORAGE_API declarations in this translation unit).
 *
 * @param is_super_lnb        Input: TRUE if SuperLNB mode, FALSE otherwise
 * @param entrypoint_count    Inout: capacity / actual count of entry points
 * @param default_entry_point Output array (NVRAM_ENTRY_POINT[])
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS MhcAcmApiPaitGetDefaultTuningData(
    BOOLEAN is_super_lnb,
    USHORT *entrypoint_count,
    void   *default_entry_point)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>()
        .MhcAcmApiPaitGetDefaultTuningData(is_super_lnb,
                                           entrypoint_count,
                                           default_entry_point);
}

/**
 * @brief Mock wrapper for reading default entry point names from PAIT.xml.
 *
 * @param is_super_lnb      Input: TRUE if SuperLNB mode, FALSE otherwise
 * @param entrypoint_count  Inout: capacity / actual number of names populated
 * @param entry_point_names Output flat buffer for entry point names
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS MhcAcmApiPaitGetDefaultEntryPointName(
    BOOLEAN is_super_lnb,
    USHORT *entrypoint_count,
    UBYTE  *entry_point_names)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>()
        .MhcAcmApiPaitGetDefaultEntryPointName(is_super_lnb,
                                               entrypoint_count,
                                               entry_point_names);
}

/**
 * @brief Mock wrapper for reading the default startup entry point index
 *        from PAIT.xml.
 *
 * @param startup_entry_point_index  Output: startup entry point index
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS MhcAcmApiPaitGetDefaultEntryPointIndex(
    USHORT *startup_entry_point_index)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>()
        .MhcAcmApiPaitGetDefaultEntryPointIndex(
            startup_entry_point_index);
}

#endif /* FEATURE_APPSTORE */

//==============================================================================
// CONFIG FILE READING API MOCKS (FEATURE_OPEN_APP_SUPPORT)
//==============================================================================

#ifdef FEATURE_OPEN_APP_SUPPORT

/**
 * @brief Mock wrapper for reading entry point names from client config file
 * @param config_file Config file name
 * @param entry_point_index Index of entry point
 * @param name_ptr Output pointer to name string
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS GetEntryPointNameStringFromClientcfg(
    const char *config_file,
    USHORT entry_point_index,
    UBYTE **name_ptr)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>()
        .GetEntryPointNameStringFromClientcfg(config_file,
                                              entry_point_index,
                                              name_ptr);
}

/**
 * @brief Mock wrapper for reading satellite tuning parameters from config file
 * @param config_file Config file name
 * @param entry_point_index Index of entry point
 * @param delivery_desc Output delivery descriptor
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS GetSatTuningParamsFromClientcfg(
    const char *config_file,
    USHORT entry_point_index,
    void *delivery_desc)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>()
        .GetSatTuningParamsFromClientcfg(config_file,
                                         entry_point_index,
                                         delivery_desc);
}

/**
 * @brief Mock wrapper for reading default startup entry point index from config
 * @param config_file Config file name
 * @param index_ptr Output pointer to index value
 * @return Mock STATUS via GetInstance mechanism
 */
STATUS GetDefaultStartupEntryPointIndexsFromClientcfg(
    const char *config_file,
    USHORT *index_ptr)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>()
        .GetDefaultStartupEntryPointIndexsFromClientcfg(config_file,
                                                        index_ptr);
}

#endif /* FEATURE_OPEN_APP_SUPPORT */

//==============================================================================
// SAFEC LIBRARY FUNCTION MOCKS (C linkage required for C code)
//==============================================================================
// Note: These provide C linkage implementations for SafeC library functions
// called from client_cfg.c. Since the actual SafeC library is not linked,
// these mocks provide the implementations expected by the C code.

#ifdef ENABLE_SAFEC_LIB_SUPPORT

size_t strnlen_s (const char *s, size_t maxsize)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().strnlen_s(s,maxsize);
}

errno_t memset_s (void *s, rsize_t smax, int c, rsize_t n)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().memset_s(s,smax,c,n);
}

errno_t strncpy_s (char * dest, rsize_t dmax,
           const char *src, rsize_t n)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().strncpy_s(dest,dmax,src,n);
}

errno_t memcpy_s (void *dest, rsize_t dmax,
          const void *src, rsize_t n)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().memcpy_s(dest,dmax,src,n);
}

errno_t strcmp_s (const char *s1, rsize_t s1max,
          const char *s2, int *indicator)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().strcmp_s(s1,s1max,s2,indicator);
}

errno_t strcpy_s(char *dest, rsize_t dmax, const char *src)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().strcpy_s(dest, dmax, src);
}

errno_t smemzero_s(void *dest, rsize_t dmax, rsize_t n)
{
    return GetInstance<Core_4_0_mw_cfg_client_cfgMock>().smemzero_s(dest, dmax, n);
}

#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef __cplusplus
}
#endif
