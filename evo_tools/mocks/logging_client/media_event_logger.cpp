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
 * media_event_logger.cpp
 * ============================
 *
 * @Author - Copilot
 * @Created date - 2026-02-19
 *
 * @brief Mock implementation file for media_event_logger.c dependencies
 *        This file implements the C function wrappers that forward calls 
 *        to the corresponding mock methods in the 
 *        Cmaf_logging_client_media_event_loggerMock class.
 *
 * @details The forwarding mechanism uses GetInstance<> template to retrieve 
 *          the active mock object and invoke the appropriate MOCK_METHOD.
 *          This enables C code under test to call C functions that are 
 *          actually redirected to C++ mock implementations for testing.
 */

#include "media_event_loggerMock.h"

/*==========================================================================
 * C FUNCTION WRAPPERS FOR MOCK METHODS
 *==========================================================================*/

extern "C" {

/**
 * @brief Forwards NotifyLoggingEvent calls to mock implementation
 * 
 * This function is called by the code under test and redirects the call
 * to the Google Mock object for verification and controlled behavior.
 */
void NotifyLoggingEvent(const char* category,
                                   const char* event,
                                   LogLevel level,
                                   const char* msg)
{
    GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .NotifyLoggingEvent(category, event, level, msg);
}

/* SafeC library function implementations */
size_t strnlen_s(const char* str, size_t strsz)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .strnlen_s(str, strsz);
}

errno_t strncpy_s(char* dest, rsize_t dmax, 
                              const char* src, rsize_t n)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .strncpy_s(dest, dmax, src, n);
}

errno_t strncmp_s(const char* s1, rsize_t s1max,
                              const char* s2, rsize_t s2max, int* indicator)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .strncmp_s(s1, s1max, s2, s2max, indicator);
}

errno_t strncasecmp_s(const char* s1, rsize_t s1max,
                                  const char* s2, rsize_t s2max, int* indicator)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .strncasecmp_s(s1, s1max, s2, s2max, indicator);
}

errno_t memset_s(void* s, rsize_t smax, int c, rsize_t n)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .memset_s(s, smax, c, n);
}

errno_t strstr_s(char* s1, rsize_t s1max,
                             const char* s2, rsize_t s2max, char** substring)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .strstr_s(s1, s1max, s2, s2max, substring);
}

errno_t memcmp_s(const void* s1, rsize_t s1max,
                             const void* s2, rsize_t n, int* indicator)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .memcmp_s(s1, s1max, s2, n, indicator);
}

errno_t memcpy_s(void* dest, rsize_t dmax,
                             const void* src, rsize_t n)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .memcpy_s(dest, dmax, src, n);
}

errno_t strncat_s(char* dest, rsize_t dmax, const char* src, rsize_t n)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .strncat_s(dest, dmax, src, n);
}

/* External API function implementations */

STATUS ENGAPIDiagnosticsGetEDIDDiagnostics(DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIDiagnosticsGetEDIDDiagnostics(diagnostic_parameter);
}

STATUS ENGAPIStorageGetPreferenceLanguage(LANG_TYPE langType, LANG_PREF lang_pref, ISO639* lang)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStorageGetPreferenceLanguage(langType, lang_pref, lang);
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderInfoEx(CONTEXT_ID context_id, XCONNECTION* xconnection, STREAM_TYPE* stream_type)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, xconnection, stream_type);
}

XSTATUS ENGAPIStreamGetActiveAudioTrack(USHORT* audio_track_index, XCONNECTION xconn)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStreamGetActiveAudioTrack(audio_track_index, xconn);
}

STATUS ENGAPIMEDIAPLAYERGetAudioTrackInfo(MEDIAPLAYER_SESSION_HANDLE session_handle, USHORT audio_track_id, MEDIAPLAYER_AUDIO_TACK_INFO* audio_track_info)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetAudioTrackInfo(session_handle, audio_track_id, audio_track_info);
}

STATUS STORAGE_API_GetGeneralSettingsEx(NVRAM_GENERAL_SETTINGS_EX* general_settings)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .STORAGE_API_GetGeneralSettingsEx(general_settings);
}

XSTATUS ENGAPIStreamGetSubtitleTrackCount(USHORT* subtitle_count, XCONNECTION xconn)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStreamGetSubtitleTrackCount(subtitle_count, xconn);
}

XSTATUS ENGAPIStreamGetActiveSubtitleTrack(USHORT* subtitle_index, XCONNECTION xconn)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStreamGetActiveSubtitleTrack(subtitle_index, xconn);
}

STATUS ENGAPIMEDIAPLAYERGetTextTrackInfo(MEDIAPLAYER_SESSION_HANDLE session_handle, USHORT text_track_id, MEDIAPLAYER_TEXT_TRACK_INFO* text_track_info)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetTextTrackInfo(session_handle, text_track_id, text_track_info);
}

STATUS TIMEUTIL_ClearTimer(TIMEUTIL_TIMER* timer)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .TIMEUTIL_ClearTimer(timer);
}

STATUS TIMEUTIL_SetTimer(TIMEUTIL_TIMER* timer)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .TIMEUTIL_SetTimer(timer);
}

STATUS ENGAPIContextGetPrimaryContextID(CONTEXT_ID* context_id)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIContextGetPrimaryContextID(context_id);
}

STATUS APPBASE_GetLocatorFromServiceReference(SERVICE_REF* serv_ref, LOCATOR* locator)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .APPBASE_GetLocatorFromServiceReference(serv_ref, locator);
}

STATUS ENGAPIDvbSimGetServiceInfo(LOCATOR* serv_loc, DVB_SERVICE_INFO* service_info)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIDvbSimGetServiceInfo(serv_loc, service_info);
}

STATUS APIGetXConnectionType(XCONNECTION xconnection, XCONNTYPE* conn_type)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .APIGetXConnectionType(xconnection, conn_type);
}

USHORT CLIENT_GetFTABaseChannelNumber(void)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .CLIENT_GetFTABaseChannelNumber();
}

STATUS ENGAPIDvbSimGetServiceName(LOCATOR* serv_loc, UBYTE* serv_name, USHORT* size)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIDvbSimGetServiceName(serv_loc, serv_name, size);
}

STATUS ENGAPITransportStreamGetContextCurrentTuningStatus(CONTEXT_ID context_id, TUNING_STATUS* status)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPITransportStreamGetContextCurrentTuningStatus(context_id, status);
}

STATUS ENGAPIStreamStateGetServiceLocator(XCONNECTION xconnection, LOCATOR* service_loc)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStreamStateGetServiceLocator(xconnection, service_loc);
}

STATUS APIServiceType(const SERVICE_REF* service_ref, UBYTE* service_type)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .APIServiceType(service_ref, service_type);
}

void GetDVBTripletAndContentId(UBYTE* contentIdentifier, UBYTE* triplet, UBYTE* contentIdInfoMsg)
{
    GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .GetDVBTripletAndContentId(contentIdentifier, triplet, contentIdInfoMsg);
}

XSTATUS LPS_API_GetXTVEventRecordTimeInfo(LOCATOR* event_locator, XTV_EVENT_RECORD_TIME_INFO* record_time_info)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .LPS_API_GetXTVEventRecordTimeInfo(event_locator, record_time_info);
}

extern "C" void* APIMalloc(size_t size)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .APIMalloc(size);
}

STATUS MEDIAPLAYER_GetCurrentContentId(UBYTE* content_id, USHORT max_length)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .MEDIAPLAYER_GetCurrentContentId(content_id, max_length);
}

void APIFree(void* ptr)
{
    GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .APIFree(ptr);
}

SYSTEM_STATUS VWSS_UTIL_GetDeviceId(UBYTE* device_id)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .VWSS_UTIL_GetDeviceId(device_id);
}

DEPLOYMENT_MODE ENGAPIStorageGetDeploymentMode(void)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIStorageGetDeploymentMode();
}

STATUS ENGAPIMEDIAPLAYERGetPosition(MEDIAPLAYER_SESSION_HANDLE session_handle, LONG* position)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetPosition(session_handle, position);
}

STATUS ENGAPIMEDIAPLAYERGetSpeed(MEDIAPLAYER_SESSION_HANDLE session_handle, LONG* speed)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetSpeed(session_handle, speed);
}

STATUS ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(CONTEXT_ID context_id, MEDIAPLAYER_STREAMING_INFO* streaming_info)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(context_id, streaming_info);
}

STATUS MPHTTPAGENT_GetCurrentPosition(LONG* position)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .MPHTTPAGENT_GetCurrentPosition(position);
}

STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(CORE_ABR_DIAGNOSTIC_INFO* abr_diagnostics)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIDiagnosticsGetABRStreamingDiagnostics(abr_diagnostics);
}

DEVICE_NO GetDefaultContextDecoder(void)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .GetDefaultContextDecoder();
}

HDI_STATUS HDIGetVideoStatusXt(DEVICE_NO decoder, VIDEO_STATUS* v_status_p)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .HDIGetVideoStatusXt(decoder, v_status_p);
}

STATUS ENGAPIMEDIAPLAYERGetPlayStatusInfo(MEDIAPLAYER_SESSION_HANDLE session_handle, MEDIAPLAYER_PLAY_STATUS_INFO* plbk_status_info)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetPlayStatusInfo(session_handle, plbk_status_info);
}

STATUS ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(SERVICE_CHANNEL_NUM chan_num, SOURCE_TYPE source_type, BOOLEAN find_nearest_serv, LOCATOR* serv_loc)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(chan_num, source_type, find_nearest_serv, serv_loc);
}

STATUS ENGAPIMEDIAPLAYERRegisterClient(char* client_name, MEDIAPLAYER_CALLBACK_FUNC callback_fn, MEDIAPLAYER_CLIENT_HANDLE* client_handle)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERRegisterClient(client_name, callback_fn, client_handle);
}

STATUS ENGAPIAppStateRegisterComponentStatusHandler(ComponentStatusCallback handler)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIAppStateRegisterComponentStatusHandler(handler);
}

STATUS ENGAPIMEDIAPLAYERDeRegisterClient(MEDIAPLAYER_CLIENT_HANDLE client_handle)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERDeRegisterClient(client_handle);
}

STATUS CLIENT_GetNumOfAlternateLanguageCodes(UBYTE* no_of_lang_codes)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .CLIENT_GetNumOfAlternateLanguageCodes(no_of_lang_codes);
}

STATUS CLIENT_GetAlternateLanguageCodes(ALTERNATE_LANG_CODES* alternate_lang_codes)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .CLIENT_GetAlternateLanguageCodes(alternate_lang_codes);
}

STATUS ENGAPIMEDIAPLAYERGetAdListCount(MEDIAPLAYER_SESSION_HANDLE session_handle,
                                        USHORT* ad_list_count)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetAdListCount(session_handle, ad_list_count);
}

STATUS ENGAPIMEDIAPLAYERGetAdList(MEDIAPLAYER_SESSION_HANDLE session_handle,
                                    MEDIAPLAYER_AD_LIST* ad_list)
{
    return GetInstance<Cmaf_logging_client_media_event_loggerMock>()
        .ENGAPIMEDIAPLAYERGetAdList(session_handle, ad_list);
}

} /* extern "C" */
