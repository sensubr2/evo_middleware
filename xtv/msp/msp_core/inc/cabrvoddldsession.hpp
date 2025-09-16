/*****************************************************************************
*  Copyright (c) 2018       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   AbrVodDld
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cabrvoddldsession.hpp
*
*  Description          :   Definition of class CAbrVodDldSession.
*
*******************************************************************************/

#ifndef CABRVODDLDSESSION_HPP
#define CABRVODDLDSESSION_HPP

#include "mspinc.h"
#include "cmediasession.hpp"
#include "avcu_api.h"

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
extern "C" {
#include "avcu_cdm_api.h"
#include "mdrm_api.h"
/* http include */
#include "http_api.h"
#include "http_api_async.h"
}
#endif

typedef struct MdrmLicenseResponse
{
    unsigned char *payload;
    uint32_t payload_size;
    unsigned char *license_expiry_payload;
    uint32_t license_expiry_payload_size;
} MDRM_LICENSE_RESPONSE;

typedef struct AvcuAbrStatistics
{
    uint32_t download_percentage;
    uint32_t highest_video_bitrate;
} AVCU_ABR_STATISTICS;

class CAbrVodDldSession : public CMediaSession {

    protected:

    SESSION_CONTEXT_HANDLE              m_contextHandle;
    XPROGRAM_ID        m_progId;        // Source content prog_id
    XTIME                     m_startTime;
    BOOL                      m_isToBeDeleted;
    BOOL                      m_isToBeStarted;
    BOOL                      m_isStopping;
    ULONG                    m_sessionResumeOrder;
    ULONG                   m_resumeOrder;
    ULONG                   m_download_percentage;
    ULONG                   m_listPosn;
    ULONG                   m_lastError;
    MEDIA_SESSION_SUSPEND_REASON   m_suspendReason;

    private:
    ABR_VOD_DOWNLOAD_STATE m_dld_state;
    AVCU_API_SESSION_CREATION_INFO m_avcu_session_info;
    AVCU_API_CONTEXT_HANDLE  m_avcu_context_handle;
    ULONG m_retry_count;
    ULONG m_max_retry_count;
    ULONG m_retry_interval;
    XRCM_JOB_HANDLE  m_rcm_job_handle;
    ULONG  m_required_disk_space;
    ULONG  m_asset_duration_msec;

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    AVCU_CDM_API_INSTANCE_HANDLE m_avcu_cdm_session_handle;
    AVCU_CDM_API_DECRYPTER_HANDLE  m_avcu_cdm_decryptor_handle;
    MDRM_API_REQUEST_HANDLE m_mdrm_req_handle;
    uint8_t *m_drm_blob;
    uint8_t *m_license_request_data;
    uint8_t *m_prov_request_data;
    uint32_t m_drm_blob_size;
    uint32_t m_license_request_size;
    uint32_t m_prov_request_size;
    uint32_t m_http_error_code;
    HTTP_API_Handle_t *m_http_session_handle;
#endif

    MSP_STATUS CreateRCMJob (void);

    MSP_STATUS ReserveDisk (void);

    void StoreLicenseExpiryTime(const unsigned char* expiry_time_in_iso8601_format);

    XSTATUS GetError(XRECORD_REASON event);

    SESSION_ERROR_TYE GetErrorType(XSTATUS error);

    XRECORD_REASON GetErrorReason(uint32_t event, uint32_t status_code);

    MSP_STATUS HandleDownloadEvents(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleInternalEvents(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStartedEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionComplete(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult, XRECORD_REASON recordReason);

    MSP_STATUS HandleSessionProgressEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionAssetInfoEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStatisticsEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    void HandleDiskReservationFailure (void);

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)

    bool ProvLicReqDoneCheckAndStopDownload(MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult, MSP_STATUS *stat);

    MSP_STATUS  CancelOnGoingProvLicRequest(void);

    MSP_STATUS HandleSessionProvReqEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionProvRespEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionAuthTokenReqEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionLicReqEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionLicRespEvent(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionHttpWriteCB(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionHttpAsyncNotifCB(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS CreateAuthTokenUrl(uint8_t *auth_token_url);

    MSP_STATUS ParseDrmProperties(char **auth_token, char **asset_id);

    MSP_STATUS SetProvLicRetryAlarm(void);

    void HandleProvLicError(MDRM_API_STATUS prov_lic_status, bool *is_do_retry);

    MSP_STATUS HandleProvLicRetryEvent(MEDIA_SESSION_EVENT *pEvent);

#endif

    MSP_STATUS StopDownload(void);

    MSP_STATUS CreateDownloadDirectory(XPROGRAM_ID  m_progId);

    void CheckAndReserveDiskSpace(AVCU_ABR_STATISTICS *abr_stat);

    MSP_STATUS FreeReservedDisk (void);

    static ABR_VOD_DOWNLOAD_EVENT_TYPE MapAvcuToAbrVodDldEventType(AVCU_API_DOWNLOAD_EVENT_TYPE event_type);

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    static ABR_VOD_DOWNLOAD_EVENT_TYPE MapAvcuCdmToAbrVodDldEventType(AVCU_CDM_API_EventType event_type, MEDIA_SESSION_HANDLE session_handle);
    static ABR_VOD_DOWNLOAD_EVENT_TYPE MapAvcuMdrmReqToAbrVodDldEventType(MDRM_API_REQUEST_TYPE request_type);
#endif
    public:

    CAbrVodDldSession ();
    ~CAbrVodDldSession ();

    MSP_STATUS Init (PVOID initParams);

    MSP_STATUS Start ();
    MSP_STATUS Stop ();
    MSP_STATUS GetProperty (SESSION_PROPERTY propSession, PVOID value);
    MSP_STATUS SetProperty (SESSION_PROPERTY propSession, PVOID value);

    MSP_STATUS ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
                         MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    // AVCU dowload event notification handler
    static void AvcuDownloadEventNotifyHandler(void *userData, AVCU_API_CONTEXT_HANDLE avcu_context,
                                               AVCU_API_DOWNLOAD_EVENT_TYPE event, uint32_t status_code);

    // AVCU download stat handler
    static void AvcuDownloadStatisticsNotifyHandler(void *userData, AVCU_API_CONTEXT_HANDLE avcu_context,
                                               AVCU_API_STATISTICS *statistics);

    // AVCU asset info handler
    static void AvcuDownloadAssetInfoNotifyHandler(void *userData, AVCU_API_CONTEXT_HANDLE avcu_context,
                                                   AVCU_API_ASSET_INFO *statistics);
    // Return download state
    ABR_VOD_DOWNLOAD_STATE GetDownloadState(void);

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    /* AVCU cdm event handler */
    static void AvcuDownloadCdmEventCallback(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                const void *userData, AVCU_CDM_API_EventType eventType, const uint8_t *eventData, uint32_t eventLen);
    /* AVCU mdrm event handler */
    static MDRM_API_STATUS AvcuDownloadMdrmRespCallback(MDRM_API_RESPONSE *response);

    // Http async notification callback.
    static void HttpAsyncNotificationCallback(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);

    // Http write callback.
    static size_t HttpWriteCallback(const char *buffer, size_t size, size_t nitems, void *outstream);

    // Http header callback.
    static size_t HttpHeaderCallback(const char *buffer, size_t size, size_t nitems, void *outstream);

    // Return AVCU context handle
    AVCU_API_CONTEXT_HANDLE GetAvcuContextHandle(void);

#endif
};


#endif


