#include "abr_wrapper_session.hpp"
#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include "abr_api.fff.h"
#include "http_api.fff.h"
#include "systemutil_api.fff.h"
#include "systemutil_api.local.fff.h"

#include <iostream>

extern "C"
{
    /* Add c only include files here */
    #include "abr_wrapper_api.h"
}

static ABR_CALLBACKS f_session_callbacks;
static ABR_SESSION_CONFIG f_session_config;
static AbrWrapper::Session  *f_session;

static uint32_t f_current_time_ms = 0;
SYSTEM_STATUS   f_content_retrieval_error;

#define N_NANOSECONDS_IN_MILLISECOND 1000000u
#define N_MILLISECONDS_IN_SECOND 1000u

static SYSTEM_STATUS mem_SYSTEMUTIL_SYNC_GetTime(SYSTEMUTIL_SYNC_timespec *ts)
{
    ts->tv_sec  = (f_current_time_ms / N_MILLISECONDS_IN_SECOND);
    ts->tv_nsec = (f_current_time_ms % N_MILLISECONDS_IN_SECOND) * N_NANOSECONDS_IN_MILLISECOND;

    return SYSTEMUTIL_STATUS_OK;
}

class TEST_GROUP_CppUTestGroupSession * sessionTestInstance;

ABR_SESSION AbrCreateSessionFake(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config);

ABR_USER_DATA SessionTest_AbrGetUserData(ABR_SESSION session)
{
    return f_session;
}


TEST_GROUP(Session)
{
    ABR_SESSION          m_abr_session;
    char                 avcu_abr_serialised_session_buffer[255];
    int                  avcu_abr_serialised_session_length;

    void setup()
    {
        m_abr_session = (void*)0x01020304;
        avcu_abr_serialised_session_length = 255u;

        //Remove the file used for storing the ABR session.
        remove("avcu_abr_session.dat");

        uint32_t                 avcu_session = 1u;
        uint32_t                 regionSize = 0x10u;;
        uint8_t                  cmRegion[1024];
        std::string              manifest_uri("http://testuri");

        sessionTestInstance = this;

        AbrGetUserData_fake.custom_fake = SessionTest_AbrGetUserData;

        RESET_FAKE(HTTP_API_Init);
        RESET_FAKE(HTTP_API_Term);
        RESET_FAKE(HTTP_API_ASYNC_Init);
        RESET_FAKE(HTTP_API_ASYNC_Term);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);
        RESET_FAKE(HTTP_API_ASYNC_DestroyQueue);
        RESET_FAKE(HTTP_API_Setopt);
        RESET_FAKE(HTTP_API_GetInfo);
        RESET_FAKE(HTTP_API_ASYNC_CreateQueue);

        RESET_FAKE(SYSTEMUTIL_SYNC_GetTime);

        HTTP_API_Init_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_Term_fake.return_val                       = HTTP_API_E_OK;
        HTTP_API_ASYNC_Init_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_Term_fake.return_val                 = HTTP_API_E_OK;
        HTTP_API_ASYNC_CreateQueue_fake.return_val          = (void*)0xABABABAB;
        HTTP_API_ASYNC_DestroyQueue_fake.return_val         = HTTP_API_E_OK;
        HTTP_API_Setopt_fake.return_val                     = HTTP_API_E_OK;
        HTTP_API_GetInfo_fake.return_val                    = HTTP_API_E_OK;

        SYSTEMUTIL_SYNC_GetTime_fake.custom_fake = mem_SYSTEMUTIL_SYNC_GetTime;

        AbrCreateSession_AbiExtDrmNoFlgNoSS_fake.custom_fake = AbrCreateSessionFake;

        AVCU_ABR_WRAPPER_API_StreamingSessionParams session_params = {0};

        session_params.avcu_session = avcu_session;
        session_params.cmd_region_size = regionSize;
        session_params.p_cmd_region = cmRegion;
        session_params.p_manifest_uri = (uint8_t*)manifest_uri.c_str();
        session_params.p_cache_folder = NULL;

        (void) AVCU_ABR_WRAPPER_API_CreateSession(
                (AVCU_ABR_WRAPPER_Handle*)&f_session,
                &session_params);
        f_session->create_abr_session();

        mock().setDataObject("controllerInstance", "AbrWrapper::PlaybackController", f_session->get_playback_controller());

    }

    void teardown()
    {
        if (NULL != f_session) {
            mock()
                .expectOneCall("AbrStop")
                .ignoreOtherParameters();
            SYSTEM_STATUS status = AVCU_ABR_WRAPPER_API_DestroySession(f_session);
            CHECK_EQUAL(AVCU_API_STATUS_OK, status);
        }

        RESET_FAKE(AbrSerialiseSession);
        RESET_FAKE(AbrRestoreSession);
        RESET_FAKE(AbrGetUserData);
        RESET_FAKE(AbrQuerySourceUri);
        RESET_FAKE( AbrSetTrickSpeed);
        RESET_FAKE(AbrCreateSession_AbiExtDrmNoFlgNoSS);

        mock().checkExpectations();
        mock().clear();
    }
};

ABR_SESSION AbrCreateSessionFake(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config)
{
    f_session_callbacks = callbacks;
    f_session_config = config;

    return sessionTestInstance->m_abr_session;
}

TEST(Session, session_store_and_apply_success)
{
    SYSTEM_STATUS status;
    char buffer[128];
    int buffer_length = 128;

    AbrSerialiseSession_fake.return_val = ABR_SERIALISE_SESSION_SUCCESS;
    AbrRestoreSession_fake.return_val = ABR_SERIALISE_SESSION_SUCCESS;

    status = AVCU_ABR_WRAPPER_API_SerialiseSession(f_session, buffer, &buffer_length);
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);
    CHECK_EQUAL(1, AbrSerialiseSession_fake.call_count);

    status = AVCU_ABR_WRAPPER_API_RestoreSession(f_session, buffer, &buffer_length);
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);
    CHECK_EQUAL(1, AbrRestoreSession_fake.call_count);

}

TEST(Session, session_store_and_apply_errors)
{
    SYSTEM_STATUS status;
    char buffer[128];
    int buffer_length = 128;

    AbrSerialiseSession_fake.return_val = ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;
    AbrRestoreSession_fake.return_val = ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;

    status = AVCU_ABR_WRAPPER_API_SerialiseSession(f_session, buffer, &buffer_length);
    CHECK_EQUAL(AVCU_API_STATUS_NO_AVAIL_MEM, status);
    CHECK_EQUAL(1, AbrSerialiseSession_fake.call_count);

    status = AVCU_ABR_WRAPPER_API_RestoreSession(f_session, buffer, &buffer_length);
    CHECK_EQUAL(AVCU_API_STATUS_NO_AVAIL_MEM, status);
    CHECK_EQUAL(1, AbrRestoreSession_fake.call_count);

    AbrSerialiseSession_fake.return_val = ABR_SERIALISE_SESSION_FAILED;
    AbrRestoreSession_fake.return_val = ABR_SERIALISE_SESSION_FAILED;

    status = AVCU_ABR_WRAPPER_API_SerialiseSession(f_session, buffer, &buffer_length);
    CHECK_EQUAL(AVCU_API_STATUS_FAILURE, status);
    CHECK_EQUAL(2, AbrSerialiseSession_fake.call_count);

    status = AVCU_ABR_WRAPPER_API_RestoreSession(f_session, buffer, &buffer_length);
    CHECK_EQUAL(AVCU_API_STATUS_FAILURE, status);
    CHECK_EQUAL(2, AbrRestoreSession_fake.call_count);
}

int IndexErrorAbrQuerySourceUri (const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode)
{

    // Make status callback with manifest download error
    CHECK_EQUAL(ABR_RETRY, f_session_callbacks._handleIndexingRetrievalError (f_session, ABR_STATUS_MALFORMED_URI));
    return 1;
}

void init_streaming(void)
{
    //Begin the streaming to excercise the speed settings.
    f_session->get_stream_selector()->begin_streaming();
    //Start Playback Controller
    mock()
        .expectOneCall("AbrStart")
        .ignoreOtherParameters();
    f_session->get_playback_controller()->start();
}

TEST(Session, error_code_when_reading_manifest_gets_propagated)
{
    AVCU_API_STREAM_INFO stream_info;

    AbrQuerySourceUri_fake.custom_fake = IndexErrorAbrQuerySourceUri;

    SYSTEM_STATUS status = AVCU_ABR_WRAPPER_API_ReadStreamInfo(f_session, &stream_info);
    CHECK_EQUAL(AVCU_API_STATUS_IO_ERROR, status);
}


TEST(Session, setspeed)
{
    SYSTEM_STATUS status;
    f_current_time_ms = 90u;

    AbrSetTrickSpeed_fake.return_val = ABR_SET_TRICK_SPEED_OK;

    init_streaming();
    //Set speed 0
    mock()
        .expectOneCall("AbrPause")
        .ignoreOtherParameters();

    status =  AVCU_ABR_WRAPPER_API_SetSpeed(f_session, 0);
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);
    CHECK_EQUAL(0,  f_session->get_playback_controller()->get_speed());

    //Set speed 1000
    mock()
        .expectOneCall("AbrResume")
        .ignoreOtherParameters();

    status =  AVCU_ABR_WRAPPER_API_SetSpeed(f_session, 1000);
    CHECK_EQUAL(1000,  f_session->get_playback_controller()->get_speed());
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);

    // Add some PTS values to data manager and check that interpolation works correctly
    f_session->get_data_manager()->set_last_delivered_pts(22500u);
    f_session->get_data_manager()->set_last_delivered_pts(32040u);
    // Time has progressed by 1 ms since first segment delivery, but we have no data
    // in the pes list so last delivered PTS should be returned */
    f_current_time_ms = 90u + 1u;
    LONGS_EQUAL(32040u, f_session->get_data_manager()->get_last_display_pts());

    //Set speed 2000
    mock()
        .expectOneCall("AbrStop")
        .ignoreOtherParameters();

    mock()
        .expectOneCall("AbrStart")
        .ignoreOtherParameters();

    status =  AVCU_ABR_WRAPPER_API_SetSpeed(f_session, 2000);
    CHECK_EQUAL(2000,  f_session->get_playback_controller()->get_speed());
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);
    CHECK_EQUAL(1, AbrSetTrickSpeed_fake.call_count);

    /* 3rd and 4th segment delivery */
    f_session->get_data_manager()->set_last_delivered_pts(41670u);
    f_session->get_data_manager()->set_last_delivered_pts(51210u);

    /* Time has progressed by 1 ms since first segment delivery. Tirck mode is active, so last delivered PTS should be returned. */
    f_current_time_ms = 90u + 2u;
    LONGS_EQUAL(51210U, f_session->get_data_manager()->get_last_display_pts());

    // Set speed back to 1000
    mock()
        .expectOneCall("AbrPause")
        .ignoreOtherParameters();

    mock()
        .expectOneCall("AbrResume")
        .ignoreOtherParameters();

    status =  AVCU_ABR_WRAPPER_API_SetSpeed(f_session, 1000);
    CHECK_EQUAL(1000,  f_session->get_playback_controller()->get_speed());
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);
    // ABR is already started, so we don't actually call it again

    /* Deliver 5th and 6th segments from a time *before* the trick mode segments */
    f_session->get_data_manager()->set_last_delivered_pts(22500);
    f_session->get_data_manager()->set_last_delivered_pts(32040U);

    LONGS_EQUAL(32040u, f_session->get_data_manager()->get_last_display_pts());
}

static void test_content_retrieval_error_listener_ex(uint32_t avcu_session, AVCU_API_ERROR_STATUS *error_status)
{
   f_content_retrieval_error = error_status->status;
}

TEST(Session, content_retrieval_error_gets_propagated_for_streaming)
{
    ABR_STATUS abr_status = ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE;
    ABR_DOWNLOADED_SEGMENT_STATUS segment_status;
    segment_status._statusCode = 503; // Service Unavailable

    AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx(f_session, test_content_retrieval_error_listener_ex);

    CHECK_EQUAL(ABR_RETRY, f_session_callbacks._handleContentRetrievalErrorEx(f_session, abr_status, &segment_status));
    CHECK_EQUAL(AVCU_API_STATUS_IP_NETWORK_DOWN, f_content_retrieval_error);
}

void eofListener(uint32_t avcu_session)
{
        mock().actualCall("eofListener");
}

void callEofOnDestroy(ABR_SESSION session) {
       f_session_callbacks._endOfContent(session);
}

TEST(Session, no_download_eof_callback_if_were_destroying_the_ABR_session)
{
    // Test checks that we don't make an eof callback if we get one from the ABR client
    // as a result of destroying the ABR session - the ABR client unpaced delivery thread
    // will make an end_of_content callback when it exits so we want to ensure that we don't
    // interpret this as being the end of the actual content.


    // Register our handler for DestroyAbrSession
    AbrDestroySession_fake.custom_fake = callEofOnDestroy;

    // Register our end of file listener
    AVCU_ABR_WRAPPER_API_RegisterEndOfFileListener(f_session, eofListener);

    // Check that the EOF callback comes through correctly when the session is not being destroyed
    mock().expectOneCall("eofListener");
    f_session_callbacks._endOfContent(m_abr_session);
    mock().checkExpectations();

    // Destroy the session
    mock()
        .expectOneCall("AbrStop")
        .ignoreOtherParameters();
    SYSTEM_STATUS status = AVCU_ABR_WRAPPER_API_DestroySession(f_session);
    CHECK_EQUAL(AVCU_API_STATUS_OK, status);

    // Check the end of file listener was not called.

    f_session = NULL;

}

static void diskFailureListener(uint32_t avcu_session, uint32_t status)
{
    mock().actualCall("diskFailureListener")
          .withParameter("status", status);
}

TEST(Session, successfull_callback_of_disk_failure_listener)
{
    f_session->disk_failure_notify(201);

    AVCU_ABR_WRAPPER_API_RegisterDiskFailureListener((AVCU_ABR_WRAPPER_Handle)f_session, diskFailureListener);

    mock().expectOneCall("diskFailureListener")
          .withParameter("status", 201);

    f_session->disk_failure_notify(201);
}

