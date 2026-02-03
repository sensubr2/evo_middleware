/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L2 component test definitions for storage_util.
 * Header file for storage_utilTest.cpp containing macros, class declarations,
 * and constants for storage_util component testing.
 */

#ifndef STORAGE_UTIL_TEST_H
#define STORAGE_UTIL_TEST_H

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "ciscosafecCommonMock.h"
#include "ucos_wrapCommonMock.h"
#include "HDI_CDI_SHIM_2_0CommonMock.h"
#include "casmCommonMock.h"
#include "AppEngineClientdefMock.h"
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

extern "C" {
#include "storage_api.h"
#include "nvram.h"
}

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* Define NVRAM memory chunk size (16KB for test purposes) */
#define TEST_NVRAM_SIZE 16384

/* NVRAM test buffer size definitions */
#define NVRAM_OAUTH_INFO_SZ            6 /* Temp buffer*/
#define NVRAM_RTN_INFO_SZ              11 /* Temp buffer*/

/* Default CLIENT configuration values for NVRAM initialization */
#define DEFAULT_NVRAM_INIT_RETRY_COUNT              3
#define DEFAULT_STARTUP_ENTRY_POINT_INDEX           0
#define DEFAULT_LOCAL_TIME_OFFSET_MINS              0
#define DEFAULT_BANNER_TIMEOUT_SECS                 5
#define DEFAULT_BOOKED_PROGRAM_ALERT_TIME           300
#define DEFAULT_AUTO_TUNE_OPTION                    0
#define DEFAULT_NO_SUBTITLES_ON_SAME_AUDIO          0
#define DEFAULT_URGENT_MAIL_ON                      0
#define DEFAULT_REGION_ID                           0
#define DEFAULT_PRIMARY_BROADCASTER_NETWORK_ID      0
#define DEFAULT_IR_RECEIVER_CONTROL_STATUS          TRUE
#define DEFAULT_IR_UNIT_PROTOCOL                    0
#define DEFAULT_VIDEO_DISPLAY_MODE                  0
#define DEFAULT_EMM_BASED_BOUQUET_OFFSET            0
#define DEFAULT_AUDIO_ROUTING                       0
#define DEFAULT_TV_TYPE                             0
#define DEFAULT_LNB_MODE                            0
#define DEFAULT_NOSIG_TIMEOUT_SECS                  3600
#define DEFAULT_REVIEW_BUFFER_DURATION              3600
#define DEFAULT_START_RECORD_GUARD_TIME             120
#define DEFAULT_END_RECORD_GUARD_TIME               120
#define DEFAULT_DELETION_MODE                       0
#define DEFAULT_RB_START_TIME                       0
#define DEFAULT_RECORD_ALLOWED_LATENCY              300
#define DEFAULT_CONTENT_TRANSFER_THRESHOLD          0
#define DEFAULT_MAX_NUM_EDITABLE_ENTRY_POINT_SLOTS  0
#define DEFAULT_HD_DISPLAY_FORMAT                   0
#define DEFAULT_HD_ASPECT_RATIO                     0
#define DEFAULT_ACTIVE_HD_PORT                      0
#define DEFAULT_VIDEO_MODE                          0
#define DEFAULT_CALLER_ID_DISPLAY_DURATION          0
#define DEFAULT_VALIDATION_MODE                     0
#define DEFAULT_ACTIVE_TO_PASSIVE_STANDBY_DURATION  0
#define DEFAULT_STARTUP_SERVICE                     0
#define DEFAULT_SLIDESHOW_DELAY                     5
#define DEFAULT_ENABLED_UPNP_SERVICES               0
#define DEFAULT_USER_SUBTITLE_PREFERENCE            0
#define DEFAULT_PDL_PLAYBACK_SETTING                0
#define DEFAULT_FRONT_PANEL_DISPLAY_SETTING         0
#define DEFAULT_EPG_TRANSPARENCY_LEVEL              0
#define DEFAULT_HOME_SCREEN_TIMEOUT                 0
#define DEFAULT_JUMP_OFFSET_DURATION                30
#define DEFAULT_TRICKPLAY_BANNER_TIMEOUT            3
#define DEFAULT_BOX_PURCHASE_MODE                   0
#define DEFAULT_STARTUP_SERV_ENABLE_STATUS          0
#define DEFAULT_CLIENT_DEFAULT_EDID_MODE            0
#define DEFAULT_BOOTUP_AD_DURATION                  0
#define DEFAULT_PARENTAL_RATING                     0
#define DEFAULT_SAT_CR_UB_CONFIG_SET                0
#define DEFAULT_INSTALLATION_MODE                   0
#define DEFAULT_CLOUD_SYNC_FLAG                     0

/* 
 * Multi-mock class combining all required mocks for storage_util component testing
 * This enables testing functions that require Core, Client, SafeC, OS, HDI, CASM, and AppEngine mocks
 * Note: STORAGE functions are accessed via wrapper stubs in global_vars.cpp → AppEngineCommonMock
 */
class StorageUtilMultiMock : public Core_4_0CommonMock, 
                              public core_4_0Client_cfgMock,
                              public ciscosafecCommonMock,
                              public ucos_wrapCommonMock,
                              public HDI_CDI_SHIM_2_0CommonMock,
                              public casmCommonMock,
                              public AppEngineClientdefMock
{
public:
    StorageUtilMultiMock();
    virtual ~StorageUtilMultiMock();
};

/* 
 * L2 Component Test Fixture for storage_util
 * Tests component-level integration with real storage_util source files
 * Compiling: storage_api.c, nvram_tlv.c, nvmap.c, and support files
 * Mocking: Core API, Client config, SafeC, OS, and HDI functions
 * Supports: STORAGE_API_GetHDSettings, NVRAM_NvRamInit, and other storage_util functions
 */
class StorageUtilComponentTest : public EvoBaseFixture<StorageUtilMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;
    
protected:
    NVRAM_HD_SETTINGS test_hd_settings;
    
    /*
     * Get the Core API mock object for setting up expectations
     */
    Core_4_0CommonMock& GetCoreMock();
    
    /*
     * Get the mock object for setting up expectations (backward compatibility)
     */
    Core_4_0CommonMock& GetMockObject();
    
    /*
     * Get the Client config mock object for setting up expectations
     */
    core_4_0Client_cfgMock& GetClientMock();
    
    /*
     * Get the SafeC mock object for setting up expectations
     */
    ciscosafecCommonMock& GetSafecMock();
    
    /*
     * Get the OS mock object for setting up expectations
     */
    ucos_wrapCommonMock& GetOSMock();
    
    /*
     * Get the HDI mock object for setting up expectations
     */
    HDI_CDI_SHIM_2_0CommonMock& GetHDIMock();
    
    /*
     * Get the CASM mock object for setting up expectations
     */
    casmCommonMock& GetCasmMock();
    
    /*
     * Get the AppEngine clientdef mock object for setting up expectations
     */
    AppEngineClientdefMock& GetClientdefMock();
};

#endif /* STORAGE_UTIL_TEST_H */
