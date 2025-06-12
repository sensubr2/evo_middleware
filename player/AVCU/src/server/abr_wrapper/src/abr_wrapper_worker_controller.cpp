
extern "C" {
#include "string.h"
#include "systemutil_thread.h"
#include "avcu_api.h"
#include "avcu_ipc_common.h"
}

#include "abr_wrapper_worker_controller.hpp"
#include "abr_wrapper_dm.hpp"
#include "abr_wrapper_pre_processor.hpp"
#include "abr_wrapper_cache_manager.hpp"

/*
 * Private defines
 */
#define THREAD_NAME "AVCU_ABR_WRAPPER_THREAD"

using namespace AbrWrapper;
/*
 * Prototypes
 */
static void *ABR_WRAPPER_WORKER_Thread(void *data);

/*
 * Public methods
 */
WorkerController::WorkerController()
    :
    m_thread_running(false),
    m_queue_created(false),
    m_pending_data_request(NULL),
    m_data_trigger_sent(false),
    m_p_data_manager(NULL)
{
    memset(&m_thread, 0, sizeof(m_thread));
    memset(&m_itc_queue, 0, sizeof(m_itc_queue));
    memset(&m_thread_private_data, 0, sizeof(m_thread_private_data));
}

WorkerController::~WorkerController()
{
    if (m_thread_running) {
        thread_destroy();
    }

    if (m_queue_created) {
        itc_queue_destroy();
    }

    if (m_pending_data_request) {
        delete m_pending_data_request;
        m_pending_data_request = NULL;

    }
}

void WorkerController::start(void)
{
    SYSTEM_STATUS status = itc_queue_create();
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = thread_create();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            itc_queue_destroy();
        }
    }
    return;
}

void WorkerController::stop(void)
{
    thread_destroy();

    itc_queue_destroy();

    if (m_pending_data_request)
    {
        delete m_pending_data_request;
        m_pending_data_request = NULL;
    }

    return;
}

SYSTEM_STATUS WorkerController::sendSamplesToAVCU(uint32_t session_handle, uint32_t n_samples, uint32_t request_id, AVCU_API_STREAM_STATUS stream_status, DataManager *p_dataManager)
{
    ITC_Payload payload;

    payload.send_samples_payload.avcuSessionHandle = session_handle;
    payload.send_samples_payload.nSamples = n_samples;
    payload.send_samples_payload.requestId = request_id;
    payload.send_samples_payload.streamStatus = stream_status;
    payload.send_samples_payload.p_dataManager = p_dataManager;

    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_SEND_SAMPLES, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_streaming_ready(DataManager * p_dataManager)
{
    ITC_Payload payload;

    payload.playback_ready_payload.p_dataManager = p_dataManager ;
    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_PLAYBACK_READY, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_end_of_chunk(DataManager * p_dataManager)
{
    ITC_Payload payload;

    payload.playback_ready_payload.p_dataManager = p_dataManager ;
    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_DELIVERY_READY, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_cancel_request(AVCU_API_SESSION_EVENT  &event)
{
    ITC_Payload payload;

    payload.cancel_request_payload.event = event;

    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_CANCEL_REQUEST, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_pending_data_request(AVCU_API_SESSION_EVENT  &event)
{
    ITC_Payload payload;

    payload.pending_data_request_payload.event = event;

    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_PENDING_DATA_REQUEST, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_render_data(DataManager * p_dataManager)
{
    ITC_Payload payload;

    payload.playback_ready_payload.p_dataManager = p_dataManager ;
    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_RENDER_DATA, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_key_uri_change(AbrWrapper::PreProcessor * p_preProcessor,
        unsigned char * keyUri)
{
    ITC_Payload payload;

    payload.handle_key_uri_change_payload.p_preProcessor = p_preProcessor;
    payload.handle_key_uri_change_payload.keyUri = keyUri;

    /* Delegate the request to the worker thread. */
     return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_HANDLE_KEY_URI_CHANGE, &payload, sizeof(payload));
}


SYSTEM_STATUS WorkerController::handle_pre_process(AbrWrapper::PreProcessor * p_preProcessor,
        unsigned char * decryptBuffer)
{
    ITC_Payload payload;

    payload.handle_pre_process_payload.p_preProcessor = p_preProcessor;
    payload.handle_pre_process_payload.decryptBuffer = decryptBuffer;

    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_HANDLE_PREPROCESS, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_license_acquistion(AbrWrapper::PreProcessor * p_preProcessor)
{
    ITC_Payload payload;

    payload.handle_pre_process_payload.p_preProcessor = p_preProcessor;

    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_HANDLE_LICENSE_ACQUISTION, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_eof_for_download(AbrWrapper::PreProcessor * p_preProcessor)
{
    ITC_Payload payload;

    payload.handle_pre_process_payload.p_preProcessor = p_preProcessor;

    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_HANDLE_EOF_FOR_DOWNLOAD, &payload, sizeof(payload));
}

SYSTEM_STATUS WorkerController::handle_cache_read(CacheManager * p_cacheManager, uint32_t xferId)
{
    ITC_Payload payload;

    payload.cache_read_payload.p_cacheManager = p_cacheManager;
    payload.cache_read_payload.xferId = xferId;

    return SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_CACHE_READ, &payload, sizeof(payload));
}

/*
 * Private methods
 */
SYSTEM_STATUS WorkerController::itc_queue_create(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("itc_queue_create");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMITC_API_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_Init() failed, status = 0x%x", status));
    }
    else
    {
        status = SYSTEMITC_API_CreateEventQueue(&m_itc_queue);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_CreateEventQueue() failed, status = 0x%x", status));

            (void) SYSTEMITC_API_Term();
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("ITC queue %p created successfully", &m_itc_queue));
            m_queue_created = true;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void WorkerController::itc_queue_destroy(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("itc_queue_destroy");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMITC_API_DeleteEventQueue(&m_itc_queue);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_DeleteEventQueue() failed, status = 0x%x", status));
    }
    else
    {
        m_queue_created = false;
    }

    status = SYSTEMITC_API_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_Term() failed, status = 0x%x", status));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return;
}

SYSTEM_STATUS WorkerController::thread_create(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("thread_create");

    status = SYSTEMUTIL_THR_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_Init() failed, status = 0x%x", status));
    }
    else
    {
        status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&m_thread, AVCU_CONFIG_FILE_NAME, THREAD_NAME);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile(..., %s, %s) failed, status = 0x%x",
            		                        AVCU_CONFIG_FILE_NAME, THREAD_NAME, status));
        }
        else
        {
            m_thread_private_data.p_itc_queue = &m_itc_queue;
            m_thread_private_data.p_worker_controller = this;

            status = SYSTEMUTIL_THR_Create(&m_thread, THREAD_NAME, ABR_WRAPPER_WORKER_Thread, &m_thread_private_data, NULL);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_Create() failed, status = 0x%x", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
        	DIAG_LOG_INFO(gAvcuSegmentId, ("%s created successfully", THREAD_NAME));
            m_thread_running = true;
        }
        else
        {
            (void) SYSTEMUTIL_THR_Term();
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void WorkerController::thread_destroy(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("thread_destroy");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_EXIT_THREAD, NULL, 0);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_EXIT_THREAD, ...) failed, status = 0x%x", status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(&m_thread, NULL)))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to join %s thread", THREAD_NAME));
        }
        else
        {
            m_thread_running = false;
        }
    }

    status = SYSTEMUTIL_THR_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_Term() failed, status = 0x%x", status));
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
}

/*
 * Private functions
 */

void WorkerController::send_pending_data_request(void)
{
    DIAG_DECLARE_FUNCTION("send_pending_data_request");

    DIAG_LOG_INFO(gAvcuSegmentId, ("Sending pending data request to data manager" ));
    m_p_data_manager->handle_data_callback(*m_pending_data_request);
    delete m_pending_data_request;
    m_pending_data_request = NULL;
    m_data_trigger_sent =false;
}

void WorkerController::handle_playback_ready(ITC_PlaybackReadyPayload * p_playbackReadyPayload)
{
    DIAG_DECLARE_FUNCTION("handle_playback_ready");
    // Playback ready is not a trigger to deliver data - the triggers are either "render data" which
    // gets sent in trick modes, or "end of chunk" which is seen in x1 playback
    DIAG_LOG_INFO(gAvcuSegmentId,
            ("Sending playback ready notification to data manager (%p)",
             p_playbackReadyPayload->p_dataManager));
    p_playbackReadyPayload->p_dataManager->handle_playback_ready();
    m_p_data_manager = p_playbackReadyPayload->p_dataManager;
}

void WorkerController::handle_cancel_request(ITC_CancelRequestPayload * p_cancelRequest)
{
    DIAG_DECLARE_FUNCTION("handle_cancel_request");

    DIAG_LOG_INFO(gAvcuSegmentId, ("p_cancelRequest->requestId = %x, m_pending_data_request = (%p)", p_cancelRequest->event.payload.requestSamples.requestId, m_pending_data_request));

    if(m_pending_data_request)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("p_cancelRequest->requestId = %x, m_pending_data_request->requestId = %x", p_cancelRequest->event.payload.requestSamples.requestId, m_pending_data_request->payload.requestSamples.requestId));

        if(m_pending_data_request->payload.requestSamples.requestId == p_cancelRequest->event.payload.requestSamples.requestId)
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("cancelling request(%p), requestId = %x", m_pending_data_request, m_pending_data_request->payload.requestSamples.requestId));
            delete m_pending_data_request;
            m_pending_data_request = NULL;
        }
    }
    m_data_trigger_sent = false;
}


void WorkerController::handle_pending_data_request(ITC_PendingDataRequestPayload * p_pendingDataRequest)
{
    if(m_pending_data_request)
    {
        /* A new request has been issued. The caller doesn’t care about the old one, so let a new request overwrite it.
         */
        if (p_pendingDataRequest->event.payload.requestSamples.requestId > m_pending_data_request->payload.requestSamples.requestId)
        {
            delete m_pending_data_request;

            m_pending_data_request = new AVCU_API_SESSION_EVENT(p_pendingDataRequest->event);
        }
    }
    else
    {
        m_pending_data_request = new AVCU_API_SESSION_EVENT(p_pendingDataRequest->event);
    }

    // Catch sneaky edge case where data request is posted to queue just after
    // trigger event has been sent.
    if (m_data_trigger_sent)
    {
        send_pending_data_request();
    }
}

void WorkerController::handle_render_data(ITC_RenderDataPayload * p_renderDataPayload)
{
    DIAG_DECLARE_FUNCTION("handle_render_data");
    // If we've had a data request before the render data callback, we need to call the handle_data
    // method on the data manager in order to service that request, as well as calling the data
    // manager to set the iframe ready flag.
    DIAG_LOG_INFO(gAvcuSegmentId,
            ("Sending iframe ready notification to data manager (%p)",
             p_renderDataPayload->p_dataManager));
    p_renderDataPayload->p_dataManager->handle_iframe_ready();
    m_data_trigger_sent = true;
    m_p_data_manager = p_renderDataPayload->p_dataManager;

    if (m_pending_data_request)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Send data to pending data request (%p)", m_pending_data_request));
        send_pending_data_request();
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("No pending data request, data will be sent later"));
    }

}

void WorkerController::handle_delivery_ready(ITC_DeliveryReadyPayload * p_deliveryReadyPayload)
{
    DIAG_DECLARE_FUNCTION("handle_delivery_ready");
    // If we've had a data request before the delivery ready callback, we need to call the handle_data
    // method on the data manager in order to service that request, as well as calling the data
    // manager to set the delivery ready flag.
    DIAG_LOG_INFO(gAvcuSegmentId,
            ("Sending delivery ready notification to data manager (%p)",
             p_deliveryReadyPayload->p_dataManager));
    p_deliveryReadyPayload->p_dataManager->handle_delivery_ready();
    m_data_trigger_sent = true;
    m_p_data_manager = p_deliveryReadyPayload->p_dataManager;

    if (m_pending_data_request)
    {
        send_pending_data_request();
    }
}


void WorkerController::handle_key_uri_change(ITC_HandleKeyUriChangePayload* p_handlekeyUriChangePayload)
{
    p_handlekeyUriChangePayload->p_preProcessor->handle_key_uri_change_wc(p_handlekeyUriChangePayload->keyUri);
}

void WorkerController::handle_pre_process(ITC_HandlePreProcessPayload * p_handlePreProcessPayload)
{
    p_handlePreProcessPayload->p_preProcessor->handle_pre_process(p_handlePreProcessPayload->decryptBuffer);
}

void WorkerController::handle_eof_for_download(ITC_HandlePreProcessPayload * p_handlePreProcessPayload)
{
    p_handlePreProcessPayload->p_preProcessor->handle_eof_for_download();
}

void WorkerController::handle_license_acquistion(ITC_HandlePreProcessPayload * p_handlePreProcessPayload)
{
    p_handlePreProcessPayload->p_preProcessor->handle_license_acquistion();
}

static void handleSendSamplesRequest(WorkerController::ITC_SendSamplesPayload *payload)
{
    DIAG_DECLARE_FUNCTION("handleSendSamplesRequest");

    // Ensure we don't leave the "iframe ready" flag hanging once data has been sent to AVCU.
    // Only relevant in I-frame trickmode when we have a single sample to send per I-frame.
    // Do it before sending the samples in case there is context switch as part of sending samples
    // that causes AVCU to request the next frame...
    payload->p_dataManager->handle_iframe_notready();

    SYSTEM_STATUS status = AVCU_API_SessionSendSamples(payload->avcuSessionHandle, payload->nSamples, payload->requestId, payload->streamStatus);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
    	DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SessionSendSamples() failed, status = 0x%x", status));
    }
}

void WorkerController::handle_cache_read(ITC_CacheReadPayload * p_cacheReadPayload)
{
    p_cacheReadPayload->p_cacheManager->DeliverDataFromCache(p_cacheReadPayload->xferId);
}

static void *ABR_WRAPPER_WORKER_Thread(void *data)
{
    WorkerController::ITC_Payload payload;
#ifdef ENABLE_LP64_SUPPORT
    size_t payload_size = sizeof(WorkerController::ITC_Payload);
    uintptr_t event = 0U;
#else
    uint32_t payload_size = sizeof(WorkerController::ITC_Payload);
    uint32_t event = 0U;
#endif

    SYSTEM_STATUS status;

    SYSTEMITC_API_QUEUE *itc_queue = ((WorkerController::ThreadPrivateData *)data)->p_itc_queue;
    WorkerController *p_worker_controller = ((WorkerController::ThreadPrivateData *)data)->p_worker_controller;

    DIAG_DECLARE_FUNCTION("ABR_WRAPPER_WORKER_Thread");
    DIAG_LOG_INFO(gAvcuSegmentId, ("thread started with arg %p", data));

    do {
        status = SYSTEMITC_API_PendEvent(itc_queue, SYSTEMITC_API_PEND_FOREVER);
        if (!SYSTEM_STATUS_IS_OK(status))
        {

        }
        else
        {
            status = SYSTEMITC_API_ReadEvent(itc_queue, &event, &payload, &payload_size);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_ReadEvent() failed, status = 0x%x", status));
            }
            else
            {
                switch (event) {
                    case WorkerController::ITC_MSG_ID_EXIT_THREAD :
                        break;
                    case WorkerController::ITC_MSG_ID_SEND_SAMPLES :
                        {
                            handleSendSamplesRequest(&payload.send_samples_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_PLAYBACK_READY :
                        {
                            p_worker_controller->handle_playback_ready(&payload.playback_ready_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_PENDING_DATA_REQUEST :
                        {
                            p_worker_controller->handle_pending_data_request(&payload.pending_data_request_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_CANCEL_REQUEST :
                        {
                            p_worker_controller->handle_cancel_request(&payload.cancel_request_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_RENDER_DATA :
                        {
                            p_worker_controller->handle_render_data(&payload.render_data_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_HANDLE_KEY_URI_CHANGE :
                        {
                            p_worker_controller->handle_key_uri_change(&payload.handle_key_uri_change_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_HANDLE_PREPROCESS :
                        {
                            p_worker_controller->handle_pre_process(&payload.handle_pre_process_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_HANDLE_LICENSE_ACQUISTION :
                        {
                            p_worker_controller->handle_license_acquistion(&payload.handle_pre_process_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_HANDLE_EOF_FOR_DOWNLOAD:
                        {
                            p_worker_controller->handle_eof_for_download(&payload.handle_pre_process_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_DELIVERY_READY :
                        {
                            p_worker_controller->handle_delivery_ready(&payload.delivery_ready_payload);
                        } break;
                    case WorkerController::ITC_MSG_ID_CACHE_READ :
                        {
                            p_worker_controller->handle_cache_read(&payload.cache_read_payload);
                        } break;
                     default :
                        {
                            DIAG_LOG_WARN(gAvcuSegmentId, ("Received unknown event: %u", event));
                        } break;
                }
            }
        }
    } while(SYSTEM_STATUS_IS_OK(status) && (event != WorkerController::ITC_MSG_ID_EXIT_THREAD));

    DIAG_LOG_INFO(gAvcuSegmentId, ("thread is exiting"));

    SYSTEMUTIL_THR_Exit(NULL);
    return NULL;
}
