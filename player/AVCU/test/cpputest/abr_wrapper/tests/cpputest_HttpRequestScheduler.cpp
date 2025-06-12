#include "abr_wrapper_http_request_scheduler.hpp"
#include "avcu_api.h"

extern "C" {

#include "http_api.fff.h"
#include "avcu_config.fff.h"
};

#include "CppUTest/TestHarness.h"

#define TEST_PRIORITY_HIGH 100
#define TEST_PRIORITY_LOW  1

TEST_GROUP(HttpRequestSchedulerSetup)
{
    void setup()
    {
        RESET_FAKE(HTTP_API_Init);
        RESET_FAKE(HTTP_API_Term);
        RESET_FAKE(HTTP_API_ASYNC_Init);
        RESET_FAKE(HTTP_API_ASYNC_Term);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);
        RESET_FAKE(HTTP_API_ASYNC_DestroyQueue);
        RESET_FAKE(HTTP_API_ASYNC_ResetQueue);
        RESET_FAKE(HTTP_API_Setopt);
        RESET_FAKE(HTTP_API_GetInfo);

        HTTP_API_Init_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_Term_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_ASYNC_Init_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_Term_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_CreateQueue_fake.return_val          = (void*)0xABABABAB;
        HTTP_API_ASYNC_ResetQueue_fake.return_val         = HTTP_API_E_OK;
        HTTP_API_ASYNC_DestroyQueue_fake.return_val         = HTTP_API_E_OK;
        HTTP_API_Setopt_fake.return_val                     = HTTP_API_E_OK;
        HTTP_API_GetInfo_fake.return_val                    = HTTP_API_E_OK;
    }
};


TEST(HttpRequestSchedulerSetup, it_should_setup_and_cleanup_interaction_with_http_client)
{
    {
        AbrWrapper::HttpRequestScheduler();
    }
    CHECK_EQUAL(1, HTTP_API_Init_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_Init_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_ASYNC_CreateQueue_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_Term_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_ASYNC_Term_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_ASYNC_ResetQueue_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_ASYNC_DestroyQueue_fake.call_count);
    CHECK_EQUAL(HTTP_API_ASYNC_CreateQueue_fake.return_val, HTTP_API_ASYNC_DestroyQueue_fake.arg0_val);
};


TEST_GROUP(HttpRequestScheduling)
{
    AbrWrapper::HttpRequestScheduler *scheduler;
    AbrWrapper::HttpRequest          *request;

    void setup() {
        scheduler = 0;
        request = 0;
        RESET_FAKE(HTTP_API_Init);
        RESET_FAKE(HTTP_API_Term);
        RESET_FAKE(HTTP_API_ASYNC_Init);
        RESET_FAKE(HTTP_API_ASYNC_Term);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);
        RESET_FAKE(HTTP_API_SessionCreate);
        RESET_FAKE(HTTP_API_SessionDestroy);
        RESET_FAKE(HTTP_API_ASYNC_Perform);
        RESET_FAKE(HTTP_API_ASYNC_CancelDownload);

        HTTP_API_Init_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_Term_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_ASYNC_Init_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_Term_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_CreateQueue_fake.return_val          = (void*)0xABABABBB;
        HTTP_API_ASYNC_DestroyQueue_fake.return_val         = HTTP_API_E_OK;
        HTTP_API_SessionCreate_fake.return_val              = (void*)0xBBBBBBCC;
        HTTP_API_Setopt_fake.return_val                     = HTTP_API_E_OK;
        HTTP_API_GetInfo_fake.return_val                    = HTTP_API_E_OK;

        AVCU_CONFIG_UseArbiter_fake.return_val              = true;

        scheduler = new AbrWrapper::HttpRequestScheduler();
    }

    void teardown() {
        delete scheduler;
        delete request;
    }
};

/* For testing Arbiter in isolation (no scheduler) */
TEST_GROUP(Arbiter)
{
    AbrWrapper::Arbiter *arbiter;

    void setup() {
        RESET_FAKE(HTTP_API_Init);
        RESET_FAKE(HTTP_API_Term);
        RESET_FAKE(HTTP_API_ASYNC_Init);
        RESET_FAKE(HTTP_API_ASYNC_Term);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);
        RESET_FAKE(HTTP_API_SessionCreate);
        RESET_FAKE(HTTP_API_SessionDestroy);
        RESET_FAKE(HTTP_API_ASYNC_Perform);
        RESET_FAKE(HTTP_API_ASYNC_CancelDownload);

        HTTP_API_Init_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_Term_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_ASYNC_Init_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_Term_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_CreateQueue_fake.return_val          = (void*)0xABABABBB;
        HTTP_API_ASYNC_DestroyQueue_fake.return_val         = HTTP_API_E_OK;
        HTTP_API_SessionCreate_fake.return_val              = (void*)0xBBBBBBCC;
        HTTP_API_Setopt_fake.return_val                     = HTTP_API_E_OK;
        HTTP_API_GetInfo_fake.return_val                    = HTTP_API_E_OK;

        AVCU_CONFIG_UseArbiter_fake.return_val              = true;

        arbiter = AbrWrapper::Arbiter::getInstance();
        CHECK_FALSE(NULL == arbiter);
    }

    void teardown() {
    }
};



static void test_request_notify_callback(HTTP_API_Handle_t      *session_handle,
                                         HTTP_API_ASYNC_Event_t  event,
                                         SYSTEM_STATUS           status,
                                         void                   *user_data)
{
    session_handle = NULL;
    event = (HTTP_API_ASYNC_Event_t)0;
    status = 0;
    user_data = NULL;
}


static size_t test_request_write_callback(char* buffer, size_t size, size_t nitems, void* outstream)
{
    buffer = NULL;
    size = 0;
    nitems = 0;
    outstream = 0;
    return 0;
}

static size_t test_request_header_callback(const char* buffer, size_t size, size_t nitems, void* outstream)
{
    size = 0;
    nitems = 0;
    outstream = 0;
    return 0;
}

static  AbrWrapper::HttpRequest* add_arbiter_request(AbrWrapper::Arbiter *arbiter, void* user_data, uint32_t priority)
{
    SYSTEM_STATUS stat;
    static uint32_t http_handle = 1;
    uint32_t parent;

    RESET_FAKE(HTTP_API_ASYNC_Perform);

    HTTP_API_SessionCreate_fake.return_val = (void *)((intptr_t)http_handle++);

    AbrWrapper::HttpRequest *high_request = new AbrWrapper::HttpRequest(&parent,
            test_request_header_callback, test_request_write_callback, HTTP_REQUEST_BUFFER_SIZE);

    stat = arbiter->add_request((void*)0xAAAAAAAA,
                                HTTP_API_SessionCreate_fake.return_val,
                                test_request_notify_callback,
                                user_data,
                                priority);
    CHECK_EQUAL(AVCU_API_STATUS_OK, stat);

    /* The new request should always be initiated right away, but it may have to wait once data arrives */
    CHECK_EQUAL(1,                                          HTTP_API_ASYNC_Perform_fake.call_count);
    CHECK_EQUAL((void*)0xAAAAAAAA,                          HTTP_API_ASYNC_Perform_fake.arg0_val);
    CHECK_EQUAL(HTTP_API_SessionCreate_fake.return_val,     HTTP_API_ASYNC_Perform_fake.arg1_val);
    LONGS_EQUAL(test_request_notify_callback,               HTTP_API_ASYNC_Perform_fake.arg2_val);
    CHECK_EQUAL(user_data,                                  HTTP_API_ASYNC_Perform_fake.arg3_val);

    return high_request;
}

TEST(HttpRequestScheduling, it_should_allow_to_schedule_a_request_and_cancel_it)
{
    int parent;
    void *req_handle;
    AbrWrapper::HttpRequest request((void*)&parent,
                                    test_request_header_callback,
                                    test_request_write_callback);

    scheduler->schedule_request(&request, test_request_notify_callback, (void*)0xABCABCDD, TEST_PRIORITY_HIGH, &req_handle);
    CHECK_EQUAL(1, HTTP_API_ASYNC_Perform_fake.call_count);
    CHECK_EQUAL(HTTP_API_ASYNC_CreateQueue_fake.return_val, HTTP_API_ASYNC_Perform_fake.arg0_val);
    CHECK_EQUAL(HTTP_API_SessionCreate_fake.return_val,     HTTP_API_ASYNC_Perform_fake.arg1_val);
    LONGS_EQUAL(test_request_notify_callback,               HTTP_API_ASYNC_Perform_fake.arg2_val);
    CHECK_EQUAL((void*)0xABCABCDD,                          HTTP_API_ASYNC_Perform_fake.arg3_val);

    scheduler->cancel_request(&request);
    CHECK_EQUAL(1, HTTP_API_ASYNC_CancelDownload_fake.call_count);
    CHECK_EQUAL(HTTP_API_ASYNC_CreateQueue_fake.return_val, HTTP_API_ASYNC_CancelDownload_fake.arg0_val);
    CHECK_EQUAL(HTTP_API_SessionCreate_fake.return_val,     HTTP_API_ASYNC_CancelDownload_fake.arg1_val);
};


TEST_GROUP(HttpRequestLifeCycle)
{
    void setup() {
        RESET_FAKE(HTTP_API_SessionCreate);
        RESET_FAKE(HTTP_API_SessionDestroy);
        RESET_FAKE(HTTP_API_Setopt);
        RESET_FAKE(HTTP_API_GetInfo);
        HTTP_API_SessionCreate_fake.return_val = (void*)0xBBCCBBCCu;
        HTTP_API_Setopt_fake.return_val        = HTTP_API_E_OK;
        HTTP_API_GetInfo_fake.return_val       = HTTP_API_E_OK;
    }
};


TEST(HttpRequestLifeCycle, It_should_not_create_resource_leak)
{
    {
        int parent;
        AbrWrapper::HttpRequest request(&parent,
                                        test_request_header_callback,
                                        test_request_write_callback);
    }

    CHECK_EQUAL(1, HTTP_API_SessionCreate_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_SessionDestroy_fake.call_count);
    CHECK_EQUAL(HTTP_API_SessionCreate_fake.return_val, HTTP_API_SessionDestroy_fake.arg0_val);
};

TEST(HttpRequestLifeCycle, request_tracks_usage)
{
    int parent;
    AbrWrapper::HttpRequest request(&parent,
                                    test_request_header_callback,
                                    test_request_write_callback);

    // Increment the usage count on the request
    request.set_in_use(true);
    CHECK_TRUE(request.is_in_use());
    request.set_in_use(true);
    CHECK_TRUE(request.is_in_use());
    request.set_in_use(false);
    CHECK_TRUE(request.is_in_use());
    request.set_in_use(false);
    CHECK_FALSE(request.is_in_use());
    // Decrement again, check we're still not in use
    request.set_in_use(false);
    CHECK_FALSE(request.is_in_use());
    // Increment again and we should be in use again
    request.set_in_use(true);
    CHECK_TRUE(request.is_in_use());
}

TEST(HttpRequestScheduling, it_adds_arbiter_request)
{
    uint32_t high_request_handle = 0xAAAAAAAA;
    uint32_t low_request_handle = 0xBBBBBBBB;
    AbrWrapper::Utils::Condition cond;
    int parent;
    void *req_handle;

    AbrWrapper::Arbiter *arbiter = AbrWrapper::Arbiter::getInstance();
    CHECK_FALSE(NULL == arbiter);

    scheduler->set_arbiter(arbiter);

    HTTP_API_SessionCreate_fake.return_val = (void*)((intptr_t)low_request_handle);

    /* Create high & low priority request via HTTP request scheduler */
    AbrWrapper::HttpRequest low_request((void*)&parent,
                                        test_request_header_callback,
                                        test_request_write_callback);
    CHECK_EQUAL(AVCU_API_STATUS_OK, scheduler->schedule_request(&low_request, test_request_notify_callback, (void*)0xD1, TEST_PRIORITY_LOW, &req_handle));

    HTTP_API_SessionCreate_fake.return_val = (void*)((intptr_t)high_request_handle);

    AbrWrapper::HttpRequest high_request((void*)&parent,
                                         test_request_header_callback,
                                         test_request_write_callback);
    CHECK_EQUAL(AVCU_API_STATUS_OK, scheduler->schedule_request(&high_request, test_request_notify_callback, (void*)0xD2, TEST_PRIORITY_HIGH, &req_handle));

    /* Arbiter should know about the requests and respond to wait checks accordingly */
    CHECK_EQUAL(true, arbiter->wait_on_request(&low_request, &cond));
    CHECK_EQUAL(false, arbiter->wait_on_request(&high_request, &cond));

    CHECK_EQUAL(AVCU_API_STATUS_OK, scheduler->cancel_request(&high_request));

    CHECK_EQUAL(false, arbiter->wait_on_request(&low_request, &cond));

    CHECK_EQUAL(AVCU_API_STATUS_OK, scheduler->cancel_request(&low_request));

    arbiter->request_complete(&high_request);
    arbiter->request_complete(&low_request);
}

TEST(Arbiter, it_can_add_request_and_cancel_it)
{
    AbrWrapper::HttpRequest *request = add_arbiter_request(arbiter, (void*)0xD1, TEST_PRIORITY_HIGH);

    CHECK_EQUAL(AVCU_API_STATUS_OK, arbiter->cancel_request((void*)0xAAAAAAAA, HTTP_API_SessionCreate_fake.return_val));

    /* Arbiter should call into HTTP to cancel the request */
    CHECK_EQUAL(1,                                      HTTP_API_ASYNC_CancelDownload_fake.call_count)
    CHECK_EQUAL((void*)0xAAAAAAAA,                      HTTP_API_ASYNC_CancelDownload_fake.arg0_val);
    CHECK_EQUAL(HTTP_API_SessionCreate_fake.return_val, HTTP_API_ASYNC_CancelDownload_fake.arg1_val);

    arbiter->request_complete(request);
    delete request;

    request = add_arbiter_request(arbiter, (void*)0xD1, TEST_PRIORITY_HIGH);

    /* Try to cancel request with HTTP_API_ASYNC_CancelDownload failing - should fail */
    HTTP_API_ASYNC_CancelDownload_fake.return_val = HTTP_API_E_INTERNAL_ERROR;
    CHECK_EQUAL(AVCU_API_STATUS_FAILURE, arbiter->cancel_request((void*)0xAAAAAAAB, HTTP_API_SessionCreate_fake.return_val));
    arbiter->request_complete(request);

    delete request;
}

TEST(Arbiter, it_can_determine_whether_to_wait_on_request)
{
    AbrWrapper::Utils::Condition cond;

    AbrWrapper::HttpRequest *high_request_1 = add_arbiter_request(arbiter, (void*)0xD1, TEST_PRIORITY_HIGH);

    /* No other request, shouldn't have to wait */
    CHECK_EQUAL(false, arbiter->wait_on_request(high_request_1, &cond));

    AbrWrapper::HttpRequest *low_request = add_arbiter_request(arbiter, (void*)0xD2, TEST_PRIORITY_LOW);

    /* New request is at a lower priority, should have to wait */
    CHECK_EQUAL(true, arbiter->wait_on_request(low_request, &cond));

    /* Add a new high priority request and both high priority requests should be allowed to compete */
    AbrWrapper::HttpRequest *high_request_2 = add_arbiter_request(arbiter, (void*)0xD3, TEST_PRIORITY_HIGH);
    CHECK_EQUAL(false, arbiter->wait_on_request(high_request_1, &cond));
    CHECK_EQUAL(false, arbiter->wait_on_request(high_request_2, &cond));

    /* Complete high priority requests, low priory request should not have to wait */
    arbiter->request_complete(high_request_1);
    arbiter->request_complete(high_request_2);
    CHECK_EQUAL(false, arbiter->wait_on_request(low_request, &cond));

    arbiter->request_complete(low_request);

    delete high_request_1;
    delete high_request_2;
    delete low_request;
}
