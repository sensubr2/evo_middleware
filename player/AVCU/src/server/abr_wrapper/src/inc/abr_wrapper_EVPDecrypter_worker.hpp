#ifndef ABR_WRAPPER_EVP_DECRYPTER_WORKER_H_
#define ABR_WRAPPER_EVP_DECRYPTER_WORKER_H_

extern "C" {
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "string.h"
#include "avcu_common.h"
}

#include "abr_wrapper_pre_processor.hpp"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"
#include "ABR.h"

using namespace avcu;

namespace AbrWrapper
{
    class PreProcessor;
    class EVPDecrypter: public AVCUAllocation {
        public:

            typedef struct __ITC_HandlePreProcessPayload
            {
                AbrWrapper::PreProcessor* p_preProcessor;
                unsigned char * decryptBuffer;
            } ITC_HandlePreProcessPayload;

            typedef struct __ITC_HandleKeyUriChangePayload
            {
                AbrWrapper::PreProcessor* p_preProcessor;
                unsigned char * keyUri;
            } ITC_HandleKeyUriChangePayload;

            typedef union __ITC_Payload
            {
                ITC_HandlePreProcessPayload handle_pre_process_payload;
                ITC_HandleKeyUriChangePayload handle_key_uri_change_payload;
            } ITC_Payload;

            typedef enum __ITC_MessageId
            {
                EVP_ITC_MSG_ID_EXIT_THREAD,
                EVP_ITC_MSG_ID_HANDLE_PREPROCESS,
                EVP_ITC_MSG_ID_HANDLE_KEY_URI_CHANGE
            } ITC_MessageId;

            typedef struct __ThreadPrivateData
            {
                SYSTEMITC_API_QUEUE * p_itc_queue;
                EVPDecrypter * p_worker_controller;
            } ThreadPrivateData;

             EVPDecrypter();
            ~EVPDecrypter();

            void start(void);
            void stop(void);
            // Public methods called from the ABR wrapper in order to post messages
            // to the ITC thread to get work done in that context.
            SYSTEM_STATUS handle_pre_process(PreProcessor * p_preProcessor,unsigned char * decryptBuffer);
            // Public methods called from the ITC thread context on the EVPDecrypter worker instance
            void handle_pre_process(ITC_HandlePreProcessPayload * p_handlePreProcessPayload);

            SYSTEM_STATUS handle_key_uri_change(PreProcessor * p_preProcessor,unsigned char * keyUri);

            void handle_key_uri_change(ITC_HandleKeyUriChangePayload* p_handlekeyUriChangePayload);

        private:
            SYSTEMITC_API_QUEUE m_itc_queue;
            SYSTEMUTIL_THR_Thread_t m_thread;

            SYSTEM_STATUS itc_queue_create(void);
            void itc_queue_destroy(void);

            SYSTEM_STATUS thread_create(void);
            void thread_destroy(void);

            bool m_thread_running;
            bool m_queue_created;
            ThreadPrivateData m_thread_private_data;
            Utils::Lock m_lock;
            uint8_t *m_iv; // Store IV to use when preprocess requested for LAST_SECTION from ABR.
    };
};
#endif

