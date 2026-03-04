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
 * media_event_loggerMock.h
 * ============================
 *
 * @Author - Copilot
 * @Created date - 2026-02-19
 *
 * @brief Mock Class header file for GoogleTest L1 unit tests targeting 
 *        media_event_logger.c
 *        This file provides Google Mock definitions for external API 
 *        dependencies required by media event logging functions. Uses 
 *        EvoMockBase pattern to handle C to C++ call transitions through 
 *        GetInstance<> template mechanism.
 *
 * @details Provides mocking capabilities for:
 *          - Logging event notification (NotifyLoggingEvent)
 *          - Logger debug macros (LOGGER_ENTRY_DBG, LOGGER_EXIT_DBG, etc.)
 */

#ifndef MEDIA_EVENT_LOGGER_MOCK_HEADER
#define MEDIA_EVENT_LOGGER_MOCK_HEADER

/* Google Test and Mock framework headers */
#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* Standard C++ library headers */
#include <iostream>
#include <cstddef>
#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif

/* Standard ANSI C headers */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* Middleware headers - same as media_event_logger.c includes */
#include "middleware_headers.h"
#include "apidlddg.h"
#include "diagnostics.h"
#include "svmcontext.h"
#define PTS VIDEO_PTS
#include <videodecoder.h>
#undef PTS
#include "stream.h"

#include "vwss_api_types.h"
#include "vwss_util.h"

/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "storage.h"

#include "logger_dbus_init.h"
#include "event_logger.h"

/* Typedef for component status callback function pointer */
typedef void (*ComponentStatusCallback)(void *payload);

/* Mock logger debug macros - converted to no-ops for testing */
#ifndef LOGGER_ENTRY_DBG
#define LOGGER_ENTRY_DBG() do {} while(0)
#endif

#ifndef LOGGER_EXIT_DBG
#define LOGGER_EXIT_DBG() do {} while(0)
#endif

#ifndef LOGGER_DBG
#define LOGGER_DBG(x) do {} while(0)
#endif

#ifndef LOGGER_ERROR_DBG
#define LOGGER_ERROR_DBG(x) do {} while(0)
#endif

/*==========================================================================
 * EXTERNAL FUNCTION DECLARATIONS (for mocking)
 *==========================================================================*/

/* External dependency function that needs mocking */
void NotifyLoggingEvent(const char* category,
                       const char* event,
                       LogLevel level,
                       const char* msg);

/* SafeC string function mock (to control test behavior) */
size_t strnlen_s(const char* str, size_t strsz);

#ifdef __cplusplus
}
#endif

/* EvoMockBase framework for C to C++ transitions */
#include "EvoMockBase.h"

using namespace ::testing;

/*==========================================================================
 * MOCK CLASS DEFINITION
 *==========================================================================*/

/**
 * @class Cmaf_logging_client_media_event_loggerMock
 * @brief Google Mock class for media event logger module dependencies
 *
 * This mock class provides controlled behavior for external API dependencies
 * required by media_event_logger.c functions. Inherits from EvoModuleMock 
 * to support the C to C++ transition pattern used throughout the Evo 
 * middleware framework.
 *
 * @details The mock provides expectations for:
 *          - Logging event notifications to Conviva
 *          - External API calls from media_event_logger.c
 *
 * @usage   Use GetInstance<Cmaf_logging_client_media_event_loggerMock>() 
 *          in test setup to establish mock expectations before calling 
 *          functions under test.
 */
class Cmaf_logging_client_media_event_loggerMock : public EvoModuleMock
{
public:
    virtual ~Cmaf_logging_client_media_event_loggerMock(){}

    /*======================================================================
     * MOCK METHOD DEFINITIONS
     *======================================================================*/
    
    /* Logging event notification mock */
    MOCK_METHOD(void, NotifyLoggingEvent, (const char*, const char*, LogLevel, const char*), ());
    
    /* SafeC library function mocks (standard C lib implementations) */
    MOCK_METHOD(size_t, strnlen_s, (const char*, size_t), ());
    MOCK_METHOD(errno_t, strncpy_s, (char*, rsize_t, const char*, rsize_t), ());
    MOCK_METHOD(errno_t, strncmp_s, (const char*, rsize_t, const char*, rsize_t, int*), ());
    MOCK_METHOD(errno_t, strncasecmp_s, (const char*, rsize_t, const char*, rsize_t, int*), ());
    MOCK_METHOD(errno_t, memset_s, (void*, rsize_t, int, rsize_t), ());
    MOCK_METHOD(errno_t, strstr_s, (char*, rsize_t, const char*, rsize_t, char**), ());
    MOCK_METHOD(errno_t, memcmp_s, (const void*, rsize_t, const void*, rsize_t, int*), ());
    MOCK_METHOD(errno_t, memcpy_s, (void*, rsize_t, const void*, rsize_t), ());
    MOCK_METHOD(errno_t, strncat_s, (char*, rsize_t, const char*, rsize_t), ());
    
    /* External API function mocks - corrected signatures based on actual middleware headers */
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetEDIDDiagnostics, (DIAGNOSTIC_PARAMETER*), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetPreferenceLanguage, (LANG_TYPE, LANG_PREF, ISO639*), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateGetCurrentDecoderInfoEx, (CONTEXT_ID, XCONNECTION*, STREAM_TYPE*), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamGetActiveAudioTrack, (USHORT*, XCONNECTION), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetAudioTrackInfo, (MEDIAPLAYER_SESSION_HANDLE, USHORT, MEDIAPLAYER_AUDIO_TACK_INFO*), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetGeneralSettingsEx, (NVRAM_GENERAL_SETTINGS_EX*), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamGetSubtitleTrackCount, (USHORT*, XCONNECTION), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamGetActiveSubtitleTrack, (USHORT*, XCONNECTION), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetTextTrackInfo, (MEDIAPLAYER_SESSION_HANDLE, USHORT, MEDIAPLAYER_TEXT_TRACK_INFO*), ());
    MOCK_METHOD(STATUS, TIMEUTIL_ClearTimer, (TIMEUTIL_TIMER*), ());
    MOCK_METHOD(STATUS, TIMEUTIL_SetTimer, (TIMEUTIL_TIMER*), ());
    MOCK_METHOD(STATUS, ENGAPIContextGetPrimaryContextID, (CONTEXT_ID*), ());
    MOCK_METHOD(STATUS, APPBASE_GetLocatorFromServiceReference, (SERVICE_REF*, LOCATOR*), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceInfo, (LOCATOR*, DVB_SERVICE_INFO*), ());
    MOCK_METHOD(STATUS, APIGetXConnectionType, (XCONNECTION, XCONNTYPE*), ());
    MOCK_METHOD(USHORT, CLIENT_GetFTABaseChannelNumber, ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceName, (LOCATOR*, UBYTE*, USHORT*), ());
    MOCK_METHOD(STATUS, ENGAPITransportStreamGetContextCurrentTuningStatus, (CONTEXT_ID, TUNING_STATUS*), ());
    MOCK_METHOD(STATUS, ENGAPIStreamStateGetServiceLocator, (XCONNECTION, LOCATOR*), ());
    MOCK_METHOD(STATUS, APIServiceType, (const SERVICE_REF*, UBYTE*), ());
    MOCK_METHOD(void, GetDVBTripletAndContentId, (UBYTE*, UBYTE*, UBYTE*), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventRecordTimeInfo, (LOCATOR*, XTV_EVENT_RECORD_TIME_INFO*), ());
    MOCK_METHOD(void*, APIMalloc, (size_t), ());
    MOCK_METHOD(STATUS, MEDIAPLAYER_GetCurrentContentId, (UBYTE*, USHORT), ());
    MOCK_METHOD(void, APIFree, (void*), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_UTIL_GetDeviceId, (UBYTE*), ());
    MOCK_METHOD(DEPLOYMENT_MODE, ENGAPIStorageGetDeploymentMode, ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetPosition, (MEDIAPLAYER_SESSION_HANDLE, LONG*), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetSpeed, (MEDIAPLAYER_SESSION_HANDLE, LONG*), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetCurrentStreamingInfo, (CONTEXT_ID, MEDIAPLAYER_STREAMING_INFO*), ());
    MOCK_METHOD(STATUS, MPHTTPAGENT_GetCurrentPosition, (LONG*), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetABRStreamingDiagnostics, (CORE_ABR_DIAGNOSTIC_INFO*), ());
    MOCK_METHOD(DEVICE_NO, GetDefaultContextDecoder, ());
    MOCK_METHOD(HDI_STATUS, HDIGetVideoStatusXt, (DEVICE_NO, VIDEO_STATUS*), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetPlayStatusInfo, (MEDIAPLAYER_SESSION_HANDLE, MEDIAPLAYER_PLAY_STATUS_INFO*), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber, (SERVICE_CHANNEL_NUM, SOURCE_TYPE, BOOLEAN, LOCATOR*), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERRegisterClient, (char*, MEDIAPLAYER_CALLBACK_FUNC, MEDIAPLAYER_CLIENT_HANDLE*), ());
    MOCK_METHOD(STATUS, ENGAPIAppStateRegisterComponentStatusHandler, (ComponentStatusCallback), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERDeRegisterClient, (MEDIAPLAYER_CLIENT_HANDLE), ());
    MOCK_METHOD(STATUS, CLIENT_GetNumOfAlternateLanguageCodes, (UBYTE*), ());
    MOCK_METHOD(STATUS, CLIENT_GetAlternateLanguageCodes, (ALTERNATE_LANG_CODES*), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetAdListCount,
                (MEDIAPLAYER_SESSION_HANDLE, USHORT*), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERGetAdList,
                (MEDIAPLAYER_SESSION_HANDLE, MEDIAPLAYER_AD_LIST*), ());
};

#endif /* MEDIA_EVENT_LOGGER_MOCK_HEADER */
