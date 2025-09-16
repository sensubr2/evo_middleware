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
*  File Name            :   cabrvoddldsession.cpp
*
*  Description          :   Implementation of class CAbrVodDldSession.
*
******************************************************************************/
#include "cmsphelper.hpp"
#include "cabrvoddldsession.hpp"
#include "cmediasessionmgr.hpp"
#include "cmediasessioneventmgr.hpp"
#include "cmediasessionnotificationmgr.hpp"

extern "C" {
#include <time.h>
#include "pvr.h"
#include "sam.h"
#include "x37_common.h"
#include "ABR.h"
#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
#include "httpclient.h"
#include "systemutil_json.h"
#include "systemutil_ctx.h"
#include "vwss_api_types.h"
#include "vwss_sp_common.h"
#include "vws_json.h"
#include "vwss_sp_util.h"
#include "systemtime.h"
#endif
}

#ifndef DISK_OVERHEAD_PER_ASSET_IN_PERCENTAGE
#define DISK_OVERHEAD_PER_ASSET_IN_PERCENTAGE (5)
#endif

#ifndef AVG_AUDIO_BIT_RATE_IN_KBS     // average audio bitrate in killo bits per seconds
#define AVG_AUDIO_BIT_RATE_IN_KBS (256)
#endif

#ifndef AVG_SUBTITLE_BIT_RATE_IN_KBS  // average subtitle bitrate in killo bits per seconds
#define AVG_SUBTITLE_BIT_RATE_IN_KBS (128)
#endif

#define INVALID_LICENSE_REQUEST (1000)
#define INVALID_AUTH_TOKEN  (1001)
#define EXPIRED_AUTH_TOKEN  (1002)
#define MISSING_PARAM  (1004)
#define INVALID_PARAM  (1005)
#define INVALID_ACTIVATION_CHALLENGE  (1007)
#define INVALID_IDENITY_COOKIE  (1009)
#define EXPIRED_IDENITY_COOKIE  (1010)
#define NOT_ENTITLED  (1015)
#define NUM_OF_BITS_IN_BYTE (8)

#define NUMBER_OF_PLANNER_PROPERTIES_REQUIRED_ON_INIT 9
#define MAX_FILE_PATH_SIZE (128)
#define XTVFS_MOUNT_PATH ("A:")
#define MAX_AUTH_TOKEN_URL_LEN (256)
#define LOCAL_HOST_HTTP_PREFIX ("http://localhost:")
#define CTAP_PREFIX  ("ctap/r1.3.0/devices/me/downloads")
#define MAX_DOWNLOAD_ID_LEN (64)
// strlen("error:") + max http status code len (5)
#define MAX_ERROR_STRING_LEN (11)


typedef enum http_status_code_
{
    HTTP_STATUS_TIMEOUT = 0,
    HTTP_STATUS_OK = 200,
    HTTP_STATUS_BAD_REQUEST = 400,
    HTTP_STATUS_UNAUTHORIZED = 401,
    HTTP_STATUS_FORBIDDEN = 403,
    HTTP_STATUS_NOT_FOUND = 404,
    HTTP_STATUS_METHOD_NOT_ALLOWED = 405,
    HTTP_STATUS_NOT_ACCEPTABLE = 406,
    HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE = 415,
    HTTP_STATUS_INTERNAL_SERVER_ERROR = 500,
    HTTP_STATUS_SERVER_BUSY = 503,
    HTTP_STATUS_INVALID = 0xFFFF
} HTTP_STATUS_CODE;

 // Status codes returned by CDM functions.
typedef enum cdm_status_code_
{
    kSuccess = 0,

    // These are analogous to the exceptions defined in the EME specification.
    // Client implementations that support the EME API should pass these
    // directly to the client application.
    // Note: kTypeError replaced kInvalidAccess in the 6/1/2015 EME spec.
    kTypeError = 1,
    kNotSupported = 2,
    kInvalidState = 3,
    kQuotaExceeded = 4, // applicable for playback

    // These are additional codes defined by Widevine. In client implementations
    // that support the EME API, these codes should be handled in the system
    // layer. If it is necessary to notify the client application of one of
    // these statuses, it should be mapped to one of the exception codes defined
    // in the EME specification.
    kNeedsDeviceCertificate = 101,
    kSessionNotFound = 102,
    kDecryptError = 103, // applicable for playback
    kNoKey = 104,
    kKeyUsageBlockedByPolicy = 105, //applicable for playback.
    kRangeError = 106,

    // The action could not be completed yet but has been scheduled to be done
    // later.  A call to |event_listener.onDeferredComplete| will be made once
    // the action is complete.
    kDeferred = 99998, // not applicable.
    // This covers errors that we do not expect (see logs for details):
    kUnexpectedError = 99999,
} CDM_STATUS_CODE;

CAbrVodDldSession::CAbrVodDldSession ()
                : CMediaSession ("AbrVodDld")
{
    m_sessionType = E_ABR_VOD_DLD_MEDIA_SESSION;
    m_sessionState  = E_SESSION_STATE_UNDEF;
    m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_UNDEFINED;
    m_lastError = XSTATUS_OK;
    m_progId = INVALID_PROG_ID;
    m_contextHandle = INVALID_HANDLE_VALUE;
    m_suspendReason = E_SUSPEND_REASON_UNKNOWN;
    m_isToBeStarted = FALSE;
    m_isStopping = FALSE;
    m_isToBeDeleted = FALSE;
    m_startTime.time = 0;
    m_startTime.milli = 0;
    m_listPosn = 0;
    m_sessionResumeOrder = 0;
    m_download_percentage = 0;
    m_required_disk_space = 0;
    m_asset_duration_msec = 0;
    m_rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    m_avcu_context_handle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    m_avcu_session_info.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    m_avcu_session_info.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    m_avcu_session_info.download_dir = SYSTEMLOCATOR_ILLEGAL_HANDLE;
#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    m_avcu_cdm_session_handle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_avcu_cdm_decryptor_handle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_mdrm_req_handle = MDRM_API_INVALID_REQUEST_HANDLE;
    m_drm_blob = NULL;
    m_drm_blob_size = 0U;
    m_license_request_data = NULL;
    m_license_request_size  = 0U;
    m_prov_request_data = NULL;
    m_prov_request_size  = 0U;
    m_http_session_handle = NULL;
    m_http_error_code = HTTP_STATUS_INVALID;
    m_retry_count = 0U; // rettry count is common for both provisioning and license request.
#endif
}

CAbrVodDldSession::~CAbrVodDldSession ()
{
    Log (E_LEVEL_INFO, "AbrVodDld Session 0x%x destroyed!!!", this);

    (CMediaSessionEventMgr::GetInstance ())->RemoveMediaSession ((MEDIA_SESSION_HANDLE) this);

    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                    E_MSP_NOTIFY_SESSION_DESTROYED,
                                                                    0);
}

MSP_STATUS CAbrVodDldSession::Init (PVOID pInitParams)
{
    MSP_STATUS stat;
    DOWNLOAD_SESSION_INIT_PARAMS *pDldParams;
    XBOOL is_disk_space_already_reserved = XFALSE;

    pDldParams = (DOWNLOAD_SESSION_INIT_PARAMS *) pInitParams;
    m_progId = pDldParams->prog_id;
    m_sessionConfigInfo = pDldParams->config_info;

    Log (E_LEVEL_INFO, "Adding Abr Vod download session Init prog_id : %d, init_typs : %lu ", m_progId, pDldParams->init_type);

    do {

        stat = (CMSPHelper::GetInstance ())->GetDPProperty( m_progId,
                                                            E_XCATALOG_PROP_BOOKING_CLIENT_ID,
                                                            &m_clientId);
        if (stat != MSP_STATUS_OK) {
            Log (E_LEVEL_SEVERE, "Failed to read client id: prog_id :%d ,status %lu", m_progId, stat);
            break;
        }

        Log (E_LEVEL_INFO, "client id: %d", m_clientId);

        stat = CreateRCMJob ();

        Log (E_LEVEL_SEVERE, "CreateRCMJob m_rcm_job_handle 0x%x", m_rcm_job_handle);

        if (E_INIT_TYPE_REBOOT == pDldParams->init_type) {

            ULONG  offset = 0;
            SYSTEM_STATUS  system_status = DP_API_STATUS_NOT_OK;
            ULONG  pvr_prop_id[NUMBER_OF_PLANNER_PROPERTIES_REQUIRED_ON_INIT]
                                                                = INITIALIZE_EMD_PLANNER_PROP;
            DBP_CONTENT_REQUEST   content_request = INITIALIZE_DBP_CONTENT_REQUEST;
            DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
            DBP_CONTENT_PROPERTY        filter_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
            DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[NUMBER_OF_PLANNER_PROPERTIES_REQUIRED_ON_INIT]
                                                                = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
            /*
             * Initialize the required properties to be read from DP.
             */
            content_request.content_req_prop.prop_id_list = &pvr_prop_id[0];

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_STATE),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_LIST_POSITION),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_IS_QUOTA_RESERVED),
                                content_request.content_req_prop.num_props);

            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                PVRDB_GetPvrPropertyID(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB),
                                content_request.content_req_prop.num_props);

            // Get download progress notification for session on reboot.
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                                EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE,
                                content_request.content_req_prop.num_props);

            content_request.num_of_req_results = 1;
            /*
             * Initialize the filter properties for program id.
             */
            DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
                                            m_progId, content_request.filter_content.num_of_properties);

            content_request.filter_content.content_property = &filter_property[0];
            /*
             * Initialize the result properties. here 'offset' is dummy.
             */
            content_result.content_res_props = &ppvr_result_prop[0];

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_sessionState, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_listPosn, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_resumeOrder, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_suspendReason, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_isToBeStarted, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_lastError, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &is_disk_space_already_reserved, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_required_disk_space, offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                &m_download_percentage, offset);

            system_status = DBP_GetContent(&content_request, &content_result);

            if (system_status == DP_API_STATUS_OK) {
              Log (E_LEVEL_INFO, "New Download Session %x \n"
                                  "Prog Id: %lu \n"
                                  "State: %d \n"
                                  "Posn: %d \n"
                                  "Susp Reason: %d \n"
                                  "To be started: %d \n"
                                  "Last error: %d \n"
                                  "is_disk_space_already_reserved: %d \n"
                                  "m_required_disk_space: %d \n"
                                  "Download progress percentage: %d \n",
                                  this,
                                  m_progId,
                                  m_sessionState,
                                  m_listPosn,
                                  m_suspendReason,
                                  m_isToBeStarted,
                                  m_lastError,
                                  is_disk_space_already_reserved,
                                  m_required_disk_space,
                                  m_download_percentage);

                if (is_disk_space_already_reserved) {
                    stat = ReserveDisk ();
                }

            } else {
                Log (E_LEVEL_INFO, "Failed to read DP Property..!!");
                break;
            }
        }

        (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                         E_XCATALOG_PROP_MSP_SESSION_TYPE,
                                                         &m_sessionType);

        (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                         E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                         &m_sessionConfigInfo);

        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_RETRY_COUNT, &m_max_retry_count);

        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_RETRY_TIME_INTERVAL, &m_retry_interval);

    } while (FALSE);

    Log (E_LEVEL_INFO,"New Download Session %p Prog Id: %lu State: %lu m_max_retry_count %d m_retry_interval %d",
         this, m_progId, m_sessionState, m_max_retry_count, m_retry_interval);

    return stat;
}

void CAbrVodDldSession::HandleDiskReservationFailure (void)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    Log (E_LEVEL_INFO,"HandleDiskReservationFailure");

    //post a self event for disk allocation failure.
    mspEvent.src_handle = m_avcu_context_handle;
    mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
    mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)this;
    mspEvent.event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ALLOC_FAILED;
    mspEvent.data =  0U;
    mspEvent.payload = NULL;
    mspEvent.payload_size = 0;

    (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
}

MSP_STATUS CAbrVodDldSession::ReserveDisk (void)
{
    MSP_STATUS stat = MSP_STATUS_DISK_ALLOC_FAILED;
    RCM_BATCH_UPDATE_HANDLE batchHandle;
    RCM_RESOURCE_USES_ASSIGNMENT_SET assignSet;
    RCM_ASSIGNMENT_REQUEST_STATUS assignStat = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;
    RCM_JOB_FAIL_REASON_INFO failInfo;
    RCM_JOB_UPDATE_INFO updateInfo;
    XSTATUS status;

    Log (E_LEVEL_INFO, "ReserveDisk:: size %d (KB)", m_required_disk_space);

    do {
        // store download file size.
        (CMSPHelper::GetInstance ())->SetDPProperty (
                                                        m_progId,
                                                        E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
                                                        &m_required_disk_space);

        status = RCM_BeginBatchUpdate (&batchHandle);

        Log (E_LEVEL_INFO, "ReserveDisk:: RCM_BeginBatchUpdate 0x%x status %d", batchHandle, status);

        if (status != XSTATUS_OK)
            break;

        updateInfo.type = E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE;
        updateInfo.specific_info.assign_purpose = F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION;

        Log (E_LEVEL_SEVERE, "RCM_UPdateJob m_rcm_job_handle 0x%x", m_rcm_job_handle);

        status = RCM_UpdateJob (batchHandle,
                                m_rcm_job_handle,
                                &updateInfo);

        Log (E_LEVEL_INFO, "ReserveDisk:: batchHandle  0x%x status = %d", batchHandle, status);

        if (status != XSTATUS_OK)
            break;

        status = RCM_EndBatchUpdate (batchHandle);

        if (status != XSTATUS_OK)
            break;

        Log (E_LEVEL_INFO, "ReserveDisk:: end batch update batchHandle  0x%x status = %d", batchHandle, status);

        status = RCM_AssignJobResources (m_rcm_job_handle, &assignSet, &assignStat, &failInfo);

        Log (E_LEVEL_INFO, "ReserveDisk:: Assign job resource batch update batchHandle  0x%x status = %d", batchHandle, status);

        if ((status != XSTATUS_OK) || (assignStat != E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS))
            break;

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (stat != MSP_STATUS_OK) {

        Log (E_LEVEL_SEVERE, "Disk reservation failed!!! Error %d RCM Assign Status %d prog id %d",
             status, assignStat, m_progId);
    }

    return stat;
}

MSP_STATUS CAbrVodDldSession::CreateRCMJob (void)
{
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_ERR;
    JOB_PARAMS jobParams;
    MEDIA_SESSION_EVENT_SRC_PARAMS srcParams;

    do {

        jobParams.type = E_RCM_JOB_TYPE_CDL;
        jobParams.specific.cdl.prog_id = m_progId;

        status = RCM_CreateJob (&jobParams,
                              (CMSPHelper::GetInstance ())->GetRCMClientHandle (),
                              &m_rcm_job_handle);

        Log (E_LEVEL_SEVERE, "RCM_CreateJob m_rcm_job_handle 0x%x", m_rcm_job_handle);

        if (status != XSTATUS_OK) {

            Log (E_LEVEL_SEVERE, "RCM_CreateJob fails!!! Stat %d", status);
            break;
        }

        srcParams.src_lifetime = E_LIFETIME_SESSION_DURATION;

        stat = (CMediaSessionEventMgr::GetInstance ())->AddMediaSessionEventSrc (
                                                  (MEDIA_SESSION_HANDLE) this,
                                                  E_EVENT_SRC_TYPE_RCM,
                                                  srcParams,
                                                  m_rcm_job_handle);

    } while (FALSE);

    return stat;
}



MSP_STATUS CAbrVodDldSession::HandleSessionStatisticsEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_STATUS prop_stat = MSP_STATUS_OK;
    AVCU_ABR_STATISTICS *abr_stat = (AVCU_ABR_STATISTICS *)pEvent->payload;

    Log (E_LEVEL_INFO,"HandleSessionStatisticsEvent :: downloadPercentage %d highest_video_bitrate %d", abr_stat->download_percentage, abr_stat->highest_video_bitrate);

    if (pEvent->src_handle != m_avcu_context_handle) {

        Log (E_LEVEL_SEVERE, "Invalid Avcu conext handle %x", pEvent->src_handle);
        stat = MSP_STATUS_ERR;
        return (stat);
    }

    if (abr_stat->download_percentage > m_download_percentage)
    {
        /* Set downloadProgress percentage */
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                     EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE,
                                                     (void*)&abr_stat->download_percentage);

        Log (E_LEVEL_INFO,"HandleSessionStatisticsEvent::EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE stat %d", prop_stat);

        m_download_percentage = abr_stat->download_percentage;
    }

    if (abr_stat->highest_video_bitrate != 0U)
    {
        Log (E_LEVEL_INFO,"HandleSessionStatisticsEvent:: handling subchannel list ");
        // check and reserve disk space if asset information is available
        CheckAndReserveDiskSpace(abr_stat);
    }

    return stat;
}

void CAbrVodDldSession::CheckAndReserveDiskSpace(AVCU_ABR_STATISTICS *abr_stat)
{
    uint32_t loop_idx = 0;
    uint64_t disk_space_in_bytes = 0;
    uint64_t num_of_bytes_per_stream = 0;
    AVCU_API_STREAM_INFO *stream_info;

    Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace");

    Log (E_LEVEL_SEVERE, "CheckAndReserveDiskSpace m_asset_duration_msec %d highest_video_bitrate %d", m_asset_duration_msec, abr_stat->highest_video_bitrate);

    // check if both asset durartion, channel list and stream detaills are available.
    if ((m_asset_duration_msec != 0U) && (abr_stat->highest_video_bitrate != 0U) &&
         (AVCU_API_STATUS_OK == AVCU_API_ReadStreamInfo(m_avcu_context_handle, &stream_info)))
    {
        // disk space required by video
        num_of_bytes_per_stream =
            (((abr_stat->highest_video_bitrate/NUM_OF_BITS_IN_BYTE)) * m_asset_duration_msec/1000);

        disk_space_in_bytes += num_of_bytes_per_stream;

        Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::disk_space_in_bytes required by video %llu", disk_space_in_bytes);

        // disk space required by audio and subtitles
        for (; loop_idx < stream_info->esNumber; loop_idx++)
        {
            num_of_bytes_per_stream = 0;
            if (stream_info->esArray[loop_idx].streamType == AVCU_API_STREAM_TYPE_AUDIO)
            {
                num_of_bytes_per_stream =
                    (((AVG_AUDIO_BIT_RATE_IN_KBS/NUM_OF_BITS_IN_BYTE)) * m_asset_duration_msec/1000);
            }
            else if (stream_info->esArray[loop_idx].streamType == AVCU_API_STREAM_TYPE_SUBTITLE)
            {
                num_of_bytes_per_stream =
                    (((AVG_SUBTITLE_BIT_RATE_IN_KBS/NUM_OF_BITS_IN_BYTE)) * m_asset_duration_msec/1000);
            }
            disk_space_in_bytes += num_of_bytes_per_stream;
            Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::disk_space_in_bytes %llu after adding bytes %llu of stream type %d", disk_space_in_bytes, num_of_bytes_per_stream, stream_info->esArray[loop_idx].streamType);
        }

        // free stream info
        (void)AVCU_API_FreeStreamInfo(m_avcu_context_handle, stream_info);

        Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::disk_space_in_bytes before overhead %llu", disk_space_in_bytes);

        // add overhead
        disk_space_in_bytes += (disk_space_in_bytes * DISK_OVERHEAD_PER_ASSET_IN_PERCENTAGE)/100;

        Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::m_required_disk_space (%d) disk_space_in_bytes after overhead (%llu)", m_required_disk_space, disk_space_in_bytes);

        if (m_required_disk_space != disk_space_in_bytes)
        {
            if (m_required_disk_space != 0U)
            {
                // If disk space is already reserved and there is a change in the space requirement due to MPD update.
                // reserve space as per new requirement.
                if (m_required_disk_space < disk_space_in_bytes)
                {
                    Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::Change in space requirement, original_reserve_space %d new_disk_space %llu",
                           m_required_disk_space, disk_space_in_bytes);

                    m_required_disk_space = disk_space_in_bytes;

                    // free previously reserved space.
                    if (MSP_STATUS_OK != FreeReservedDisk())
                    {
                        // disk space reservation failed, notifying failure.
                        HandleDiskReservationFailure();
                        return;
                    }

                    // reserve disk space.
                    if (MSP_STATUS_OK != ReserveDisk())
                    {
                       // disk space reservation failed, notifying failure.
                       HandleDiskReservationFailure();
                       return;
                    }
                }
                else
                {
                    Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::disk space requriment reduced, no need re-reserve the disk space");
                }
            }
            else
            {
                // first time, reserve disk space.
                m_required_disk_space = disk_space_in_bytes;
                // reserve disk space
                if (MSP_STATUS_OK != ReserveDisk())
                {
                    // disk space reservation failed, notifying failure.
                    HandleDiskReservationFailure();
                }
            }
        }
        else
        {
             Log (E_LEVEL_INFO,"CheckAndReserveDiskSpace::no change in disk space requirement...!!");
        }
    }
}

MSP_STATUS CAbrVodDldSession::FreeReservedDisk (void)
{
    RCM_JOB_INFO job_info;
    MSP_STATUS stat = MSP_STATUS_ERR;
    XSTATUS status = XSTATUS_OK;

    do {

        status = RCM_GetJobInfo (m_rcm_job_handle, &job_info);

        if (status != XSTATUS_OK)
            break;

        status = RCM_BeginReleasing (m_rcm_job_handle, &job_info.assignment);

        if (status != XSTATUS_OK)
            break;

        status = RCM_ResourcesReleased (m_rcm_job_handle, &job_info.assignment);

        if (status != XSTATUS_OK)
            break;

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (stat != MSP_STATUS_OK) {
        Abort (__FILE__, __LINE__, "Free reserved disk space failed!!! Error %d", status);
    }

    return stat;
}

MSP_STATUS CAbrVodDldSession::HandleSessionAssetInfoEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    Log (E_LEVEL_INFO,"HandleSessionAssetInfoEvent asset_druation %d", pEvent->data);

    if (pEvent->src_handle != m_avcu_context_handle) {

        Log (E_LEVEL_SEVERE, "Invalid Avcu conext handle %x", pEvent->src_handle);
        stat = MSP_STATUS_ERR;
        return (stat);
    }

    m_asset_duration_msec = pEvent->data;

    return stat;
}

MSP_STATUS CAbrVodDldSession::HandleSessionStartedEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_STATUS prop_stat = MSP_STATUS_OK;
    XDOWNLOAD_BOOKING_STATUS bookingStatus = E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING;
    XRECORD_BOOKING_STATUS recBookingStatus = E_XRECORD_BOOKING_STATUS_RECORDING;

    Log (E_LEVEL_INFO,"Handling SessionStartedEvent");

    do {

        if (pEvent->src_handle != m_avcu_context_handle) {

            Log (E_LEVEL_SEVERE, "Invalid Avcu conext handle %x", pEvent->src_handle);
            stat = MSP_STATUS_ERR;
            break;
        }

        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_STARTED;

        /* set booking status to RECORDING */
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                 (void*)&recBookingStatus);

        Log (E_LEVEL_INFO,"HandleSessionStartedEvent::E_XCATALOG_PROP_RECORD_BOOKING_STATUS stat %d", prop_stat);

        /* set download status to DOWNLOADING */
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                     E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                     (void*)&bookingStatus);

        Log (E_LEVEL_INFO,"HandleSessionStartedEvent::E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS stat %d", prop_stat);

        if (m_isStopping)
        {
            BOOL isStopping = FALSE;

            stat = StopDownload();

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                            E_MSP_NOTIFY_SESSION_STOPPED,
                                                                            m_suspendReason);
            pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;
            m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_STOPPED;
            SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);
        }
    } while (FALSE);

    return stat;
}

MSP_STATUS CAbrVodDldSession::StopDownload(void)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_STATUS prop_stat = MSP_STATUS_OK;
    XRECORD_BOOKING_STATUS recBookingStatus = E_XRECORD_BOOKING_STATUS_SUSPENDED;

    Log (E_LEVEL_INFO,"Handling StopDownload");

    /* set download status to SUSPENDED */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                 (void*)&recBookingStatus);
    Log (E_LEVEL_INFO,"StopDownload::E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS stat %d", prop_stat);

    if (m_avcu_context_handle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
    {
        AVCU_API_DestroyContext(m_avcu_context_handle);
        m_avcu_context_handle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    }

    if (m_avcu_session_info.url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(m_avcu_session_info.url);
        m_avcu_session_info.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    }

    if (m_avcu_session_info.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_API_DestroySession(m_avcu_session_info.sessionHandle);
        m_avcu_session_info.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    }

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    if (m_avcu_cdm_session_handle != AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL)
    {
        AVCU_CDM_API_DestroyInstance(m_avcu_cdm_session_handle);
        m_avcu_cdm_session_handle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    }

    if (m_mdrm_req_handle != MDRM_API_INVALID_REQUEST_HANDLE)
    {
        if (MDRM_API_STATUS_OK != MDRM_API_DestroyRequest(m_mdrm_req_handle))
        {
            Log (E_LEVEL_SEVERE,"MDRM_API_DestroyRequest failed...!!");
        }
        m_mdrm_req_handle = MDRM_API_INVALID_REQUEST_HANDLE;
    }

    if (NULL != m_http_session_handle)
    {
        HTTP_API_SessionDestroy(m_http_session_handle);
        m_http_session_handle = NULL;
    }

    // free the memory allocated for auth token.
    if (m_drm_blob != NULL)
    {
        free(m_drm_blob);
        m_drm_blob = NULL;
        m_drm_blob_size = 0U;
    }

    // free the memory allocated for license request data.
    if (m_license_request_data != NULL)
    {
        free(m_license_request_data);
        m_license_request_data = NULL;
        m_license_request_size = 0U;
    }

    // free the memory allocated for prov request data.
    if (m_prov_request_data != NULL)
    {
        free(m_prov_request_data);
        m_prov_request_data = NULL;
        m_prov_request_size = 0U;
    }

    // There can be pause download during prov/license fetching retry flow so resetting retry counter.
    m_retry_count = 0U;

#endif
    return (stat);
}

XRECORD_REASON CAbrVodDldSession::GetErrorReason(uint32_t event, uint32_t status_code)
{
    XRECORD_REASON error_reason = E_XREC_ERR_REASON_UNKNOWN;

    switch (event)
    {
        // content reterival errors
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR:
        {
            switch (status_code)
            {
                case ABR_STATUS_POINTER_FILE_CORRUPT:
                case ABR_STATUS_OBJECT_NOT_AVAILABLE:
                    error_reason = E_XREC_ERR_IP_CONTENT_NOT_FOUND;
                break;

                case ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED:
                case ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED:
                    error_reason = E_XREC_ERR_IP_ACCESS_DENIED;
                break;

                case ABR_STATUS_MALFORMED_URI:
                    error_reason = E_XREC_ERR_IP_INVALID_URL;
                break;

                case ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY:
                default:
                    // there is no mapping corresponding to NO_MEM, if required will define new error reason later.
                    error_reason = E_XREC_ERR_IP_ERROR_UNSPECIFIED;
                break;
            }
        }
        break;

        // Disk errors
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ERROR:
        {
            switch (status_code)
            {
                case SAM_NO_SPACE:
                    error_reason = E_XREC_ERR_REASON_NO_DISK;
                break;

                default:
                    // all disk errors are currently mapped to FILE_ERROR, if required we can map required error codes later.
                    error_reason = E_XREC_ERR_REASON_FILE_ERROR;
                break;
            }
        }
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_FETCH_ERROR:
        {
            switch (status_code)
            {
                case HTTP_STATUS_METHOD_NOT_ALLOWED:
                case HTTP_STATUS_NOT_ACCEPTABLE:
                case HTTP_STATUS_BAD_REQUEST:
                    error_reason = E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST;
                break;

                case HTTP_STATUS_UNAUTHORIZED:
                case HTTP_STATUS_FORBIDDEN:
                    error_reason = E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED;
                break;

                case HTTP_STATUS_NOT_FOUND:
                    error_reason = E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND;
                break;

                case HTTP_STATUS_INTERNAL_SERVER_ERROR:
                case HTTP_STATUS_SERVER_BUSY:
                    error_reason = E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_SERVER_ERROR;
                break;

                case HTTP_STATUS_TIMEOUT:
                    error_reason = E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT;
                break;

                case HTTP_STATUS_INVALID:
                default:
                    error_reason = E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED;
                break;
            }
        }
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_FETCH_ERROR:
        {
            switch (status_code)
            {
                case INVALID_LICENSE_REQUEST:
                case MISSING_PARAM:
                case INVALID_PARAM:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_BAD_REQUEST;
                break;

                case INVALID_AUTH_TOKEN:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_INVALID_TOKEN;
                break;
 
                case EXPIRED_AUTH_TOKEN:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_EXPIRED_TOKEN;
                break;

                 case INVALID_ACTIVATION_CHALLENGE:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE;
                break;

                 case INVALID_IDENITY_COOKIE:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_INVALID_IDENTITY_TOKEN;
                break;

                 case EXPIRED_IDENITY_COOKIE:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_EXPIRED_IDENTITY_TOKEN;
                break;

                 case NOT_ENTITLED:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_NOT_ENTITLED;
                break;

                default:
                    error_reason = E_XREC_ERR_REASON_LIC_FETCH_IP_ERROR_UNSPECIFIED;
                break;
            }
        }
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_FETCH_ERROR:
        {
            switch (status_code)
            {
                case HTTP_STATUS_METHOD_NOT_ALLOWED:
                case HTTP_STATUS_NOT_ACCEPTABLE:
                case HTTP_STATUS_BAD_REQUEST:
                    error_reason = E_XREC_ERR_REASON_PROV_FETCH_IP_HTTP_BAD_REQUEST;
                break;

                case HTTP_STATUS_UNAUTHORIZED:
                case HTTP_STATUS_FORBIDDEN:
                    error_reason = E_XREC_ERR_REASON_PROV_FETCH_IP_ACCESS_DENIED;
                break;

                case HTTP_STATUS_NOT_FOUND:
                    error_reason = E_XREC_ERR_REASON_PROV_FETCH_IP_CONTENT_NOT_FOUND;
                break;

                case HTTP_STATUS_INTERNAL_SERVER_ERROR:
                case HTTP_STATUS_SERVER_BUSY:
                    error_reason = E_XREC_ERR_REASON_PROV_FETCH_IP_SERVER_ERROR;
                break;

                case HTTP_STATUS_TIMEOUT:
                    error_reason = E_XREC_ERR_REASON_PROV_FETCH_IP_HTTP_REQUEST_TIMED_OUT;
                break;

                case HTTP_STATUS_INVALID:
                default:
                    error_reason = E_XREC_ERR_REASON_PROV_FETCH_IP_ERROR_UNSPECIFIED;
                break;
            }
        }
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_ERROR:
        {
            switch (status_code)
            {
                case kTypeError:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_TYPE_ERROR;
                break;

                case kNotSupported:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED;
                break;

                case kInvalidState:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_INVALID_STATE;
                break;

                case kNeedsDeviceCertificate:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT;
                break;

                case kSessionNotFound:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND;
                break;

                case kNoKey:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NO_KEY;
                break;

                case kRangeError:
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_RANGE_ERR;
                break;

                case kUnexpectedError:
                default:
                    // there is no mapping corresponding to NO_MEM, if required will define new error reason later.
                    error_reason = E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR;
                break;
            }
        }
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_UPDATE_ERROR:
        {
            switch (status_code)
            {
                case kTypeError:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_TYPE_ERROR;
                break;

                case kNotSupported:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NOT_SUPPORTED;
                break;

                case kInvalidState:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_INVALID_STATE;
                break;

                case kNeedsDeviceCertificate:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NEED_DEV_CERT;
                break;

                case kSessionNotFound:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_SESS_NOT_FOUND;
                break;

                case kNoKey:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NO_KEY;
                break;

                case kRangeError:
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_RANGE_ERR;
                break;

                case kUnexpectedError:
                default:
                    // there is no mapping corresponding to NO_MEM, if required will define new error reason later.
                    error_reason = E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_UNEXPECTED_ERR;
                break;
            }
        }
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_COMPLETED:
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_READY:
            error_reason = E_XREC_ERR_REASON_OK;
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_ERROR:
            error_reason = E_XREC_ERROR_REASON_KEY_GENERATION_ERROR;
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_ERROR:
            error_reason = E_XREC_ERROR_REASON_DECRYPTER_CREATION_ERROR;
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ALLOC_FAILED:
            error_reason = E_XREC_ERR_REASON_NO_DISK;
        break;

        default:
        break;
    }

    Log (E_LEVEL_INFO,"GetErrorReason :: (event = %d) (status_code = %d) (error_reason = %d) ", event, status_code, error_reason);

    return (error_reason);
}

XSTATUS CAbrVodDldSession::GetError(XRECORD_REASON error_reason)
{
    XSTATUS error = XSTATUS_IP_ERR_REQUEST_TIMEOUT;

    switch (error_reason)
    {
        // download failed due to disk full
        case E_XREC_ERR_REASON_NO_DISK:
            error = XSTATUS_DISK_FULL;
        break;

        // download failed due File system related errors.
        case E_XREC_ERR_REASON_FILE_ERROR:
            error = XSTATUS_IP_ERR_FILE_ERROR;
        break;

        case E_XREC_ERR_IP_INVALID_URL:
            error = XSTATUS_IP_ERR_INVALID_URL;
        break;

        // download failed because content was not found on server
        case E_XREC_ERR_IP_CONTENT_NOT_FOUND:
            error = XSTATUS_IP_ERR_CONTENT_NOT_FOUND;
        break;

        case E_XREC_ERR_IP_ERROR_UNSPECIFIED:
            error = XSTATUS_IP_ERR_UNSPECIFIED;
        break;

       case E_XREC_ERR_IP_HTTP_BAD_REQUEST:
           error = XSTATUS_IP_ERR_BAD_REQUEST;
       break;

        case E_XREC_ERR_IP_ACCESS_DENIED:
            error = XSTATUS_IP_ERR_ACCESS_FORBIDDEN;
        break;

       case E_XREC_ERR_IP_SERVER_ERROR:
           error = XSTATUS_IP_ERR_SERVER_ERROR;
       break;

       case E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT:
           error = XSTATUS_IP_ERR_REQUEST_TIMEOUT;
       break;

       case E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND:
            error = XSTATUS_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND;
       break;

       case E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED:
            error = XSTATUS_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED;
       break;

       case E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST:
           error = XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST;
       break;

       case E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED:
            error = XSTATUS_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED;
       break;

       case E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_SERVER_ERROR:
           error = XSTATUS_AUTH_TOKEN_FETCH_IP_SERVER_ERROR;
       break;

       case E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT:
           error = XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT;
       break;


       case E_XREC_ERR_REASON_PROV_FETCH_IP_CONTENT_NOT_FOUND:
            error = XSTATUS_PROV_FETCH_IP_CONTENT_NOT_FOUND;
       break;

       case E_XREC_ERR_REASON_PROV_FETCH_IP_ERROR_UNSPECIFIED:
            error = XSTATUS_PROV_FETCH_IP_ERROR_UNSPECIFIED;
       break;

       case E_XREC_ERR_REASON_PROV_FETCH_IP_HTTP_BAD_REQUEST:
           error = XSTATUS_PROV_FETCH_IP_HTTP_BAD_REQUEST;
       break;

       case E_XREC_ERR_REASON_PROV_FETCH_IP_ACCESS_DENIED:
            error = XSTATUS_PROV_FETCH_IP_ACCESS_DENIED;
       break;

       case E_XREC_ERR_REASON_PROV_FETCH_IP_SERVER_ERROR:
           error = XSTATUS_PROV_FETCH_IP_SERVER_ERROR;
       break;

       case E_XREC_ERR_REASON_PROV_FETCH_IP_HTTP_REQUEST_TIMED_OUT:
           error = XSTATUS_PROV_FETCH_IP_HTTP_REQUEST_TIMED_OUT;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_BAD_REQUEST:
           error = XSTATUS_LIC_FETCH_BAD_REQUEST;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_INVALID_TOKEN:
           error = XSTATUS_LIC_FETCH_INVALID_TOKEN;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_EXPIRED_TOKEN:
           error = XSTATUS_LIC_FETCH_EXPIRED_TOKEN;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE:
           error = XSTATUS_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_INVALID_IDENTITY_TOKEN:
           error = XSTATUS_LIC_FETCH_INVALID_IDENTITY_TOKEN;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_EXPIRED_IDENTITY_TOKEN:
           error = XSTATUS_LIC_FETCH_EXPIRED_IDENTITY_TOKEN;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_NOT_ENTITLED:
           error = XSTATUS_LIC_FETCH_NOT_ENTITLED;
       break;

       case E_XREC_ERR_REASON_LIC_FETCH_IP_ERROR_UNSPECIFIED:
           error = XSTATUS_LIC_FETCH_IP_ERRROR_UNSPECIFIED;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_TYPE_ERROR:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_TYPE_ERROR;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_INVALID_STATE:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_INVALID_STATE;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NO_KEY:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_NO_KEY;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_RANGE_ERR:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_RANGE_ERR;
       break;

       case E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_TYPE_ERROR:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_TYPE_ERROR;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NOT_SUPPORTED:
           error = XSTATUS_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_INVALID_STATE:
           error = XSTATUS_PROV_UPDATE_CDM_ERR_INVALID_STATE;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NEED_DEV_CERT:
           error = XSTATUS_PROV_UPDATE_CDM_ERR_NEED_DEV_CERT;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_SESS_NOT_FOUND:
           error = XSTATUS_PROV_UPDATE_CDM_ERR_SESS_NOT_FOUND;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NO_KEY:
           error = XSTATUS_PROV_UPDATE_CDM_ERR_NO_KEY;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_RANGE_ERR:
           error = XSTATUS_PROV_UPDATE_CDM_ERR_RANGE_ERR;
       break;

       case E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_UNEXPECTED_ERR:
           error = XSTATUS_PROV_UPDATE_CDM_ERR_UNEXPECTED_ERR;
       break;

       case E_XREC_ERROR_REASON_KEY_GENERATION_ERROR:
           error = XSTATUS_KEY_GENERATION_ERR;
       break;

       case E_XREC_ERROR_REASON_DECRYPTER_CREATION_ERROR:
           error = XSTATUS_DECRYPTER_CREATION_ERR;
       break;

        default:
        break;
    }

    Log (E_LEVEL_INFO,"GetError :: (error_reason = %d) (error = %d)", error_reason, error);

    return (error);
}

SESSION_ERROR_TYE CAbrVodDldSession::GetErrorType(XSTATUS error)
{
    SESSION_ERROR_TYE error_type = E_SESSION_ERROR_TYPE_NONE;

    switch (error)
    {
        case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
        case XSTATUS_DISK_FULL:
        case XSTATUS_IP_ERR_FILE_ERROR:
        case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
        case E_XREC_ERR_IP_INVALID_URL:
        case XSTATUS_IP_ERR_UNSPECIFIED:
        case XSTATUS_IP_ERR_BAD_REQUEST:
        case XSTATUS_IP_ERR_SERVER_ERROR:
        case XSTATUS_IP_ERR_REQUEST_TIMEOUT:
        case XSTATUS_IP_ERR_INTERNAL:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_SERVER_ERROR:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED:
        case XSTATUS_PROV_FETCH_IP_HTTP_BAD_REQUEST:
        case XSTATUS_PROV_FETCH_IP_ACCESS_DENIED:
        case XSTATUS_PROV_FETCH_IP_CONTENT_NOT_FOUND:
        case XSTATUS_PROV_FETCH_IP_SERVER_ERROR:
        case XSTATUS_PROV_FETCH_IP_HTTP_REQUEST_TIMED_OUT:
        case XSTATUS_PROV_FETCH_IP_ERROR_UNSPECIFIED:
        case XSTATUS_KEY_UPDATE_CDM_ERR_TYPE_ERROR:
        case XSTATUS_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED:
        case XSTATUS_KEY_UPDATE_CDM_ERR_INVALID_STATE:
        case XSTATUS_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT:
        case XSTATUS_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND:
        case XSTATUS_KEY_UPDATE_CDM_ERR_NO_KEY:
        case XSTATUS_KEY_UPDATE_CDM_ERR_RANGE_ERR:
        case XSTATUS_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR:
        case XSTATUS_PROV_UPDATE_CDM_ERR_TYPE_ERROR:
        case XSTATUS_PROV_UPDATE_CDM_ERR_NOT_SUPPORTED:
        case XSTATUS_PROV_UPDATE_CDM_ERR_INVALID_STATE:
        case XSTATUS_PROV_UPDATE_CDM_ERR_NEED_DEV_CERT:
        case XSTATUS_PROV_UPDATE_CDM_ERR_SESS_NOT_FOUND:
        case XSTATUS_PROV_UPDATE_CDM_ERR_NO_KEY:
        case XSTATUS_PROV_UPDATE_CDM_ERR_RANGE_ERR:
        case XSTATUS_PROV_UPDATE_CDM_ERR_UNEXPECTED_ERR:
        case XSTATUS_LIC_FETCH_BAD_REQUEST:
        case XSTATUS_LIC_FETCH_INVALID_TOKEN:
        case XSTATUS_LIC_FETCH_EXPIRED_TOKEN:
        case XSTATUS_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE:
        case XSTATUS_LIC_FETCH_INVALID_IDENTITY_TOKEN:
        case XSTATUS_LIC_FETCH_EXPIRED_IDENTITY_TOKEN:
        case XSTATUS_LIC_FETCH_NOT_ENTITLED:
        case XSTATUS_LIC_FETCH_IP_ERRROR_UNSPECIFIED:
        case XSTATUS_KEY_GENERATION_ERR:
        case XSTATUS_DECRYPTER_CREATION_ERR:
            error_type = E_SESSION_ERROR_TYPE_FATAL;
        break;

        default:
        break;
    }

    Log (E_LEVEL_INFO,"GetErrorType :: (error = %d) (error_type = %d)", error, error_type);

    return (error_type);
}

MSP_STATUS CAbrVodDldSession::HandleSessionComplete(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult, XRECORD_REASON completeReason)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_STATUS prop_stat = MSP_STATUS_OK;
    XDOWNLOAD_BOOKING_STATUS bookingStatus = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
    XDOWNLOAD_COMPLETION_STATUS completionStatus = E_XDOWNLOAD_COMPLETION_NORMAL;
    XCONTENT_STATUS contentStatus = E_XCONTENT_STATUS_ALL;
    BOOLEAN  isFailedStatus = FALSE;
    BOOLEAN recordStrategy = TRUE;
    XEVENT_STATUS eventStatus = E_XEVENT_STAT_RECORDED;
    XRECORD_BOOKING_STATUS recBookingStatus = E_XRECORD_BOOKING_STATUS_ENDED;

    Log (E_LEVEL_INFO,"HandleSessionComplete (event = %d)", pEvent->event);

    if (pEvent->src_handle != m_avcu_context_handle) {

        Log (E_LEVEL_SEVERE, "Invalid Avcu conext handle %x", pEvent->src_handle);
        stat = MSP_STATUS_ERR;
        return (stat);
    }

    if (completeReason == E_XREC_ERR_REASON_OK)
    {
        XULONG download_percentage = 100U;
        XULONG duration = 0U;
        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_COMPLETED;
        pResult->transfer_event = E_SESSION_TRANSFER_EVENT_COMPLETED;
        // AVCU will max report download percentage as 99% so updating download percentage to 100 on download complete.
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                     EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE,
                                                     (void*)&download_percentage);
        Log (E_LEVEL_INFO,"HandleSessionComplete::EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE stat %d", prop_stat);

        /* Updating the content duration same as record duration at the end of the download because 
        we don't have an use-case of playback of partial download*/
        prop_stat = (CMSPHelper::GetInstance ())->GetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_DURATION,
                                                 (void*)&duration);
        Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_DURATION stat %d duration %lu", prop_stat, duration);

        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_DURATION_REAL,
                                                 (void*)&duration);
        Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_DURATION_REAL stat %d", prop_stat);

        // transfer ownership
        XSTATUS x_stat = PVR_TransferJobOwnership(m_progId, m_rcm_job_handle);
        Log (E_LEVEL_INFO,"HandleSessionComplete::PVR_TransferJobOwnership x_stat %d", x_stat);
    }
    else
    {
        uint32_t error = (uint32_t)GetError(completeReason);
        // Report download failed to media session manager.
        pResult->transfer_event = E_SESSION_TRANSFER_EVENT_ERROR_OCCURED;
        // Get error type, recoverable or fatal.
        pResult->error_type = GetErrorType((XSTATUS)error);
        // set last error property
        SetProperty (E_SESSION_PROP_LAST_ERROR, &error);
        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_ERROR_OCCURED;
        // update database properties to download failed.
        contentStatus = E_XCONTENT_STATUS_PARTIAL;
        eventStatus = E_XEVENT_STAT_FAILED_RECORDING;
        isFailedStatus = TRUE;
    }

    stat = StopDownload();

    /* set recordStrategy prop, For PDL it is being after importing the content  */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_STRATEGY_RECORD,
                                                 (void*)&recordStrategy);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_STRATEGY_RECORD stat %d", prop_stat);

    /* set booking status to RECORDED */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                 (void*)&recBookingStatus);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_RECORD_BOOKING_STATUS stat %d", prop_stat);

    /* set download status to ENDED */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                 (void*)&bookingStatus);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS stat %d", prop_stat);

    /* set content partial status to COMPLETE */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                                                 (void*)&contentStatus);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS stat %d", prop_stat);

    /* set record reason prop */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_RECORD_REASON,
                                                 (void*)&completeReason);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_RECORD_REASON stat %d", prop_stat);

    /* set is failed prop */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_IS_FAILED,
                                                 (void*)&isFailedStatus);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_IS_FAILED stat %d", prop_stat);

    /* set completion prop */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS,
                                                 (void*)&completionStatus);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS stat %d", prop_stat);

    /* set eventStatus prop  */
    prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_EVENT_STATUS,
                                                 (void*)&eventStatus);

    Log (E_LEVEL_INFO,"HandleSessionComplete::E_XCATALOG_PROP_EVENT_STATUS stat %d", prop_stat);

    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                    (MEDIA_SESSION_HANDLE) this,
                                    E_MSP_NOTIFY_SESSION_COMPLETED,
                                    (ULONG)completeReason);

    return stat;
}

ABR_VOD_DOWNLOAD_STATE CAbrVodDldSession::GetDownloadState(void)
{
     return (m_dld_state);
}

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)

AVCU_API_CONTEXT_HANDLE CAbrVodDldSession::GetAvcuContextHandle(void)
{
     return (m_avcu_context_handle);
}

MSP_STATUS CAbrVodDldSession::HandleProvLicRetryEvent(MEDIA_SESSION_EVENT *pEvent)
{
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    MEDIA_SESSION_ALARM_EVENT alarm_event = {0};
    MEDIA_SESSION_EVENT session_event = {0};

    if (m_dld_state != E_ABR_VOD_DOWNLOAD_STATE_PROV_LIC_RETRY)
    {
        Log(E_LEVEL_SEVERE, " Retry timer event received in wrong state (%d) ", m_dld_state);
    }
    else if ((m_prov_request_data == NULL) && (m_license_request_data == NULL))
    {
        Log(E_LEVEL_SEVERE, " Provisioning and License request data is not valid so can't retry ");
    }
    else
    {
        memcpy (&alarm_event, pEvent->payload, pEvent->payload_size);

        session_event.sess_handle = (MEDIA_SESSION_HANDLE)this;
        session_event.src_handle   = m_avcu_cdm_decryptor_handle;
        session_event.src_type = E_EVENT_SRC_TYPE_AVCU;

        Log(E_LEVEL_INFO, " HandleProvLicRetryEvent:: dld_state %d alarm_event :%d", m_dld_state, alarm_event.event);

        if (alarm_event.event == E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_RETRY)
        {
             // updating the state to started so that provsioing request is retried.
             m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_STARTED;

             session_event.payload = (void*)m_prov_request_data;
             session_event.payload_size = m_prov_request_size;

             msp_status = HandleSessionProvReqEvent(&session_event, NULL);
        }
        else if (alarm_event.event == E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_RETRY)
        {
            // updating the state to started so that license request is retried.
            m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_STARTED;

            session_event.payload = (void*)m_license_request_data;
            session_event.payload_size = m_license_request_size;

            if (m_drm_blob != NULL)
            {
                free(m_drm_blob);
                m_drm_blob = NULL;
                m_drm_blob_size = 0;
            }
            // start from authentication token even in case of license request failure.
            msp_status = HandleSessionAuthTokenReqEvent(&session_event, NULL);
        }
        else
        {
            Log(E_LEVEL_SEVERE, " Invalid alarm event (%d) ", alarm_event.event);
        }
    }

    return (msp_status);
}

MSP_STATUS CAbrVodDldSession::SetProvLicRetryAlarm(void)
{
    MSP_STATUS msp_status = MSP_STATUS_OK;
    MEDIA_SESSION_ALARM_EVENT *alarm_event = NULL;
    MSP_ALARM_HANDLE alarm_handle;

    alarm_event = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

    if (NULL == alarm_event)
    {
        Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");
        return (MSP_STATUS_ERR);
    }

    if (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_PROV_RESP_RECVD)
    {
        alarm_event->event = (ULONG)E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_RETRY;
    }
    else if ((m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_RESP_RECVD) ||
                (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_LIC_RESP_RECVD))
    {
        alarm_event->event = (ULONG)E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_RETRY;
    }
    else
    {
        Log(E_LEVEL_SEVERE, "SetProvLicRetryAlarm() called in wrong state (%d) ", m_dld_state);
        msp_status = MSP_STATUS_ERR;
    }

    if (msp_status == MSP_STATUS_OK)
    {
        alarm_event->data = 0;
        alarm_event->session_handle = (MEDIA_SESSION_HANDLE) this;

        (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) CTime::GetCurrentTime () + (XDURATION) m_retry_interval),
                                                                                  alarm_event, &alarm_handle);
        m_retry_count++;

        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_PROV_LIC_RETRY;

        Log(E_LEVEL_INFO, "SetProvLicRetryAlarm() :: Alarm set, m_retry_interval (%d) m_retry_count (%d) alarm_handle (%d)", m_retry_interval, m_retry_count, alarm_handle);
    }

    return (msp_status);
}

bool CAbrVodDldSession::ProvLicReqDoneCheckAndStopDownload(MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult, MSP_STATUS *stat)
{
    bool is_session_stopped = false;
    BOOL isStopping = FALSE;

    if (m_isStopping)
    {
        *stat = StopDownload();

        (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                        E_MSP_NOTIFY_SESSION_STOPPED,
                                                                        m_suspendReason);

        pResult->transfer_event = E_SESSION_TRANSFER_EVENT_STOPPED;

        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_STOPPED;

        SetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

        is_session_stopped = true;
    }

    return (is_session_stopped);
}

MSP_STATUS CAbrVodDldSession::CancelOnGoingProvLicRequest(void)
{
    MSP_STATUS status = MSP_STATUS_OK;

    switch (m_dld_state) {

        case E_ABR_VOD_DOWNLOAD_STATE_PROV_REQ_IN_PROG:
        case E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_IN_PROG:
            // Destroy MDRM request. If API returns OK, then request is cancelled/destroyed.
            if (MDRM_API_STATUS_OK == MDRM_API_DestroyRequest(m_mdrm_req_handle))
            {
                Log (E_LEVEL_INFO, "MDRM Request sucessfully destoryed");
                m_mdrm_req_handle = MDRM_API_INVALID_REQUEST_HANDLE;
            }
            else
            {
                Log (E_LEVEL_INFO, "Could not destory the request, wait for the Prov/Licence request response callback in m_dld_state (%d)", m_dld_state);
                status = MSP_STATUS_ASYNC;
            }
        break;

        case E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG:

            if (m_http_session_handle != NULL)
            {
                // Cancel Http request. If API returns OK, then wait for cancel callback.
                // If we could not cancel the request, then wait for the downlaod complete notification.
                if (OK != HTTPCLIENT_API_CancelDownload(m_http_session_handle))
                {
                    Log (E_LEVEL_SEVERE, "Auth request cancel failed...!!");
                }
                status = MSP_STATUS_ASYNC;
            }
            else
            {
                Log (E_LEVEL_SEVERE, "Invalid http session handle in m_dld_state (%d)", m_dld_state);
            }
        break;

        case E_ABR_VOD_DOWNLOAD_STATE_PROV_LIC_RETRY:

            (CMediaSessionAlarmMgr::GetInstance ())->CancelAlarm ((MEDIA_SESSION_HANDLE) this, TRUE);
        break;

        default:
            Log (E_LEVEL_INFO, "Cancel Request is being called in wrong state");
        break;
    }
    return (status);
}

MSP_STATUS CAbrVodDldSession::HandleSessionProvRespEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    bool is_do_retry = false;
    MSP_STATUS stat = MSP_STATUS_ERR;
    uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};

    // handle provisioning response.
    if (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_PROV_REQ_IN_PROG)
    {
        // If download was paused/cancelled during provisioning request, then stop the download.
        if (ProvLicReqDoneCheckAndStopDownload(pResult, &stat))
        {
            return (stat);
        }

        if (pEvent->data != MDRM_API_STATUS_OK)
        {
            // check if we need to do retry for prov/license error.
            HandleProvLicError((MDRM_API_STATUS)pEvent->data, &is_do_retry);
        }

        // change the download status to provisioning response received.
        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_PROV_RESP_RECVD;

        if (!is_do_retry)
        {
            if (NULL == pEvent->payload)
            {
                memcpy((void*)&error_string[0], "error:", strlen("error:"));

                // for internal error, http_error_code will be invalid (FFFF)
                sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

                pEvent->payload_size = (MAX_ERROR_STRING_LEN + 1);

                Log(E_LEVEL_INFO, "HandleSessionProvRespEvent() :: error_string %s", error_string);
            }

            // reset retry counter before setting the provisioning response with CDM.
            m_retry_count = 0U;

            // set provisioning response with CDM.
            if (AVCU_CDM_API_STATUS_OK == AVCU_CDM_API_ProvisionResponseUpdate(
                                              m_avcu_cdm_decryptor_handle,
                                               this, &CAbrVodDldSession::AvcuDownloadCdmEventCallback,
                                               (NULL == pEvent->payload) ? (const uint8_t*)error_string : (const uint8_t*)pEvent->payload,
                                               pEvent->payload_size))
            {
                stat = MSP_STATUS_OK;
                Log(E_LEVEL_INFO, "HandleSessionProvRespEvent() :: AVCU_CDM_API_ProvisionResponseUpdate success");
            }
            else
            {
                Log(E_LEVEL_SEVERE, "HandleSessionProvRespEvent()::AVCU_CDM_API_ProvisionResponseUpdate failed...!!");
            }
        }
        else
        {
            // do retry
            stat = SetProvLicRetryAlarm();

            if (stat != MSP_STATUS_OK)
            {
                m_http_error_code = HTTP_STATUS_INVALID; // internal error.

                memcpy((void*)&error_string[0], "error:", strlen("error:"));

                // for internal error, http_error_code will be invalid (FFFF)
                sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

                (void)AVCU_CDM_API_ProvisionResponseUpdate(m_avcu_cdm_decryptor_handle, this,
                               &CAbrVodDldSession::AvcuDownloadCdmEventCallback, (const uint8_t*)error_string, (MAX_ERROR_STRING_LEN + 1));

                Log(E_LEVEL_SEVERE, " Provisioning retry failed, notifying provisioning error (%s) to CDM", error_string);
            }
        }

        if (m_mdrm_req_handle != MDRM_API_INVALID_REQUEST_HANDLE)
        {
            if (MDRM_API_STATUS_OK != MDRM_API_DestroyRequest(m_mdrm_req_handle))
            {
                Log (E_LEVEL_SEVERE,"MDRM_API_DestroyRequest failed...!!");
            }
            m_mdrm_req_handle = MDRM_API_INVALID_REQUEST_HANDLE;
        }
    }
    else
    {
        Log(E_LEVEL_SEVERE, " HandleSessionProvRespEvent()::Provisioning response received in wrong state (%d)", m_dld_state);
    }

    return (stat);
}

MSP_STATUS CAbrVodDldSession::CreateAuthTokenUrl(uint8_t *auth_token_url)
{
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    MSP_STATUS stat = MSP_STATUS_ERR;
    uint8_t download_id[MAX_DOWNLOAD_ID_LEN];
    uint32_t vws_server_port = 0;

    if ((SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile("vws.cfg", &cfg_handle)) &&
        (SYSTEMCONFIG_HANDLE_INVALID != cfg_handle))
    {
        Log(E_LEVEL_INFO, "CreateAuthTokenUrl:: vws config file open failed...!!");
    }
    else if (SYSTEMCONFIG_STATUS_OK!= SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           "vwsc_httpserver_configuration", "vwsc_httpserver_portnum", &vws_server_port))
    {
        Log(E_LEVEL_INFO, "CreateAuthTokenUrl:: vws config file read failed...!!");
    }
    else if (MSP_STATUS_OK != (stat= (CMSPHelper::GetInstance()->GetDPProperty (m_progId, EMD_PLANNER_PROP_DOWNLOAD_ID, &download_id[0]))))
    {
        Log(E_LEVEL_INFO, "CreateAuthTokenUrl:: Get download Id failed...!!");
    }
    else
    {
        stat = MSP_STATUS_OK;

        snprintf((char*)auth_token_url, MAX_AUTH_TOKEN_URL_LEN, "%s%u/%s/%s/%s",
                     LOCAL_HOST_HTTP_PREFIX, vws_server_port, CTAP_PREFIX, download_id, "drmProperties");

        Log(E_LEVEL_INFO, "CreateAuthTokenUrl:: URL (%s)", auth_token_url);
    }

    if (cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_handle);
    }

    return (stat);
}

// Http async notification callback.
void CAbrVodDldSession::HttpAsyncNotificationCallback(HTTP_API_Handle_t *sessionHandle,
                                                  HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    mspEvent.src_handle = (MEDIA_SESSION_EVENT_SRC_HANDLE)sessionHandle;
    mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
    mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)userData;
    mspEvent.event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_HTTP_ASYNC_NOTIF_CB;
    mspEvent.data =  event;
    mspEvent.payload = NULL;
    mspEvent.payload_size= 0;

    // post an event to MSP task.
    (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
}

// Http write callback.
size_t CAbrVodDldSession::HttpWriteCallback(const char *buffer, size_t size, size_t nitems, void *user_tag)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    size_t number_of_bytes = 0;
    uint8_t *payload = NULL;

    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();;

    number_of_bytes = size * nitems;

    if ((NULL == buffer) || (number_of_bytes == 0))
    {
        number_of_bytes = 0;
        pEvtMgr->Log(E_LEVEL_SEVERE, " HttpWriteCallback()::Invalid parameters (buffer = %p)  (number_of_bytes = %d)", buffer, number_of_bytes);
    }
    else if ((payload = (uint8_t*)malloc(number_of_bytes))  == NULL)
    {
        number_of_bytes = 0;
        pEvtMgr->Log(E_LEVEL_SEVERE, " HttpWriteCallback()::Memory allocation for number_of_bytes failed...!!");
    }
    else
    {
        // copy response to allocated buffer.
        memcpy((void*)payload, buffer, number_of_bytes);

        mspEvent.src_handle = (MEDIA_SESSION_EVENT_SRC_HANDLE)NULL;
        mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)user_tag;
        mspEvent.event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_HTTP_WR_CB;
        mspEvent.data =  0;
        mspEvent.payload = (void*)payload;
        mspEvent.payload_size= number_of_bytes;

        // post an event to MSP task.
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent, FALSE);
    }

    return (number_of_bytes);
}

// Http header callback.
size_t CAbrVodDldSession::HttpHeaderCallback(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t number_of_bytes = 0;

    number_of_bytes = size * nitems;

    return (number_of_bytes);
}

MSP_STATUS CAbrVodDldSession::HandleSessionHttpAsyncNotifCB(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_EVENT mspEvent = {0};
    HTTP_API_Handle_t *http_session_handle = (HTTP_API_Handle_t*)pEvent->src_handle;
    ULONG http_code = 0U;
    bool is_do_retry = false;
    bool is_notify_error = false;

    // If download was paused/cancelled during auth token request, then stop the download.
    if (ProvLicReqDoneCheckAndStopDownload(pResult, &stat))
    {
        return (stat);
    }

    if (m_dld_state != E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG)
    {
        Log (E_LEVEL_INFO, "HandleSessionHttpAsyncNotifCB::Auth token reponse received in wrong state (%d)", m_dld_state);
        is_notify_error = true;
    }
    else if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != pEvent->data)
    {
        Log (E_LEVEL_INFO, "HandleSessionHttpAsyncNotifCB::download failed...!!");

        is_do_retry = m_retry_count >= m_max_retry_count ? false: true;

        is_notify_error = is_do_retry ? false: true;

        m_http_error_code = HTTP_STATUS_TIMEOUT;
    }
    else if (HTTP_API_E_OK != HTTP_API_GetInfo(http_session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code))
    {
        Log (E_LEVEL_INFO, "HandleSessionHttpAsyncNotifCB:: HTTP_API_GetInfo failed ");
        is_notify_error = true;
    }
    else if (http_code != HTTP_STATUS_OK)
    {
        Log (E_LEVEL_INFO, "HandleSessionHttpAsyncNotifCB:: http response code  (%d)", http_code);

        m_http_error_code = http_code;

        if ((http_code == HTTP_STATUS_INTERNAL_SERVER_ERROR) ||
             (http_code == HTTP_STATUS_SERVER_BUSY))
        {
            is_do_retry = m_retry_count >= m_max_retry_count ? false: true;

            is_notify_error = is_do_retry ? false: true;
        }
        else
        {
            is_notify_error = true;
        }
    }
    else if (m_drm_blob == NULL)
    {
        Log (E_LEVEL_INFO, "HandleSessionHttpAsyncNotifCB::Auth token reponse is NULL");
        is_notify_error = true;
    }
    else
    {
        Log (E_LEVEL_INFO, "HandleSessionHttpAsyncNotifCB::Auth token reponse received...!!");
    }

    // update download state.
    m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_RESP_RECVD;

    if (is_notify_error)
    {
        uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};

        memcpy((void*)&error_string[0], "error:", strlen("error:"));

        sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

        if (AVCU_CDM_API_STATUS_OK !=  AVCU_CDM_API_MediaKeyUpdate(m_avcu_cdm_decryptor_handle, this,
                                &CAbrVodDldSession::AvcuDownloadCdmEventCallback, (const uint8_t*)error_string, (MAX_ERROR_STRING_LEN + 1)))
        {
            Log (E_LEVEL_SEVERE, "HandleSessionHttpAsyncNotifCB::Auth token error reponse setting with CDM failed...!!");
        }
    }
    else
    {
        if (!is_do_retry)
        {
            mspEvent.src_handle = (MEDIA_SESSION_EVENT_SRC_HANDLE)NULL;
            mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
            mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)pEvent->sess_handle;
            mspEvent.event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_REQ;
            mspEvent.data =  0;
            mspEvent.payload = NULL;
            mspEvent.payload_size= 0;

            // post an event to MSP task.
            (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
        }
        else
        {
            // do retry
            stat = SetProvLicRetryAlarm();

            if (stat != MSP_STATUS_OK)
            {
                uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};
                m_http_error_code = HTTP_STATUS_INVALID; // internal error.

                memcpy((void*)&error_string[0], "error:", strlen("error:"));

                // for internal error, error_code will be invalid (FFFF)
                sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

                (void)AVCU_CDM_API_MediaKeyUpdate(m_avcu_cdm_decryptor_handle, this,
                               &CAbrVodDldSession::AvcuDownloadCdmEventCallback, (const uint8_t*)error_string, (MAX_ERROR_STRING_LEN  + 1));

                Log(E_LEVEL_SEVERE, " License retry failed, notifying license error to CDM (%s) ", error_string);
            }
        }
    }

    if ((NULL != http_session_handle) && (m_http_session_handle == http_session_handle))
    {
        HTTP_API_SessionDestroy(m_http_session_handle);
        m_http_session_handle = NULL;
    }

    return (stat);
}

MSP_STATUS CAbrVodDldSession::HandleSessionHttpWriteCB(MEDIA_SESSION_EVENT *pEvent, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    if (m_dld_state != E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG)
    {
        Log (E_LEVEL_SEVERE, "HandleSessionHttpWriteCB::Auth token reponse received in wrong state (%d)", m_dld_state);
    }
    else if ((m_drm_blob != NULL) && (NULL == (m_drm_blob = (uint8_t*)realloc(m_drm_blob, (m_drm_blob_size + pEvent->payload_size)))))
    {
        Log (E_LEVEL_SEVERE, "HandleSessionHttpWriteCB::re-allocation failed....!!");
    }
    else if ((m_drm_blob == NULL) && (NULL == (m_drm_blob = (uint8_t*)malloc(pEvent->payload_size))))
    {
        Log (E_LEVEL_SEVERE, "HandleSessionHttpWriteCB::memory allocation failed....!!");
    }
    else
    {
        memcpy((void*)(m_drm_blob + m_drm_blob_size), pEvent->payload, pEvent->payload_size);
        m_drm_blob_size+= pEvent->payload_size;
        Log (E_LEVEL_INFO, "HandleSessionHttpWriteCB::m_drm_blob(%s)", m_drm_blob);
    }

    return (stat);
}


// Perform Auth token request.
MSP_STATUS CAbrVodDldSession::HandleSessionAuthTokenReqEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    uint8_t auth_token_url[MAX_AUTH_TOKEN_URL_LEN + 1] = {0};

    if ((m_dld_state != E_ABR_VOD_DOWNLOAD_STATE_STARTED) &&
        (m_dld_state != E_ABR_VOD_DOWNLOAD_STATE_PROV_RESP_RECVD))
    {
        Log (E_LEVEL_INFO, "HandleSessionAuthTokenReqEvent::Auth token request event received in wrong state (%d)", m_dld_state);
    }
    else if (HTTPCLIENT_API_Initialise() != OK)
    {
        Log(E_LEVEL_INFO, "HandleSessionAuthTokenReqEvent:: Http Client Initialise failed...!!");
    }
    else if (MSP_STATUS_OK != CreateAuthTokenUrl(auth_token_url))
    {
        Log(E_LEVEL_INFO, "HandleSessionAuthTokenReqEvent:: Auth token URL creation failed...!!");
    }
    else if ((m_license_request_data == NULL) && (NULL == (m_license_request_data = (uint8_t*)malloc(pEvent->payload_size + 1))))
    {
        Log(E_LEVEL_INFO, "HandleSessionAuthTokenReqEvent:: Memory allocation for m_license_request_data failed...!!");
    }
    else if (HTTPCLIENT_API_SendAsyncRequest(auth_token_url, &CAbrVodDldSession::HttpAsyncNotificationCallback,
                                       (void*)&CAbrVodDldSession::HttpWriteCallback, (void*)&CAbrVodDldSession::HttpHeaderCallback,
                                       HTTP_REQUEST_METHOD_GET , (ULONG)this, NULL, 0, &m_http_session_handle) != OK)
    {
        Log(E_LEVEL_INFO, "HandleSessionAuthTokenReqEvent:: Http request failed...!!");

        free(m_license_request_data);
        m_license_request_data = NULL;
        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_FAILED;
    }
    else
    {
        stat = MSP_STATUS_OK;
        // update download state to auth token request in progress.
        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG;

        // cache license challenge request data
        if (m_license_request_size == 0U)
        {
            memcpy((void*)m_license_request_data, (const void*)pEvent->payload, pEvent->payload_size);
            m_license_request_data[pEvent->payload_size] = '\0';
            m_license_request_size = pEvent->payload_size;
        }
    }

    // update m_avcu_cdm_decryptor_handle
    if (m_avcu_cdm_decryptor_handle == AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL)
    {
        m_avcu_cdm_decryptor_handle = pEvent->src_handle;
    }

    if (stat != MSP_STATUS_OK)
    {
        uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};
        m_http_error_code = HTTP_STATUS_INVALID; // internal error.

        memcpy((void*)&error_string[0], "error:", strlen("error:"));

        // for internal error, error_code will be invalid (FFFF)
        sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

        (void)AVCU_CDM_API_MediaKeyUpdate(m_avcu_cdm_decryptor_handle, this,
                               &CAbrVodDldSession::AvcuDownloadCdmEventCallback, (const uint8_t*)error_string, (MAX_ERROR_STRING_LEN + 1));

        Log(E_LEVEL_SEVERE, " HandleSessionAuthTokenReqEvent failed, notifying licence error (%s) to CDM", error_string);
    }

    return (stat);
}

// Parse DRM properties jason payload to get auth token and asset_id.
MSP_STATUS CAbrVodDldSession::ParseDrmProperties(char **auth_token, char **asset_id)
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_JSON_Item json_drm_object;
    const char *string_asset_id = NULL;
    const char *string_auth_token = NULL;
    char blob_string[VWS_TEMP_STRING_LENGTH_2048B] = {0};

    if (m_drm_blob == NULL)
    {
        Log (E_LEVEL_INFO, "ParseDrmProperties::m_drm_blob is null..!!");
    }
    else if (NULL == (json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (const char *)m_drm_blob)))
    {
        Log (E_LEVEL_INFO, "ParseDrmProperties::VWSS_UTIL_InitSystemUtilJson failed...!!");
    }
    else if (NULL == (json_drm_object = SYSTEMUTIL_JSON_Object_GetItem(json_root, "drmProperties")))
    {
        Log (E_LEVEL_INFO, "ParseDrmProperties::SYSTEMUTIL_JSON_Object_GetItem failed...!!");
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(json_drm_object, "blob", &blob_string[0], VWS_TEMP_STRING_LENGTH_2048B))
    {
        Log (E_LEVEL_INFO, "ParseDrmProperties::getting value for blob failed...!!");
    }
    else
    {
        string_asset_id = strstr((const char*)blob_string, "AssetId=");
        string_auth_token = strstr((const char*)blob_string, "&AuthToken=");
        // check if asset_id and auth token are present in the drm blob
        if ((string_asset_id == NULL) || (string_auth_token == NULL))
        {
            Log (E_LEVEL_INFO, "ParseDrmProperties::getting string_asset_id or  string_auth_token failed...!!");
        }
        else
        {
            string_asset_id+= strlen("AssetId=");
            if (NULL != (*asset_id = (char*)malloc((string_auth_token - string_asset_id) + 1)))
            {
                memset(*asset_id, 0, (string_auth_token - string_asset_id) + 1);
                memcpy((void*)*asset_id, (const void*)string_asset_id, (string_auth_token - string_asset_id));
                string_auth_token+= strlen("&AuthToken=");
                if (NULL != (*auth_token = (char*)malloc(strlen(string_auth_token) + 1)))
                {
                    stat = MSP_STATUS_OK;
                    memset(*auth_token, 0, strlen(string_auth_token) + 1);
                    memcpy(*auth_token, string_auth_token, strlen(string_auth_token));
                    Log (E_LEVEL_INFO, "ParseDrmProperties::asset_id (%s) auth_token (%s)", *asset_id, *auth_token);
                }
            }
        }
    }
    return (stat);
}

// Perform license request.
MSP_STATUS CAbrVodDldSession::HandleSessionLicReqEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    uint8_t num_of_params = 0;
    uint8_t loop_count  = 0;
    char *auth_token = NULL;
    char *asset_id = NULL;
    const uint32_t CONTENT_TYPE_DVOD = 3;
    MSP_STATUS stat = MSP_STATUS_ERR;
    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    MDRM_API_REQUEST_PARAMETERS  request_params;
    MDRM_API_REQ_RESP_PARAM_TYPE lic_req_params[] = {
                   MDRM_API_PARAM_TYPE_S_CONTENT_ID, MDRM_API_PARAM_TYPE_I_CONTENT_TYPE,
                   MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN, MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE };

    num_of_params = sizeof(lic_req_params)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);

    if (m_dld_state != E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_RESP_RECVD)
    {
        Log (E_LEVEL_SEVERE, "HandleSessionLicReqEvent::License request event received in wrong state (%d)", m_dld_state);
    }
    else if (m_drm_blob == NULL)
    {
        Log (E_LEVEL_SEVERE, "HandleSessionLicReqEvent::drm blob is not valid ");
    }
    else if (NULL == (request_params.request.license_params =
                                (MDRM_API_LICENSE_PARAMS*)malloc(sizeof(MDRM_API_LICENSE_PARAMS))))
    {
        Log (E_LEVEL_SEVERE, "HandleSessionLicReqEvent::memory allocation for license params failed ");
    }
    else if (NULL == (request_params.request.license_params->params  =
                                 (MDRM_API_REQ_RESP_PARAM*)malloc(sizeof(MDRM_API_REQ_RESP_PARAM) * num_of_params)))
    {
        Log (E_LEVEL_SEVERE, "HandleSessionLicReqEvent::memory allocation for license req/resp params failed ");
    }
    else if (MSP_STATUS_OK != ParseDrmProperties(&auth_token, &asset_id))
    {
        Log (E_LEVEL_SEVERE, "HandleSessionLicReqEvent::ParseDrmProperties parsing failed ");
    }
    else
    {
        request_params.request_type = MDRM_API_REQUEST_TYPE_LICENSE_REQUEST;
        request_params.request.license_params->number_of_params = num_of_params;

        stat = MSP_STATUS_OK;
        for (; ((loop_count < num_of_params) && (stat == MSP_STATUS_OK)); loop_count++)
        {
            request_params.request.license_params->params[loop_count].param_type = lic_req_params[loop_count];

            switch (lic_req_params[loop_count]) {

                case MDRM_API_PARAM_TYPE_S_CONTENT_ID:
                    request_params.request.license_params->params[loop_count].param.content_id = asset_id;
                break;

                case MDRM_API_PARAM_TYPE_I_CONTENT_TYPE:
                    request_params.request.license_params->params[loop_count].param.License_content_type = CONTENT_TYPE_DVOD;
                break;

                case MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN:
                    request_params.request.license_params->params[loop_count].param.authorizationToken= auth_token;
                break;

                case MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE:
                    request_params.request.license_params->params[loop_count].param.licenseChallenge= (char *)m_license_request_data;
                break;

                default:
                    stat = MSP_STATUS_ERR;
                break;
            }
        }

        if (stat == MSP_STATUS_OK)
        {
            if (MDRM_API_STATUS_OK != (mdrm_status = MDRM_API_PerformRequest(&request_params, (MDRM_API_USER_TAG)this,
                         &CAbrVodDldSession::AvcuDownloadMdrmRespCallback, &m_mdrm_req_handle)))
            {
                stat = MSP_STATUS_ERR;
                m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_FAILED;
                Log(E_LEVEL_SEVERE, " HandleSessionLicReqEvent()::MDRM_API_PerformRequest failed...!!");
            }
            else
            {
                // update state to license request in progress
                Log (E_LEVEL_INFO, "HandleSessionLicReqEvent::License request sent sucessfully...!!");
                m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_IN_PROG;
            }
        }
    }

    if ( NULL != request_params.request.license_params->params)
    {
        free(request_params.request.license_params->params);
    }

    if(NULL != request_params.request.license_params)
    {
        free(request_params.request.license_params);
    }

    if (auth_token != NULL)
    {
        free(auth_token);
    }

    if (asset_id != NULL)
    {
        free(asset_id);
    }

    if (stat != MSP_STATUS_OK)
    {
        uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};
        m_http_error_code = HTTP_STATUS_INVALID; // internal error.

        memcpy((void*)&error_string[0], "error:", strlen("error:"));

        // for internal error, error_code will be invalid (FFFF)
        sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

        (void)AVCU_CDM_API_MediaKeyUpdate(m_avcu_cdm_decryptor_handle, this,
                               &CAbrVodDldSession::AvcuDownloadCdmEventCallback, (const uint8_t*)error_string, (MAX_ERROR_STRING_LEN + 1));

        Log(E_LEVEL_SEVERE, " HandleSessionLicReqEvent failed, notifying licence error (%s) to CDM", error_string);
    }

    return (stat);
}

void CAbrVodDldSession::StoreLicenseExpiryTime(const unsigned char* expiry_time_in_iso8601_format)
{
    MSP_STATUS prop_stat = MSP_STATUS_OK;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar;
    SYSTEMTIME_TIMEDATE time;
    XULONG time_in_seconds = 0;

    sscanf((const char*)expiry_time_in_iso8601_format, "%d-%d-%dT%d:%d:%dZ",
               &clock_calendar.year, &clock_calendar.month, &clock_calendar.day, &clock_calendar.hour, &clock_calendar.minute, &clock_calendar.second);

    if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_ConvertClockCalendarToTimeDate(&clock_calendar, &time))
    {

        Log(E_LEVEL_INFO, " StoreLicenseExpiryTime()::epoch time in seconds %u", time);

        time_in_seconds = (XULONG)time;
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                     E_XCATALOG_PROP_EXPIRATION_TIME,
                                                     (void*)&time_in_seconds);
    }
    else
    {
        Log(E_LEVEL_SEVERE, " StoreLicenseExpiryTime()::SYSTEMTIME_ConvertClockCalendarToTimeDate failed...!!");
    }
}

// Handle license response.
MSP_STATUS CAbrVodDldSession::HandleSessionLicRespEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    MDRM_LICENSE_RESPONSE *license_response = (MDRM_LICENSE_RESPONSE*)pEvent->payload;
    uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};
    bool is_do_retry = false;

    do {

        if (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_IN_PROG)
        {
            // If download was paused/cancelled during license request, then stop the download.
            if (ProvLicReqDoneCheckAndStopDownload(pResult, &stat))
            {
                break;
            }

            if (pEvent->data == MDRM_API_STATUS_OK)
            {
                // Store license expiry to catalog
                StoreLicenseExpiryTime((const unsigned char*) license_response->license_expiry_payload);
            }
            else
            {
                // check if we need to do retry for prov/license error.
                HandleProvLicError((MDRM_API_STATUS)pEvent->data, &is_do_retry);
            }

            // change the download status to license response received.
            m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_LIC_RESP_RECVD;

            if (!is_do_retry)
            {
                if (license_response == NULL)
                {
                    memcpy((void*)&error_string[0], "error:", strlen("error:"));

                    // for internal error, error_code will be invalid (FFFF)
                    sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);
                }

                // reset retry counter before setting the license response with CDM.
                m_retry_count = 0U;

                if (AVCU_CDM_API_STATUS_OK ==  AVCU_CDM_API_MediaKeyUpdate(
                               m_avcu_cdm_decryptor_handle, this, &CAbrVodDldSession::AvcuDownloadCdmEventCallback,
                               (license_response) ? (const uint8_t*)license_response->payload : (const uint8_t*)error_string,
                               (license_response) ? license_response->payload_size : (MAX_ERROR_STRING_LEN + 1)))
                {
                    stat = MSP_STATUS_OK;
                }
                else
                {
                    Log(E_LEVEL_SEVERE, " HandleSessionLicRespEvent()::AVCU_CDM_API_MediaKeyUpdate failed...!!");
                }
            }
            else
            {
                // do retry
                stat = SetProvLicRetryAlarm();

                if (stat != MSP_STATUS_OK)
                {
                    m_http_error_code = HTTP_STATUS_INVALID;

                    memcpy((void*)&error_string[0], "error:", strlen("error:"));

                    // for internal error, error_code will be invalid (FFFF)
                    sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);
 
                    (void)AVCU_CDM_API_MediaKeyUpdate(m_avcu_cdm_decryptor_handle, this,
                                   &CAbrVodDldSession::AvcuDownloadCdmEventCallback, error_string, (MAX_ERROR_STRING_LEN + 1));

                    Log(E_LEVEL_SEVERE, " License retry failed, notifying licence error (%s) to CDM", error_string);
                }
            }

            if (m_mdrm_req_handle != MDRM_API_INVALID_REQUEST_HANDLE)
            {
                if (MDRM_API_STATUS_OK != MDRM_API_DestroyRequest(m_mdrm_req_handle))
                {
                    Log (E_LEVEL_SEVERE,"MDRM_API_DestroyRequest failed...!!");
                }
                m_mdrm_req_handle = MDRM_API_INVALID_REQUEST_HANDLE;
            }
        }
        else
        {
            Log(E_LEVEL_SEVERE, " HandleSessionLicRespEvent()::License response received in wrong state (%d)", m_dld_state);
        }
    }while(false);

    if (license_response != NULL)
    {
        if (license_response->payload != NULL)
        {
            free(license_response->payload);
            license_response->payload = NULL;
        }

        if (license_response->license_expiry_payload != NULL)
        {
            free(license_response->license_expiry_payload);
            license_response->license_expiry_payload = NULL;
        }
    }

    return (stat);
}

// Perform provisioning request.
MSP_STATUS CAbrVodDldSession::HandleSessionProvReqEvent(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{

    MSP_STATUS stat = MSP_STATUS_ERR;
    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    MDRM_API_REQUEST_PARAMETERS request_params;
    MDRM_API_REQ_RESP_PARAM_TYPE provisioningRequest[] = {MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA};
    uint8_t num_of_params = 0;
    uint8_t loop_count = 0;

    // handle provisioning request only if download state is started.
    if (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_STARTED)
    {
        num_of_params = sizeof(provisioningRequest)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);

        if (NULL == (request_params.request.provisionin_params =
                (MDRM_API_PROVISIONING_PARAMS*)malloc(sizeof(MDRM_API_PROVISIONING_PARAMS))))
        {
            Log (E_LEVEL_SEVERE, "HandleSessionProvReqEvent::Memory allocation for provisioning_params failed...!!");
        }
        else if (NULL == (request_params.request.provisionin_params->params  =
                (MDRM_API_REQ_RESP_PARAM*)malloc(sizeof(MDRM_API_REQ_RESP_PARAM) * num_of_params)))
        {
            Log (E_LEVEL_SEVERE, "HandleSessionProvReqEvent::Memory allocation for provisionin request response parameters failed...!!");
        }
        else if ((m_prov_request_data == NULL) && (NULL == (m_prov_request_data = (uint8_t*)malloc(pEvent->payload_size + 1))))
        {
            Log(E_LEVEL_INFO, "HandleSessionProvReqEvent:: Memory allocation for m_prov_request_data failed...!!");
        }
        else
        {
            stat = MSP_STATUS_OK;
            request_params.request_type = MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST;
            request_params.request.provisionin_params->number_of_params = num_of_params;

            for (; ((loop_count < num_of_params) && (stat == MSP_STATUS_OK)); loop_count++)
            {
                request_params.request.provisionin_params->params[loop_count].param_type = provisioningRequest[loop_count];

                switch (provisioningRequest[loop_count])
                {
                    case MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA:
                        request_params.request.provisionin_params->params[loop_count].param.provisioningRequestData= (char *)pEvent->payload;
                    break;

                    default:
                        stat = MSP_STATUS_ERR;
                    break;
                }
            }

            if (stat == MSP_STATUS_OK)
            {
                Log (E_LEVEL_INFO, "HandleSessionProvReqEvent::Perform Provisioning request");

                // cache cdm decryptor handle. This needs to be passed back to CDM in update provisioning response.
                if (m_avcu_cdm_decryptor_handle == AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL)
                {
                    m_avcu_cdm_decryptor_handle = pEvent->src_handle;
                }

                // Perform provisioning request and wait for the response.
                mdrm_status = MDRM_API_PerformRequest(&request_params, (MDRM_API_USER_TAG)this,
                                                           &CAbrVodDldSession::AvcuDownloadMdrmRespCallback, &m_mdrm_req_handle);

                if (mdrm_status == MDRM_API_STATUS_OK)
                {
                    Log (E_LEVEL_INFO, "HandleSessionProvReqEvent::Peroform Provisioning request success....");

                    m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_PROV_REQ_IN_PROG;

                    if (m_prov_request_size == 0U)
                    {
                        memcpy((void*)m_prov_request_data, pEvent->payload, pEvent->payload_size);
                        m_prov_request_data[pEvent->payload_size] = '\0';
                        m_prov_request_size = pEvent->payload_size;
                    }
                }
                else
                {
                    stat  = MSP_STATUS_ERR;
                    Log (E_LEVEL_INFO, "HandleSessionProvReqEvent::Provisioning request failed mdrm_status (%d)", mdrm_status);
                }
           }
        }
    }
    else
    {
        Log (E_LEVEL_INFO, "HandleSessionProvReqEvent::Provisioning response received in wrong state (%d)", m_dld_state);
    }

    if ( NULL != request_params.request.provisionin_params->params)
    {
        free(request_params.request.provisionin_params->params);
    }

    if (NULL != request_params.request.provisionin_params)
    {
        free(request_params.request.provisionin_params);
    }

    if (stat != MSP_STATUS_OK)
    {
        uint8_t error_string[MAX_ERROR_STRING_LEN + 1] = {0};
        m_http_error_code = HTTP_STATUS_INVALID; // internal error.

        memcpy((void*)&error_string[0], "error:", strlen("error:"));

        // for internal error, error_code will be invalid (FFFF)
        sprintf((char*)&error_string[strlen("error:")], "%d", m_http_error_code);

        (void)AVCU_CDM_API_ProvisionResponseUpdate(m_avcu_cdm_decryptor_handle, this,
                               &CAbrVodDldSession::AvcuDownloadCdmEventCallback, (const uint8_t*)error_string, (MAX_ERROR_STRING_LEN + 1));

        Log(E_LEVEL_SEVERE, " Provisioning retry failed, notifying provisioning error to CDM");
    }

    return stat;
}

void CAbrVodDldSession::HandleProvLicError(MDRM_API_STATUS prov_lic_status, bool *is_do_retry)
{

    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();

    m_http_error_code = HTTP_STATUS_INVALID;

    *is_do_retry = false;

    switch (prov_lic_status) {

        case MDRM_API_STATUS_BAD_REQUEST:
            m_http_error_code = HTTP_STATUS_BAD_REQUEST;
        break;

        case MDRM_API_STATUS_UNAUTHORIZED:
            m_http_error_code = HTTP_STATUS_UNAUTHORIZED;
        break;

        case MDRM_API_STATUS_FORBIDDEN:
            m_http_error_code = HTTP_STATUS_FORBIDDEN;
        break;

        case MDRM_API_STATUS_NOT_FOUND:
            m_http_error_code = HTTP_STATUS_NOT_FOUND;
        break;

        case MDRM_API_STATUS_METHOD_NOT_ALLOWED:
            m_http_error_code = HTTP_STATUS_METHOD_NOT_ALLOWED;
        break;

        case MDRM_API_STATUS_NOT_ACCEPTABLE:
            m_http_error_code = HTTP_STATUS_NOT_ACCEPTABLE;
        break;

        case MDRM_API_STATUS_UNSUPPORTED_MEDIA_TYPE:
            m_http_error_code = HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE;
        break;

        case MDRM_API_STATUS_SERVER_BUSY:

            *is_do_retry = m_retry_count >= m_max_retry_count ? false: true;

             m_http_error_code = HTTP_STATUS_SERVER_BUSY;

        break;

        case MDRM_API_STATUS_REQUEST_TIMEOUT:

            *is_do_retry = m_retry_count >= m_max_retry_count ? false: true;

             m_http_error_code = HTTP_STATUS_TIMEOUT;

        break;

        case MDRM_API_STATUS_INTERNAL_SERVER_ERROR:

            *is_do_retry = m_retry_count >= m_max_retry_count ? false: true;

             m_http_error_code = HTTP_STATUS_INTERNAL_SERVER_ERROR;

        break;

        default:
            pEvtMgr->Log(E_LEVEL_SEVERE, " HandleProvLicError()::Unhandled MDRM error %d\n", prov_lic_status);
        break;
    }
}

// AVCU multi drm provisioning response callback
MDRM_API_STATUS CAbrVodDldSession::AvcuDownloadMdrmRespCallback(MDRM_API_RESPONSE *response)
{
    MDRM_API_STATUS status = MDRM_API_STATUS_OK;
    MSP_STATUS msp_status = MSP_STATUS_OK;
    MEDIA_SESSION_EVENT mspEvent = {0};
    MDRM_LICENSE_RESPONSE *mdrm_license_payload = NULL;
    unsigned char *license_payload = NULL;
    unsigned char *license_expiry_payload = NULL;
    unsigned char *payload = NULL;
    const char* error_string = "error:";
    uint32_t error_string_size = strlen(error_string);
    uint32_t payloadSize = 0;
    uint32_t license_payload_size = 0;
    uint32_t license_expiry_payload_size = 0;
    uint32_t indx = 0;

    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();;

    if  (response->status == MDRM_API_STATUS_OK)
    {
        switch (response->request_type) {

            case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:

                for (; indx < response->response.license_response->number_of_params; indx++)
                {
                    if (response->response.license_response->params[indx].param_type == MDRM_API_PARAM_TYPE_S_LICENSE_DATA)
                    {
                        license_payload_size =
                                     strlen(response->response.license_response->params[indx].param.licenseData);
                        license_payload = (unsigned char*)response->response.license_response->params[indx].param.licenseData;
                    }
                    else if (response->response.license_response->params[indx].param_type == MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY)
                    {
                        license_expiry_payload_size =
                                      strlen(response->response.license_response->params[indx].param.licenseExpiry);
                        license_expiry_payload = (unsigned char*)response->response.license_response->params[indx].param.licenseExpiry;
                    }
                    else
                    {
                        // unhandled property
                    }
                }

                // handle license response
                if ((license_payload_size == 0) || (license_expiry_payload_size == 0))
                {
                    // Invalid MDRM response
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::license response is invalid license_payload_size (%d) license_expiry_payload_size (%d)", license_payload_size, license_expiry_payload_size);
                    break;
                }
                else if (NULL == (mdrm_license_payload = (MDRM_LICENSE_RESPONSE*)calloc(1, sizeof(MDRM_LICENSE_RESPONSE))))
                {
                    // Memory allocation for MDRM_LICENSE_RESPONSE failed
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for MDRM_LICENSE_RESPONSE failed..!!");
                    break;
                }
                else if (NULL == (mdrm_license_payload->payload = (unsigned char*)(malloc(license_payload_size + 1))))
                {
                    // Memory allocation for license payload failed
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for license_payload_size failed..!!");
                    msp_status = MSP_STATUS_ERR;
                    break;
                }
                else if (NULL == (mdrm_license_payload->license_expiry_payload = (unsigned char*)(malloc(license_expiry_payload_size + 1))))
                {
                    // Memory allocation for license expiry payload failed
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for license_expiry_payload_size failed..!!");
                    msp_status = MSP_STATUS_ERR;
                    break;
                }
                else
                {
                    memcpy((void*)mdrm_license_payload->payload, (const void*)license_payload, license_payload_size);
                    mdrm_license_payload->payload_size = (license_payload_size + 1);
                    mdrm_license_payload->payload[license_payload_size] = '\0';

                    memcpy((void*)mdrm_license_payload->license_expiry_payload, (const void*)license_expiry_payload, license_expiry_payload_size);
                    mdrm_license_payload->license_expiry_payload_size = (license_expiry_payload_size + 1);
                    mdrm_license_payload->license_expiry_payload[license_expiry_payload_size] = '\0';

                    mspEvent.payload = (void*)mdrm_license_payload;
                    mspEvent.payload_size = sizeof(MDRM_LICENSE_RESPONSE);
                }
            break;

            case MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST:

                // handle provisioning response
                payloadSize = strlen(response->response.provisionin_params->params->param.provisionResponseData);

                // allocate memory to copy the provisioning response
                if (NULL != (payload = (unsigned char*)(malloc(payloadSize + 1))))
                {
                    memcpy((void*)payload, (const void*)response->response.provisionin_params->params->param.provisionResponseData, payloadSize);
                    payload[payloadSize] = '\0';

                    mspEvent.payload = (void*)payload;
                    mspEvent.payload_size = (payloadSize + 1);
                }
                else
                {
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for provsioning payload failed..!!");
                }
            break;

            default:
            break;
        }
    }
    else
    {
        if (response->request_type == MDRM_API_REQUEST_TYPE_LICENSE_REQUEST)
        {
            if (response->response.license_response == NULL)
            {
                pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback():: license response is NULL");
            }
            else if (response->response.license_response->params[0].param.error_text != NULL)
            {
                if ((NULL == (mdrm_license_payload = (MDRM_LICENSE_RESPONSE*)calloc(1, sizeof(MDRM_LICENSE_RESPONSE)))))
                {
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for MDRM_LICENSE_RESPONSE payload failed..!!");
                }
                else if (0U == (mdrm_license_payload->payload_size = (strlen(response->response.license_response->params[0].param.error_text) + error_string_size)))
                {
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::error text string size is zero..!!");
                    msp_status = MSP_STATUS_ERR;
                }
                else if (NULL != (mdrm_license_payload->payload = (unsigned char*)(malloc(mdrm_license_payload->payload_size + 1))))
                {
                    // copy error_string
                    memcpy((void*)mdrm_license_payload->payload, error_string, error_string_size);                

                    // copy error_text
                    memcpy((void*)&mdrm_license_payload->payload[error_string_size], (const void*)response->response.license_response->params[0].param.error_text,
                                  (mdrm_license_payload->payload_size - error_string_size));

                    mdrm_license_payload->payload[mdrm_license_payload->payload_size] = '\0';
                    mdrm_license_payload->payload_size+=1;  // add null terminator to payload size.

                    mspEvent.payload = (void*)mdrm_license_payload;
                    mspEvent.payload_size = sizeof(MDRM_LICENSE_RESPONSE);
                }
                else
                {
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for license error text payload failed..!!");
                    msp_status = MSP_STATUS_ERR;
                }
            }
        }
        else if (response->request_type == MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST)
        {
            if (response->response.provisionin_params == NULL)
            {
                pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Provisioning response is NULL");
            }
            else if (response->response.provisionin_params->params[0].param.error_text != NULL)
            {
                payloadSize = (strlen(response->response.provisionin_params->params[0].param.error_text) + error_string_size);

                if (NULL != (payload = (unsigned char*)(malloc(payloadSize + 1))))
                {
                    // copy error string
                    memcpy((void*)payload, error_string, error_string_size);
                    // copy error text
                    memcpy((void*)&payload[error_string_size], (const void*)response->response.provisionin_params->params[0].param.error_text,  (payloadSize- error_string_size));

                    payload[payloadSize] = '\0';

                    mspEvent.payload = (void*)payload;
                    mspEvent.payload_size = (payloadSize + 1);
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::payload[%s]", payload);
                }
                else
                {
                    pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadMdrmRespCallback()::Memory allocation for provsionig error text payload failed..!!");
                }
            }
        }
    }

    if ((msp_status == MSP_STATUS_ERR) &&
         (mdrm_license_payload != NULL))
    {
        if (mdrm_license_payload->payload != NULL)
        {
            free(mdrm_license_payload->payload);
            mdrm_license_payload->payload = NULL;
        }

        if (mdrm_license_payload->license_expiry_payload != NULL)
        {
            free(mdrm_license_payload->license_expiry_payload);
            mdrm_license_payload->license_expiry_payload = NULL;
        }

        free(mdrm_license_payload);
        mdrm_license_payload = NULL;
    }

    mspEvent.src_handle = response->request_handle;
    mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
    mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)response->user_tag;
    mspEvent.event = (ULONG)CAbrVodDldSession::MapAvcuMdrmReqToAbrVodDldEventType(response->request_type);
    mspEvent.data =  response->status;

    // post an event to MSP task.
    (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent, FALSE);

    return (status);
}

// AVCU cdm event callback
void CAbrVodDldSession::AvcuDownloadCdmEventCallback(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                const void *userData, AVCU_CDM_API_EventType eventType, const uint8_t *requestData, uint32_t requestDataLen)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    unsigned char *payload = NULL;
    uint32_t payloadSize = 0;

    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();;

    // For provisiong fetch and license fetch errors, will rely on http error code cached in msp session.
    // For remaining error event, will process the error codes in MSP task context.
    if ((NULL != requestData) && (eventType != AVCU_CDM_API_EventType_ProvisioningFetchError))
    {
        if (NULL == (payload = (unsigned char*)malloc(requestDataLen + 1)))
        {
            // memory allocation failed.
            pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadCdmEventCallback()::Memory allocation for requestDataLen failed...!!");
            return;
        }
        else
        {
            memcpy((void*)payload, (const void*)requestData, requestDataLen);
            payload[requestDataLen] = '\0';
            mspEvent.src_handle = cdmDecrypterHandle;
            // update payloadSize
            payloadSize = (requestDataLen + 1);
        }
    }

    pEvtMgr->Log(E_LEVEL_INFO, " AvcuDownloadCdmEventCallback()::eventType (%d)", eventType);

    switch (eventType) {

        case AVCU_CDM_API_EventType_KeyMessage:
        case AVCU_CDM_API_EventType_ProvisionMessage:
        // Provisioning/License request event 
        break;

        case AVCU_CDM_API_EventType_KeyReady:
            // handle license ready event from CDM.
            mspEvent.src_handle = const_cast<CAbrVodDldSession*>(reinterpret_cast<const CAbrVodDldSession*>(userData))->GetAvcuContextHandle();
        break;

        case AVCU_CDM_API_EventType_ProvisioningFetchError:
        case AVCU_CDM_API_EventType_KeyError:
        case AVCU_CDM_API_EventType_ProvisioningUpdateError:
        case AVCU_CDM_API_EventType_LicenseFetchError:
            // handle provisioning/license error event from CDM.
            mspEvent.src_handle = const_cast<CAbrVodDldSession*>(reinterpret_cast<const CAbrVodDldSession*>(userData))->GetAvcuContextHandle();
        break;

        default:
            pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadCdmEventCallback()::invalid eventType (%d)", eventType);
        break;
    }

    mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
    mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)userData;
    mspEvent.event = (ULONG)CAbrVodDldSession::MapAvcuCdmToAbrVodDldEventType(eventType, mspEvent.sess_handle);
    mspEvent.data =  0;
    mspEvent.payload = (void*)payload;
    mspEvent.payload_size= payloadSize;

    // post an event to MSP task.
    (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent, FALSE);
}

ABR_VOD_DOWNLOAD_EVENT_TYPE CAbrVodDldSession::MapAvcuCdmToAbrVodDldEventType(AVCU_CDM_API_EventType event_type, MEDIA_SESSION_HANDLE session_handle)
{
    ABR_VOD_DOWNLOAD_EVENT_TYPE event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_UNDEFINED;
    ABR_VOD_DOWNLOAD_STATE dld_state;

    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();;

    switch (event_type) {

        case AVCU_CDM_API_EventType_ProvisionMessage:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_REQ;
        break;

        case AVCU_CDM_API_EventType_KeyMessage:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_REQ;
        break;

        case AVCU_CDM_API_EventType_KeyReady:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_READY;
        break;

        case AVCU_CDM_API_EventType_KeyError:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_ERROR;
        break;

        case AVCU_CDM_API_EventType_ProvisioningFetchError:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_FETCH_ERROR;
        break;

        case AVCU_CDM_API_EventType_ProvisioningUpdateError:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_UPDATE_ERROR;
        break;

        case AVCU_CDM_API_EventType_LicenseFetchError:
            dld_state = const_cast<CAbrVodDldSession*>(reinterpret_cast<const CAbrVodDldSession*>(session_handle))->GetDownloadState();

            if ((dld_state == E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG) ||
                (dld_state == E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_RESP_RECVD) ||
                (dld_state == E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_FAILED))
            {
                event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_FETCH_ERROR;
            }
            else
            {
                event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_FETCH_ERROR;
            }
        break;

        default:
            pEvtMgr->Log(E_LEVEL_SEVERE, " MapAvcuCdmToAbrVodDldEventType()::Invalid event_type (%d)", event_type);
        break;
    }

    return (event);
}

ABR_VOD_DOWNLOAD_EVENT_TYPE CAbrVodDldSession::MapAvcuMdrmReqToAbrVodDldEventType(MDRM_API_REQUEST_TYPE request_type)
{
    ABR_VOD_DOWNLOAD_EVENT_TYPE event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_UNDEFINED;

    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();;

    switch (request_type) {

        case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_RESP;
        break;

        case MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_RESP;
        break;

        default:
            pEvtMgr->Log(E_LEVEL_SEVERE, " MapAvcuMdrmReqToAbrVodDldEventType()::Invalid request_type (%d)", request_type);
        break;
    }

    return (event);
}

#endif

MSP_STATUS CAbrVodDldSession::HandleInternalEvents(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    Log(E_LEVEL_INFO, "HandleInternalEvents() :: pEvent->event (%d)", pEvent->event);

    switch (pEvent->event)
    {
        case E_MSP_EVENT_TIMER_MSG:
#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
            stat = HandleProvLicRetryEvent (pEvent);
#endif
        break;

        default:
            Log (E_LEVEL_SEVERE, "HandleInternalEvents::received invalid internal event %d", pEvent->event);
        break;
    }

    return (stat);
}

MSP_STATUS CAbrVodDldSession::HandleDownloadEvents(MEDIA_SESSION_EVENT *pEvent,
	                                      MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;
#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    uint32_t cdm_status_code = 0;
    uint32_t lic_error_code = 0;
    char *error_payload = NULL;
#endif

    Log(E_LEVEL_INFO, "HandleDownloadEvents() :: pEvent->event (%d)", pEvent->event);

    switch (pEvent->event)
    {
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_ASSET_INFO:
            stat = HandleSessionAssetInfoEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_STARTED:
            stat = HandleSessionStartedEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_COMPLETED:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ERROR:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ALLOC_FAILED:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_STATISTICS:
            stat = HandleSessionStatisticsEvent (pEvent, pResult);
        break;

#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_REQ:
            stat = HandleSessionProvReqEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_RESP:
            stat = HandleSessionProvRespEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_REQ:
            stat = HandleSessionAuthTokenReqEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_REQ:
            stat = HandleSessionLicReqEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_RESP:
            stat = HandleSessionLicRespEvent (pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_HTTP_WR_CB:
            stat = HandleSessionHttpWriteCB(pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_HTTP_ASYNC_NOTIF_CB:
            stat = HandleSessionHttpAsyncNotifCB(pEvent, pResult);
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_READY:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_ERROR:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_ERROR:
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, pEvent->data));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_ERROR:
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_UPDATE_ERROR:
            error_payload = (char*)pEvent->payload;
            cdm_status_code = (uint32_t)atoi((const char*)&error_payload[strlen("error:")]);
            Log (E_LEVEL_INFO, "HandleDownloadEvents::download event (%d) cdm_status_code (%d)", pEvent->event, cdm_status_code);
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, cdm_status_code));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_FETCH_ERROR:
        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_FETCH_ERROR:
              stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, m_http_error_code));
        break;

        case E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_FETCH_ERROR:
            error_payload = (char*)pEvent->payload;
            lic_error_code = (uint32_t)atoi((const char*)&error_payload[strlen("error:")]);
            Log (E_LEVEL_INFO, "HandleDownloadEvents::download event (%d) lic_error_code (%d)", pEvent->event, lic_error_code);
            stat = HandleSessionComplete (pEvent, pResult, GetErrorReason(pEvent->event, lic_error_code));
        break;
#endif

        default:
            Log (E_LEVEL_SEVERE, "HandleDownloadEvents::received invalid internal download event %d", pEvent->event);
        break;
    }

    return stat;
}

MSP_STATUS CAbrVodDldSession::ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
                                            MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (pEvent->sess_handle != (MEDIA_SESSION_HANDLE) this) {

            Log (E_LEVEL_SEVERE, "Not meant for this session %x", pEvent->sess_handle);
            stat = MSP_STATUS_ERR;
            break;
        }

        switch (pEvent->src_type)
        {
            case E_EVENT_SRC_TYPE_INTERNAL:
                stat = HandleInternalEvents (pEvent, pResult);
            break;

            case E_EVENT_SRC_TYPE_AVCU:
                stat = HandleDownloadEvents (pEvent, pResult);
            break;

            default:
            break;
        }
    }while (FALSE);

    return stat;
}

void CAbrVodDldSession::AvcuDownloadEventNotifyHandler(void *userData, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_DOWNLOAD_EVENT_TYPE event, uint32_t status_code)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    mspEvent.src_handle = avcu_context;
    mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
    mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)userData;
    mspEvent.event = (ULONG)CAbrVodDldSession::MapAvcuToAbrVodDldEventType(event);
    mspEvent.data =  status_code;
    mspEvent.payload = NULL; /* For started and completed will be NULL. It will be extended for error related notifications */
    mspEvent.payload_size= 0;

    (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
}

void CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler(void *userData, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_ASSET_INFO *asset_info)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    if (NULL != asset_info)
    {
        mspEvent.src_handle = avcu_context;
        mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)userData;

        mspEvent.event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_ASSET_INFO;
        mspEvent.data  =  asset_info->abr.assetDurationMs;
        mspEvent.payload = NULL;
        mspEvent.payload_size= 0;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
    }
}

void CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler(void *userData, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_STATISTICS *statistics)
{
    uint32_t loop_idx = 0;
    MEDIA_SESSION_EVENT mspEvent = {0};
    AVCU_ABR_STATISTICS *abr_stat = NULL;
    CMediaSessionEventMgr *pEvtMgr = CMediaSessionEventMgr::GetInstance ();;

    if (NULL != statistics)
    {
        if (NULL == (abr_stat = (AVCU_ABR_STATISTICS*)malloc(sizeof(AVCU_ABR_STATISTICS))))
        {
            // failed to allocate memory for AVCU_ABR_STATISTICS
            pEvtMgr->Log(E_LEVEL_SEVERE, " AvcuDownloadStatisticsNotifyHandler():: failed to get memory allocated for AVCU_ABR_STATISTICS");
        }
        else
        {
             abr_stat->download_percentage = statistics->abr.downloadProgressPercentage;

             for (; loop_idx < statistics->abr.subChannelListLength; loop_idx++)
             {
                 // for video we are only selecting single bitrate channel for download.
                 if (statistics->abr.subChannelList[loop_idx].canBeSelected)
                 {
                     abr_stat->highest_video_bitrate = statistics->abr.subChannelList[loop_idx].bitrateKbps;
                     break;
                 }
             }

             mspEvent.src_handle = avcu_context;
             mspEvent.src_type = E_EVENT_SRC_TYPE_AVCU;
             mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)userData;
             mspEvent.event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_STATISTICS;
             mspEvent.data  =  0;
             mspEvent.payload = abr_stat;
             mspEvent.payload_size = sizeof(AVCU_ABR_STATISTICS);

            (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
        }
    }
}

ABR_VOD_DOWNLOAD_EVENT_TYPE CAbrVodDldSession::MapAvcuToAbrVodDldEventType(AVCU_API_DOWNLOAD_EVENT_TYPE event_type)
{
    ABR_VOD_DOWNLOAD_EVENT_TYPE event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_UNDEFINED;

    switch (event_type)
    {
        case AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_STARTED;
            break;

        case AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_COMPLETED;
            break;

        case AVCU_API_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR;
            break;

        case AVCU_API_DOWNLOAD_EVENT_TYPE_DISK_ERROR:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ERROR;
            break;

        case AVCU_API_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_FAILED:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_ERROR;
            break;

        case AVCU_API_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_FAILED:
            event = E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_ERROR;
            break;

        default:
            break;
    }

    return (event);
}

MSP_STATUS CAbrVodDldSession::CreateDownloadDirectory(XPROGRAM_ID  prog_id)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS xstat;

    Log (E_LEVEL_INFO, "Entry :: CreateDownloadDirectory ");

    if (((xstat = PVR_CreateTransferDirectory(prog_id)) != X_OK) &&
        (XSTATUS_ALREADY_EXIST != xstat))
    {
        Log (E_LEVEL_INFO, " PVR_CreateTransferDirectory failed..!! ");
        stat = MSP_STATUS_ERR;
    }
    else
    {
        Log (E_LEVEL_INFO, " PVR_CreateTransferDirectory passed..!! ");
    }

    return (stat);
}

MSP_STATUS CAbrVodDldSession::Stop (void)
{
    MSP_STATUS stat = MSP_STATUS_ASYNC;
    BOOL isStopping = TRUE;

    do {

        Log (E_LEVEL_INFO, "ABR VOD Download Session stop invoked 0x%x", this);

        if (m_dld_state < E_ABR_VOD_DOWNLOAD_STATE_STARTED) {

            Log (E_LEVEL_INFO, "Waiting for 'started' notification before enforcing stop...");
            SetProperty(E_SESSION_PROP_IS_STOPPING, &isStopping);
            break;
        }
#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
        else if ((m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_PROV_REQ_IN_PROG) ||
                    (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG) ||
                    (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_IN_PROG) ||
                    (m_dld_state == E_ABR_VOD_DOWNLOAD_STATE_PROV_LIC_RETRY))
        {
            if (MSP_STATUS_ASYNC == CancelOnGoingProvLicRequest())
            {
                Log (E_LEVEL_INFO, "Waiting for 'cancelled' callback before enforcing stop...");
                SetProperty(E_SESSION_PROP_IS_STOPPING, &isStopping);
                break;
            }
        }
#endif
        stat = StopDownload(); /* Blocks until AVCU session destroyed */

        (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
                                                                        E_MSP_NOTIFY_SESSION_STOPPED,
                                                                        m_suspendReason);

        m_dld_state = E_ABR_VOD_DOWNLOAD_STATE_STOPPED;
    } while (FALSE);

    return (stat);
}

MSP_STATUS CAbrVodDldSession::Start ()
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_STATUS prop_stat = MSP_STATUS_OK;
    BOOL isToBeStarted = FALSE;
    MEDIA_SESSION_SUSPEND_REASON reason = E_SUSPEND_REASON_UNKNOWN;
    uint8_t mpd_url[IP_DEFS_MAX_HTTP_URL_LEN] = {0};
    uint8_t *chr_ptr;
    USHORT count = 0;
    AVCU_API_PARAM_BAG avcu_pbag;
    uint8_t download_dir[MAX_FILE_PATH_SIZE] = {0};
    XDOWNLOAD_BOOKING_STATUS bookingStatus = E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD;
    XRECORD_BOOKING_STATUS recBookingStatus = E_XRECORD_BOOKING_STATUS_STARTING_RECORD;

    do {

        SetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted);

        Log (E_LEVEL_INFO, "Start Abr Vod Download Session %p", this);

        Log (E_LEVEL_SEVERE, "Start m_rcm_job_handle 0x%x", m_rcm_job_handle);

        /* change the suspend reason to unknown as are starting the session */
        reason = E_SUSPEND_REASON_UNKNOWN;

        SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        stat= (CMSPHelper::GetInstance()->GetDPProperty (m_progId, E_XCATALOG_PROP_CONTENT_SRC_URL, &mpd_url[0]));

        if (stat != MSP_STATUS_OK)
            break;

        chr_ptr = mpd_url;

        while ((' ' == *chr_ptr) && (count < IP_DEFS_MAX_HTTP_URL_LEN))
        {
            chr_ptr++;
            count++;
        }

        if (('\0' == *chr_ptr) || (count == IP_DEFS_MAX_HTTP_URL_LEN))
        {
            Log (E_LEVEL_INFO, "MPD URL is not valid...!!");
            stat = MSP_STATUS_ERR;
            break;
        }

        stat = MSP_STATUS_ERR;

        snprintf((char*)download_dir, MAX_FILE_PATH_SIZE, "%s\\%X", XTVFS_MOUNT_PATH, (unsigned int)m_progId);

        Log (E_LEVEL_INFO, "MPD URL %s - Download Directory Path %s", &chr_ptr[0], &download_dir[0]);

        /* set download status to STARTING */
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                 (void*)&bookingStatus);

        Log (E_LEVEL_INFO,"Start::E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS stat %d", prop_stat);

        /* set booking status to STARTING RECORD */
        prop_stat = (CMSPHelper::GetInstance ())->SetDPProperty (m_progId,
                                                 E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                 (void*)&recBookingStatus);

        Log (E_LEVEL_INFO,"Start::E_XCATALOG_PROP_RECORD_BOOKING_STATUS stat %d", prop_stat);

        if (MSP_STATUS_OK != CreateDownloadDirectory(m_progId))
        {
            Log (E_LEVEL_INFO, "CreateDownloadDirectory failed...!!");
        }
        else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_URI_RESOURCE,
                                      &m_avcu_session_info.url) != SYSTEMLOCATOR_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "SYSTEMLOCATOR_CreateEmpty for MPD URL failed...!!");
        }
        else if (SYSTEMLOCATOR_SetStringProperty(m_avcu_session_info.url, SYSTEMLOCATOR_PROPID_S_URI,
                                                  &chr_ptr[0]) != SYSTEMLOCATOR_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "SYSTEMLOCATOR_SetStringProperty for MPD URL failed...!!");
        }
        else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_FILE,
                                      &m_avcu_session_info.download_dir) != SYSTEMLOCATOR_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "SYSTEMLOCATOR_CreateEmpty for download directory failed...!!");
        }
        else if (SYSTEMLOCATOR_SetStringProperty(m_avcu_session_info.download_dir, SYSTEMLOCATOR_PROPID_S_FILE,
                                                  &download_dir[0]) != SYSTEMLOCATOR_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "SYSTEMLOCATOR_SetStringProperty for download directory failed...!!");
        }
        else if (AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD,
                                       NULL, 0, NULL, &m_avcu_session_info) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU create session failed...!!");
        }
#if defined(FEATURE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
        else if (AVCU_CDM_API_CreateInstance(m_avcu_session_info.sessionHandle,
                                                &m_avcu_cdm_session_handle, NULL) != AVCU_CDM_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_CDM_API_CreateInstance failed...!!");
        }
        else if (AVCU_CDM_API_SetAVCUSession(m_avcu_cdm_session_handle,
                                                 m_avcu_session_info.sessionHandle) != AVCU_CDM_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_CDM_API_SetAVCUSession failed...!!");
        }
        else if (AVCU_CDM_API_RegisterSessionCallback(m_avcu_cdm_session_handle,
                                                this, &CAbrVodDldSession::AvcuDownloadCdmEventCallback) != AVCU_CDM_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_CDM_API_RegisterSessionCallback failed...!!");
        }
#endif
        else if (SYSTEMLOCATOR_GetStringProperty(m_avcu_session_info.url, SYSTEMLOCATOR_PROPID_S_URI,
                                                 IP_DEFS_MAX_HTTP_URL_LEN, &mpd_url[0]) != SYSTEMLOCATOR_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "SYSTEMLOCATOR_GetStringProperty failed...!!");
        }
        else if (AVCU_API_InitParameterBag(&avcu_pbag) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_InitParameterBag creation failed...!!");
        }
        else if (AVCU_API_SetParameterBagUserData(&avcu_pbag, (AVCU_API_PARAM_USER_DATA) this) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_SetParameterBagUserData failed...!!");
        }
        else if (AVCU_API_SetParameterBagDownloadEventNotifyFunc(&avcu_pbag, &CAbrVodDldSession::AvcuDownloadEventNotifyHandler) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_SetParameterBagDownloadEventNotifyFunc failed...!!");
        }
        else if (AVCU_API_SetParameterBagStatisticsNotifyFunc(&avcu_pbag, &CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_SetParameterBagStatisticsNotifyFunc failed...!!");
        }
        else if (AVCU_API_SetParameterBagAssetInfoNotifyFunc(&avcu_pbag, &CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_SetParameterBagAssetInfoNotifyFunc failed...!!");
        }
        else if (AVCU_API_CreateContext((const char*)&mpd_url[0], &avcu_pbag, &m_avcu_context_handle) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_CreateContext failed...!!");
        }
        else if (AVCU_API_SetSpeed(m_avcu_context_handle, AVCU_API_SPEED_PLAY) != AVCU_API_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "AVCU_API_SetSpeed failed...!!");
        }
        else if (SYSTEMLOCATOR_Delete(m_avcu_session_info.url) != SYSTEMLOCATOR_STATUS_OK)
        {
            Log (E_LEVEL_INFO, "SYSTEMLOCATOR_Delete failed...!!");
        }
        else
        {
            m_avcu_session_info.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
            m_avcu_session_info.download_dir = SYSTEMLOCATOR_ILLEGAL_HANDLE;
            stat = MSP_STATUS_OK;

            Log (E_LEVEL_INFO, "Download session created sucessfully...!!");
        }

        if (stat != MSP_STATUS_OK)
        {
            (void)StopDownload();
            Log (E_LEVEL_INFO, "Download session created failed, free the AVCU resources...!!");
            break;
        }

        // Suppress start notification if session is already active.
        if (m_sessionState != E_SESSION_STATE_ACTIVE) {

            Log (E_LEVEL_INFO, "Notify abr vod dld session started to clients...!!");

            (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
					(MEDIA_SESSION_HANDLE) this,
					E_MSP_NOTIFY_SESSION_STARTED,
					0);
        }
    } while (FALSE);

    return stat;
}

MSP_STATUS CAbrVodDldSession::SetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch (propSession)
        {
            case E_SESSION_PROP_LIST_POSN:
                memcpy (&m_listPosn, value, sizeof (m_listPosn));
                stat = (CMSPHelper::GetInstance ())->SetDPProperty (
                              m_progId,
                              E_XCATALOG_PROP_MSP_LIST_POSITION,
                              value);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_listPosn, stat);
            break;

            case E_SESSION_PROP_LAST_ERROR:
                memcpy (&m_lastError, value, sizeof (m_lastError));
                stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,
						value);
                // notify error status to clients.
                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients ((MEDIA_SESSION_HANDLE) this,
						E_MSP_NOTIFY_SESSION_ERROR_OCCURED,
						m_lastError);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_lastError, stat);
            break;

            case E_SESSION_PROP_STATE:
                memcpy (&m_sessionState, value, sizeof (m_sessionState));
		  stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_STATE,
						value);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_sessionState, stat);
            break;

            case E_SESSION_PROP_SUSPEND_REASON:
                memcpy (&m_suspendReason, value, sizeof (m_suspendReason));
                stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,
						value);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_suspendReason, stat);
            break;

            case E_SESSION_PROP_RESUME_ORDER:
                memcpy (&m_sessionResumeOrder, value, sizeof (m_sessionResumeOrder));
                stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,
						value);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_sessionResumeOrder, stat);
            break;

            case E_SESSION_PROP_TO_BE_STARTED:
                memcpy (&m_isToBeStarted, value, sizeof (m_isToBeStarted));
                stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,
						value);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_isToBeStarted, stat);
            break;

            case E_SESSION_PROP_TO_BE_DELETED:
                memcpy (&m_isToBeDeleted, value, sizeof (m_isToBeDeleted));
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d", propSession, m_isToBeDeleted);
            break;

            case E_SESSION_PROP_CONTEXT_HANDLE:
                memcpy (&m_contextHandle, value, sizeof (m_contextHandle));
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d", propSession, m_contextHandle);
            break;

            case E_SESSION_PROP_IS_STOPPING:
                memcpy (&m_isStopping, value, sizeof (m_isStopping));
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d", propSession, m_isStopping);
            break;

            case E_SESSION_PROP_START_TIME:
                memcpy (&m_startTime, value, sizeof (m_startTime));
                stat = (CMSPHelper::GetInstance ())->SetDPProperty (
						m_progId,
						E_XCATALOG_PROP_START_TIME,
						&m_startTime.time);
                Log (E_LEVEL_INFO, "SetProperty: property %d value %d stat 0x%x", propSession, m_startTime.time, stat);
            break;

            default:
                stat = MSP_STATUS_INVALID_REQUEST;
                Log (E_LEVEL_SEVERE, "SetProperty: Unknown or Unsupported property %d", propSession);
            break;
        }
    }while(FALSE);

    return stat;
}


MSP_STATUS CAbrVodDldSession::GetProperty (SESSION_PROPERTY propSession, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch (propSession)
        {
            case E_SESSION_PROP_PROG_ID:
                memcpy (value, &m_progId, sizeof (m_progId));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %lu", propSession, m_progId);
            break;

            case E_SESSION_PROP_LAST_ERROR:
                memcpy (value, &m_lastError, sizeof (m_lastError));
            break;

            case E_SESSION_PROP_CLIENT_ID:
                  memcpy (value, &m_clientId, sizeof (m_clientId));
                  Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_clientId);
            break;

            case E_SESSION_PROP_TYPE:
                memcpy (value, &m_sessionType, sizeof (m_sessionType));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_sessionType);
            break;

            case E_SESSION_PROP_LIST_POSN:
                memcpy (value, &m_listPosn, sizeof (m_listPosn));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_listPosn);
            break;

            case E_SESSION_PROP_STATE:
               memcpy (value, &m_sessionState, sizeof (m_sessionState));
               Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_sessionState);
            break;

            case E_SESSION_PROP_RESUME_ORDER:
               memcpy (value, &m_sessionResumeOrder, sizeof (m_sessionResumeOrder));
               Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_sessionResumeOrder);
            break;

            case E_SESSION_PROP_TO_BE_STARTED:
                memcpy (value, &m_isToBeStarted, sizeof (m_isToBeStarted));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_isToBeStarted);
            break;

            case E_SESSION_PROP_TO_BE_DELETED:
                memcpy (value, &m_isToBeDeleted, sizeof (m_isToBeDeleted));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_isToBeDeleted);
            break;

            case E_SESSION_PROP_CONTEXT_HANDLE:
                memcpy (value, &m_contextHandle, sizeof (m_contextHandle));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_contextHandle);
            break;

            case E_SESSION_PROP_IS_STOPPING:
                memcpy (value, &m_isStopping, sizeof (m_isStopping));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_isStopping);
            break;

            case E_SESSION_PROP_SUSPEND_REASON:
                memcpy (value, &m_suspendReason, sizeof (m_suspendReason));
                Log (E_LEVEL_INFO, "GetProperty: property %d value %d", propSession, m_suspendReason);
            break;

            case E_SESSION_PROP_START_TIME:
                memcpy (value, &m_startTime, sizeof (m_startTime));
            break;

            default:
                Log (E_LEVEL_SEVERE, "GetProperty: Unknown or Unsupported property %d", propSession);
            break;
        }
    }while(FALSE);
    return stat;
}
