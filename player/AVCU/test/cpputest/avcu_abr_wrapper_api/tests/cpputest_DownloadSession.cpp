#include "abr_wrapper_session.hpp"

#include "instanceTracking.hpp"
#include "abr_api.fff.h"

#include <iostream>
#include <cstdint>

#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

extern "C"
{
    /* Add c only include files here */
#include "abr_wrapper_api.h"

}

using namespace AbrWrapper;

porting::vector<MOCK_INSTANCE_TRACKER> * g_mockInstanceTrackers;

void* AVCU_MEM_mallocAligned(unsigned int    size, unsigned int alignment)
{
    return mock().actualCall("AVCU_MEM_mallocAligned")
        .withParameter("size", size)
        .withParameter("alignment", alignment)
        .returnPointerValue();
}

void * AVCU_MEM_malloc(unsigned int size)
{
    return malloc(size);
}

void AVCU_MEM_free(void * mem)
{
    bool isFromMalloc = true;
    porting::vector<MOCK_INSTANCE_TRACKER>::iterator it = g_mockInstanceTrackers->begin();
    for (;
            it != g_mockInstanceTrackers->end();
            it++)
    {
        if (it->buffer == mem) {
            isFromMalloc = false;
            break;
        }
    }

    if (isFromMalloc) {
        free(mem);
    }
}

#define TEST_ABR_SESSION_ID (reinterpret_cast<ABR_SESSION>(0xABCD))

ABR_CALLBACKS f_abrCallbacks;
ABR_SESSION_CONFIG f_abrConfig;

static ABR_SESSION AbrCreateDownloadSessionFake(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config)
{
    CHECK_EQUAL_TEXT(ABR_SESSION_TYPE_NRTRECORDING, config._sessionType, "Wrong ABR session type created");

    f_abrCallbacks = callbacks;
    f_abrConfig = config;

    return TEST_ABR_SESSION_ID;
}

ABR_USER_DATA AbrGetUserDataFake(ABR_SESSION session)
{
    CHECK_EQUAL_TEXT(TEST_ABR_SESSION_ID, session, "Wrong ABR session id passed");

    return f_abrConfig._userData;
}

TEST_GROUP(DownloadSession)
{
    void setup()
    {
        g_mockInstanceTrackers = &m_mockInstanceTrackers;

        MOCK_INSTANCE_TRACKER videoStreamMocks;
        MOCK_INSTANCE_TRACKER audioStreamMocks;
        MOCK_INSTANCE_TRACKER subsStreamMocks;

        videoStreamMocks.type = ABR_STREAM_VIDEO;
        audioStreamMocks.type = ABR_STREAM_AUDIO;
        subsStreamMocks.type = ABR_STREAM_SUBTITLE;

        g_mockInstanceTrackers->push_back(videoStreamMocks);
        g_mockInstanceTrackers->push_back(audioStreamMocks);
        g_mockInstanceTrackers->push_back(subsStreamMocks);

        AbrCreateSession_AbiExtDrmNoFlgNoSS_fake.custom_fake = AbrCreateDownloadSessionFake;
        AbrGetUserData_fake.custom_fake = AbrGetUserDataFake;
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();

        g_mockInstanceTrackers->clear();

        RESET_FAKE(AbrCreateSession_AbiExtDrmNoFlgNoSS);
    }

    void expectCreateDownloadSession(AVCU_ABR_WRAPPER_Handle & handle)
    {
        uint32_t avcuSession = 1U;
        std::string manifest("http://server.domain.com/download/asset");
        std::string cache("A:/Path/to/a/location/on/disk");

        // Check that buffers are allocated for download with correct size and alignment
        mock().expectOneCall("AVCU_MEM_mallocAligned")
            .withParameter("size", DL_VIDEO_BUFFER_SIZE)
            .withParameter("alignment", DL_ALIGNMENT)
            .andReturnValue(g_mockInstanceTrackers->at(0).buffer);

        mock().expectOneCall("AVCU_MEM_mallocAligned")
            .withParameter("size", DL_AUDIO_BUFFER_SIZE)
            .withParameter("alignment", DL_ALIGNMENT)
            .andReturnValue(g_mockInstanceTrackers->at(1).buffer);

        mock().expectOneCall("AVCU_MEM_mallocAligned")
            .withParameter("size", DL_SUBS_BUFFER_SIZE)
            .withParameter("alignment", DL_ALIGNMENT)
            .andReturnValue(g_mockInstanceTrackers->at(2).buffer);

        mock("mem").ignoreOtherCalls();

        // Check that the circular buffer is created with the required alignment and quantum
        mock("cb").expectOneCall("CircularBuffer with buffer")
            .withParameter("p_buffer", g_mockInstanceTrackers->at(0).buffer)
            .withParameter("buffer_size", DL_VIDEO_BUFFER_SIZE);

        mock("cb").expectOneCall("CircularBuffer with buffer")
            .withParameter("p_buffer", g_mockInstanceTrackers->at(1).buffer)
            .withParameter("buffer_size", DL_AUDIO_BUFFER_SIZE);

        mock("cb").expectOneCall("CircularBuffer with buffer")
            .withParameter("p_buffer", g_mockInstanceTrackers->at(2).buffer)
            .withParameter("buffer_size", DL_SUBS_BUFFER_SIZE);

        mock("cb").expectNCalls(3, "set_object_quantum_size")
            .withParameter("object_quantum_size", 4096);

        // Check that the CacheManager is passed the path to the cache folder
        mock("cm").expectOneCall("CacheManager")
            .withStringParameter("cacheFolder", cache.c_str())
            .withParameter("type", ABR_STREAM_VIDEO);

        mock("cm").expectOneCall("CacheManager")
            .withStringParameter("cacheFolder", cache.c_str())
            .withParameter("type", ABR_STREAM_AUDIO);

        mock("cm").expectOneCall("CacheManager")
            .withStringParameter("cacheFolder", cache.c_str())
            .withParameter("type", ABR_STREAM_SUBTITLE);

        // Check that the HttpManager is passed a CacheManager instance
        // This check is done within the mock HttpManager class using the
        // global MOCK_INSTANCE_TRACKER vector
        mock("hm").expectOneCall("HttpManager")
            .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);

        mock("hm").expectOneCall("HttpManager")
            .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);

        mock("hm").expectOneCall("HttpManager")
            .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);

        // There will be other mock calls to other classes, but we don't really care
        // about those in this instance.
        mock("pc").ignoreOtherCalls();
        mock("hrs").ignoreOtherCalls();
        mock("wc").ignoreOtherCalls();
        mock("pp").ignoreOtherCalls();

        mock("dm").expectOneCall("DataManager");

        mock("ss").expectOneCall("StreamSelector");
        mock("ss").expectOneCall("set_subchannel_restriction")
            .withParameter("restriction", StreamSelector::VIDEO_HIGHEST_BITRATE_ONLY);
        mock("ss").expectOneCall("select_all_streams")
            .withParameter("all_streams", true);

        mock("ss").expectOneCall("begin_streaming");

        mock("ss").ignoreOtherCalls();

        // Create a download session
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_CreateDownloadSession(
                        &handle,
                        avcuSession,
                        (uint8_t*) manifest.c_str(),
                        (uint8_t*) cache.c_str())));


    }


    porting::vector<MOCK_INSTANCE_TRACKER> m_mockInstanceTrackers;
};

void contentRetrievalListener(uint32_t avcu_session, SYSTEM_STATUS status)
{
    mock().actualCall("contentRetrievalListener")
        .withParameter("status", status);
}

TEST(DownloadSession, createDownloadSession)
{
    AVCU_ABR_WRAPPER_Handle handle;
    AVCU_API_STREAM_INFO stream_info;

    expectCreateDownloadSession(handle);

    // Call AVCU_ABR_WRAPPER_API_GetStreamInfo to get stream info.
    mock("ss").expectOneCall("get_stream_info");
    
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_GetStreamInfo(
                    &handle,
                    &stream_info)));

    // stream selector mock is going to return 2 streams, audio and video.
    LONGS_EQUAL(2, stream_info.esNumber);

    CHECK_EQUAL(AVCU_API_STREAM_TYPE_VIDEO, stream_info.esArray[0].streamType);
    CHECK_EQUAL(AVCU_API_STREAM_ENCODING_TYPE_V_AVC, stream_info.esArray[0].encodingType);

    CHECK_EQUAL(AVCU_API_STREAM_TYPE_AUDIO, stream_info.esArray[1].streamType);
    CHECK_EQUAL(AVCU_API_STREAM_ENCODING_TYPE_A_AAC, stream_info.esArray[1].encodingType);

    // Call the handle_pes callback and check that it has been routed to the
    // correct ("_for_download") version
    mock("dm").expectOneCall("handle_pes_for_download");

    ABR_PES pes;
    f_abrCallbacks._demux._handleAllPes(TEST_ABR_SESSION_ID, &pes);

    // Call the handle_license_acquistion callback and check that it has been routed to the
    // correct ("_for_download") version
    mock("pp").expectOneCall("handle_license_acquistion_for_download");

    f_abrCallbacks._licenseAcquisition(TEST_ABR_SESSION_ID, NULL, 0);

    // Check that we get an error if we try and seek within a download session
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_Seek(
            handle,
            0,
            AVCU_API_SEEK_DIRECTION_CURRENT)));

    // Check that we can't set the speed to anything other than PLAY on a download session
    mock("dm").expectOneCall("update_speed")
        .withParameter("speed", AVCU_API_SPEED_PLAY);

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_SetSpeed(handle, 2000)));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_SetSpeed(handle, 16000)));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_SetSpeed(handle, 1000)));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_SetSpeed(handle, 0)));

    // Check that we don't get error notifications for certain content retrieval error types
    AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(handle, contentRetrievalListener);
    f_abrCallbacks._handleContentRetrievalErrorEx(TEST_ABR_SESSION_ID, ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE, NULL);
    f_abrCallbacks._handleContentRetrievalErrorEx(TEST_ABR_SESSION_ID, ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION, NULL);
    f_abrCallbacks._handleContentRetrievalErrorEx(TEST_ABR_SESSION_ID, ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT, NULL);
    f_abrCallbacks._handleContentRetrievalErrorEx(TEST_ABR_SESSION_ID, ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT, NULL);

    // Now check that we do get an error notification for a different error type
    mock().expectOneCall("contentRetrievalListener")
        .withParameter("status", ABR_STATUS_OBJECT_NOT_AVAILABLE);
    f_abrCallbacks._handleContentRetrievalErrorEx(TEST_ABR_SESSION_ID, ABR_STATUS_OBJECT_NOT_AVAILABLE, NULL);

    //
    // Call the handle_handle_eof callback and check that it has been routed to the
    // correct ("_for_download") version
    mock("pp").expectOneCall("handle_eof_for_download");

    f_abrCallbacks._network._endOfAssetDownload(TEST_ABR_SESSION_ID);

    mock("dm").ignoreOtherCalls();

    mock("hm").expectNCalls(3, "~HttpManager");
    mock("cm").expectNCalls(3, "~CacheManager");
    mock("cb").expectNCalls(3, "~CircularBuffer");
    // Destroy it
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_DestroySession(handle)));

}

void callEofOnDestroy(ABR_SESSION session) {
    f_abrCallbacks._network._endOfAssetDownload(session);
}


TEST(DownloadSession, NoLicenceOrEOFNotifcationOnSessionDestroy)
{
    // Register our handler for DestroyAbrSession
    AbrDestroySession_fake.custom_fake = callEofOnDestroy;

    AVCU_ABR_WRAPPER_Handle handle;

    expectCreateDownloadSession(handle);

    mock("dm").expectOneCall("~DataManager");
    mock("hm").expectNCalls(3, "~HttpManager");
    mock("cm").expectNCalls(3, "~CacheManager");
    mock("cb").expectNCalls(3, "~CircularBuffer");
    // Destroy it
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_DestroySession(handle)));

}

static ABR_SESSION AbrCreateStreamingSessionFake(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config)
{
    CHECK_EQUAL_TEXT(ABR_SESSION_TYPE_PLAYBACK, config._sessionType, "Wrong ABR session type created");

    f_abrConfig = config;

    return TEST_ABR_SESSION_ID;
}



TEST_GROUP(Session)
{
    void setup()
    {
        // There will be other mock calls to other classes, but we don't really care
        // about those in this instance.
        mock("pc").ignoreOtherCalls();
        mock("hrs").ignoreOtherCalls();
        mock("wc").ignoreOtherCalls();
        mock("dm").ignoreOtherCalls();
        mock("pp").ignoreOtherCalls();

        g_mockInstanceTrackers = &m_mockInstanceTrackers;

        MOCK_INSTANCE_TRACKER videoStreamMocks;
        MOCK_INSTANCE_TRACKER audioStreamMocks;
        MOCK_INSTANCE_TRACKER subsStreamMocks;

        videoStreamMocks.type = ABR_STREAM_VIDEO;
        audioStreamMocks.type = ABR_STREAM_AUDIO;
        subsStreamMocks.type = ABR_STREAM_SUBTITLE;

        g_mockInstanceTrackers->push_back(videoStreamMocks);
        g_mockInstanceTrackers->push_back(audioStreamMocks);
        g_mockInstanceTrackers->push_back(subsStreamMocks);

    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();

    }

    static const uint32_t m_test_avcu_session = 0x1234;
    porting::vector<MOCK_INSTANCE_TRACKER> m_mockInstanceTrackers;
};

TEST(Session, create_session_and_allocate_mem)
{
    AbrWrapper::Session *session;
    AbrWrapper::CircularBuffer *circ_buff;

    AbrCreateSession_AbiExtDrmNoFlgNoSS_fake.custom_fake = AbrCreateStreamingSessionFake;

    g_mockInstanceTrackers->at(0).buffer_size = VIDEO_CIRCULAR_BUFFER_SIZE;
    g_mockInstanceTrackers->at(1).buffer_size = AUDIO_CIRCULAR_BUFFER_SIZE;
    g_mockInstanceTrackers->at(2).buffer_size = SUBTITLE_CIRCULAR_BUFFER_SIZE;

    mock("cb").expectOneCall("CircularBuffer with size")
        .withParameter("buffer_size", g_mockInstanceTrackers->at(0).buffer_size);

    mock("cb").expectOneCall("CircularBuffer with size")
        .withParameter("buffer_size", g_mockInstanceTrackers->at(1).buffer_size);

    mock("cb").expectOneCall("CircularBuffer with size")
        .withParameter("buffer_size", g_mockInstanceTrackers->at(2).buffer_size);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_UNDEF);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_UNDEF);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_UNDEF);

    mock("mem").ignoreOtherCalls();
    mock("ss").ignoreOtherCalls();

    session = new AbrWrapper::Session(m_test_avcu_session,
            0,
            NULL,
            "http://some.server.com/path/to/asset",
            NULL,
            NULL);

    //CHECK_EQUAL(m_test_avcu_session, session->get_avcu_session());
    CHECK(session->get_http_manager(ABR_STREAM_VIDEO) != NULL);
    CHECK(session->get_http_manager(ABR_STREAM_AUDIO) != NULL);
    CHECK(session->get_http_manager(ABR_STREAM_SUBTITLE) != NULL);

    CHECK(session->get_playback_controller() != NULL);

    mock("hm").expectNCalls(3, "~HttpManager");
    mock("cb").expectNCalls(3, "~CircularBuffer");

    delete session;

    RESET_FAKE(AbrCreateSession_AbiExtDrmNoFlgNoSS);
}

TEST(Session, create_session_and_use_provided_mem)
{
    AbrWrapper::Session *session;

    AbrCreateSession_AbiExtDrmNoFlgNoSS_fake.custom_fake = AbrCreateDownloadSessionFake;

    mock("cb").expectOneCall("CircularBuffer with buffer")
        .withParameter("p_buffer", g_mockInstanceTrackers->at(0).buffer)
        .withParameter("buffer_size", sizeof(g_mockInstanceTrackers->at(0).buffer));

    mock("cb").expectOneCall("CircularBuffer with buffer")
        .withParameter("p_buffer", g_mockInstanceTrackers->at(1).buffer)
        .withParameter("buffer_size", sizeof(g_mockInstanceTrackers->at(1).buffer));

    mock("cb").expectOneCall("CircularBuffer with buffer")
        .withParameter("p_buffer", g_mockInstanceTrackers->at(2).buffer)
        .withParameter("buffer_size", sizeof(g_mockInstanceTrackers->at(2).buffer));

    // In EVO, provided memory is only for the download case so we will expect
    // quantum size and cache manager instances as per a download session
    mock("cb").expectNCalls(3, "set_object_quantum_size")
        .withParameter("object_quantum_size", 4096);

    mock("cm").expectNCalls(3, "CacheManager")
        .ignoreOtherParameters();

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD);



    mock("mem").ignoreOtherCalls();
    mock("ss").ignoreOtherCalls();

    DOWNLOAD_SESSION_PARAMETERS params = {0};

    params.dl_video_buffer = g_mockInstanceTrackers->at(0).buffer;
    params.dl_video_size = sizeof(g_mockInstanceTrackers->at(0).buffer);
    params.dl_audio_buffer = g_mockInstanceTrackers->at(1).buffer;
    params.dl_audio_size = sizeof(g_mockInstanceTrackers->at(1).buffer);
    params.dl_subs_buffer = g_mockInstanceTrackers->at(2).buffer;
    params.dl_subs_size = sizeof(g_mockInstanceTrackers->at(2).buffer);

    session = new AbrWrapper::Session(m_test_avcu_session,
            "http://some.server.com/path/to/asset",
            params);

    //CHECK_EQUAL(m_test_avcu_session, session->get_avcu_session());

    CHECK(session->get_http_manager(ABR_STREAM_AUDIO) != NULL);
    CHECK(session->get_http_manager(ABR_STREAM_VIDEO) != NULL);
    CHECK(session->get_http_manager(ABR_STREAM_SUBTITLE) != NULL);

    CHECK_EQUAL(session->get_http_manager(ABR_STREAM_VIDEO),
                session->get_http_manager(VideoMemoryPool));
    CHECK_EQUAL(session->get_http_manager(ABR_STREAM_AUDIO),
                session->get_http_manager(AudioMemoryPool));
    CHECK_EQUAL(session->get_http_manager(ABR_STREAM_SUBTITLE),
                session->get_http_manager(SubtitleMemoryPool));

    CHECK(session->get_playback_controller() != NULL);

    mock("hm").expectNCalls(3, "~HttpManager");
    mock("cm").expectNCalls(3, "~CacheManager");
    mock("cb").expectNCalls(3, "~CircularBuffer");

    delete session;

    RESET_FAKE(AbrCreateSession_AbiExtDrmNoFlgNoSS);
}

TEST(Session, create_session_no_allocation)
{
    AbrWrapper::Session *session;
    AbrWrapper::CircularBuffer *circ_buff;

    mock("mem").ignoreOtherCalls();
    mock("ss").ignoreOtherCalls();

    DOWNLOAD_SESSION_PARAMETERS params = {0};

    session = new AbrWrapper::Session(m_test_avcu_session,
            "http://some.server.com/path/to/asset",
            params);

    //CHECK_EQUAL(m_test_avcu_session, session->get_avcu_session());
    POINTERS_EQUAL(NULL, session->get_http_manager(ABR_STREAM_AUDIO));
    POINTERS_EQUAL(NULL, session->get_http_manager(ABR_STREAM_VIDEO));
    POINTERS_EQUAL(NULL, session->get_http_manager(ABR_STREAM_SUBTITLE));

    delete session;
}

static ABR_SESSION AbrCreatePlaybackSessionFake(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config)
{
    CHECK_EQUAL_TEXT(ABR_SESSION_TYPE_PLAYBACK, config._sessionType, "Wrong ABR session type created");

    f_abrCallbacks = callbacks;
    f_abrConfig = config;

    return TEST_ABR_SESSION_ID;
}


TEST_GROUP(PlaybackFromCache)
{
    void setup()
    {
        g_mockInstanceTrackers = &m_mockInstanceTrackers;

        MOCK_INSTANCE_TRACKER videoStreamMocks;
        MOCK_INSTANCE_TRACKER audioStreamMocks;
        MOCK_INSTANCE_TRACKER subsStreamMocks;

        videoStreamMocks.type = ABR_STREAM_VIDEO;
        audioStreamMocks.type = ABR_STREAM_AUDIO;
        subsStreamMocks.type = ABR_STREAM_SUBTITLE;

        g_mockInstanceTrackers->push_back(videoStreamMocks);
        g_mockInstanceTrackers->push_back(audioStreamMocks);
        g_mockInstanceTrackers->push_back(subsStreamMocks);

        AbrCreateSession_AbiExtDrmNoFlgNoSS_fake.custom_fake = AbrCreatePlaybackSessionFake;

        mock("mem").ignoreOtherCalls();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();

        g_mockInstanceTrackers->clear();

        RESET_FAKE(AbrCreateSession_AbiExtDrmNoFlgNoSS);
        RESET_FAKE(AbrGetUserData);
    }
    porting::vector<MOCK_INSTANCE_TRACKER> m_mockInstanceTrackers;
};

TEST(PlaybackFromCache, playback_with_cache_folder_creates_cache_manager_instance_and_resticts_bitrate)
{
    AVCU_ABR_WRAPPER_Handle handle;
    uint32_t avcuSession = 1U;
    AbrWrapper::CircularBuffer *circ_buff;

    g_mockInstanceTrackers->at(0).buffer_size = VIDEO_CIRCULAR_BUFFER_SIZE;
    g_mockInstanceTrackers->at(1).buffer_size = AUDIO_CIRCULAR_BUFFER_SIZE;
    g_mockInstanceTrackers->at(2).buffer_size = SUBTITLE_CIRCULAR_BUFFER_SIZE;


    std::string manifest("http://server.domain.com/download/asset");
    std::string cache("A:/Path/to/a/location/on/disk");

    // Check that the CacheManager is passed the path to the cache folder
    mock("cm").expectOneCall("CacheManager")
        .withStringParameter("cacheFolder", cache.c_str())
        .withParameter("type", ABR_STREAM_VIDEO);

    mock("cm").expectOneCall("CacheManager")
        .withStringParameter("cacheFolder", cache.c_str())
        .withParameter("type", ABR_STREAM_AUDIO);

    mock("cm").expectOneCall("CacheManager")
        .withStringParameter("cacheFolder", cache.c_str())
        .withParameter("type", ABR_STREAM_SUBTITLE);

    mock("cb").expectOneCall("CircularBuffer with size")
        .withParameter("buffer_size", g_mockInstanceTrackers->at(0).buffer_size);

    mock("cb").expectOneCall("CircularBuffer with size")
        .withParameter("buffer_size", g_mockInstanceTrackers->at(1).buffer_size);

    mock("cb").expectOneCall("CircularBuffer with size")
        .withParameter("buffer_size", g_mockInstanceTrackers->at(2).buffer_size);


    // Check that the HttpManager is passed a CacheManager instance
    // This check is done within the mock HttpManager class using the
    // global MOCK_INSTANCE_TRACKER vector
    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH);

    mock("hm").expectOneCall("HttpManager")
        .withParameter("job_type", HTTP_MANAGER_JOB_TYPE_DASH);


    mock("wc").expectOneCall("WorkerController");
    mock("wc").expectOneCall("start");

    // There will be other mock calls to other classes, but we don't really care
    // about those in this instance.
    mock("pc").ignoreOtherCalls();
    mock("hrs").ignoreOtherCalls();
    mock("pp").ignoreOtherCalls();
    mock("dm").ignoreOtherCalls();
    mock("wc").ignoreOtherCalls();

    mock("ss").expectOneCall("StreamSelector");
    mock("ss").expectOneCall("set_subchannel_restriction")
        .withParameter("restriction", StreamSelector::VIDEO_HIGHEST_BITRATE_ONLY);

    mock("ss").ignoreOtherCalls();

    AVCU_ABR_WRAPPER_API_DecryptionParams decryptionParams;

    AVCU_ABR_WRAPPER_API_StreamingSessionParams sessionParams;

    sessionParams.avcu_session = avcuSession;
    sessionParams.cmd_region_size = 0;
    sessionParams.p_cmd_region = NULL;
    sessionParams.p_manifest_uri = (uint8_t*) manifest.c_str();
    sessionParams.decryption_params = &decryptionParams;
    sessionParams.is_hd_constrained = false;
    sessionParams.p_cache_folder = cache.c_str();

    // Create a playback session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_CreateSession(
                    &handle,
                    &sessionParams)));

    mock("hm").expectNCalls(3, "~HttpManager");
    mock("cm").expectNCalls(3, "~CacheManager");
    mock("cb").expectNCalls(3, "~CircularBuffer");

    // Destroy it
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_ABR_WRAPPER_API_DestroySession(handle)));
}

