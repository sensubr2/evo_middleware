#ifndef ABR_WRAPPER_WORKER_CONTROLLER_H_
#define ABR_WRAPPER_WORKER_CONTROLLER_H_

extern "C" {
#include "systemitc_api.h"
#include "systemutil_thread.h"

#include "avcu_api.h"
#include "avcu_common.h"
}

#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"

using namespace avcu;

namespace AbrWrapper
{
    class DataManager;
    class PreProcessor;
    class CacheManager;

    class WorkerController : public AVCUAllocation {
        public:
            typedef struct __ITC_SendSamplesPayload
            {
                uint32_t avcuSessionHandle;
                uint32_t nSamples;
                uint32_t requestId;
                AVCU_API_STREAM_STATUS streamStatus;
                AbrWrapper::DataManager *p_dataManager;
            } ITC_SendSamplesPayload;

            typedef struct __ITC_PlaybackReadyPayload
            {
                AbrWrapper::DataManager* p_dataManager;
            } ITC_PlaybackReadyPayload;

            typedef struct __ITC_PendingDataRequestPayload
            {
                AVCU_API_SESSION_EVENT event;
            } ITC_PendingDataRequestPayload;

            typedef struct __ITC_CancelRequestPayload
            {
                AVCU_API_SESSION_EVENT event;
            } ITC_CancelRequestPayload;

            typedef struct __ITC_RenderDataPayload
            {
                AbrWrapper::DataManager* p_dataManager;
            } ITC_RenderDataPayload;

            typedef struct __ITC_HandleKeyUriChangePayload
            {
                AbrWrapper::PreProcessor* p_preProcessor;
                unsigned char * keyUri;
            } ITC_HandleKeyUriChangePayload;

            typedef struct __ITC_HandlePreProcessPayload
            {
                AbrWrapper::PreProcessor* p_preProcessor;
                unsigned char * decryptBuffer;
            } ITC_HandlePreProcessPayload;

            typedef struct __ITC_DeliveryReadyPayload
            {
                AbrWrapper::DataManager* p_dataManager;
            } ITC_DeliveryReadyPayload;

            typedef struct __ITC_CacheReadPayload
            {
                AbrWrapper::CacheManager * p_cacheManager;
                uint32_t xferId;
            } ITC_CacheReadPayload;

            typedef union __ITC_Payload
            {
                ITC_SendSamplesPayload send_samples_payload;
                ITC_PlaybackReadyPayload playback_ready_payload;
                ITC_PendingDataRequestPayload pending_data_request_payload;
                ITC_CancelRequestPayload cancel_request_payload;
                ITC_RenderDataPayload render_data_payload;
                ITC_HandleKeyUriChangePayload handle_key_uri_change_payload;
                ITC_HandlePreProcessPayload handle_pre_process_payload;
                ITC_DeliveryReadyPayload delivery_ready_payload;
                ITC_CacheReadPayload cache_read_payload;
            } ITC_Payload;

            typedef enum __ITC_MessageId
            {
                ITC_MSG_ID_EXIT_THREAD,
                ITC_MSG_ID_SEND_SAMPLES,
                ITC_MSG_ID_PLAYBACK_READY,
                ITC_MSG_ID_PENDING_DATA_REQUEST,
                ITC_MSG_ID_CANCEL_REQUEST,
                ITC_MSG_ID_RENDER_DATA,
                ITC_MSG_ID_HANDLE_KEY_URI_CHANGE,
                ITC_MSG_ID_HANDLE_PREPROCESS,
                ITC_MSG_ID_DELIVERY_READY,
                ITC_MSG_ID_HANDLE_LICENSE_ACQUISTION,
                ITC_MSG_ID_HANDLE_EOF_FOR_DOWNLOAD,
                ITC_MSG_ID_CACHE_READ
            } ITC_MessageId;

            typedef struct __ThreadPrivateData
            {
                SYSTEMITC_API_QUEUE * p_itc_queue;
                WorkerController * p_worker_controller;
            } ThreadPrivateData;

            WorkerController();
            ~WorkerController();

            void start(void);
            void stop(void);

            // Public methods called from the ABR wrapper in order to post messages
            // to the ITC thread to get work done in that context.
            SYSTEM_STATUS sendSamplesToAVCU(uint32_t session_handle, uint32_t n_samples, uint32_t request_id, AVCU_API_STREAM_STATUS stream_status, DataManager *p_dataManager);
            SYSTEM_STATUS handle_streaming_ready(DataManager * p_dataManager);
            SYSTEM_STATUS handle_pending_data_request(AVCU_API_SESSION_EVENT  &event);
            SYSTEM_STATUS handle_cancel_request(AVCU_API_SESSION_EVENT  &event);
            SYSTEM_STATUS handle_render_data(DataManager * p_dataManager);
            SYSTEM_STATUS handle_pre_process(PreProcessor * p_preProcessor,
                    unsigned char * decryptBuffer);
            SYSTEM_STATUS handle_key_uri_change(PreProcessor * p_preProcessor,
                    unsigned char * keyUri);
            SYSTEM_STATUS handle_license_acquistion(AbrWrapper::PreProcessor * p_preProcessor);
            void handle_license_acquistion(ITC_HandlePreProcessPayload * p_handlePreProcessPayload);

            SYSTEM_STATUS handle_eof_for_download(AbrWrapper::PreProcessor * p_preProcessor);
            void handle_eof_for_download(ITC_HandlePreProcessPayload * p_handlePreProcessPayload);

            SYSTEM_STATUS handle_end_of_chunk(DataManager * p_dataManager);
            SYSTEM_STATUS handle_cache_read(CacheManager * p_cacheManager, uint32_t xferId);

            // Public methods called from the ITC thread context on the worker instance
            void handle_playback_ready(ITC_PlaybackReadyPayload * p_playbackReadyPayload);
            void handle_pending_data_request(ITC_PendingDataRequestPayload * p_pendingDataRequest);
            void handle_cancel_request(ITC_CancelRequestPayload * p_cancelRequest);
            void handle_render_data(ITC_RenderDataPayload * p_renderDataPayload);
            void handle_key_uri_change(ITC_HandleKeyUriChangePayload* p_handlekeyUriChangePayload);
            void handle_pre_process(ITC_HandlePreProcessPayload * p_handlePreProcessPayload);
            void handle_delivery_ready(ITC_DeliveryReadyPayload * p_deliveryReadyPayload);
            void handle_cache_read(ITC_CacheReadPayload * p_cacheReadPayload);

        private:
            void send_pending_data_request(void);

            SYSTEMITC_API_QUEUE m_itc_queue;
            SYSTEMUTIL_THR_Thread_t m_thread;

            SYSTEM_STATUS itc_queue_create(void);
            void itc_queue_destroy(void);

            SYSTEM_STATUS thread_create(void);
            void thread_destroy(void);

            bool m_thread_running;
            bool m_queue_created;

            AVCU_API_SESSION_EVENT *m_pending_data_request;
            bool m_data_trigger_sent;
            AbrWrapper::DataManager * m_p_data_manager;

            ThreadPrivateData m_thread_private_data;

    };
};

#endif
