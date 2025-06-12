extern "C"
{
#include "diag_log.h"
}
#include "abr_wrapper_playback_controller.hpp"
#include "avcu_common.h"

/* Timeout to wait for _handleSegmentUriDetails callback from abr after calling AbrGetIFrameDetails() */
#define ABR_WRAPPER_IFRAME_SEGMENT_DETAILS_COND_TIMEOUT_IN_MS 100
#define OPERATION_COMPLETION_TIMEOUT_IN_MS 2500

AbrWrapper::PlaybackController::PlaybackController(StreamMapper       *p_stream_mapper)
    : m_abr_session(NULL)
    , m_stream_mapper(p_stream_mapper)
    , m_current_playback_state(AVCU_PLAYBACK_CONTROL_STATE_NOT_STARTED)
    , m_paused(false)
    , m_speed(AVCU_API_SPEED_PLAY)
    , m_is_trick_mode_active(false)
    , m_wait_for_ready_notification(false)
    , m_current_delivery_mode(ABR_DELIVERY_MODE_NOT_DELIVERING)
{
    DIAG_DECLARE_FUNCTION("PlaybackController");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

AbrWrapper::PlaybackController::~PlaybackController()
{
    DIAG_DECLARE_FUNCTION("~PlaybackController");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}


void AbrWrapper::PlaybackController::handle_delivery_mode_change(
        const enum ABR_DELIVERY_MODE oldDeliveryMode,
        const enum ABR_DELIVERY_MODE newDeliveryMode)
{
    DIAG_DECLARE_FUNCTION("handle_delivery_mode_change");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);

    m_current_delivery_mode = newDeliveryMode;

    if (oldDeliveryMode != newDeliveryMode)
    {
        m_cond_abr_ready.signal();
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::PlaybackController::handle_streaming_ready()
{
    DIAG_DECLARE_FUNCTION("handle_streaming_ready");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);

    if (m_wait_for_ready_notification)
    {
        m_wait_for_ready_notification = false;
        m_cond_abr_ready.signal();
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::PlaybackController::start()
{
    DIAG_DECLARE_FUNCTION("start");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);

    if ( m_current_playback_state != AVCU_PLAYBACK_CONTROL_STATE_STARTED )
    {
        m_current_playback_state = AVCU_PLAYBACK_CONTROL_STATE_STARTED;
        AbrStart(m_abr_session);

        while (m_current_delivery_mode != ABR_DELIVERY_MODE_DELIVERING)
        {
            if (m_cond_abr_ready.timed_wait(lock, OPERATION_COMPLETION_TIMEOUT_IN_MS))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get delivery mode notification for start() operation within %u ms", OPERATION_COMPLETION_TIMEOUT_IN_MS));
                break;
            }
        }

        if (m_current_delivery_mode == ABR_DELIVERY_MODE_DELIVERING)
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("Playback started"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::PlaybackController::stop()
{
    DIAG_DECLARE_FUNCTION("stop");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);

    if (( m_current_playback_state != AVCU_PLAYBACK_CONTROL_STATE_STOPPED ) && m_abr_session)
    {
        m_current_playback_state = AVCU_PLAYBACK_CONTROL_STATE_STOPPED;
        m_paused  = false;
        m_is_trick_mode_active = false;
        m_speed = AVCU_API_SPEED_PAUSE;

        // Unlock the lock around the call to AbrStop because the delivery mode
        // change notification also needs this lock and can cause a deadlock if
        // the notification is done in this thread context, or if the AbrStop
        // call pends until the notification has been sent.
        lock.unlock();
        AbrStop(m_abr_session, ABR_STOP_MOSTLY);
        lock.lock();

        while (m_current_delivery_mode != ABR_DELIVERY_MODE_NOT_DELIVERING)
        {
            if (m_cond_abr_ready.timed_wait(lock, OPERATION_COMPLETION_TIMEOUT_IN_MS))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get delivery mode notification for stop() operation within %u ms", OPERATION_COMPLETION_TIMEOUT_IN_MS));
                break;
            }
        }

        if (m_current_delivery_mode == ABR_DELIVERY_MODE_NOT_DELIVERING)
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("Playback stopped"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::PlaybackController::pause()
{
    DIAG_DECLARE_FUNCTION("pause");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);

    if ( ( m_current_playback_state == AVCU_PLAYBACK_CONTROL_STATE_STARTED ) && !m_paused)
    {
        m_paused = true;
        m_speed = AVCU_API_SPEED_PAUSE;

        AbrPause(m_abr_session);

        while (m_current_delivery_mode != ABR_DELIVERY_MODE_PAUSED)
        {
            if (m_cond_abr_ready.timed_wait(lock, OPERATION_COMPLETION_TIMEOUT_IN_MS))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get delivery mode notification for pause() operation within %u ms", OPERATION_COMPLETION_TIMEOUT_IN_MS));
                break;
            }
        }

        if (m_current_delivery_mode == ABR_DELIVERY_MODE_PAUSED)
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("Playback paused"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::PlaybackController::resume()
{
    DIAG_DECLARE_FUNCTION("resume");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);

    if (( m_current_playback_state == AVCU_PLAYBACK_CONTROL_STATE_STARTED ) && m_paused)
    {
        m_paused = false;
        m_speed = AVCU_API_SPEED_PLAY;

        // If we're coming out of trick speed we will expect a streaming
        // ready notification when resume is called
        if (m_is_trick_mode_active)
        {
            m_wait_for_ready_notification = true;
        }
        m_is_trick_mode_active = false;

        AbrResume(m_abr_session);

        while (m_wait_for_ready_notification)
        {
            if (m_cond_abr_ready.timed_wait(lock, OPERATION_COMPLETION_TIMEOUT_IN_MS))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get ready notification for resume() operation within %u ms", OPERATION_COMPLETION_TIMEOUT_IN_MS));
                m_wait_for_ready_notification = false;
            }
        }

        if (!m_wait_for_ready_notification)
        {
            while (m_current_delivery_mode != ABR_DELIVERY_MODE_DELIVERING)
            {
                if (m_cond_abr_ready.timed_wait(lock, OPERATION_COMPLETION_TIMEOUT_IN_MS))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get delivery mode notification for resume() operation within %u ms", OPERATION_COMPLETION_TIMEOUT_IN_MS));
                    break;
                }
            }

            if (m_current_delivery_mode == ABR_DELIVERY_MODE_DELIVERING)
            {
                DIAG_LOG_MIL(gAvcuSegmentId, ("Playback resumed"));
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}


void AbrWrapper::PlaybackController::seek(int                          seek_position,
                                          const enum ABR_POSITION_TYPE position_mode)
{
    DIAG_DECLARE_FUNCTION("seek");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL2(gAvcuSegmentId, ("seek: %d m_current_playback_state: %u is_streaming: %u",seek_position,m_current_playback_state,m_stream_mapper->is_streaming()));

    /* After replacing AbrQuerySourceUri to AbrSetSourceUri in readStreamInfo IPDTH-27527.
    For DAI Resume usecase we have faced an issue. Seek value not applied because of playback_controller
    is not started state. So now we are one more check to proceed AbrSeek.
    Before this implementation Position was applied through AbrSetSourceUri.
    */
    if((m_current_playback_state != AVCU_PLAYBACK_CONTROL_STATE_NOT_STARTED) || m_stream_mapper->is_streaming())
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("seek_position: %d, position_mode: %d", seek_position, position_mode));
        AbrSeek(m_abr_session, seek_position, position_mode);

        // Check that the seek has completed before returning
        enum ABR_SEEK_BOUNDARY_CLIPPING clipping;
        int attained_position;

        attained_position = get_last_seek_position(&clipping);
        DIAG_LOG_INFO(gAvcuSegmentId, ("attained_position: %d, clipping %d", attained_position, clipping));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

int AbrWrapper::PlaybackController::get_last_seek_position(enum ABR_SEEK_BOUNDARY_CLIPPING *const boundary_clipping)
{
    DIAG_DECLARE_FUNCTION("get_last_seek_position");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    int last_seek_position = -1;

    if ( m_current_playback_state != AVCU_PLAYBACK_CONTROL_STATE_NOT_STARTED )
    {
        last_seek_position = AbrGetLastSeekPosition(m_abr_session, boundary_clipping);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, last_seek_position);
    return last_seek_position;
}

int AbrWrapper::PlaybackController::get_current_position(const enum ABR_POSITION_TYPE position_mode)
{
    DIAG_DECLARE_FUNCTION("get_current_position");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    // session not started case we can return position value as 0.
    int current_position = 0;
    if ( m_current_playback_state != AVCU_PLAYBACK_CONTROL_STATE_NOT_STARTED ){
        //TBD Make all MW/App components to use int64 so following conversion wont required.
        //convert time from ms-> sec because AVCU stores the same in int storage which is not sufficient.
        if(position_mode == ABR_POSITION_EPOCH){
            abr_int64_t cp64 = AbrGetCurrentPosition(m_abr_session, ABR_POSITION_EPOCH);
            current_position = cp64/ 1000;
            DIAG_LOG_INFO(gAvcuSegmentId, ("Long pos = (%d) seconds", current_position));
        }
        else
        {
            current_position = AbrGetCurrentPosition(m_abr_session, position_mode);
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, current_position);
    return current_position;
}

SYSTEM_STATUS AbrWrapper::PlaybackController::set_speed(const int speed)
{
    DIAG_DECLARE_FUNCTION("set_speed");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    Utils::Lock::ScopedLock lock(m_lock);

    if ( m_current_playback_state != AVCU_PLAYBACK_CONTROL_STATE_STARTED )
    {
        m_wait_for_ready_notification = true;

        enum ABR_SET_TRICK_SPEED_RESULT result = AbrSetTrickSpeed(m_abr_session, ABR_TRICK_MODE_TYPE_IFRAME, speed);
        if (result == ABR_SET_TRICK_SPEED_OK)
        {
            m_speed = speed;

            m_is_trick_mode_active = true;

            while (m_wait_for_ready_notification) {
                if (m_cond_abr_ready.timed_wait(lock, OPERATION_COMPLETION_TIMEOUT_IN_MS)) {
                    m_wait_for_ready_notification = false;
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to complete set_speed(%d) operation within %u ms", speed, OPERATION_COMPLETION_TIMEOUT_IN_MS));
                }
            }

            status = AVCU_API_STATUS_OK;
        }

        DIAG_LOG_MIL(gAvcuSegmentId, ("SetSpeed to %d completed", speed));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

int AbrWrapper::PlaybackController::get_speed()
{
    DIAG_DECLARE_FUNCTION("get_speed");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, m_speed);
    return m_speed;
}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
SYSTEM_STATUS AbrWrapper::PlaybackController::get_iframe_details(AVCU_API_TNL_IFRAME_DETAILS_REQUEST *iframe_details_request)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("get_iframe_details");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if( (NULL != iframe_details_request) && (iframe_details_request->requestType == ABR_URI_RANGE_REQUEST) )
    {
        ABR_URI_REQUEST_INFO uriRequestInfo;
        memset(&uriRequestInfo, 0, sizeof(ABR_URI_REQUEST_INFO));

        uriRequestInfo._requestType = ABR_URI_RANGE_REQUEST;
        uriRequestInfo.requestInfo._segmentRangeRequest._segmentStart = (unsigned long) iframe_details_request->startSegmentId;
        uriRequestInfo.requestInfo._segmentRangeRequest._count = (unsigned long)iframe_details_request->count;
        uriRequestInfo._requestId = (unsigned int) iframe_details_request->requestId;

        Utils::Lock::ScopedLock iframe_details_lock(m_iframe_details_lock);
        m_iframe_details_request_ptr = iframe_details_request;

        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Calling AbrGetIFrameDetails():ABR_URI_RANGE_REQUEST. m_abr_session = %p, uriRequestInfo.requestInfo._segmentRangeRequest._segmentStart = %lu, uriRequestInfo.requestInfo._segmentRangeRequest._count = %lu, segmentUrlListCount = %u", m_abr_session, uriRequestInfo.requestInfo._segmentRangeRequest._segmentStart, uriRequestInfo.requestInfo._segmentRangeRequest._count, m_iframe_details_request_ptr->segmentUrlListCount));

        m_pending_on_iframe_details_callback = true;
        AbrGetIFrameDetails(m_abr_session, &uriRequestInfo);

        // Conditional lock will timeout to prevent blocking
        if (m_cond_iframe_seg_details.timed_wait(iframe_details_lock, ABR_WRAPPER_IFRAME_SEGMENT_DETAILS_COND_TIMEOUT_IN_MS))
        {
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("m_cond_iframe_seg_details - Conditional timed-out, returning AVCU_API_STATUS_OS_TIMEOUT to caller."));
            status = AVCU_API_STATUS_OS_TIMEOUT;
        }
        m_pending_on_iframe_details_callback = false;

        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("After m_cond_iframe_seg_details.timed_wait; m_iframe_details_request_ptr->segmentUrlListCount = %u", m_iframe_details_request_ptr->segmentUrlListCount));

        m_iframe_details_request_ptr = NULL;
    }
    else
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("input to function(iframe_details_request) is NULL or iframe_details_request->requestType is NOT ABR_URI_RANGE_REQUEST. Only ABR_URI_RANGE_REQUEST is supported in this function. Enhance this function for AVCU_ABR_URI_INDEX_LIST_REQUEST."));
        status = AVCU_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AbrWrapper::PlaybackController::handle_segment_uri_details(const ABR_URI_LIST* uriList)
{
    uint32_t i = 0;
    uint32_t uri_count = 0;

    DIAG_DECLARE_FUNCTION("handle_segment_uri_details");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("ABR callback - handle_segment_uri_details() received."));

    if(NULL != uriList)
    {
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("uriList->_uriListCount = %lu", uriList->_uriListCount));

        //Notify the waiting function after copying the data, so that it can wake up and return.
        if(m_pending_on_iframe_details_callback)
        {
            Utils::Lock::ScopedLock iframe_details_lock(m_iframe_details_lock);

            if(NULL != m_iframe_details_request_ptr)
            {
                DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("m_iframe_details_request_ptr->segmentUrlListCount = %u, uriList->_uriListCount = %lu", m_iframe_details_request_ptr->segmentUrlListCount, uriList->_uriListCount));

                m_iframe_details_request_ptr->segmentUrlFilledCount = 0;

                if(uriList->_uriListCount > m_iframe_details_request_ptr->segmentUrlListCount)
                {
                    DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("Abr callback contains more urls than requested. requested num of urls = %u, received num of urls = %lu", m_iframe_details_request_ptr->segmentUrlListCount, uriList->_uriListCount));
                }

                if(uriList->_uriListCount < m_iframe_details_request_ptr->segmentUrlListCount)
                {
                    uri_count = (uint32_t)uriList->_uriListCount;

                    DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("Abr callback contains less urls than requested. requested num of urls = %u, received num of urls = %lu", m_iframe_details_request_ptr->segmentUrlListCount, uriList->_uriListCount));
                }
                else
                {
                    uri_count = m_iframe_details_request_ptr->segmentUrlListCount;
                }

                for(i = 0; i < uri_count; i++)
                {
                        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("iframe uri from ABR = %s, uriLength = %lu\n", uriList->_uriList[i]._uri, uriList->_uriList[i]._uriLength));
                        if(uriList->_uriList[i]._uri, uriList->_uriList[i]._uriLength < m_iframe_details_request_ptr->sizeAllocatedForSingleUrl)
                        {
                            memcpy( (&(m_iframe_details_request_ptr->segmentUrlList[i*m_iframe_details_request_ptr->sizeAllocatedForSingleUrl])), uriList->_uriList[i]._uri, uriList->_uriList[i]._uriLength);
                            m_iframe_details_request_ptr->segmentUrlList[(i*m_iframe_details_request_ptr->sizeAllocatedForSingleUrl) + uriList->_uriList[i]._uriLength] = '\0';
                            m_iframe_details_request_ptr->segmentUrlFilledCount++;
                        }
                        else
                        {
                            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("length of uri returned by ABR is not within sizeAllocatedForSingleUrl. Unable to copy the segmnet url! i = %u, uriList->_uriList[i]._uri, uriList->_uriList[i]._uriLength = %lu, m_iframe_details_request_ptr->sizeAllocatedForSingleUrl = %u", i, uriList->_uriList[i]._uri, uriList->_uriList[i]._uriLength, m_iframe_details_request_ptr->sizeAllocatedForSingleUrl));
                        }
                }
            }

            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("calling m_cond_iframe_seg_details.signal from abr_wrapper_cb_handle_segment_uri_details: segmentUrlFilledCount = %u", m_iframe_details_request_ptr->segmentUrlFilledCount));

            m_cond_iframe_seg_details.signal();
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}
#endif //end of ENABLE_THUMBNAIL_SCRUBBING

