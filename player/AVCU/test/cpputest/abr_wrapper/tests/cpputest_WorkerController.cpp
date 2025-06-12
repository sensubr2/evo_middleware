
#include "abr_wrapper_worker_controller.cpp"

#include "abr_wrapper_dm.hpp"
#include "abr_wrapper_stream_mapper.hpp"
#include "abr_wrapper_playback_controller.hpp"
#include "abr_wrapper_worker_controller.hpp"
#include "abr_wrapper_http_mapper.hpp"
#include "CppUTest/TestHarness.h"
#include "systemitc_api.fff.h"
#include "systemutil_api.fff.h"
#include <cstring>
#include <iostream>

using namespace AbrWrapper;

template<typename Tag, typename Tag::type M>
struct AccessPrivates { 
    friend typename Tag::type get(Tag) {
        return M;
    }
};

struct AccessPendingDataRequest {
    typedef AVCU_API_SESSION_EVENT * WorkerController::*type;
    friend type get(AccessPendingDataRequest);
};

struct AccessThreadPrivateData {
    typedef WorkerController::ThreadPrivateData WorkerController::*type;
    friend type get(AccessThreadPrivateData);
};

template struct AccessPrivates<AccessPendingDataRequest, &WorkerController::m_pending_data_request>;
template struct AccessPrivates<AccessThreadPrivateData, &WorkerController::m_thread_private_data>;

SYSTEM_STATUS TestCreateEventQueue(SYSTEMITC_API_QUEUE * pQueue)
{
    uint32_t * allocation = (uint32_t*)calloc(1, sizeof(uint32_t));
    std::memcpy((char *)pQueue, &allocation, sizeof(uint32_t *));

    return SYSTEMITC_OK;
}

SYSTEM_STATUS TestDeleteEventQueue(const SYSTEMITC_API_QUEUE* pQueue)
{
    uint32_t * allocation;
    std::memcpy(&allocation, pQueue, sizeof(uint32_t*));

    free(allocation);

    return SYSTEMITC_OK;
}

SYSTEM_STATUS TestInitThread( SYSTEMUTIL_THR_Thread_t* pThread, const char* file, const char* threadName)
{
    uint32_t * allocation = (uint32_t*)calloc(1, sizeof(uint32_t));
    std::memcpy((char *)pThread, &allocation, sizeof(uint32_t *));

    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS TestJoinThread(SYSTEMUTIL_THR_Thread_t* pThread, void ** ignored)
{
    uint32_t * allocation;
    std::memcpy(&allocation, pThread, sizeof(uint32_t*));

    free(allocation);

    return SYSTEMUTIL_STATUS_OK;
}

WorkerController::ThreadPrivateData f_threadPrivateData;

SYSTEM_STATUS TestCreateThread(SYSTEMUTIL_THR_Thread_t * thread,
        const char *thread_name,
        void *(*start_routine) (void *arg), void *arg,
        SYSTEMUTIL_CTX_Context ctx)
{
    f_threadPrivateData = *((WorkerController::ThreadPrivateData *)arg);

    return SYSTEMUTIL_STATUS_OK;
}


class TEST_GROUP_CppUTestGroupWorkerController * workerControllerTestInstance;

TEST_GROUP(WorkerController)
{
    WorkerController * worker_controller ;
    bool m_playback_ready;
    AVCU_API_SESSION_EVENT * m_data_callback_event;
    bool m_retrieve_decrypt_params_called;
    unsigned char m_decryptBuffer[32];

    void setup()
    {
        worker_controller = new WorkerController();
        m_playback_ready = false;
        m_data_callback_event = NULL;
        m_retrieve_decrypt_params_called = false;
        workerControllerTestInstance = this;
    }
    void teardown()
    {
        if (worker_controller) {
            delete worker_controller;
        }

        if (m_data_callback_event) {
            delete m_data_callback_event;
        }

        RESET_FAKE( SYSTEMITC_API_Init);
        RESET_FAKE( SYSTEMITC_API_CreateEventQueue);

        RESET_FAKE(SYSTEMUTIL_THR_Init);
        RESET_FAKE(SYSTEMUTIL_THR_InitThreadParamFromConfigFile);
        RESET_FAKE(SYSTEMUTIL_THR_Create);
        RESET_FAKE(SYSTEMITC_API_DeleteEventQueue);
        RESET_FAKE(SYSTEMITC_API_Term);
        RESET_FAKE(SYSTEMUTIL_THR_Join);
        RESET_FAKE(SYSTEMUTIL_THR_Term);

        RESET_FAKE(SYSTEMITC_API_PostEvent);

    }

    void call_and_check_start()
    {
        SYSTEMITC_API_Init_fake.return_val = SYSTEMITC_OK;
        SYSTEMITC_API_CreateEventQueue_fake.custom_fake = TestCreateEventQueue;

        SYSTEMUTIL_THR_Init_fake.return_val = SYSTEMUTIL_STATUS_OK;
        SYSTEMUTIL_THR_InitThreadParamFromConfigFile_fake.custom_fake = TestInitThread;
        SYSTEMUTIL_THR_Create_fake.custom_fake = TestCreateThread;
        worker_controller->start();

        
        CHECK_EQUAL(1, SYSTEMITC_API_Init_fake.call_count);
        CHECK_EQUAL(1, SYSTEMITC_API_CreateEventQueue_fake.call_count);
        CHECK_EQUAL(1, SYSTEMUTIL_THR_Init_fake.call_count);
        CHECK_EQUAL(1, SYSTEMUTIL_THR_InitThreadParamFromConfigFile_fake.call_count);
        CHECK_EQUAL(1, SYSTEMUTIL_THR_Create_fake.call_count);
        POINTERS_EQUAL(f_threadPrivateData.p_itc_queue, 
                (worker_controller->*get(AccessThreadPrivateData())).p_itc_queue);
        POINTERS_EQUAL(f_threadPrivateData.p_worker_controller, worker_controller);
    }

    void set_fakes_for_stop()
    {
        SYSTEMITC_API_DeleteEventQueue_fake.custom_fake = TestDeleteEventQueue;
        SYSTEMITC_API_Term_fake.return_val = SYSTEMITC_OK;

        SYSTEMUTIL_THR_Join_fake.custom_fake = TestJoinThread;
        SYSTEMUTIL_THR_Term_fake.return_val = SYSTEMUTIL_STATUS_OK;

    }

    void check_stop_completed()
    {
        CHECK_EQUAL(1, SYSTEMUTIL_THR_Join_fake.call_count);
        CHECK_EQUAL(1, SYSTEMUTIL_THR_Term_fake.call_count);
        CHECK_EQUAL(1, SYSTEMITC_API_DeleteEventQueue_fake.call_count);
        CHECK_EQUAL(1, SYSTEMITC_API_Term_fake.call_count);
    }

    unsigned char *  retrieve_decrypt_params_for_buffer(
            unsigned char * decryptBuffer,
            unsigned long * dataLength)
    {
        if (decryptBuffer == m_decryptBuffer) {
            m_retrieve_decrypt_params_called = true;
        }
        return NULL;
    }

};


TEST(WorkerController, stop_tidies_up_resources)
{

    call_and_check_start();

    set_fakes_for_stop();

    worker_controller->stop();

    check_stop_completed();
}


TEST(WorkerController, dtor_tidies_up_resources)
{
    call_and_check_start();

    set_fakes_for_stop();

    delete worker_controller;

    check_stop_completed();

    worker_controller = NULL;
 
}


TEST(WorkerController, pending_data_request_stores_event)
{
    WorkerController::ITC_PendingDataRequestPayload payload;

    payload.event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    payload.event.payload.requestSamples.formatVersion = 1;
    payload.event.payload.requestSamples.requestId = 1;
    payload.event.payload.requestSamples.numSamples = 10;
    payload.event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    payload.event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    payload.event.payload.requestSamples.payload.V1.metadataSegmentOffset = 512;
    payload.event.payload.requestSamples.payload.V1.metadataEntryLength = 128;

    POINTERS_EQUAL(NULL, worker_controller->*get(AccessPendingDataRequest()));

    worker_controller->handle_pending_data_request(&payload);

    MEMCMP_EQUAL(&(payload.event), worker_controller->*get(AccessPendingDataRequest()), sizeof(AVCU_API_SESSION_EVENT));
}


