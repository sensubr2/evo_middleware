#include "abr_wrapper_http_manager.hpp"
#include "abr_wrapper_http_request_scheduler.hpp" /* For Arbiter */
#include "abr_wrapper_cache_manager.hpp" /* For CacheManager */
#include "abr_wrapper_worker_controller.hpp" /* For CacheManager event decoding */
#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include "CacheFileSystemAccessorImpl.hpp" /* For CacheManager */
#include "http_api.fff.h"
#include "abr_api.fff.h"
#include "systemutil_api.fff.h"
#include "systemitc_api.fff.h"

#include "avcu_config.fff.h"

#include "avcu_api.h"
#include "avcu_mem.h"
#include "abr_wrapper_session_interface.hpp"

#include <vector>

#define CACHE_DIR "A:\\DL\\Asset01"

template<typename Tag, typename Tag::type M>
struct AccessPrivates {
    friend typename Tag::type get(Tag) {
        return M;
    }
};

struct Sem_cancel_request {
    typedef AbrWrapper::Utils::Semaphore AbrWrapper::HttpManager::*type;
    friend type get(Sem_cancel_request);
};

struct Request_state {
    typedef AbrWrapper::HTTP_TRANSFER_STATE AbrWrapper::HttpManager::*type;
    friend type get(Request_state );
};


template struct AccessPrivates<Sem_cancel_request, &AbrWrapper::HttpManager::m_sem_cancel_request>;
template struct AccessPrivates<Request_state , &AbrWrapper::HttpManager::m_active_request_state>;

static std::vector<ABR_HTTP_TRANSFER_PIECE>  *f_received_data;
static AbrWrapper::CircularBuffer           *f_buffer;
static AbrWrapper::HttpManager              *f_http_manager;

static uint32_t Fake_AVCU_CONFIG_ArbiterGetPriority(AVCU_CONFIG_ARBITER_PRIORITY priority)
{
    uint32_t retval = 0U;

    switch (priority)
    {
        case AVCU_CONFIG_ARBITER_PRIORITY_STREAMING:
            retval = 4U;
            break;
        case AVCU_CONFIG_ARBITER_PRIORITY_DOWNLOAD:
            retval = 1U;
            break;
        default:
            FAIL("Unexpected priority type");
            break;
    }

    return retval;
}

SYSTEM_STATUS Custom_HTTP_API_ASYNC_CancelDownload(HTTP_API_ASYNC_Handle_t* handle, HTTP_API_Handle_t *ptr)
{
    f_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED, HTTP_API_E_OK);

    return HTTP_API_E_OK;
}


namespace AbrWrapper {
class TestSession : public SessionInterface {
    public:
        TestSession() {}
        ~TestSession() {}
        void disk_failure_notify(uint32_t error_code) {
            mock("TestSession").actualCall("disk_failure_notify")
                .withParameter("error_code", error_code);
    }
};
}

uint32_t f_cacheXferId;
SYSTEM_STATUS GetXferIdFromEvent(SYSTEMITC_API_QUEUE * queue, uintptr_t message, const void * payload, size_t payload_size)
{
    if (message == AbrWrapper::WorkerController::ITC_MSG_ID_CACHE_READ) {
        f_cacheXferId = ((AbrWrapper::WorkerController::ITC_Payload *)payload)->cache_read_payload.xferId;
    }

    return SYSTEMITC_OK;
}

TEST_GROUP(HttpManagerInteraction)
{
    AbrWrapper::HttpManager    *m_http_manager;
    AbrWrapper::HttpManager    *m_dash_dl_http_manager;
    AbrWrapper::CircularBuffer *m_buffer;
    AbrWrapper::CircularBuffer *m_dash_dl_buffer;
    AbrWrapper::CacheFileSystemAccessorImpl *m_fs_accessor;
    AbrWrapper::CacheManager* m_cache_manager;
    AbrWrapper::SessionInterface* m_session_iface;
    std::vector<ABR_HTTP_TRANSFER_PIECE>  m_received_data;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE m_cacheIndex;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE m_cacheData;
    AbrWrapper::int64_t_Comparator m_int64_t_Comparator;
    AbrWrapper::WorkerController m_workerController;
    bool m_cacheInReadMode;
    void setup()
    {
        RESET_FAKE(HTTP_API_SessionCreate);
        RESET_FAKE(HTTP_API_Setopt);
        RESET_FAKE(HTTP_API_ASYNC_Setopt);
        RESET_FAKE(HTTP_API_ASYNC_Perform);
        RESET_FAKE(AbrAsyncHttpDataReceived);
        RESET_FAKE(AbrAsyncHttpResponseReceived);
        RESET_FAKE(AbrAsyncTransferComplete);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondWait);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondSignal);

        RESET_FAKE(SYSTEMITC_API_Init);
        RESET_FAKE(SYSTEMITC_API_CreateEventQueue);
        RESET_FAKE(SYSTEMUTIL_THR_Init);
        RESET_FAKE(SYSTEMUTIL_THR_InitThreadParamFromConfigFile);
        RESET_FAKE(SYSTEMUTIL_THR_Create);
        RESET_FAKE(SYSTEMITC_API_DeleteEventQueue);
        RESET_FAKE(SYSTEMITC_API_Term);
        RESET_FAKE(SYSTEMUTIL_THR_Join);
        RESET_FAKE(SYSTEMUTIL_THR_Term);
        RESET_FAKE(SYSTEMITC_API_PostEvent);

        RESET_FAKE(HTTP_API_ASYNC_CancelDownload);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);


        HTTP_API_SessionCreate_fake.return_val = (void*)0xDEADBEEF;
        HTTP_API_ASYNC_CreateQueue_fake.return_val = (void*)0xABABABAB;
        HTTP_API_Setopt_fake.return_val = HTTP_API_E_OK;
        HTTP_API_ASYNC_Setopt_fake.return_val = HTTP_API_E_OK;
        HTTP_API_ASYNC_Perform_fake.return_val = HTTP_API_E_OK;

        AVCU_CONFIG_UseArbiter_fake.return_val = true;
        AVCU_CONFIG_ArbiterGetPriority_fake.custom_fake = Fake_AVCU_CONFIG_ArbiterGetPriority;
        HTTP_API_ASYNC_CancelDownload_fake.custom_fake = Custom_HTTP_API_ASYNC_CancelDownload;

        mock().installComparator("int64_t", m_int64_t_Comparator);

        m_fs_accessor = new AbrWrapper::CacheFileSystemAccessorImpl(porting::string(CACHE_DIR));

        create_http_manager();

        f_buffer = m_buffer;
        f_http_manager = m_http_manager;
        f_received_data = &m_received_data;

        SYSTEMITC_API_PostEvent_fake.custom_fake = GetXferIdFromEvent;
    }

    void teardown()
    {
        RESET_FAKE(SYSTEMUTIL_SYNC_CondWait);

        RESET_FAKE(SYSTEMITC_API_Init);
        RESET_FAKE(SYSTEMITC_API_CreateEventQueue);
        RESET_FAKE(SYSTEMUTIL_THR_Init);
        RESET_FAKE(SYSTEMUTIL_THR_InitThreadParamFromConfigFile);
        RESET_FAKE(SYSTEMUTIL_THR_Create);
        RESET_FAKE(SYSTEMITC_API_DeleteEventQueue);
        RESET_FAKE(SYSTEMITC_API_Term);
        RESET_FAKE(SYSTEMUTIL_THR_Join);
        RESET_FAKE(SYSTEMUTIL_THR_Term);
        RESET_FAKE(SYSTEMITC_API_PostEvent);

        m_received_data.clear();
        f_buffer = 0;

        delete_http_manager();


        mock().checkExpectations();
        delete m_fs_accessor;
        mock().removeAllComparatorsAndCopiers();
        mock().clear();
    }

    void create_cache_manager(bool isDownload = true)
    {
        // Expect CacheManager to open index and data files
        porting::string indexFile = porting::string(CACHE_DIR).append("\\VideoIdx.txt");
        porting::string dataFile = porting::string(CACHE_DIR).append("\\VideoDat.STR");
        // Assign pointers to the ACCESSOR_HANDLE for the files - doesn't really matter what
        m_cacheIndex = (AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE)0x1234;
        m_cacheData = (AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE)0x5678;

        mock("fs").expectOneCall("open")
            .withParameter("filename", indexFile.c_str())
            .ignoreOtherParameters()
            .andReturnValue(m_cacheIndex);

        mock("fs").expectOneCall("open")
            .withParameter("filename", dataFile.c_str())
            .ignoreOtherParameters()
            .andReturnValue(m_cacheData);

        // CacheManager will try and validate the cache, which will be empty
        mock("fs").expectOneCall("get_size")
            .withParameter("file", m_cacheData);

        // Index file is empty. This will allow cache validation to pass 
        mock("fs").expectOneCall("read")
            .withParameter("file", m_cacheIndex)
            .ignoreOtherParameters()
            .andReturnValue(0);

        // Both files then seek back to start
        int64_t offset = 0;
        mock("fs").expectOneCall("seek")
            .withParameter("file", m_cacheIndex)
            .withParameterOfType("int64_t", "offset", &offset)
            .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

        mock("fs").expectOneCall("seek")
            .withParameter("file", m_cacheData)
            .withParameterOfType("int64_t", "offset", &offset)
            .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::WRITE_ORIGIN_END);

        // Expect get_size call to update the data file offset for pause/resume use-case.
        mock("fs").expectOneCall("get_size")
            .withParameter("file", m_cacheData);

        m_cacheInReadMode = true;

        //m_fs_accessor = new AbrWrapper::CacheFileSystemAccessorImpl(porting::string(CACHE_DIR));

        // Set up FS to have no alignment constraints (as it makes it easier for the tests)
        m_fs_accessor->setAlignmentInBytes(1);
        mock("fs").expectOneCall("getAlignmentInBytes");

        m_cache_manager = new AbrWrapper::CacheManager(porting::string(CACHE_DIR),
                m_dash_dl_buffer,
                &m_workerController,
                ABR_STREAM_VIDEO,
                m_fs_accessor,
                isDownload);
    }

    void create_http_manager()
    {
        m_buffer = new AbrWrapper::CircularBuffer(50);
        m_dash_dl_buffer = new AbrWrapper::CircularBuffer(50);

        m_http_manager = new AbrWrapper::HttpManager(m_buffer);
        m_http_manager->set_abr_session((void *)0x11FEED11);
        f_http_manager = m_http_manager;

        create_cache_manager();

        m_session_iface = new AbrWrapper::TestSession();

        m_dash_dl_http_manager = new AbrWrapper::HttpManager(m_dash_dl_buffer, AbrWrapper::HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD, m_cache_manager, m_session_iface);
        m_dash_dl_http_manager->set_abr_session((void *)0x11FEED11);
    }
    void delete_http_manager()
    {
        if (m_http_manager) {

            AbrAsyncDestroyHttpContentDownload(m_http_manager);

            uint32_t value = (m_http_manager->*get(Sem_cancel_request())).get_value();
            if (value == 0U) {
                (m_http_manager->*get(Sem_cancel_request())).post();
            }
            delete m_http_manager;
            delete m_buffer;

            m_http_manager = NULL;
        }
        if (m_dash_dl_http_manager) {

            // If there has not already been a write to the CacheManager, then the
            // flush call will make it seek to the end of file ready to write any
            // data there is.
            expectCacheManagerSeekToEndOnWriteAfterRead();

            // Expect CacheManager to close index and data files
            mock("fs").expectNCalls(2, "close")
                .ignoreOtherParameters();

            AbrAsyncDestroyHttpContentDownload(m_dash_dl_http_manager);

            uint32_t value = (m_dash_dl_http_manager->*get(Sem_cancel_request())).get_value();
            if (value == 0U) {
                (m_dash_dl_http_manager->*get(Sem_cancel_request())).post();
            }
            delete m_dash_dl_http_manager;
            // Cache manager has to go before the download circular buffer, since it will
            // flush any existing cache entries from buffer to disk
            delete m_cache_manager;
            delete m_session_iface;
            delete m_dash_dl_buffer;

            m_dash_dl_http_manager = NULL;
        }
    }

    /* Argument request_url has default value NULL in which case a default string will be used as URL */
    void issue_request(AbrWrapper::HttpManager *l_http_manager, OBJECT_TYPE type, const char *request_url=NULL, uint32_t range_start=0, uint32_t range_size=0, const char* refId=NULL)
    {
        DOWNLOAD_REQUEST_DETAIL * request = static_cast<DOWNLOAD_REQUEST_DETAIL *>(calloc(1, sizeof(DOWNLOAD_REQUEST_DETAIL)));;

        request->context = (void *)0x1234;
        if(NULL == request_url)
        {
            request->objectUrl = "test URL string";
        }
        else
        {
            request->objectUrl = request_url;
        }

        if (NULL != refId)
        {
            request->referenceId = refId;
        }

        request->startPosition = range_start;
        request->requestSize = range_size;

        CHECK_EQUAL(ABR_ASYNC_ACTION_PENDING, l_http_manager->issue_http_request(type, request));

        free(request);
    }

    void expectCacheManagerSeekToEndOnWriteAfterRead(void)
    {
        if (m_cacheInReadMode) {
            static int64_t expOffset = 0LL;
            mock("fs").expectOneCall("seek")
                .withParameter("file", m_cacheData)
                .withParameterOfType("int64_t", "offset", &expOffset)
                .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::WRITE_ORIGIN_END);
            mock("fs").expectOneCall("seek")
                .withParameter("file", m_cacheIndex)
                .withParameterOfType("int64_t", "offset", &expOffset)
                .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::WRITE_ORIGIN_END);

            m_cacheInReadMode = false;
        }
    }

};

void CheckAbrAsyncHttpDataReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status)
{
    if (objectData) {
        f_received_data->push_back(*objectData);
    }
}

SYSTEM_STATUS ReleaseDataOnCondWait(SYSTEMUTIL_SYNC_Cond_t* cond, SYSTEMUTIL_THR_Mutex_t* mutex)
{
    f_buffer->release_content(f_received_data->front().data, f_received_data->front().dataByteCount);
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS CancelRequestOnCondWait(SYSTEMUTIL_SYNC_Cond_t* cond, SYSTEMUTIL_THR_Mutex_t* mutex)
{
    f_http_manager->cancel_http_request();
    return SYSTEMUTIL_STATUS_OK;
}

static size_t test_request_write_callback(char* buffer, size_t size, size_t nitems, void* outstream)
{
    return 0;
}
static size_t test_request_header_callback(const char* buffer, size_t size, size_t nitems, void* outstream)
{
    return 0;
}


static void test_request_notify_callback(HTTP_API_Handle_t      *session_handle,
                                         HTTP_API_ASYNC_Event_t  event,
                                         SYSTEM_STATUS           status,
                                         void                   *user_data)
{
}


TEST(HttpManagerInteraction, create_a_transfer)
{
    issue_request(m_http_manager, MEMORY_POOL);

    // Stick in the checks of the API options that have been set
    CHECK_EQUAL(10, HTTP_API_Setopt_fake.call_count);
    CHECK_EQUAL(1, HTTP_API_ASYNC_Perform_fake.call_count);

    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

    issue_request(m_http_manager, INTERMEDIATE_BUFFER);

    // Stick in the checks of the API options that have been set
    // HttpRequest instance is reused rather than being created fresh so we have
    // fewer Setopt calls made.
    CHECK_EQUAL(13, HTTP_API_Setopt_fake.call_count);
    CHECK_EQUAL(2, HTTP_API_ASYNC_Perform_fake.call_count);

}

TEST(HttpManagerInteraction, write_callback_needs_to_copy_data_out_of_the_buffer)
{
    unsigned char test_data[40];

    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;

    for (int i = 0; i < 40; i++) {
        test_data[i] = i;
    }

    issue_request(m_http_manager, MEMORY_POOL);
    m_http_manager->http_async_write_callback(test_data, 10, 4);

    for (int i = 0; i < 40; i++) {
        test_data[i] = 40 - i;
    }

    CHECK_EQUAL(1, m_received_data.size());
    CHECK_EQUAL(40, m_received_data.at(0).dataByteCount);
    for (int i = 0; i < 40; i++) {
        CHECK_EQUAL(i, m_received_data.at(0).data[i]);
    }

}

TEST(HttpManagerInteraction, transfers_are_paused_when_buffer_is_full)
{
    unsigned char test_data[40];

    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;
    SYSTEMUTIL_SYNC_CondWait_fake.custom_fake = ReleaseDataOnCondWait;

    for (int i = 0; i < 40; i++) {
        test_data[i] = 40 - i;
    }

    issue_request(m_http_manager, MEMORY_POOL);
    CHECK_EQUAL(30, m_http_manager->http_async_write_callback(test_data, 10, 3));
    CHECK_EQUAL(10, m_http_manager->http_async_write_callback(&test_data[30], 10, 1));
    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

    CHECK_EQUAL(2, m_received_data.size());
    CHECK_EQUAL(2, AbrAsyncHttpDataReceived_fake.call_count);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_IO_PENDING, AbrAsyncHttpDataReceived_fake.arg4_val);

    for (int i = 0; i < 40; i++) {
        test_data[i] = i;
    }

    CHECK_EQUAL(30, m_received_data.at(0).dataByteCount);
    CHECK_EQUAL(10, m_received_data.at(1).dataByteCount);
    for (int i = 0; i < 30; i++) {
        CHECK_EQUAL(40 - i, m_received_data.at(0).data[i]);
    }
    for (int i = 30; i < 40; i++) {
        CHECK_EQUAL(40 - i, m_received_data.at(1).data[i-30]);
    }

    // Not enough space for another 40 bytes of data
    issue_request(m_http_manager, MEMORY_POOL);
    CHECK_EQUAL(40, m_http_manager->http_async_write_callback(test_data, 10, 4));

    CHECK_EQUAL(4, m_received_data.size());
    CHECK_EQUAL(6, AbrAsyncHttpDataReceived_fake.call_count);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE, AbrAsyncHttpDataReceived_fake.arg4_history[2]);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_IO_PENDING,        AbrAsyncHttpDataReceived_fake.arg4_history[3]);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME, AbrAsyncHttpDataReceived_fake.arg4_history[4]);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_IO_PENDING,        AbrAsyncHttpDataReceived_fake.arg4_val);
    CHECK_EQUAL(10, m_received_data.at(2).dataByteCount);
    for (int i = 0; i < 10; i++) {
        CHECK_EQUAL(i, m_received_data.at(2).data[i]);
    }
    CHECK_EQUAL(30, m_received_data.at(3).dataByteCount);
    for (int i = 10; i < 40; i++) {
        CHECK_EQUAL(i, m_received_data.at(3).data[i-10]);
    }
}

TEST(HttpManagerInteraction, trigger_an_update_notification)
{
    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;

    HTTP_API_TriggerWriteCallback_fake.return_val = HTTP_API_E_OK;

    // Can't force an update without an active request
    CHECK_EQUAL(ABR_ASYNC_ACTION_INVALID_HANDLE, m_http_manager->force_data_update_notification());

    issue_request(m_http_manager, MEMORY_POOL);

    CHECK_EQUAL(ABR_ASYNC_ACTION_PENDING, m_http_manager->force_data_update_notification());

    CHECK_EQUAL((void *)0xDEADBEEF, HTTP_API_TriggerWriteCallback_fake.arg0_val);
    CHECK_EQUAL(HTTP_API_ACTIVATE_TRIGGER, HTTP_API_TriggerWriteCallback_fake.arg1_val);

    RESET_FAKE(HTTP_API_TriggerWriteCallback);
}

TEST(HttpManagerInteraction, check_parsing_and_retrieval_of_response_header)
{
    issue_request(m_http_manager, INTERMEDIATE_BUFFER);

    // Return value != 0, so the request doesn’t get cancelled.
    AbrAsyncHttpResponseReceived_fake.return_val = 1u;

    std::string * header = new std::string("Content-Length: 1234\r\n");

    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    header->replace(header->begin(), header->end(),"Connection:keep-alive\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    header->replace(header->begin(), header->end(),"Content-Type: application/x-www-form-urlencoded\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    header->replace(header->begin(), header->end(),"Host: \tThis is my host name\t  \t\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    header->replace(header->begin(), header->end(),"Accept: text/plain\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    header->replace(header->begin(), header->end(),"\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));

    delete header;

    CHECK_EQUAL(1, AbrAsyncHttpResponseReceived_fake.call_count);

    const char * parsed_response;
    CHECK_EQUAL(ABR_HEADER_PRESENT, m_http_manager->get_response_header("Content-Length", &parsed_response));
    STRCMP_EQUAL("1234", parsed_response);
    CHECK_EQUAL(ABR_HEADER_PRESENT, m_http_manager->get_response_header("Host", &parsed_response));
    STRCMP_EQUAL("This is my host name", parsed_response);
    CHECK_EQUAL(ABR_HEADER_MISSING, m_http_manager->get_response_header("Banana", &parsed_response));
}

TEST(HttpManagerInteraction, dtor_should_cancel_active_requests)
{
    delete_http_manager();
    create_http_manager();

    issue_request(m_http_manager, INTERMEDIATE_BUFFER);

    delete_http_manager();

    LONGS_EQUAL(0, AbrAsyncTransferComplete_fake.call_count);

    CHECK_EQUAL(1, HTTP_API_ASYNC_CancelDownload_fake.call_count);
    CHECK_EQUAL(HTTP_API_ASYNC_CreateQueue_fake.return_val, HTTP_API_ASYNC_CancelDownload_fake.arg0_val);
    CHECK_EQUAL(HTTP_API_SessionCreate_fake.return_val,     HTTP_API_ASYNC_CancelDownload_fake.arg1_val);

    create_http_manager();
}

TEST(HttpManagerInteraction, callbacks_only_made_when_session_is_valid)
{
    AbrAsyncDestroyHttpContentDownload(m_http_manager);

    issue_request(m_http_manager, INTERMEDIATE_BUFFER);

    std::string * header = new std::string("Content-Length: 1234\r\n");

    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    header->replace(header->begin(), header->end(),"\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));

    delete header;

    LONGS_EQUAL(0, AbrAsyncHttpResponseReceived_fake.call_count);

    m_http_manager->http_async_write_callback(NULL, 10, 4);

    LONGS_EQUAL(0, AbrAsyncHttpDataReceived_fake.call_count);
}

TEST(HttpManagerInteraction, cancel_interrupts_paused_transfers_when_buffer_is_full)
{
    unsigned char test_data[40];

    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;
    SYSTEMUTIL_SYNC_CondWait_fake.custom_fake = CancelRequestOnCondWait;

    for (int i = 0; i < 40; i++) {
        test_data[i] = 40 - i;
    }

    issue_request(m_http_manager, MEMORY_POOL);
    CHECK_EQUAL(30, m_http_manager->http_async_write_callback(test_data, 10, 3));
    CHECK_EQUAL(10, m_http_manager->http_async_write_callback(&test_data[30], 10, 1));
    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

    CHECK_EQUAL(2, m_received_data.size());
    CHECK_EQUAL(2, AbrAsyncHttpDataReceived_fake.call_count);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_IO_PENDING, AbrAsyncHttpDataReceived_fake.arg4_val);

    for (int i = 0; i < 40; i++) {
        test_data[i] = i;
    }

    CHECK_EQUAL(30, m_received_data.at(0).dataByteCount);
    CHECK_EQUAL(10, m_received_data.at(1).dataByteCount);
    for (int i = 0; i < 30; i++) {
        CHECK_EQUAL(40 - i, m_received_data.at(0).data[i]);
    }
    for (int i = 30; i < 40; i++) {
        CHECK_EQUAL(40 - i, m_received_data.at(1).data[i-30]);
    }

    // Not enough space for another 40 bytes of data
    issue_request(m_http_manager, MEMORY_POOL);
    // The cancel should cause 0 bytes to be returned, which will make the
    // HTTP library signal an error back to the client. We then need to ensure
    // this error is turned into a cancel notification to the ABR library.
    CHECK_EQUAL(0, m_http_manager->http_async_write_callback(test_data, 10, 4));

    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_WRITE_ERROR);

    CHECK_EQUAL(2, m_received_data.size());
    CHECK_EQUAL(3, AbrAsyncHttpDataReceived_fake.call_count);
    CHECK_EQUAL(ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE, AbrAsyncHttpDataReceived_fake.arg4_val);

    CHECK_EQUAL(2, AbrAsyncTransferComplete_fake.call_count);
    CHECK_EQUAL(ABR_ASYNC_RESULT_CANCELLED, AbrAsyncTransferComplete_fake.arg3_val);

}

TEST(HttpManagerInteraction, cancel_signals_condition_if_transfer_is_waiting_for_space)
{
    issue_request(m_http_manager, MEMORY_POOL);

    (m_http_manager->*get(Request_state())) = AbrWrapper::HTTP_TRANSFER_PENDING_SPACE;

    m_http_manager->cancel_http_request();

    CHECK_EQUAL(0, HTTP_API_ASYNC_CancelDownload_fake.call_count);
    CHECK_EQUAL(1, SYSTEMUTIL_SYNC_CondSignal_fake.call_count);
}

size_t ResponseReceivedReturnZero(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode)
{
    return 0;
}

TEST(HttpManagerInteraction, transfer_cancelled_if_0_returned_from_ABR_response_handler_intermediate_buffer)
{
    AbrAsyncHttpResponseReceived_fake.custom_fake = ResponseReceivedReturnZero;
    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;
    issue_request(m_http_manager, INTERMEDIATE_BUFFER);

    std::string * header = new std::string("Content-Length: 1234\r\n");
    unsigned char test_data[40];

    for (int i = 0; i < 40; i++) {
        test_data[i] = i;
    }

    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));

    header->replace(header->begin(), header->end(),"\r\n");
    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // The cancel should cause 0 bytes to be returned, which will make the
    // HTTP library signal an error back to the client. This also means that
    // AbrAsyncHttpDataReceived() should not be called.
    CHECK_EQUAL(0, m_http_manager->http_async_write_callback(test_data, 10, 4));

    delete header;

    LONGS_EQUAL(1, AbrAsyncHttpResponseReceived_fake.call_count);
    LONGS_EQUAL(1, HTTP_API_ASYNC_CancelDownload_fake.call_count);
    LONGS_EQUAL(0, AbrAsyncHttpDataReceived_fake.call_count);
}


TEST(HttpManagerInteraction, transfer_cancelled_if_0_returned_from_ABR_response_handler_mem_pool)
{
    AbrAsyncHttpResponseReceived_fake.custom_fake = ResponseReceivedReturnZero;
    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;
    SYSTEMUTIL_SYNC_CondWait_fake.custom_fake = CancelRequestOnCondWait;

    issue_request(m_http_manager, MEMORY_POOL);

    std::string * header = new std::string("Content-Length: 1234\r\n");
    unsigned char test_data[40];

    for (int i = 0; i < 40; i++) {
        test_data[i] = i;
    }

    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));

    header->replace(header->begin(), header->end(),"\r\n");

    CHECK_EQUAL(header->size(), m_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // The cancel should cause 0 bytes to be returned, which will make the
    // HTTP library signal an error back to the client. This also means that
    // AbrAsyncHttpResponseReceived() should not be called.

    CHECK_EQUAL(0, m_http_manager->http_async_write_callback(test_data, 20, 4));

    delete header;

    LONGS_EQUAL(1, AbrAsyncHttpResponseReceived_fake.call_count);
    LONGS_EQUAL(1, HTTP_API_ASYNC_CancelDownload_fake.call_count);
    LONGS_EQUAL(0, AbrAsyncHttpDataReceived_fake.call_count);
}




TEST(HttpManagerInteraction, interaction_with_arbiter)
{
    uint32_t parent;
    AbrWrapper::Utils::Condition cond;

    AbrWrapper::Arbiter *arbiter = AbrWrapper::Arbiter::getInstance();
    CHECK_FALSE(NULL == arbiter);

    /* Add a high-priority (live) request via HTTP manager */
    HTTP_API_SessionCreate_fake.return_val = (void*)0xAAAAAAA0;
    issue_request(m_http_manager, MEMORY_POOL);

    /* Manually add a lower priority request to the arbiter */
    HTTP_API_SessionCreate_fake.return_val =  (void*)0xAAAAAAA1;
    AbrWrapper::HttpRequest *manual_low_request = new AbrWrapper::HttpRequest(&parent,
            test_request_header_callback, test_request_write_callback, HTTP_REQUEST_BUFFER_SIZE);

    CHECK_EQUAL(AVCU_API_STATUS_OK,
                arbiter->add_request((void*)0xAAAAAAAA,
                                     HTTP_API_SessionCreate_fake.return_val,
                                     test_request_notify_callback,
                                     (void*)0xD1,
                                     1U));

    /* Lower priority request should have to wait, since HTTP manager should
       have added higher priority request to the arbiter */
    CHECK_EQUAL(true, arbiter->wait_on_request(manual_low_request, &cond));

    /* End live request, low priority request should be allowed to run */
    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);
    CHECK_EQUAL(false, arbiter->wait_on_request(manual_low_request, &cond));

    /* Have another live request come and go and make sure low priority request can still run after */
    HTTP_API_SessionCreate_fake.return_val =  (void*)0xAAAAAAA2;
    issue_request(m_http_manager, MEMORY_POOL);
    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);
    CHECK_EQUAL(false, arbiter->wait_on_request(manual_low_request, &cond));

    /* Ensure low priority request is asked to wait again if new live priority request is active */
    HTTP_API_SessionCreate_fake.return_val =  (void*)0xAAAAAAA3;
    issue_request(m_http_manager, MEMORY_POOL);
    CHECK_EQUAL(true, arbiter->wait_on_request(manual_low_request, &cond));
    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

    arbiter->request_complete(manual_low_request);
    arbiter->releaseInstance();

    delete manual_low_request;
}

TEST(HttpManagerInteraction, arbiter_suspend_dash_dl_timeout_when_blocked_by_arbiter)
{
    AbrWrapper::Utils::Condition cond;

    AbrWrapper::Arbiter *arbiter = AbrWrapper::Arbiter::getInstance();
    CHECK_FALSE(NULL == arbiter);

    /* Add a high-priority (live) request via HTTP manager */
    HTTP_API_SessionCreate_fake.return_val = (void*)0xAAAAAAA0;
    issue_request(m_http_manager, MEMORY_POOL);

    /* Manually add a tcr request to the arbiter */
    HTTP_API_SessionCreate_fake.return_val = (void*)0xAAAAAAA1;

    int64_t file_start = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    issue_request(m_dash_dl_http_manager, MEMORY_POOL);

    /* Lower priority request should have to wait, since HTTP manager should
       have added higher priority request to the arbiter */
    CHECK_EQUAL(true, arbiter->wait_on_request(m_dash_dl_http_manager->get_active_request(), &cond));

    /* End live request, low priority request should be allowed to run */
    m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);
    CHECK_EQUAL(false, arbiter->wait_on_request(m_dash_dl_http_manager->get_active_request(), &cond));

    arbiter->request_complete(m_dash_dl_http_manager->get_active_request());
    arbiter->releaseInstance();
}


void DashDLAbrAsyncHttpDataReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status)
{
    f_http_manager->free_objects(MEMORY_POOL, objectData, 1);
}

// Check that a dash download session type will use a CacheManager instance to write downloaded
// fragment data to disk. The abr_wrapper test executable contains a test implementation of a
// file system accessor class, which uses the CppUMock framework to check the calls being made
// from the CacheManager class.
TEST(HttpManagerInteraction, dash_download_session_writes_successful_http_transfers_to_disk)
{
    unsigned char test_data[40];
    std::string * header = new std::string("\r\n");

    mock().strictOrder();

    AbrAsyncHttpResponseReceived_fake.return_val = 1;
    AbrAsyncHttpDataReceived_fake.custom_fake = DashDLAbrAsyncHttpDataReceived;
    f_http_manager = m_dash_dl_http_manager;
    // Test transfer of an MPD file to the INTERMEDIATE_BUFFER
    // MPD file will be opened when the request is issued
    mock("fs").expectOneCall("open")
        .ignoreOtherParameters();

    issue_request(m_dash_dl_http_manager, INTERMEDIATE_BUFFER, "http://some.server.com/asset.mpd");
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // For INTERMEDIATE_BUFFER transfers the cache manager will flush the data to disk immediately
    // Retrieve some bytes
    mock("fs").expectOneCall("write")
        .withParameter("size", 30)
        .ignoreOtherParameters();
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    mock("fs").expectOneCall("close")
        .ignoreOtherParameters();
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

    // Test transfer of a data fragment to the MEMORY_POOL
    // Start a transfer
    // CacheManager will check if this entry already exists in the cache - say it doesn't
    int64_t file_start = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(-1);
    issue_request(m_dash_dl_http_manager, MEMORY_POOL);
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // Retrieve some bytes
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Cancel the transfer - the circular buffer will be cleared
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED, HTTP_API_E_OK);
    CHECK_TRUE(m_dash_dl_buffer->is_empty());
    // Start a transfer
    // CacheManager will check if this entry already exists in the cache - say it doesn't
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(-1);
    issue_request(m_dash_dl_http_manager, MEMORY_POOL);
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // Retrieve some bytes
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Fill the circular buffer - we should call the cache manager to flush to disk in
    // order to free up space in the buffer so will expect to see a write to disk here

    expectCacheManagerSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", 30)
        .ignoreOtherParameters();
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Finish the transfer - we will expect the rest of the data and an index file entry
    // to be written for file.
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);
    mock("fs").expectOneCall("write")
        .withParameter("size", 30)
        .ignoreOtherParameters();
    mock("fs").expectOneCall("write")
        .ignoreOtherParameters();

    delete header;
}

// Check that a dash download session type will react to a disk error reported by the CacheManager
// instance when writing the downloaded fragment.
TEST(HttpManagerInteraction, dash_download_session_handling_of_disk_write_errors)
{
    unsigned char test_data[40];
    std::string * header = new std::string("\r\n");
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = (AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE)0x90AB;

    mock().strictOrder();

    AbrAsyncHttpResponseReceived_fake.return_val = 1;
    AbrAsyncHttpDataReceived_fake.custom_fake = DashDLAbrAsyncHttpDataReceived;
    f_http_manager = m_dash_dl_http_manager;
    // Test transfer of an MPD file to the INTERMEDIATE_BUFFER
    // MPD file will be opened when the request is issued
    mock("fs").expectOneCall("open")
        .ignoreOtherParameters()
        .andReturnValue(mpdFile);

    issue_request(m_dash_dl_http_manager, INTERMEDIATE_BUFFER, "http://some.server.com/asset.mpd");
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // For INTERMEDIATE_BUFFER transfers the cache manager will flush the data to disk immediately
    // Retrieve some bytes
    mock("fs").expectOneCall("write")
        .withParameter("size", 30)
        .ignoreOtherParameters()
        .andReturnValue(-520);
    /* Expect no bytes to be written */
    CHECK_EQUAL(0 /* Expect no bytes to be written */, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    mock("fs").expectOneCall("close")
        .ignoreOtherParameters();

    mock("TestSession").expectOneCall("disk_failure_notify")
        .withParameter("error_code", 520);

    // HTTP library will raise HTTP_API_ASYNC_EVENT_ERROR with a HTTP_API_E_WRITE_ERROR */
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_WRITE_ERROR);

    // Test transfer of a data fragment to the MEMORY_POOL
    // Start a transfer
    // CacheManager will check if this entry already exists in the cache - say it doesn't
    int64_t file_start = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(-1);
    issue_request(m_dash_dl_http_manager, MEMORY_POOL);
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // Retrieve some bytes
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Cancel the transfer - the circular buffer will be cleared
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED, HTTP_API_E_OK);
    CHECK_TRUE(m_dash_dl_buffer->is_empty());
    // Start a transfer
    // CacheManager will check if this entry already exists in the cache - say it doesn't
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(-1);
    issue_request(m_dash_dl_http_manager, MEMORY_POOL);
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // Retrieve some bytes
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Fill the circular buffer - we should call the cache manager to flush to disk in
    // order to free up space in the buffer so will expect to see a write to disk here

    expectCacheManagerSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", 30)
        .ignoreOtherParameters()
        .andReturnValue(-333);
    CHECK_EQUAL(0, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Finish the transfer - we will expect the rest of the data and an index file entry
    // to be written for file.

    mock("TestSession").expectOneCall("disk_failure_notify")
        .withParameter("error_code", 333);

    // HTTP library will raise HTTP_API_ASYNC_EVENT_ERROR with a HTTP_API_E_WRITE_ERROR */
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_WRITE_ERROR);

    delete header;
}

TEST(HttpManagerInteraction, dash_download_does_not_get_a_cancel_on_a_timeout)
{
    unsigned char test_data[40];
    std::string * header = new std::string("\r\n");

    AbrAsyncHttpResponseReceived_fake.return_val = 1;
    AbrAsyncHttpDataReceived_fake.custom_fake = DashDLAbrAsyncHttpDataReceived;
    f_http_manager = m_dash_dl_http_manager;

    // No more entries in the cache file
    int64_t file_start = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(-1);

    issue_request(m_dash_dl_http_manager, MEMORY_POOL);
    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    // Retrieve some bytes
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    // Timeout the transfer - expect the ABR client will be notified with "SERVER_UNREACHABLE"
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_OPERATION_TIMEOUTED);
    CHECK_EQUAL(1, AbrAsyncTransferComplete_fake.call_count);
    CHECK_EQUAL(ABR_ASYNC_RESULT_SERVER_UNREACHABLE, AbrAsyncTransferComplete_fake.arg3_val);

    expectCacheManagerSeekToEndOnWriteAfterRead();

    delete header;
}

TEST(HttpManagerInteraction, dash_download_checks_for_fragment_in_cache_when_download_requested)
{
    unsigned char test_data[40];
    porting::string * header = new porting::string("\r\n");
    porting::string cachedRefId("6000 Bitrate/6000000 3 ");
    porting::string unCachedRefId("12000 Bitrate/6000000 4 ");

    delete_http_manager();

    m_buffer = new AbrWrapper::CircularBuffer(50);
    m_dash_dl_buffer = new AbrWrapper::CircularBuffer(50);

    m_http_manager = new AbrWrapper::HttpManager(m_buffer);
    m_http_manager->set_abr_session((void *)0x11FEED11);
    f_http_manager = m_http_manager;

    // Expect CacheManager to open index and data files
    porting::string indexFile = porting::string(CACHE_DIR).append("\\VideoIdx.txt");
    porting::string dataFile = porting::string(CACHE_DIR).append("\\VideoDat.STR");

    // Assign pointers to the ACCESSOR_HANDLE for the files - doesn't really matter what
    m_cacheIndex = &indexFile;
    m_cacheData = &dataFile;

    // Add entry to the cache
    m_fs_accessor->addCurrentCacheIndexEntry(m_cacheIndex, cachedRefId, 0, sizeof(test_data));
    m_fs_accessor->setFileContents(m_cacheData, test_data, sizeof(test_data));
    mock("fs").expectOneCall("open")
        .withParameter("filename", indexFile.c_str())
        .ignoreOtherParameters()
        .andReturnValue(m_cacheIndex);

    mock("fs").expectOneCall("open")
        .withParameter("filename", dataFile.c_str())
        .ignoreOtherParameters()
        .andReturnValue(m_cacheData);

    // Set up FS to have no alignment constraints (as it makes it easier for the tests)
    m_fs_accessor->setAlignmentInBytes(1);
    mock("fs").expectOneCall("getAlignmentInBytes");
    // CacheManager will try and validate the cache, which will have one valid entry
    mock("fs").expectOneCall("get_size")
        .withParameter("file", m_cacheData);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    // One more attempt to read beyond the end of the file
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(0); // EOF no more data to read

    int64_t offset = 0;
    // Both files then seek back to start
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);


    // Seek data file to the end to align to the sector boundary.
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheData)
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::WRITE_ORIGIN_END);

    // Expect get_size call to update the data file offset for pause/resume use-case.
    mock("fs").expectOneCall("get_size")
        .withParameter("file", m_cacheData);

    m_cacheInReadMode = true;

    m_cache_manager = new AbrWrapper::CacheManager(porting::string(CACHE_DIR),
            m_dash_dl_buffer,
            &m_workerController,
            ABR_STREAM_VIDEO,
            m_fs_accessor,
            true);

    m_session_iface = new AbrWrapper::TestSession();
    m_dash_dl_http_manager = new AbrWrapper::HttpManager(m_dash_dl_buffer, AbrWrapper::HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD, m_cache_manager, m_session_iface);
    m_dash_dl_http_manager->set_abr_session((void *)0x11FEED11);

    mock().strictOrder();

    AbrAsyncHttpResponseReceived_fake.return_val = 1;
    AbrAsyncHttpDataReceived_fake.custom_fake = DashDLAbrAsyncHttpDataReceived;
    f_http_manager = m_dash_dl_http_manager;

    // Check that the cache manager was called to check if the URL was present
    // If the cache manager has the URL, the HttpManager won't make a request for
    // the fragment from the HTTP library. Once the fragment has been transferred
    // the HttpManager shouldn't write it back to the CacheManager if it came
    // from there in the first place.
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    // Start a transfer to the MEMORY_POOL
    issue_request(m_dash_dl_http_manager, MEMORY_POOL, "http://some.server/asset/cached.mp4", 0, 0, cachedRefId.c_str());

    // Check that there have been no calls to the HTTP library to transfer this asset,
    // as it should have been found in the cache.
    CHECK_EQUAL(0, HTTP_API_ASYNC_Perform_fake.call_count);

    // Check that the segmentPosition field was parsed off from the reference Id
    LONGS_EQUAL(6000, m_dash_dl_http_manager->get_last_request_segment_position());

    // Call from worker controller context would be made to cache manager to transfer data
    // for this asset.
    // CacheManager will supply dummy data (since we're in a download connection) without
    // accessing the data file on disk

    m_cache_manager->DeliverDataFromCache(f_cacheXferId);

    // Check that there was nothing written back to the cache manager for the first
    // fragment
    mock().checkExpectations();

    // If the cache manager doesn't have the URL, the HttpManager will request the
    // fragment from the HTTP library as normal (and will write it to cache)

    // No more entries in the cache file (EOF - 0 bytes returned)
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(0);

    // Cache manager seeks back to the previous fragment
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters()
        .andReturnValue(0);

    // Expect 2 reads as the "backwards leftovers" will be greater than the
    // file size
    mock("fs").expectNCalls(2, "read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();
    // Cache manager attempts to read all entries from the start.
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectNCalls(1, "read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    // Start a transfer to the MEMORY_POOL
    issue_request(m_dash_dl_http_manager, MEMORY_POOL, "http://some.server/asset/notCached.mp4", 0, 0, unCachedRefId.c_str());

    CHECK_EQUAL(1, HTTP_API_ASYNC_Perform_fake.call_count);

    CHECK_EQUAL(header->size(), m_dash_dl_http_manager->http_async_header_callback(header->data(), header->size(), 1));
    CHECK_EQUAL(30, m_dash_dl_http_manager->http_async_write_callback(test_data, 10, 3));
    m_dash_dl_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

    // Check that the segmentPosition field was parsed off from the reference Id
    LONGS_EQUAL(12000, m_dash_dl_http_manager->get_last_request_segment_position());

    m_fs_accessor->addExpectedCacheIndexEntry(m_cacheIndex, unCachedRefId, sizeof(test_data), 30);

    expectCacheManagerSeekToEndOnWriteAfterRead();

    // Check the 30 bytes of new data are written and the cache entry added to the index
    mock("fs").expectOneCall("write")
        .withParameter("size", 30)
        .withParameter("file", m_cacheData)
        .ignoreOtherParameters();
    mock("fs").expectOneCall("write")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    delete header;
}


TEST(HttpManagerInteraction, dash_download_doesnt_call_scheduler_to_cancel_requests_that_were_from_cache)
{
    porting::string * header = new porting::string("\r\n");
    porting::string refId("6000 Bitrate/6000000 3 ");
    porting::string refIdNo2("12000 Bitrate/6000000 4 ");

    m_fs_accessor->addCurrentCacheIndexEntry(m_cacheIndex, refId, 0, 1000);
    m_fs_accessor->addCurrentCacheIndexEntry(m_cacheIndex, refIdNo2, 1000, 1000);

    mock().strictOrder();

    AbrAsyncHttpResponseReceived_fake.return_val = 1;
    AbrAsyncHttpDataReceived_fake.custom_fake = DashDLAbrAsyncHttpDataReceived;
    f_http_manager = m_dash_dl_http_manager;

    // Start a transfer on the dash download session from cache, but don't complete it.
    int64_t file_start = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    // Start a transfer to the MEMORY_POOL
    issue_request(m_dash_dl_http_manager, MEMORY_POOL, "http://some.server/asset/cached.mp4", 0, 0, refId.c_str());

    // Check that the segmentPosition field was parsed off from the reference Id
    LONGS_EQUAL(6000, m_dash_dl_http_manager->get_last_request_segment_position());

    // Check that there have been no calls to the HTTP library to transfer this asset,
    // as it should have been found in the cache.
    CHECK_EQUAL(0, HTTP_API_ASYNC_Perform_fake.call_count);

    // Cancel the transfer via the ABR client callbacks.
    m_dash_dl_http_manager->cancel_http_request();
    // Simlulate a message for delivery of the data being next on the queue
    // after the transfer has been cancelled - we shouldn't get any data callbacks
    // for this.
    m_cache_manager->DeliverDataFromCache(f_cacheXferId);

    CHECK_EQUAL(0, HTTP_API_ASYNC_CancelDownload_fake.call_count);
    // We will get a callback from the CacheManager instance that the transfer has
    // been cancelled, and this will be passed to the ABR client.
    LONGS_EQUAL(1, AbrAsyncTransferComplete_fake.call_count);
    LONGS_EQUAL(ABR_ASYNC_RESULT_CANCELLED, AbrAsyncTransferComplete_fake.arg3_val);

    // Start a transfer on the dash download session from cache, but don't complete it.
    // Start a transfer to the MEMORY_POOL
    issue_request(m_dash_dl_http_manager, MEMORY_POOL, "http://some.server/asset/alsocached.mp4", 0, 0, refIdNo2.c_str());

    // Check that the segmentPosition field was parsed off from the reference Id
    LONGS_EQUAL(12000, m_dash_dl_http_manager->get_last_request_segment_position());

    // Check that there have been no calls to the HTTP library to transfer this asset,
    // as it should have been found in the cache.
    CHECK_EQUAL(0, HTTP_API_ASYNC_Perform_fake.call_count);

    expectCacheManagerSeekToEndOnWriteAfterRead();

    // Destroy the HttpManager instance and check that no calls are made to cancel on the
    // HTTP library.
    delete_http_manager();

    // There should not have been another call the ABR client for this second cancel
    // as it would have occurred after the ABR client had been "decoupled" during the
    // destruction of the HttpManager instance.
    LONGS_EQUAL(1, AbrAsyncTransferComplete_fake.call_count);
    CHECK_EQUAL(0, HTTP_API_ASYNC_CancelDownload_fake.call_count);

    delete header;
}

TEST(HttpManagerInteraction, dash_playback_from_cache_reads_MPD_and_fragments_from_cache)
{
    unsigned char test_data[40];
    porting::string * header = new porting::string("\r\n");
    porting::string cachedMPD("http://some.server/asset/playlist.mpd");
    porting::string cachedRefId("6000 Bitrate/6000000 3 ");
    porting::string cachedMPDOnDisk(CACHE_DIR);
    cachedMPDOnDisk.append("\\playlist.mpd");

    mock().strictOrder();

    AbrAsyncHttpDataReceived_fake.custom_fake = CheckAbrAsyncHttpDataReceived;
    AbrAsyncHttpResponseReceived_fake.return_val = 1;

    // Create a playback cache manager
    // If there has not already been a write to the CacheManager, then the
    // flush call will make it seek to the end of file ready to write any
    // data there is.
    expectCacheManagerSeekToEndOnWriteAfterRead();

    // Expect CacheManager to close index and data files
    mock("fs").expectNCalls(2, "close")
        .ignoreOtherParameters();

    delete m_cache_manager;
    create_cache_manager(false);

    m_fs_accessor->addCurrentCacheIndexEntry(m_cacheIndex, cachedRefId, 0, sizeof(test_data));
    m_fs_accessor->setFileContents(m_cacheData, test_data, sizeof(test_data));

    AbrWrapper::HttpManager * dash_playback_http_manager = new AbrWrapper::HttpManager(m_dash_dl_buffer, AbrWrapper::HTTP_MANAGER_JOB_TYPE_DASH, m_cache_manager);
    dash_playback_http_manager->set_abr_session((void *)0x11FEED11);

    f_http_manager = dash_playback_http_manager;

    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = dash_playback_http_manager;

    m_fs_accessor->setFileContents(mpdFile , NULL, 1234, false);

    mock("fs").expectOneCall("open")
        .withParameter("filename", cachedMPDOnDisk.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(mpdFile);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", mpdFile);

    mock("fs").expectOneCall("read")
        .withParameter("file", mpdFile)
        .ignoreOtherParameters()
        .andReturnValue(1234);

    mock("fs").expectOneCall("close")
        .withParameter("file", mpdFile);

    // Check that the cache manager was called to check if the MPD file was
    // present in the cache, and that the CacheManager delivers the data for
    // the file.
    issue_request(dash_playback_http_manager, INTERMEDIATE_BUFFER, cachedMPD.c_str());

    // Check that there have been no calls to the HTTP library to transfer this asset,
    // as it should have been found in the cache.
    CHECK_EQUAL(0, HTTP_API_ASYNC_Perform_fake.call_count);

    m_cache_manager->DeliverDataFromCache(f_cacheXferId);

    CHECK_EQUAL(1, AbrAsyncHttpDataReceived_fake.call_count);
    LONGS_EQUAL(1, AbrAsyncTransferComplete_fake.call_count);
    LONGS_EQUAL(ABR_ASYNC_RESULT_COMPLETE, AbrAsyncTransferComplete_fake.arg3_val);

    mock().checkExpectations();

    // Check that the cache manager was called to check if the URL was present.
    // If the cache manager has the URL, the HttpManager won't make a request for
    // the fragment from the HTTP library. Once the fragment has been transferred
    // the HttpManager shouldn't write it back to the CacheManager if it came
    // from there in the first place.
    int64_t file_start = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheIndex)
        .withParameterOfType("int64_t", "offset", &file_start)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheIndex)
        .ignoreOtherParameters();

    // Start a transfer to the MEMORY_POOL
    issue_request(dash_playback_http_manager, MEMORY_POOL, "http://some.server/asset/cached.mp4", 0, 0, cachedRefId.c_str());

    // Check that there have been no calls to the HTTP library to transfer this asset,
    // as it should have been found in the cache.
    CHECK_EQUAL(0, HTTP_API_ASYNC_Perform_fake.call_count);

    // Call from worker controller context would be made to cache manager to transfer data
    // for this asset.
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheData)
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheData)
        .withParameter("size", 40)
        .andReturnValue(40);


    m_cache_manager->DeliverDataFromCache(f_cacheXferId);

    CHECK_EQUAL(2, AbrAsyncHttpDataReceived_fake.call_count);
    LONGS_EQUAL(2, AbrAsyncTransferComplete_fake.call_count);
    LONGS_EQUAL(ABR_ASYNC_RESULT_COMPLETE, AbrAsyncTransferComplete_fake.arg3_val);

    // Release the data from the circular buffer to make space for the next transfer
    for (std::vector<ABR_HTTP_TRANSFER_PIECE>::iterator it = f_received_data->begin();
            it != f_received_data->end(); it++) {
        m_dash_dl_buffer->release_content(it->data, it->dataByteCount);
    }
    f_received_data->clear();

    // Check that there was nothing written back to the cache manager for the first
    // fragment
    mock().checkExpectations();

    // Do another transfer but this time for a ranged GET request
    issue_request(dash_playback_http_manager, MEMORY_POOL, "http://some.server/asset/cached.mp4", 10, 20, cachedRefId.c_str());

    // Check that there have been no calls to the HTTP library to transfer this asset,
    // as it should have been found in the cache.
    CHECK_EQUAL(0, HTTP_API_ASYNC_Perform_fake.call_count);

    // Call from worker controller context would be made to cache manager to transfer data
    // for this asset.
    // CacheManager will seek to the start of the fragment in the data file
    expOffset = 10LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_cacheData)
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", AbrWrapper::CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("read")
        .withParameter("file", m_cacheData)
        .withParameter("size", 20)
        .andReturnValue(20);


    m_cache_manager->DeliverDataFromCache(f_cacheXferId);

    CHECK_EQUAL(3, AbrAsyncHttpDataReceived_fake.call_count);
    LONGS_EQUAL(3, AbrAsyncTransferComplete_fake.call_count);
    LONGS_EQUAL(ABR_ASYNC_RESULT_COMPLETE, AbrAsyncTransferComplete_fake.arg3_val);


    delete header;
    delete dash_playback_http_manager;
}
