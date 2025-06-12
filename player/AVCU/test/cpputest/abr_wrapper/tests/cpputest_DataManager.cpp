#include "abr_wrapper_dm.hpp"
#include "abr_wrapper_stream_selector.hpp"
#include "abr_wrapper_http_mapper.hpp"
#include "abr_wrapper_http_manager.hpp"
#include "CacheFileSystemAccessorImpl.hpp"
#include "abr_api.fff.h"
#include "http_api.fff.h"
#include "systemitc_api.fff.h"
#include "systemutil_api.fff.h"
#include "systemutil_api.local.fff.h"
#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"



#include <iostream>

using namespace AbrWrapper;

class TEST_GROUP_CppUTestGroupDataManager * dataManagerTestInstance;

template<typename Tag, typename Tag::type M>
struct AccessPrivates {
    friend typename Tag::type get(Tag) {
        return M;
    }
};

struct AccessMetadataOffset {
    typedef uint32_t DataManager::*type;
    friend type get(AccessMetadataOffset );
};

struct AccessMetadataLength {
    typedef uint32_t DataManager::*type;
    friend type get(AccessMetadataLength );
};

struct AccessSampleOffset {
    typedef uint32_t DataManager::*type;
    friend type get(AccessSampleOffset);
};

struct AccessSampleLength {
    typedef uint32_t DataManager::*type;
    friend type get(AccessSampleLength);
};

struct NumRequestedSamples {
    typedef uint32_t DataManager::*type;
    friend type get(NumRequestedSamples);
};

struct PlaybackReady {
    typedef bool DataManager::*type;
    friend type get(PlaybackReady);
};

struct DeliveryReady {
    typedef bool DataManager::*type;
    friend type get(DeliveryReady);
};

struct IFrameReady {
    typedef bool DataManager::*type;
    friend type get(IFrameReady);
};

template struct AccessPrivates<AccessMetadataOffset , &DataManager::m_avcu_metadata_segment_offset>;
template struct AccessPrivates<AccessMetadataLength , &DataManager::m_avcu_metadata_entry_length>;
template struct AccessPrivates<AccessSampleOffset , &DataManager::m_avcu_sample_segment_offset>;
template struct AccessPrivates<AccessSampleLength , &DataManager::m_avcu_sample_segment_length>;
template struct AccessPrivates<NumRequestedSamples , &DataManager::m_avcu_requested_samples>;
template struct AccessPrivates<PlaybackReady , &DataManager::m_playback_ready>;
template struct AccessPrivates<DeliveryReady , &DataManager::m_delivery_ready>;
template struct AccessPrivates<IFrameReady , &DataManager::m_iframe_ready>;

static std::list<ABR_HTTP_TRANSFER_PIECE> f_received_data;

void DMAbrAsyncHttpDataReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status)
{
    if (objectData) {
        f_received_data.push_back(*objectData);
    }
}

typedef struct __ITC_SendSamplesPayload
{
    uint32_t avcuSessionHandle;
    uint32_t nSamples;
    uint32_t requestId;
    AVCU_API_STREAM_STATUS streamStatus;
} ITC_SendSamplesPayload;

typedef union __ITC_Payload
{
    ITC_SendSamplesPayload send_samples_payload;
} ITC_Payload;

static std::list<ITC_Payload> f_samples_payloads;

SYSTEM_STATUS DMCopySendSamplesEvents(SYSTEMITC_API_QUEUE *qhandle, uintptr_t event, const void *payload, size_t payloadsize)
{
    if (WorkerController::ITC_MSG_ID_SEND_SAMPLES == event)
    {
       f_samples_payloads.push_back(*((ITC_Payload *)payload));
    }

    return SYSTEMITC_OK;
}

static SYSTEM_STATUS mem_SYSTEMUTIL_THR_MutexInit(SYSTEMUTIL_THR_Mutex_t *mutex,
                                       SYSTEMUTIL_THR_MutexAttr_t *attr,
                                       SYSTEMUTIL_CTX_Context ctx)
{
    uint32_t * allocation = (uint32_t*)calloc(1, sizeof(uint32_t));
    memcpy((char *)mutex, &allocation, sizeof(uint32_t *));

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS mem_SYSTEMUTIL_THR_MutexDestroy(SYSTEMUTIL_THR_Mutex_t *mutex)
{
    uint32_t * allocation;
    memcpy(&allocation, mutex, sizeof(uint32_t*));

    free(allocation);

    return SYSTEMUTIL_STATUS_OK;
}

#define N_NANOSECONDS_IN_MILLISECOND 1000000u
#define N_MILLISECONDS_IN_SECOND 1000u

static uint32_t f_current_time_ms = 0;

static SYSTEM_STATUS mem_SYSTEMUTIL_SYNC_GetTime(SYSTEMUTIL_SYNC_timespec *ts)
{
    ts->tv_sec  = (f_current_time_ms / N_MILLISECONDS_IN_SECOND);
    ts->tv_nsec = (f_current_time_ms % N_MILLISECONDS_IN_SECOND) * N_NANOSECONDS_IN_MILLISECOND;

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS mem_SYSTEMUTIL_SYNC_GetTime_FAILURE(SYSTEMUTIL_SYNC_timespec *ts)
{
    return SYSTEMUTIL_STATUS_FAILED;
}


static AVCU_API_ABR_STATISTICS f_received_statistics;

static AVCU_API_ABR_URI f_received_uris[3u];

static AVCU_API_ABR_SUBCHANNEL f_received_schannels[2u];

static void satistics_cb(uint32_t avcu_session, AVCU_API_ABR_STATISTICS *statistics)
{
    uint32_t n_elements;

    memcpy(&f_received_statistics, statistics, sizeof(AVCU_API_ABR_STATISTICS));

   /* Copy uris */
    f_received_statistics.activeUriList = f_received_uris;

    n_elements = (statistics->activeUriListLength > 3u) ? 3u : statistics->activeUriListLength;

    for (uint32_t i = 0u; i < n_elements; i++)
    {
        memcpy(&f_received_statistics.activeUriList[i], &statistics->activeUriList[i], sizeof(AVCU_API_ABR_URI));
    }

    /* Copy subchannels */
    f_received_statistics.subChannelList = f_received_schannels;

    n_elements = (statistics->subChannelListLength > 2u) ? 2u : statistics->subChannelListLength;

    for (uint32_t i = 0u; i < n_elements; i++)
    {
        memcpy(&f_received_statistics.subChannelList[i], &statistics->subChannelList[i], sizeof(AVCU_API_ABR_SUBCHANNEL));
    }
}

namespace AbrWrapper {

class TestHttpManager : public HttpMapper {
    public:
        TestHttpManager(HTTP_MANAGER_JOB_TYPE job_type = HTTP_MANAGER_JOB_TYPE_UNDEF, WorkerController * worker_controller = NULL)
            :
                m_buffer(10240),
                m_cache_manager(NULL)
        {
            porting::string cache_folder = porting::string("A:\\Path\\to\\a\\folder");

            // We don't care what happens with the cache file system
            mock("fs").ignoreOtherCalls();

            m_cache_fs_accessor = new CacheFileSystemAccessorImpl(cache_folder);

            if (job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD)
            {
                m_cache_fs_accessor->setAlignmentInBytes(1);
                m_cache_manager = new CacheManager (cache_folder, &m_buffer, worker_controller, ABR_STREAM_VIDEO, m_cache_fs_accessor, true);
                m_http_manager = new HttpManager (&m_buffer, job_type, m_cache_manager);
            }
            else
            {
                m_http_manager = new HttpManager (&m_buffer, job_type, NULL);
            }

            m_http_manager->set_abr_session((void *)0x11FEED11);
        };
        ~TestHttpManager() {
            delete m_http_manager;
            if (NULL != m_cache_manager) {
                delete m_cache_manager;
            }

            delete m_cache_fs_accessor;

            // Cache manager FS accessor uses mocks so need to clear them to avoid memory leaks
            mock().clear();

        };

        HttpManager* get_http_manager(MemoryPoolType type) {
            return m_http_manager;
        }
        HttpManager* get_http_manager(ABR_STREAM_TYPE type) {
            return m_http_manager;
        }

        // Stick some data into the contiguous buffer
        void push_http_transfer_to_buffer()
        {
            DOWNLOAD_REQUEST_DETAIL * request = static_cast<DOWNLOAD_REQUEST_DETAIL *>(calloc(1, sizeof(DOWNLOAD_REQUEST_DETAIL)));;
            unsigned char test_data[40];

            request->context = (void *)0x1234;
            request->objectUrl = "test URL string";
            CHECK_EQUAL(ABR_ASYNC_ACTION_PENDING, m_http_manager->issue_http_request(MEMORY_POOL, request));

            int previous_capacity = m_buffer.used_capacity();

            free(request);

            for (int i = 0; i < 40; i++) {
                test_data[i] = i;
            }

            m_http_manager->http_async_write_callback(test_data, 10, 4);

            m_http_manager->http_async_notification_callback(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK);

            CHECK_EQUAL(40, m_buffer.used_capacity() - previous_capacity);
        }

        int get_buffer_occupancy()
        {
            return m_buffer.used_capacity();
        }

        void free_transfer_from_buffer()
        {
            LONGS_EQUAL(ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY, m_http_manager->free_objects(MEMORY_POOL, &f_received_data.front(), 1));
            f_received_data.pop_front();
        }

        void set_requested_segment_position(uint32_t position_ms)
        {
            m_http_manager->m_current_requested_segment_position = position_ms;
        }

        CircularBuffer m_buffer;
        CacheFileSystemAccessorImpl *m_cache_fs_accessor;
        CacheManager * m_cache_manager;
        HttpManager * m_http_manager;
};

} // namespace AbrWrapper

class TestStreamSelector : public StreamMapper {
    public :
        std::vector<Subchannel> m_subchannels;
        TestStreamSelector() {}
        ~TestStreamSelector() {}

        SYSTEM_STATUS find_subchannel_resolution(uint32_t bitrate,
                uint32_t *p_vertical_res,
                uint32_t *p_horizontal_res) const
        {
            return AVCU_API_STATUS_OK;
        }
        SYSTEM_STATUS find_stream_type(uint32_t  stream_id,
                uint32_t *p_stream_type) const
        {
            return AVCU_API_STATUS_OK;
        }
        SYSTEM_STATUS find_stream_type(uint32_t  stream_id,
                ABR_STREAM_TYPE *p_stream_type) const
        {
            if (stream_id == 0) {
                *p_stream_type = ABR_STREAM_VIDEO;
            } else {
                *p_stream_type = ABR_STREAM_AUDIO;
            }
            return AVCU_API_STATUS_OK;
        }
        std::vector<Subchannel> get_subchannels(void) const
        {
            return m_subchannels;
        }
        void begin_streaming(void)
        {
        }
};

struct TestBaseClass
{
    DataManager * m_data_manager;
    PlaybackController * m_playback_controller;
    TestHttpManager *m_test_http_manager;
    TestStreamSelector * m_test_stream_selector;
    WorkerController m_worker_controller;

    uint8_t m_cm_region[10240];
    uint32_t m_cm_size;
    uint32_t m_metadata_start;
    uint32_t m_metadata_size;

    void initTestCase(HTTP_MANAGER_JOB_TYPE job_type = HTTP_MANAGER_JOB_TYPE_UNDEF, CacheManager * cacheManager = NULL)
    {
        m_cm_size = 10240;
        m_metadata_start = 5120;
        m_metadata_size = (10 * sizeof(uint32_t)) + (36 * sizeof(uint8_t));

        HTTP_API_SessionCreate_fake.return_val = (void*)0xDEADBEEF;
        HTTP_API_ASYNC_CreateQueue_fake.return_val = (void*)0xABABABAB;
        HTTP_API_Setopt_fake.return_val = HTTP_API_E_OK;
        HTTP_API_ASYNC_Setopt_fake.return_val = HTTP_API_E_OK;
        HTTP_API_ASYNC_Perform_fake.return_val = HTTP_API_E_OK;

        SYSTEMUTIL_THR_MutexInit_fake.custom_fake = mem_SYSTEMUTIL_THR_MutexInit;
        SYSTEMUTIL_THR_MutexDestroy_fake.custom_fake = mem_SYSTEMUTIL_THR_MutexDestroy;

        SYSTEMUTIL_SYNC_GetTime_fake.custom_fake = mem_SYSTEMUTIL_SYNC_GetTime;

        SYSTEMUTIL_SYNC_CondSignal_fake.return_val = SYSTEMUTIL_STATUS_OK;
        SYSTEMUTIL_SYNC_CondTimedWait_fake.return_val  = SYSTEMUTIL_STATUS_OK;

        RESET_FAKE(SYSTEMITC_API_PostEvent);

        m_test_http_manager = new TestHttpManager(job_type, &m_worker_controller);
        m_test_stream_selector = new TestStreamSelector();
        m_playback_controller = new PlaybackController;
        m_playback_controller->set_abr_session(reinterpret_cast<ABR_SESSION>(0xABCD));
        m_data_manager = new DataManager(0,
                m_test_stream_selector,
                m_playback_controller,
                m_cm_size,
                m_cm_region,
                m_test_http_manager,
                &m_worker_controller);

        mock().setDataObject("controllerInstance", "AbrWrapper::PlaybackController", m_playback_controller);

    }

    ~TestBaseClass()
    {
        f_received_data.clear();
        f_samples_payloads.clear();

        delete m_data_manager;
        delete m_test_stream_selector;
        delete m_playback_controller;
        delete m_test_http_manager;

        RESET_FAKE(HTTP_API_SessionCreate);
        RESET_FAKE(HTTP_API_Setopt);
        RESET_FAKE(HTTP_API_ASYNC_Setopt);
        RESET_FAKE(HTTP_API_ASYNC_Perform);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);
        RESET_FAKE(AbrAsyncHttpDataReceived);
        RESET_FAKE(SYSTEMITC_API_PostEvent);

        RESET_FAKE(SYSTEMUTIL_THR_MutexInit);
        RESET_FAKE(SYSTEMUTIL_THR_MutexInit);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondTimedWait);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondSignal);
        RESET_FAKE(SYSTEMUTIL_SYNC_GetTime);

        mock().checkExpectations();
        mock().clear();
    }
};

TEST_GROUP(DataManager) , public TestBaseClass
{
    void setup()
    {
        initTestCase();

        dataManagerTestInstance = this;
    }

    void teardown()
    {
    }

    void setup_sample_request_params()
    {
        m_data_manager->*get(AccessMetadataOffset()) = m_metadata_start;
        m_data_manager->*get(AccessMetadataLength()) = m_metadata_size;
        m_data_manager->*get(AccessSampleOffset()) = 0;
        m_data_manager->*get(AccessSampleLength()) = m_metadata_start;
    }

    void push_transfer_via_http_manager(uint8_t * expected_data, int stream_id = 0)
    {
        ABR_TS_PACKET_PAYLOAD_PORTION portion[3];
        ABR_PES pes = {0};
        ABR_PTS_90_KHZ pts = 0;

        AbrAsyncHttpDataReceived_fake.custom_fake = DMAbrAsyncHttpDataReceived;

        int previous_occupancy = m_test_http_manager->get_buffer_occupancy();

        m_test_http_manager->push_http_transfer_to_buffer();

        pes._id = stream_id;
        pes._dataCount = 1;

        for (int i = 0; i < 3; i++) {
            portion[i]._data = f_received_data.front().data + (i*10) + 5;
            portion[i]._dataLength = 5;

            memcpy(&expected_data[i*5], f_received_data.front().data + (i*10) + 5, 5);

            pes._pts = pts;
            pts += (i * 2250);
            pes._data = &portion[i];
            m_data_manager->handle_pes(&pes);
        }

        m_test_http_manager->free_transfer_from_buffer();
        CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy() - previous_occupancy);
    }

    void push_transfer_with_mulitple_pes_data_fragments(uint8_t * expected_data, int stream_id = 0)
    {
        ABR_TS_PACKET_PAYLOAD_PORTION portion[3];
        ABR_PES pes = {0};
        ABR_PTS_90_KHZ pts = 0;

        AbrAsyncHttpDataReceived_fake.custom_fake = DMAbrAsyncHttpDataReceived;

        int previous_occupancy = m_test_http_manager->get_buffer_occupancy();

        m_test_http_manager->push_http_transfer_to_buffer();

        pes._id = stream_id;
        pes._dataCount = 3;

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                portion[j]._data = f_received_data.front().data + (i*13) + 1 + (j*4);
                portion[j]._dataLength = 3;

                memcpy(&expected_data[(i*9)+(j*3)], f_received_data.front().data + (i*13) + 1 + (j*4), 3);

            }
            pes._pts = pts;
            pts += (i * 2250);
            pes._data = &portion[0];
            m_data_manager->handle_pes(&pes);
        }

        m_test_http_manager->free_transfer_from_buffer();
        CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy() - previous_occupancy);
    }

};


TEST(DataManager, last_displayed_pts_is_interpolated_correctly)
{
    f_current_time_ms = 90u;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    LONGS_EQUAL(22500u, m_data_manager->get_last_display_pts());

    /* Deliver 2nd PTS - time has not progressed yet, so 1st PTS should be returned */
    m_data_manager->set_last_delivered_pts(32040u);
    LONGS_EQUAL(22500u, m_data_manager->get_last_display_pts());

    /* Time has progressed by 1 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(22590u, m_data_manager->get_last_display_pts());

    /* Time has progressed by 105 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 105u;
    LONGS_EQUAL(31950, m_data_manager->get_last_display_pts());

    /* Time has progressed by 106 ms since first segment delivery, so interpolated PTS should equal last delivered PTS */
    f_current_time_ms = 90u + 106u;
    LONGS_EQUAL(32040u, m_data_manager->get_last_display_pts());

    /* Time has progressed by 2 hours since first segment delivery - invalid PTS should be returned */
    f_current_time_ms = 90u + 7200000u;
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_delivered_pts_is_returned_on_time_reversal)
{
    f_current_time_ms = 90u;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st sample delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    LONGS_EQUAL(22500u, m_data_manager->get_last_display_pts());

    /* 2nd sample delivery */
    m_data_manager->set_last_delivered_pts(32040u);
    LONGS_EQUAL(22500u, m_data_manager->get_last_display_pts());

    /* Time has regressed by 1 ms since first sample delivery, expect invalid PTS to be returned and PTS interpolation should be restarted. */
    f_current_time_ms = 90u - 1u;
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());


    /* 1st sample delivery after interpolation restart */
    m_data_manager->set_last_delivered_pts(41670u);
    LONGS_EQUAL(41670u, m_data_manager->get_last_display_pts());

    /* 2nd sample delivery */
    m_data_manager->set_last_delivered_pts(51210u);
    LONGS_EQUAL(41670u, m_data_manager->get_last_display_pts());

    /* Time has progressed by 1 ms since interpolation restart, PTS should be interpolated */
    f_current_time_ms = 90u;
    m_data_manager->set_last_delivered_pts(51210u);
    LONGS_EQUAL(41760u, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_displayed_pts_is_invalid_value_if_last_delivered_pts_is_not_set)
{
    f_current_time_ms = 0u;

    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_displayed_pts_is_interpolated_correctly_even_when_time_sampling_fails)
{
    SYSTEMUTIL_SYNC_GetTime_fake.custom_fake = mem_SYSTEMUTIL_SYNC_GetTime_FAILURE;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st sample delivery - time sampling fails, so last_delivered PTS is returned */
    m_data_manager->set_last_delivered_pts(22500u);
    LONGS_EQUAL(22500u, m_data_manager->get_last_display_pts());

    /* 2nd sample delivery - time sampling fails, so last_delivered PTS is returned */
    m_data_manager->set_last_delivered_pts(32040u);
    LONGS_EQUAL(32040u, m_data_manager->get_last_display_pts());

    /* 3rd and 4th sample delivery - this time the time sampling succeedes, so interpolated PTS is returned */
    SYSTEMUTIL_SYNC_GetTime_fake.custom_fake = mem_SYSTEMUTIL_SYNC_GetTime;
    f_current_time_ms = 90u;
    m_data_manager->set_last_delivered_pts(41670u);
    m_data_manager->set_last_delivered_pts(51210u);
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(41760u, m_data_manager->get_last_display_pts());

    /* Time sampling fails again, so invalid PTS is returned */
    SYSTEMUTIL_SYNC_GetTime_fake.custom_fake = mem_SYSTEMUTIL_SYNC_GetTime_FAILURE;
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());
    // Time is now returned as the last delivered PTS, following the reset
    m_data_manager->set_last_delivered_pts(60840u);
    LONGS_EQUAL(60840u, m_data_manager->get_last_display_pts());
    m_data_manager->set_last_delivered_pts(70470u);
    LONGS_EQUAL(70470u, m_data_manager->get_last_display_pts());

    /* Time sampling succeedes again, so interpolated PTS is returned */
    SYSTEMUTIL_SYNC_GetTime_fake.custom_fake = mem_SYSTEMUTIL_SYNC_GetTime;
    f_current_time_ms = 270u;
    m_data_manager->set_last_delivered_pts(80010u);
    m_data_manager->set_last_delivered_pts(89640u);
    f_current_time_ms = 270u + 1u;
    LONGS_EQUAL(80100u, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_displayed_pts_is_interpolated_correctly_after_seek)
{
    f_current_time_ms = 90u;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st and 2nd segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    m_data_manager->set_last_delivered_pts(32040u);

    /* Time has progressed by 1 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(22590u, m_data_manager->get_last_display_pts());

    /* Seek should restart PTS interpolation. Last displayed PTS should be set to 0. */
    m_data_manager->handle_seek();

    /* Deliver 3rd  and 4th sample. Interpolated PTS should be ofset from 3rd delivered sample */
    m_data_manager->set_last_delivered_pts(41670u);
    m_data_manager->set_last_delivered_pts(51210u);
    LONGS_EQUAL(41670u, m_data_manager->get_last_display_pts());
    f_current_time_ms = 90u + 2u;
    LONGS_EQUAL(41760, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_displayed_pts_drops_to_last_delivered_when_pes_lists_are_empty)
{
    f_current_time_ms = 90u;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st and 2nd segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    m_data_manager->set_last_delivered_pts(32040u);

    /* Time has progressed by 1 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(22590u, m_data_manager->get_last_display_pts());

    // Now drain the buffer and expect the last displayed PTS to jump to the end
    setup_sample_request_params();
    m_data_manager->*get(NumRequestedSamples()) = 3;

    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(3, m_data_manager->copy_samples_to_cm_device(3, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    LONGS_EQUAL(32040u, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_displayed_pts_interpolation_restarts_after_empty_pes_lists_are_refilled)
{
    f_current_time_ms = 90u;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st and 2nd segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    m_data_manager->set_last_delivered_pts(32040u);

    /* Time has progressed by 1 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(22590u, m_data_manager->get_last_display_pts());

    // Now drain the buffer and expect the last displayed PTS to jump to the end
    setup_sample_request_params();
    m_data_manager->*get(NumRequestedSamples()) = 3;

    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(3, m_data_manager->copy_samples_to_cm_device(3, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    LONGS_EQUAL(32040u, m_data_manager->get_last_display_pts());

    f_current_time_ms = 90u + 103u;
    // Add some more data to the pes lists
    push_transfer_via_http_manager(expected_data);

    // Check PTS was reset to invalid value
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());

    // Now deliver some more data - PTS should advance and interpolate correctly
    // Time has not gone beyond the last delivered PTS
    m_data_manager->set_last_delivered_pts(41670u);
    m_data_manager->set_last_delivered_pts(51210u);
    LONGS_EQUAL(41670u, m_data_manager->get_last_display_pts());
    f_current_time_ms = 90u + 108u;
    LONGS_EQUAL(42120u, m_data_manager->get_last_display_pts());
}

TEST(DataManager, interpolation_restarts_if_counter_exceeds_last_delivered_pts)
{
    f_current_time_ms = 90u;

    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    /* 1st and 2nd segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    m_data_manager->set_last_delivered_pts(32040u);

    /* Time has progressed by 1 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(22590u, m_data_manager->get_last_display_pts());

    // Fast forward time beyond the last delivered PTS - expect to get back
    // last delivered PTS as last displayed PTS value.
    f_current_time_ms = 90u + 350u;
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());

    // Now deliver some more data - PTS should advance and interpolate
    // correctly.
    m_data_manager->set_last_delivered_pts(41670u);
    m_data_manager->set_last_delivered_pts(51210u);
    LONGS_EQUAL(41670u, m_data_manager->get_last_display_pts());
    f_current_time_ms = 90u + 351;
    LONGS_EQUAL(41760, m_data_manager->get_last_display_pts());

}


enum ABR_SET_TRICK_SPEED_RESULT DataManagerFakeAbrSetTrickSpeed(const ABR_SESSION session, const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection)
{
    dataManagerTestInstance->m_playback_controller->handle_streaming_ready();

    return ABR_SET_TRICK_SPEED_OK;
}

TEST(DataManager, last_delivered_pts_is_returned_when_trick_mode_is_active)
{
    f_current_time_ms = 90u;

    AbrSetTrickSpeed_fake.custom_fake = DataManagerFakeAbrSetTrickSpeed;
    m_playback_controller->set_speed(2000);

    /* Make sure trick mode is active. */
    LONGS_EQUAL(true, m_playback_controller->is_trick_mode_active());

    /* 1st and 2nd segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    m_data_manager->set_last_delivered_pts(32040u);

    /* Time has progressed by 1 ms since first segment delivery. Tirck mode is active, so last delivered PTS should be returned. */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(32040u, m_data_manager->get_last_display_pts());
}

TEST(DataManager, last_delivered_pts_is_reset_after_change_of_speed)
{
    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    f_current_time_ms = 90u;

    // Start at x1
    m_data_manager->update_speed(1000);

    // Expect a call to AbrStart.
    mock()
        .expectOneCall("AbrStart")
        .ignoreOtherParameters();

    m_playback_controller->start();

    /* 1st and 2nd segment delivery */
    m_data_manager->set_last_delivered_pts(22500u);
    m_data_manager->set_last_delivered_pts(32040u);

    /* Time has progressed by 1 ms since first segment delivery, so interpolated PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(22590u, m_data_manager->get_last_display_pts());

    AbrSetTrickSpeed_fake.custom_fake = DataManagerFakeAbrSetTrickSpeed;

    mock()
        .expectOneCall("AbrStop")
        .ignoreOtherParameters();

    m_playback_controller->stop();
    m_playback_controller->set_speed(2000);

    mock()
        .expectOneCall("AbrStart")
        .ignoreOtherParameters();

    m_playback_controller->start();
    m_data_manager->update_speed(2000);

    /* Make sure trick mode is active. */
    CHECK_TRUE(m_playback_controller->is_trick_mode_active());

    /* 3rd and 4th segment delivery */
    m_data_manager->set_last_delivered_pts(41670u);
    m_data_manager->set_last_delivered_pts(51210u);

    /* Time has progressed by 1 ms since first segment delivery. Tirck mode is active, so last delivered PTS should be returned. */
    f_current_time_ms = 90u + 2u;
    LONGS_EQUAL(51210U, m_data_manager->get_last_display_pts());

    /* Set speed back to x1 */
    mock()
        .expectOneCall("AbrPause")
        .ignoreOtherParameters();

    mock()
        .expectOneCall("AbrResume")
        .ignoreOtherParameters();

    m_playback_controller->pause();
    m_playback_controller->resume();
    m_playback_controller->start();
    m_data_manager->update_speed(1000);
    /* Change of speed should restart interpolation (where appropriate)
     * Last displayed PTS should be set to zero */
    f_current_time_ms = 90u + 500u;
    LONGS_EQUAL(ABR_PTS_90_KHZ_UNDEFINED, m_data_manager->get_last_display_pts());

    /* Deliver 5th and 6th segments from a time *before* the trick mode segments */
    m_data_manager->set_last_delivered_pts(41670u);
    m_data_manager->set_last_delivered_pts(51210u);

    LONGS_EQUAL(41670u, m_data_manager->get_last_display_pts());
    f_current_time_ms = 90u + 501u;
    LONGS_EQUAL(41760u, m_data_manager->get_last_display_pts());
}

TEST(DataManager, interleaved_pes_delivery_preserves_order_of_samples_of_same_type)
{
    ABR_TS_PACKET_PAYLOAD_PORTION portion;
    ABR_PES pes = { 0 };

    int video_sequence[] = {0,2,1,3,5,4,6,8,7,9};
    uint32_t expected_stream_sequence[] = {0,1,1,0,0,1,0,1,1,0,0,1,0,1,1,0,0,1,0,1};
    uint32_t expected_pts_sequence[] = {0,0,1,2,1,2,3,3,4,5,4,5,6,6,7,8,7,8,9,9};

    uint8_t dummy;

    portion._data = &dummy;
    portion._dataLength = 1;

    pes._id = 0;
    pes._data = &portion;
    pes._dataCount = 1;

    int i;
    for (i = 0; i < 10; i++) {
        pes._pts = video_sequence[i] * 90;
        m_data_manager->handle_pes(&pes);
    }
    pes._id = 1;

    for (i = 0; i < 10; i++) {
        pes._pts = i * 90;
        m_data_manager->handle_pes(&pes);
    }

    setup_sample_request_params();
    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    for(int j = 0, i = m_metadata_start; j < 1; j++, i += m_metadata_size)
    {
        CHECK_EQUAL(expected_pts_sequence[j], (uint32_t)m_cm_region[i+(2*sizeof(uint32_t))]);
        CHECK_EQUAL(expected_stream_sequence[j], (uint32_t)m_cm_region[i+(4*sizeof(uint32_t))]);
    }

    LONGS_EQUAL(5, m_data_manager->copy_samples_to_cm_device(5, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    for(int j = 1, i = m_metadata_start; j < 6; j++, i += m_metadata_size)
    {
        CHECK_EQUAL(expected_pts_sequence[j], (uint32_t)m_cm_region[i+(2*sizeof(uint32_t))]);
        CHECK_EQUAL(expected_stream_sequence[j], (uint32_t)m_cm_region[i+(4*sizeof(uint32_t))]);
    }

    LONGS_EQUAL(12, m_data_manager->copy_samples_to_cm_device(12, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    for(int j = 6, i = m_metadata_start; j < 18; j++, i += m_metadata_size)
    {
        CHECK_EQUAL(expected_pts_sequence[j], (uint32_t)m_cm_region[i+(2*sizeof(uint32_t))]);
        CHECK_EQUAL(expected_stream_sequence[j], (uint32_t)m_cm_region[i+(4*sizeof(uint32_t))]);
    }

    LONGS_EQUAL(2, m_data_manager->copy_samples_to_cm_device(10, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    for(int j = 18, i = m_metadata_start; j < 20; j++, i += m_metadata_size)
    {
        CHECK_EQUAL(expected_pts_sequence[j], (uint32_t)m_cm_region[i+(2*sizeof(uint32_t))]);
        CHECK_EQUAL(expected_stream_sequence[j], (uint32_t)m_cm_region[i+(4*sizeof(uint32_t))]);
    }
}

TEST(DataManager, stats_listener_returns_sensible_data)
{
    Subchannel schannel_1 = { 0 };
    schannel_1.bitrateKbps = 350;
    schannel_1.name = "stream(1)";

    Subchannel schannel_2 = { 0 };
    schannel_2.bitrateKbps = 3000;
    schannel_2.name = "stream(2)";

    m_test_stream_selector->m_subchannels.push_back(schannel_1);
    m_test_stream_selector->m_subchannels.push_back(schannel_2);

    ABR_FEEDBACK_URI uri_1 = { 0x1111, "http://dash-store.com/video1.mpd", NULL };
    ABR_FEEDBACK_URI uri_2 = { 0x2222, "http://dash-store.com/video2.mpd", NULL };
    ABR_FEEDBACK_URI uri_3 = { 0x3333, "http://dash-store.com/video3.mpd", NULL };

    uri_1.nextUriSource = &uri_2;
    uri_2.nextUriSource = &uri_3;

    ABR_FEEDBACK_DETAIL feedback = { 0x11,
                                     0x22,
                                     0x33,
                                     0x44,
                                     0x55,
                                     0x66,
                                     0x77,
                                     0x88,
                                     0x99,
                                     0xAA,
                                     0xBB,
                                     0xCC,
                                     0xDD,
                                     0xEE,
                                     0xFF,
                                     (uint32_t)NULL };

    feedback._activePlaylistUriList = &uri_1;

    m_data_manager->register_statistics_listener(satistics_cb);

    m_data_manager->handle_statistics(&feedback);

    CHECK_EQUAL(feedback._bufferLevelBytes,               f_received_statistics.bufferLevelBytes);
    CHECK_EQUAL(feedback._bufferDuration,                 f_received_statistics.bufferDuration);
    CHECK_EQUAL(feedback._bufferFullnessPercentage,       f_received_statistics.bufferFullnessPercentage);
    CHECK_EQUAL(feedback._observedBitrate,                f_received_statistics.observedBitrate);
    CHECK_EQUAL(feedback._downloadedChunkNo,              f_received_statistics.downloadedChunkNo);
    CHECK_EQUAL(feedback._downloadedChunkSize,            f_received_statistics.downloadedChunkSize);
    CHECK_EQUAL(feedback._decoderChunkSize,               f_received_statistics.decoderChunkSize);
    CHECK_EQUAL(feedback._downloadedChunkBitrate,         f_received_statistics.downloadedChunkBitrate);
    CHECK_EQUAL(feedback._decoderChunkBitrate,            f_received_statistics.decoderChunkBitrate);
    CHECK_EQUAL(feedback._downloadedChunkObservedBitrate, f_received_statistics.downloadedChunkObservedBitrate);
    CHECK_EQUAL(feedback._decoderChunkObservedBitrate,    f_received_statistics.decoderChunkObservedBitrate);
    CHECK_EQUAL(feedback._initialBufferingAmountMs,       f_received_statistics.initialBufferingAmountMs);
    CHECK_EQUAL(feedback._acquiredByteCount,              f_received_statistics.acquiredByteCount);
    CHECK_EQUAL(3u,                                       f_received_statistics.activeUriListLength);
    CHECK_EQUAL(2u,                                       f_received_statistics.subChannelListLength);

    CHECK_EQUAL(uri_1.streamID, f_received_statistics.activeUriList[0].streamID);
    STRCMP_EQUAL(uri_1.uri,     f_received_statistics.activeUriList[0].uri);

    CHECK_EQUAL(uri_2.streamID, f_received_statistics.activeUriList[1].streamID);
    STRCMP_EQUAL(uri_2.uri,     f_received_statistics.activeUriList[1].uri);

    CHECK_EQUAL(uri_3.streamID, f_received_statistics.activeUriList[2].streamID);
    CHECK_EQUAL(uri_3.uri,      f_received_statistics.activeUriList[2].uri);

    CHECK_EQUAL(schannel_1.bitrateKbps,   f_received_statistics.subChannelList[0].bitrateKbps);
    STRCMP_EQUAL(schannel_1.name.c_str(), f_received_statistics.subChannelList[0].name);

    CHECK_EQUAL(schannel_2.bitrateKbps,   f_received_statistics.subChannelList[1].bitrateKbps);
    STRCMP_EQUAL(schannel_2.name.c_str(), f_received_statistics.subChannelList[1].name);
}

TEST(DataManager, stats_listener_returns_empty_uri_list)
{
    ABR_FEEDBACK_DETAIL feedback = { 0 };

    feedback._bufferLevelBytes               = 0x11;
    feedback._bufferDuration                 = 0x22;
    feedback._bufferFullnessPercentage       = 0x33;
    feedback._observedBitrate                = 0x44;
    feedback._downloadedChunkNo              = 0x55;
    feedback._decoderChunkNo                 = 0x66;
    feedback._downloadedChunkSize            = 0x77;
    feedback._decoderChunkSize               = 0x88;
    feedback._downloadedChunkBitrate         = 0x99;
    feedback._decoderChunkBitrate            = 0xAA;
    feedback._downloadedChunkObservedBitrate = 0xBB;
    feedback._decoderChunkObservedBitrate    = 0xCC;
    feedback._initialBufferingAmountMs       = 0xDD;
    feedback._acquiredByteCount              = 0xEE;
    feedback._activePlaylistUriList          = NULL;

    m_data_manager->register_statistics_listener(satistics_cb);

    m_data_manager->handle_statistics(&feedback);

    CHECK_EQUAL(feedback._bufferLevelBytes,               f_received_statistics.bufferLevelBytes);
    CHECK_EQUAL(feedback._bufferDuration,                 f_received_statistics.bufferDuration);
    CHECK_EQUAL(feedback._bufferFullnessPercentage,       f_received_statistics.bufferFullnessPercentage);
    CHECK_EQUAL(feedback._observedBitrate,                f_received_statistics.observedBitrate);
    CHECK_EQUAL(feedback._downloadedChunkNo,              f_received_statistics.downloadedChunkNo);
    CHECK_EQUAL(feedback._downloadedChunkSize,            f_received_statistics.downloadedChunkSize);
    CHECK_EQUAL(feedback._decoderChunkSize,               f_received_statistics.decoderChunkSize);
    CHECK_EQUAL(feedback._downloadedChunkBitrate,         f_received_statistics.downloadedChunkBitrate);
    CHECK_EQUAL(feedback._decoderChunkBitrate,            f_received_statistics.decoderChunkBitrate);
    CHECK_EQUAL(feedback._downloadedChunkObservedBitrate, f_received_statistics.downloadedChunkObservedBitrate);
    CHECK_EQUAL(feedback._decoderChunkObservedBitrate,    f_received_statistics.decoderChunkObservedBitrate);
    CHECK_EQUAL(feedback._initialBufferingAmountMs,       f_received_statistics.initialBufferingAmountMs);
    CHECK_EQUAL(feedback._acquiredByteCount,              f_received_statistics.acquiredByteCount);
    CHECK_EQUAL(0u,                                       f_received_statistics.activeUriListLength);
    CHECK_EQUAL(0u,                                       f_received_statistics.subChannelListLength);
    CHECK_EQUAL(0u,                                       f_received_statistics.downloadProgressPercentage);
}

TEST(DataManager, check_feedback_cb_does_not_crash)
{
    ABR_FEEDBACK_DETAIL feedback;

    /* listener is not registered */
    m_data_manager->handle_statistics(&feedback);
}

TEST(DataManager, reference_counting_of_pes_data_prevents_premature_freeing_when_http_frees_first)
{
    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    setup_sample_request_params();
    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(3, m_data_manager->copy_samples_to_cm_device(3, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    MEMCMP_EQUAL(expected_data, m_cm_region, 15);

    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());

}

TEST(DataManager, pointers_not_in_cm_should_not_confuse_reference_counting)
{
    ABR_TS_PACKET_PAYLOAD_PORTION portion;
    uint8_t expected_data[15];
    uint8_t local_data[] = {0xa, 0xb, 0xc};
    ABR_PES pes = {0};

    pes._id = 0;
    pes._dataCount = 1;

    portion._data = local_data;
    portion._dataLength = 3;

    pes._pts = 0;
    pes._data = &portion;
    m_data_manager->handle_pes(&pes);

    push_transfer_via_http_manager(expected_data);

    setup_sample_request_params();
    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(2, m_data_manager->copy_samples_to_cm_device(2, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(2, m_data_manager->copy_samples_to_cm_device(2, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    MEMCMP_EQUAL(local_data, m_cm_region, 3);
    MEMCMP_EQUAL(expected_data, m_cm_region + 3, 15);

    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, reference_counting_of_pes_lists_with_multiple_data_blocks)
{
    uint8_t expected_data[27];
    push_transfer_with_mulitple_pes_data_fragments(expected_data);

    setup_sample_request_params();
    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    MEMCMP_EQUAL(expected_data, m_cm_region, 27);

    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());

}

TEST(DataManager, copy_to_cm_should_do_bounds_checking_to_prevent_overwrite_of_metadata_area)
{
    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    setup_sample_request_params();
    // Put the sample start near the metadata start, such that we can
    // only copy 2 sample to the cm region
    m_data_manager->*get(AccessSampleOffset()) = m_metadata_start - 12;
    m_data_manager->*get(AccessSampleLength()) = 12;

    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(2, m_data_manager->copy_samples_to_cm_device(3, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(expected_data, &m_cm_region[m_metadata_start - 12], 10);
    LONGS_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    setup_sample_request_params();
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(3, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(&expected_data[10], &m_cm_region[0], 5);
    LONGS_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, check_EOS_sent_with_last_data_when_EOF_and_waiting_transfer)
{
    uint8_t expected_data[15];

    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;
    push_transfer_via_http_manager(expected_data);

    setup_sample_request_params();
    m_data_manager->*get(NumRequestedSamples()) = 3;

    m_data_manager->handle_eof();

    MEMCMP_EQUAL(expected_data, m_cm_region, 15);
    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    LONGS_EQUAL(1, f_samples_payloads.size());
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_EOS, f_samples_payloads.front().send_samples_payload.streamStatus);
    LONGS_EQUAL(3, f_samples_payloads.front().send_samples_payload.nSamples);
}

TEST(DataManager, check_EOS_sent_when_transfer_requested_of_last_data)
{
    uint8_t expected_data[15];

    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;
    push_transfer_via_http_manager(expected_data);

    m_data_manager->handle_eof();

    setup_sample_request_params();

    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(2, m_data_manager->copy_samples_to_cm_device(2, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(2, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_EOS, status);

    MEMCMP_EQUAL(expected_data, m_cm_region, 15);
    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, check_no_EOS_sent_if_less_data_requested_than_available_when_EOF)
{
    uint8_t expected_data[15];
    uint8_t local_data[15];

    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;
    push_transfer_via_http_manager(expected_data);

    setup_sample_request_params();
    m_data_manager->*get(NumRequestedSamples()) = 2;

    ABR_TS_PACKET_PAYLOAD_PORTION portion[3];
    ABR_PES pes = {0};
    ABR_PTS_90_KHZ pts = 4 * 2250;

    pes._id = 1;
    pes._dataCount = 1;

    for (int i = 0; i < 3; i++) {
        portion[i]._data = &local_data[i*5];
        portion[i]._dataLength = 5;

        pes._pts = pts;
        pts += (i * 2250);
        pes._data = &portion[i];
        m_data_manager->handle_pes(&pes);
    }


    m_data_manager->handle_eof();

    MEMCMP_EQUAL(expected_data, m_cm_region, 10);
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    LONGS_EQUAL(1, f_samples_payloads.size());
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, f_samples_payloads.front().send_samples_payload.streamStatus);
    LONGS_EQUAL(2, f_samples_payloads.front().send_samples_payload.nSamples);
}

TEST(DataManager, if_EOF_we_always_say_we_have_enough_samples_to_prevent_blocking)
{
    m_data_manager->handle_eof();

    // No samples requested, so expect false
    CHECK_FALSE(m_data_manager->has_enough_samples());

    uint8_t local_data[15];

    ABR_TS_PACKET_PAYLOAD_PORTION portion[3];
    ABR_PES pes = {0};
    ABR_PTS_90_KHZ pts = 4 * 2250;

    pes._id = 1;
    pes._dataCount = 1;

    for (int i = 0; i < 3; i++) {
        portion[i]._data = &local_data[i*5];
        portion[i]._dataLength = 5;

        pes._pts = pts;
        pts += (i * 2250);
        pes._data = &portion[i];
        m_data_manager->handle_pes(&pes);

        pes._id = 0;
    }

    // No samples requested, so expect false
    CHECK_FALSE(m_data_manager->has_enough_samples());

    m_data_manager->*get(NumRequestedSamples()) = 1;

    // Less samples requested than available - expect true
    CHECK_TRUE(m_data_manager->has_enough_samples());

    m_data_manager->*get(NumRequestedSamples()) = 10;

    // More samples requested than available, but EOF so expect true
    CHECK_TRUE(m_data_manager->has_enough_samples());
}

TEST(DataManager, request_for_data_after_EOF_gets_EOS_with_0_samples)
{
    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;

    m_data_manager->handle_eof();

    AVCU_API_SESSION_EVENT event;
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1;
    event.payload.requestSamples.requestId = 1;
    event.payload.requestSamples.numSamples = 10;
    event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    event.payload.requestSamples.payload.V1.metadataSegmentOffset = m_metadata_start;
    event.payload.requestSamples.payload.V1.metadataEntryLength = m_metadata_size;

    m_data_manager->*get(PlaybackReady()) = true;
    m_data_manager->handle_delivery_ready();
    m_data_manager->handle_data_callback(event);

    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    LONGS_EQUAL(WorkerController::ITC_MSG_ID_SEND_SAMPLES, SYSTEMITC_API_PostEvent_fake.arg1_val);
    LONGS_EQUAL(1, f_samples_payloads.size());
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_EOS, f_samples_payloads.front().send_samples_payload.streamStatus);
    LONGS_EQUAL(0, f_samples_payloads.front().send_samples_payload.nSamples);
}

TEST(DataManager, check_that_asset_info_callback_works_without_avcu_listener_registered)
{
    ABR_ASSET_INFO asset_info;

    /* Do not call m_data_manager->register_asset_info_listener, so this callback
       pointer remains set to NULL. */
    m_data_manager->handle_asset_info(&asset_info);
}

const uint32_t dummy_asset_duration_ms = 0x87654321;
const uint32_t dummy_trick_mode_available = 0x12348765;

static void asset_info_callback(uint32_t avcu_session, AVCU_API_ABR_ASSET_INFO * asset_info)
{
    LONGS_EQUAL(0, avcu_session);
    LONGS_EQUAL(AVCU_API_ABR_ASSET_TYPE_GROWING_VOD, asset_info->assetType);
    LONGS_EQUAL(dummy_asset_duration_ms, asset_info->assetDurationMs);
    LONGS_EQUAL(dummy_trick_mode_available, asset_info->trickModeAvailable);
}

TEST(DataManager, check_that_asset_info_callback_works_with_avcu_listener_registered)
{
    ABR_ASSET_INFO asset_info;

    asset_info._assetType = ABR_ASSET_TYPE_GROWING_VOD;
    asset_info._assetDurationMs = dummy_asset_duration_ms;
    asset_info._trickModeAvailable = dummy_trick_mode_available;

    m_data_manager->register_asset_info_listener(asset_info_callback);

    m_data_manager->handle_asset_info(&asset_info);
}

TEST(DataManager, check_that_get_duration_returns_zero_if_never_set)
{
    LONGS_EQUAL(0, m_data_manager->get_asset_duration_ms());
}

TEST(DataManager, check_that_get_duration_returns_correct_value)
{
    ABR_ASSET_INFO asset_info;

    asset_info._assetType = ABR_ASSET_TYPE_GROWING_VOD;
    asset_info._assetDurationMs = dummy_asset_duration_ms;
    asset_info._trickModeAvailable = dummy_trick_mode_available;

    m_data_manager->handle_asset_info(&asset_info);

    LONGS_EQUAL(dummy_asset_duration_ms, m_data_manager->get_asset_duration_ms());
}

TEST(DataManager, seek_resets_EOF_status)
{
    uint8_t expected_data[15];

    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;
    push_transfer_via_http_manager(expected_data);

    m_data_manager->handle_eof();

    m_data_manager->handle_seek();

    setup_sample_request_params();

    AVCU_API_STREAM_STATUS status;
    LONGS_EQUAL(2, m_data_manager->copy_samples_to_cm_device(2, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(2, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);

    MEMCMP_EQUAL(expected_data, m_cm_region, 15);
    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, verify_render_data_marks_iframe_as_ready)
{
    uint8_t expected_data[15];

    m_data_manager->handle_streaming_ready();

    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;

    // Push three PES packets to the data manager.  Each is 5 bytes long.
    push_transfer_via_http_manager(expected_data);

    AVCU_API_STREAM_STATUS status;

    // A call to render_data will flag an I-frame as ready
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);

    // Now a call to copy_samples_to_cm_device should copy the I-frame
    setup_sample_request_params();
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(expected_data, m_cm_region, 5);

    // Get the next I-frame
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
    setup_sample_request_params();
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(&expected_data[5], m_cm_region, 5);

    // And the final I-frame
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
    setup_sample_request_params();
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(&expected_data[10], m_cm_region, 5);

    // Finally, assert that the HTTP manager buffer is empty.
    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, verify_reset_iframe_ready_flag)
{
    AVCU_API_SESSION_EVENT event;
    ABR_CHUNK_TOKEN_ENTRY tokens_to_flush[1];
    uint8_t expected_data1[15];
    ABR_CHUNK_INFO chunk_info;

    m_data_manager->*get(PlaybackReady()) = true;
    //Setup the event data
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1;
    event.payload.requestSamples.requestId = 1;
    event.payload.requestSamples.numSamples = 10;
    event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    event.payload.requestSamples.payload.V1.metadataSegmentOffset = m_metadata_start;
    event.payload.requestSamples.payload.V1.metadataEntryLength = m_metadata_size;

    // Push the PES packets to the data manager.  Each is 5 bytes long.
    chunk_info._token = 1;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data1, 0);

    // A call to render_data will flag an I-frame as ready
    m_data_manager->handle_iframe_ready();
    //Set the trick mode speed 2000
    AbrSetTrickSpeed_fake.custom_fake = DataManagerFakeAbrSetTrickSpeed;
    m_playback_controller->set_speed(2000);
    m_data_manager->*get(PlaybackReady()) = true;

    //Verify no call to defer the data callback as m_iframe_ready flag is true
    m_data_manager->handle_data_callback(event);
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(WorkerController::ITC_MSG_ID_SEND_SAMPLES , SYSTEMITC_API_PostEvent_fake.arg1_val);

    // A call to render_data will flag an I-frame as ready
    m_data_manager->handle_iframe_ready();

    //Now call the flush_chunk_tokens callback as part of the speed change
    tokens_to_flush[0].value = 1;
    m_data_manager->flush_chunk_tokens(tokens_to_flush, 1);

    //Verify a call to defer the data callback  as m_iframe_ready flag is false now
    m_data_manager->handle_data_callback(event);
    CHECK_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(WorkerController::ITC_MSG_ID_PENDING_DATA_REQUEST , SYSTEMITC_API_PostEvent_fake.arg1_val);
}

TEST(DataManager, multiple_render_data_obsoletes_old_iframes)
{
    uint8_t expected_data[15];


    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;

    // Push three PES packets to the data manager.  Each is 5 bytes long.
    push_transfer_via_http_manager(expected_data);


    AVCU_API_STREAM_STATUS status;

    // A call to render_data will flag an I-frame as ready.  A second call
    // should obsolete the first I-frame, such that the second is presented
    // when copy_samples_to_device is called.
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);

    // Get the next I-frame
    setup_sample_request_params();
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(&expected_data[5], m_cm_region, 5);

    // And the final I-frame
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
    setup_sample_request_params();
    LONGS_EQUAL(1, m_data_manager->copy_samples_to_cm_device(1, &status));
    LONGS_EQUAL(AVCU_API_STREAM_STATUS_OK, status);
    MEMCMP_EQUAL(&expected_data[10], m_cm_region, 5);

    // Finally, assert that the HTTP manager buffer is empty.
    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, render_data_before_handle_pes_is_ignored)
{
    // Calling render_data should not cause a crash.
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
}

TEST(DataManager, flush_all_chunks)
{
    uint8_t expected_data[15];

    push_transfer_via_http_manager(expected_data);

    // The data has been pushed to the DataManager class and
    // has been freed from the HttpManager interface, so a
    // flush from the DataManager should get rid of all the
    // data from the circular buffer.
    m_data_manager->flush_chunk_tokens(NULL, 0);

    CHECK_EQUAL(0, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, flush_specific_tokens)
{
    ABR_CHUNK_INFO chunk_info;
    uint8_t expected_data1[15];
    uint8_t expected_data2[15];
    uint8_t expected_data3[15];

    chunk_info._token = 1;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data1, 0);

    chunk_info._token = 2;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data2, 1);

    chunk_info._token = 3;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data3, 0);

    ABR_CHUNK_TOKEN_ENTRY tokens_to_flush[2];
    tokens_to_flush[0].value = 3;
    tokens_to_flush[1].value = 1;
    m_data_manager->flush_chunk_tokens(tokens_to_flush, 2);

    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush[0].flushResult);
    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush[1].flushResult);

    // Only one transfer is remaining.
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, flush_invalid_token_fails)
{
    ABR_CHUNK_INFO chunk_info;
    uint8_t expected_data[15];

    chunk_info._token = 1;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 0);

    chunk_info._token = 2;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 1);

    chunk_info._token = 3;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 0);

    ABR_CHUNK_TOKEN_ENTRY tokens_to_flush[3];
    tokens_to_flush[0].value = 7;
    tokens_to_flush[1].value = 2;
    tokens_to_flush[2].value = 3;
    m_data_manager->flush_chunk_tokens(tokens_to_flush, 3);

    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::NotValid, tokens_to_flush[0].flushResult);
    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush[1].flushResult);
    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush[2].flushResult);

    // Only one transfers remaining.
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());
}

TEST(DataManager, flush_from_middle_doesnt_free_data_until_end_flushed)
{
    ABR_CHUNK_INFO chunk_info;
    uint8_t expected_data[15];

    chunk_info._token = 1;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 0);

    chunk_info._token = 2;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 1);

    chunk_info._token = 3;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 0);

    ABR_CHUNK_TOKEN_ENTRY tokens_to_flush;
    tokens_to_flush.value = 2;
    m_data_manager->flush_chunk_tokens(&tokens_to_flush, 1);

    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush.flushResult);

    // 3 transfers remaining.
    CHECK_EQUAL(120, m_test_http_manager->get_buffer_occupancy());

    // Data only gets released when the last transfer in the buffer is
    // flushed
    tokens_to_flush.value = 3;
    m_data_manager->flush_chunk_tokens(&tokens_to_flush, 1);

    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush.flushResult);

    // 1 transfers remaining.
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

    // Add in 2 more transfers
    chunk_info._token = 4;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 1);

    chunk_info._token = 5;
    m_data_manager->start_of_chunk(&chunk_info);
    push_transfer_via_http_manager(expected_data, 0);

    tokens_to_flush.value = 4;
    m_data_manager->flush_chunk_tokens(&tokens_to_flush, 1);

    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush.flushResult);

    // 3 transfers remaining.
    CHECK_EQUAL(120, m_test_http_manager->get_buffer_occupancy());

    // Data only gets released when the first transfer in the buffer is
    // flushed
    tokens_to_flush.value = 1;
    m_data_manager->flush_chunk_tokens(&tokens_to_flush, 1);

    CHECK_EQUAL(ABR_CHUNK_TOKEN_ENTRY::Flushed, tokens_to_flush.flushResult);

    // 1 transfers remaining.
    CHECK_EQUAL(40, m_test_http_manager->get_buffer_occupancy());

}

void * f_captured_payload;

SYSTEM_STATUS post_event_capture_payload(SYSTEMITC_API_QUEUE *qhandle, uintptr_t event, const void *payload, size_t payloadsize)
{
    f_captured_payload = malloc(payloadsize);

    memcpy(f_captured_payload, payload, payloadsize);

    return SYSTEMITC_OK;
}

TEST(DataManager, handle_data_callback_without_playback_ready_passes_request_to_worker_thread)
{
    AVCU_API_SESSION_EVENT event;
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1;
    event.payload.requestSamples.requestId = 1;
    event.payload.requestSamples.numSamples = 10;
    event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    event.payload.requestSamples.payload.V1.metadataSegmentOffset = m_metadata_start;
    event.payload.requestSamples.payload.V1.metadataEntryLength = m_metadata_size;

    SYSTEMITC_API_PostEvent_fake.custom_fake = post_event_capture_payload;

    // Call the handle_data callback on the DM
    // We won't notify playback ready so the DM should
    // time out and not make any send samples call to AVCU.
    m_data_manager->handle_data_callback(event);
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(WorkerController::ITC_MSG_ID_PENDING_DATA_REQUEST, SYSTEMITC_API_PostEvent_fake.arg1_val);
    MEMCMP_EQUAL(
            &event,
            &(((WorkerController::ITC_Payload*)f_captured_payload)->pending_data_request_payload.event),
            sizeof(event));
}

TEST(DataManager, streaming_ready_followed_by_end_of_chunk_posts_to_worker_thread_at_x1)
{
    SYSTEMITC_API_PostEvent_fake.custom_fake = post_event_capture_payload;
    // Make a playback ready callback
    m_data_manager->handle_streaming_ready();
    // Make an end of chunk callback
    m_data_manager->handle_end_of_chunk();
    // Expect a call to the worker thread with the relevant event type.
    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);
    LONGS_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_PLAYBACK_READY, SYSTEMITC_API_PostEvent_fake.arg1_history[0]);
    LONGS_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_DELIVERY_READY, SYSTEMITC_API_PostEvent_fake.arg1_history[1]);
    POINTERS_EQUAL(m_data_manager, (((AbrWrapper::WorkerController::ITC_Payload*)f_captured_payload)->playback_ready_payload.p_dataManager));
    // Set the playback ready flag to true
    m_data_manager->*get(PlaybackReady()) = true;
    // Make another playback ready callback
    m_data_manager->handle_streaming_ready();
    // There should be no additional calls to the worker thread
    CHECK_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);
}

TEST(DataManager, streaming_ready_posts_to_worker_thread_at_trick_speed)
{
    SYSTEMITC_API_PostEvent_fake.custom_fake = post_event_capture_payload;
    // Make a playback ready callback
    m_data_manager->handle_streaming_ready();
    // Expect a call to the worker thread with the relevant event type.
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_PLAYBACK_READY, SYSTEMITC_API_PostEvent_fake.arg1_val);
    POINTERS_EQUAL(m_data_manager, (((AbrWrapper::WorkerController::ITC_Payload*)f_captured_payload)->playback_ready_payload.p_dataManager));
    // Set the playback ready flag to true
    m_data_manager->*get(PlaybackReady()) = true;
    // Make another playback ready callback
    m_data_manager->handle_streaming_ready();
    // There should be no additional calls to the worker thread
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
}

TEST(DataManager, speed_change_resets_delivery_ready_flag)
{
    // Set the playback ready flag to true
    m_data_manager->*get(DeliveryReady()) = true;
    // signal a change of speed
    m_data_manager->update_speed(2000);
    // Expect playback ready flag to be false now.
    CHECK_FALSE(m_data_manager->*get(DeliveryReady()));
}

TEST(DataManager, seek_resets_delivery_ready_flag)
{
    // Set the playback ready flag to true
    m_data_manager->*get(DeliveryReady()) = true;
    // signal a change of speed
    m_data_manager->handle_seek();
    // Expect playback ready flag to be false now.
    CHECK_FALSE(m_data_manager->*get(DeliveryReady()));
}

TEST(DataManager, playback_ready_sets_flag)
{
    // Expect a call to AbrStart.
    mock()
        .expectOneCall("AbrStart")
        .ignoreOtherParameters();
    // Make a playback ready callback
    m_data_manager->handle_playback_ready();
    // Check the flag is set true
    CHECK_TRUE(m_data_manager->*get(PlaybackReady()));
}

TEST(DataManager, handle_data_callback_with_less_than_requested_samples_gets_as_many_as_are_available)
{
    SYSTEMITC_API_PostEvent_fake.custom_fake = DMCopySendSamplesEvents;
    // Set the playback ready flag to true
    m_data_manager->*get(PlaybackReady()) = true;

    m_data_manager->handle_delivery_ready();

    uint8_t local_data[15];

    ABR_TS_PACKET_PAYLOAD_PORTION portion[3];
    ABR_PES pes = {0};
    ABR_PTS_90_KHZ pts = 4 * 2250;

    pes._id = 1;
    pes._dataCount = 1;

    for (int i = 0; i < 3; i++) {
        portion[i]._data = &local_data[i*5];
        portion[i]._dataLength = 5;

        pes._pts = pts;
        pts += (i * 2250);
        pes._data = &portion[i];
        m_data_manager->handle_pes(&pes);

        pes._id = 0;
    }

    AVCU_API_SESSION_EVENT event;
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1;
    event.payload.requestSamples.requestId = 1;
    event.payload.requestSamples.numSamples = 10;
    event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    event.payload.requestSamples.payload.V1.metadataSegmentOffset = m_metadata_start;
    event.payload.requestSamples.payload.V1.metadataEntryLength = m_metadata_size;

    m_data_manager->handle_data_callback(event);

    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    LONGS_EQUAL(WorkerController::ITC_MSG_ID_SEND_SAMPLES, SYSTEMITC_API_PostEvent_fake.arg1_val);
    LONGS_EQUAL(1, f_samples_payloads.size());
    // We've run out of samples, but not seen an EOS so this is not end of stream.
    // It's also not an underflow if the decoders still have data
    CHECK_FALSE(AVCU_API_STREAM_STATUS_EOS == f_samples_payloads.front().send_samples_payload.streamStatus);
    LONGS_EQUAL(3, f_samples_payloads.front().send_samples_payload.nSamples);
}

TEST(DataManager, handle_data_callback_without_iframe_ready_passes_request_to_worker_thread)
{
    AVCU_API_SESSION_EVENT event;
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1;
    event.payload.requestSamples.requestId = 1;
    event.payload.requestSamples.numSamples = 10;
    event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    event.payload.requestSamples.payload.V1.metadataSegmentOffset = m_metadata_start;
    event.payload.requestSamples.payload.V1.metadataEntryLength = m_metadata_size;

    SYSTEMITC_API_PostEvent_fake.custom_fake = post_event_capture_payload;

    m_data_manager->*get(PlaybackReady()) = true;
    AbrSetTrickSpeed_fake.custom_fake = DataManagerFakeAbrSetTrickSpeed;
    m_playback_controller->set_speed(2000);
    // Call the handle_data callback on the DM
    // We won't notify playback ready so the DM should
    // time out and not make any send samples call to AVCU.
    m_data_manager->handle_data_callback(event);
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(WorkerController::ITC_MSG_ID_PENDING_DATA_REQUEST, SYSTEMITC_API_PostEvent_fake.arg1_val);
    MEMCMP_EQUAL(
            &event,
            &(((WorkerController::ITC_Payload*)f_captured_payload)->pending_data_request_payload.event),
            sizeof(event));
}

TEST(DataManager, handle_data_callback_without_delivery_ready_passes_request_to_worker_thread)
{
    AVCU_API_SESSION_EVENT event;
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1;
    event.payload.requestSamples.requestId = 1;
    event.payload.requestSamples.numSamples = 10;
    event.payload.requestSamples.payload.V1.sampleSegmentOffset = 0;
    event.payload.requestSamples.payload.V1.sampleSegmentLength = 512;
    event.payload.requestSamples.payload.V1.metadataSegmentOffset = m_metadata_start;
    event.payload.requestSamples.payload.V1.metadataEntryLength = m_metadata_size;

    SYSTEMITC_API_PostEvent_fake.custom_fake = post_event_capture_payload;

    m_data_manager->*get(PlaybackReady()) = true;
    // Call the handle_data callback on the DM
    // We won't notify playback ready so the DM should
    // time out and not make any send samples call to AVCU.
    m_data_manager->handle_data_callback(event);
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(WorkerController::ITC_MSG_ID_PENDING_DATA_REQUEST, SYSTEMITC_API_PostEvent_fake.arg1_val);
    MEMCMP_EQUAL(
            &event,
            &(((WorkerController::ITC_Payload*)f_captured_payload)->pending_data_request_payload.event),
            sizeof(event));
}


TEST(DataManager, render_data_posts_to_worker_thread)
{
    uint8_t expected_data[15];
    SYSTEMITC_API_PostEvent_fake.custom_fake = post_event_capture_payload;
    // Put some data in the pes list
    push_transfer_via_http_manager(expected_data);
    // Make a render data callback
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
    // Expect a call to the worker thread with the relevant event type.
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(WorkerController::ITC_MSG_ID_RENDER_DATA, SYSTEMITC_API_PostEvent_fake.arg1_val);
    POINTERS_EQUAL(m_data_manager, (((WorkerController::ITC_Payload*)f_captured_payload)->render_data_payload.p_dataManager));

    // Make another render data callback
    m_data_manager->render_data(ABR_RENDER_TYPE_STEP);
    // Expect another call to the worker thread with the relevant event type.
    CHECK_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_RENDER_DATA, SYSTEMITC_API_PostEvent_fake.arg1_val);
    POINTERS_EQUAL(m_data_manager, (((AbrWrapper::WorkerController::ITC_Payload*)f_captured_payload)->render_data_payload.p_dataManager));
}

TEST(DataManager, iframe_ready_sets_flag)
{
    // Make an iframe ready callback
    m_data_manager->handle_iframe_ready();
    // Check the flag is set true
    CHECK_TRUE(m_data_manager->*get(IFrameReady()));
}

TEST_GROUP(DataManagerDownload) , public TestBaseClass
{
    void setup()
    {
        initTestCase(HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);
    }

    void teardown()
    {
    }
};

TEST(DataManagerDownload, download_progress)
{
    ABR_ASSET_INFO asset_info;

    ABR_FEEDBACK_DETAIL feedback = { 0x11,
                                     0x22,
                                     0x33,
                                     0x44,
                                     0x55,
                                     0x66,
                                     0x77,
                                     0x88,
                                     0x99,
                                     0xAA,
                                     0xBB,
                                     0xCC,
                                     0xDD,
                                     0xEE,
                                     0xFF,
                                     (uint32_t)NULL };

    asset_info._assetType = ABR_ASSET_TYPE_VOD;
    asset_info._assetDurationMs = 108 * 60 * 1000; /* 108 minutes */
    asset_info._trickModeAvailable = 0;
    m_data_manager->handle_asset_info(&asset_info);

    m_test_http_manager->set_requested_segment_position((37*60 + 18)*1000);

    m_data_manager->register_statistics_listener(satistics_cb);

    m_data_manager->handle_statistics(&feedback);

    CHECK_EQUAL(34, f_received_statistics.downloadProgressPercentage);
}

TEST(DataManagerDownload, pes_data_discarded_and_last_displayed_pts_is_last_delivered_pts_in_download_session)
{
    ABR_TS_PACKET_PAYLOAD_PORTION portion[3];
    ABR_PES pes;
    ABR_PTS_90_KHZ pts = 0;

    AbrAsyncHttpDataReceived_fake.custom_fake = DMAbrAsyncHttpDataReceived;

    int previous_occupancy = m_test_http_manager->get_buffer_occupancy();

    m_test_http_manager->push_http_transfer_to_buffer();
    m_test_http_manager->set_requested_segment_position(50);

    // Add video stream data with stream id of 0
    pes._id = 0;
    pes._dataCount = 3;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            portion[j]._data = f_received_data.front().data + (i*13) + 1 + (j*4);
            portion[j]._dataLength = 3;
        }
        pes._pts = pts;
        pts += 2250;
        pes._data = &portion[0];
        m_data_manager->handle_pes_for_download(&pes);
    }

    m_test_http_manager->free_transfer_from_buffer();
    // Cache Manager is holding a reference to data in the circular buffer until
    // it is flushed to disk.
    CHECK_EQUAL(previous_occupancy + 40, m_test_http_manager->get_buffer_occupancy());
    previous_occupancy = m_test_http_manager->get_buffer_occupancy();

    LONGS_EQUAL(4500u, m_data_manager->get_last_display_pts());

    /* Time has progressed by 105 ms since first segment delivery, but we're in a download
     * mode so we won't be doing any interpolation of time. */
    f_current_time_ms = 105u;
    LONGS_EQUAL(4500u, m_data_manager->get_last_display_pts());

    // Now add some audio and expect the LDPTS value to still be the same
    pes._id = 1;

    m_test_http_manager->push_http_transfer_to_buffer();

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            portion[j]._data = f_received_data.front().data + (i*13) + 1 + (j*4);
            portion[j]._dataLength = 3;
        }
        pes._pts = pts;
        pes._data = &portion[0];
        m_data_manager->handle_pes_for_download(&pes);
    }

    m_test_http_manager->free_transfer_from_buffer();
    CHECK_EQUAL(previous_occupancy + 40, m_test_http_manager->get_buffer_occupancy());
    previous_occupancy = m_test_http_manager->get_buffer_occupancy();

    f_current_time_ms = 105u;
    LONGS_EQUAL(4500u, m_data_manager->get_last_display_pts());

    // Add a bit more video and check the LDPTS increases again
    m_test_http_manager->push_http_transfer_to_buffer();
    m_test_http_manager->set_requested_segment_position(100);

    pes._id = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            portion[j]._data = f_received_data.front().data + (i*13) + 1 + (j*4);
            portion[j]._dataLength = 3;
        }
        pes._pts = pts;
        pes._data = &portion[0];
        m_data_manager->handle_pes_for_download(&pes);
        pts += 4575;
    }

    LONGS_EQUAL(9000, m_data_manager->get_last_display_pts());

    m_test_http_manager->free_transfer_from_buffer();
    CHECK_EQUAL(previous_occupancy + 40, m_test_http_manager->get_buffer_occupancy());

}

