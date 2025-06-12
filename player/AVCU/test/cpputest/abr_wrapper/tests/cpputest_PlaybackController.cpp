#include "abr_wrapper_playback_controller.hpp"
#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include "avcu_api.h"

#include "abr_api.fff.h"

class TEST_GROUP_CppUTestGroupPlaybackControllerInitialState * initialStateInstance;
class TEST_GROUP_CppUTestGroupPlaybackControllerPlaybackStarted * PlaybackStartedInstance;

static const ABR_SEEK_BOUNDARY_CLIPPING abr_seek_not_clipped = ABR_SEEK_NOT_CLIPPED;

TEST_GROUP(PlaybackControllerInitialState)
{
    ABR_SESSION                    m_abr_session;
    AbrWrapper::PlaybackController *m_controller;
    void setup()
    {
        RESET_FAKE(AbrGetCurrentPosition);
        RESET_FAKE(AbrSeek);
        RESET_FAKE(AbrSetTrickSpeed);
        m_abr_session = (void*)0x01020304;
        m_controller = new AbrWrapper::PlaybackController();
        m_controller->set_abr_session(m_abr_session);

        initialStateInstance = this;

        mock().setDataObject("controllerInstance", "AbrWrapper::PlaybackController", m_controller);

    }

    void teardown()
    {
        delete m_controller;
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(PlaybackControllerInitialState, playback_is_not_started_and_not_paused)
{
    CHECK_EQUAL(false, m_controller->is_started());
    CHECK_EQUAL(false, m_controller->is_paused());
};

TEST(PlaybackControllerInitialState, playback_can_be_started)
{
    mock()
        .expectOneCall("AbrStart")
        .withParameter("session", m_abr_session);

    m_controller->start();
    CHECK_EQUAL(true, m_controller->is_started());
};

TEST(PlaybackControllerInitialState, playback_can_t_be_paused_when_not_started)
{
    m_controller->pause();
};

TEST(PlaybackControllerInitialState, playback_can_t_be_resumed_when_not_started)
{
    m_controller->resume();
};

TEST(PlaybackControllerInitialState, playback_can_t_be_stopped_when_not_started)
{
    mock()
        .expectOneCall("AbrStop")
        .withParameter("session", m_abr_session)
        .ignoreOtherParameters();

    m_controller->stop();
    m_controller->stop();
};

TEST(PlaybackControllerInitialState, playback_can_t_retrieve_position_when_not_started)
{
    CHECK_EQUAL(-1, m_controller->get_current_position(ABR_POSITION_START_POINT));
    CHECK_EQUAL(0, AbrGetCurrentPosition_fake.call_count);
};

TEST(PlaybackControllerInitialState, playback_can_t_seek_when_not_started)
{
    mock().expectNoCall("AbrGetLastSeekPosition");

    m_controller->seek(10, ABR_POSITION_START_POINT);
    CHECK_EQUAL(0, AbrSeek_fake.call_count);
};

TEST(PlaybackControllerInitialState, playback_can_t_retrieve_seek_position_when_not_started)
{
    enum ABR_SEEK_BOUNDARY_CLIPPING clipping;

    mock().expectNoCall("AbrGetLastSeekPosition");

    CHECK_EQUAL(-1, m_controller->get_last_seek_position(&clipping));
};


enum ABR_SET_TRICK_SPEED_RESULT InitialStateFakeAbrSetTrickSpeed(const ABR_SESSION session, const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection)
{
    initialStateInstance->m_controller->handle_streaming_ready();

    return ABR_SET_TRICK_SPEED_OK;
}

TEST(PlaybackControllerInitialState, set_speed_when_not_started_results_in_call_to_abr_lib)
{
    int speed = 16000;

    AbrSetTrickSpeed_fake.custom_fake = InitialStateFakeAbrSetTrickSpeed;

    CHECK_EQUAL(AVCU_API_STATUS_OK, m_controller->set_speed(speed));

    CHECK_EQUAL(1, AbrSetTrickSpeed_fake.call_count);
    CHECK_EQUAL(m_abr_session, AbrSetTrickSpeed_fake.arg0_val);
    CHECK_EQUAL(ABR_TRICK_MODE_TYPE_IFRAME, AbrSetTrickSpeed_fake.arg1_val);
    CHECK_EQUAL(speed, AbrSetTrickSpeed_fake.arg2_val);
}

TEST_GROUP(PlaybackControllerPlaybackStarted)
{
    ABR_SESSION                     m_abr_session;
    AbrWrapper::PlaybackController *m_controller;
    void setup()
    {
        RESET_FAKE(AbrGetCurrentPosition);
        RESET_FAKE(AbrSeek);
        RESET_FAKE(AbrSetTrickSpeed);

        m_abr_session = (void*)0x01020304;
        m_controller = new AbrWrapper::PlaybackController();
        m_controller->set_abr_session(m_abr_session);

        mock().setDataObject("controllerInstance", "AbrWrapper::PlaybackController", m_controller);

        mock()
            .expectOneCall("AbrStart")
            .withParameter("session", m_abr_session);

        m_controller->start();
        CHECK_EQUAL(true, m_controller->is_started());
        CHECK_EQUAL(false, m_controller->is_paused());

        PlaybackStartedInstance = this;
    }

    void teardown()
    {
        delete m_controller;
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(PlaybackControllerPlaybackStarted, playback_can_only_be_started_once)
{
    m_controller->start();
};

TEST(PlaybackControllerPlaybackStarted, playback_can_be_paused)
{
    mock()
        .expectOneCall("AbrPause")
        .withParameter("session", m_abr_session);

    m_controller->pause();
    CHECK_EQUAL(true, m_controller->is_started());
    CHECK_EQUAL(true, m_controller->is_paused());
};

TEST(PlaybackControllerPlaybackStarted, playback_can_be_stopped)
{
    mock()
        .expectOneCall("AbrStop")
        .withParameter("session", m_abr_session)
        .withParameter("stopMode", ABR_STOP_MOSTLY);

    m_controller->stop();
    CHECK_EQUAL(false,                     m_controller->is_started());
    CHECK_EQUAL(false,                     m_controller->is_paused());
};

TEST(PlaybackControllerPlaybackStarted, playback_cannot_be_resumed)
{
    m_controller->resume();
    CHECK_EQUAL(true,  m_controller->is_started());
    CHECK_EQUAL(false, m_controller->is_paused());
};

TEST(PlaybackControllerPlaybackStarted, can_retrieve_the_current_position)
{
    int position = m_controller->get_current_position(ABR_POSITION_START_POINT);
    CHECK_EQUAL(1, AbrGetCurrentPosition_fake.call_count);
    CHECK_EQUAL(m_abr_session, AbrGetCurrentPosition_fake.arg0_val);
    CHECK_EQUAL(ABR_POSITION_START_POINT, AbrGetCurrentPosition_fake.arg1_val);
    CHECK_EQUAL(0, position);
};

TEST(PlaybackControllerPlaybackStarted, can_retrieve_last_seek_position)
{
    mock().expectOneCall("AbrGetLastSeekPosition")
        .withParameter("session", m_abr_session)
        .withOutputParameterReturning("clipping", &abr_seek_not_clipped, sizeof(abr_seek_not_clipped))
        .andReturnValue(0);

    enum ABR_SEEK_BOUNDARY_CLIPPING clipping;
    int position = m_controller->get_last_seek_position(&clipping);

    CHECK_EQUAL(0, position);
}

TEST(PlaybackControllerPlaybackStarted, can_seek_to_position)
{
    mock().expectOneCall("AbrGetLastSeekPosition")
        .withParameter("session", m_abr_session)
        .withOutputParameterReturning("clipping", &abr_seek_not_clipped, sizeof(abr_seek_not_clipped))
        .andReturnValue(0);

    m_controller->seek(10, ABR_POSITION_START_POINT);
    CHECK_EQUAL(1, AbrSeek_fake.call_count);
    CHECK_EQUAL(m_abr_session, AbrSeek_fake.arg0_val);
    CHECK_EQUAL(10, AbrSeek_fake.arg1_val);
    CHECK_EQUAL(ABR_POSITION_START_POINT, AbrSeek_fake.arg2_val);

}

TEST(PlaybackControllerPlaybackStarted, set_speed_when_started_has_no_effect)
{
    int initial_speed;
    int speed = 16000;

    initial_speed = m_controller->get_speed();
    CHECK_EQUAL(1000, initial_speed);

    CHECK_EQUAL(AVCU_API_STATUS_FAILURE, m_controller->set_speed(speed));
    CHECK_EQUAL(0, AbrSetTrickSpeed_fake.call_count);
    CHECK_EQUAL(1000, m_controller->get_speed());
}

void ResumeFakePostsReadyCallback(const ABR_SESSION session)
{
    PlaybackStartedInstance->m_controller->handle_streaming_ready();
}

enum ABR_SET_TRICK_SPEED_RESULT PlaybackStartedFakeAbrSetTrickSpeed(const ABR_SESSION session, const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection)
{
    PlaybackStartedInstance->m_controller->handle_streaming_ready();

    return ABR_SET_TRICK_SPEED_OK;
}


TEST(PlaybackControllerPlaybackStarted, resume_from_trickmode_sequence)
{
    AbrSetTrickSpeed_fake.custom_fake = PlaybackStartedFakeAbrSetTrickSpeed;

    // First, go to trick speed
    int speed = 16000;

    mock()
        .expectOneCall("AbrStop")
        .withParameter("session", m_abr_session)
        .ignoreOtherParameters();

    m_controller->stop();
    m_controller->set_speed(speed);

    mock()
        .expectOneCall("AbrStart")
        .withParameter("session", m_abr_session);

    m_controller->start();

    CHECK_EQUAL(16000, m_controller->get_speed());

    // Now the sequence to go back to x1
    mock()
        .expectOneCall("AbrPause")
        .withParameter("session", m_abr_session);

    m_controller->pause();

    CHECK_EQUAL(0, m_controller->get_speed());

    m_controller->handle_streaming_ready();
    mock()
        .expectOneCall("AbrResume")
        .withParameter("session", m_abr_session);

    m_controller->resume();

    CHECK_EQUAL(1000, m_controller->get_speed());

    m_controller->start();
    // Playback is already started, so will not call AbrStart again
    CHECK_EQUAL(1000, m_controller->get_speed());
}



TEST_GROUP(PlaybackControllerPlaybackPaused)
{
    ABR_SESSION                    m_abr_session;
    AbrWrapper::PlaybackController *m_controller;
    void setup()
    {
        RESET_FAKE(AbrSetTrickSpeed);

        m_abr_session = (void*)0x01020304;
        m_controller = new AbrWrapper::PlaybackController();
        m_controller->set_abr_session(m_abr_session);

        mock().setDataObject("controllerInstance", "AbrWrapper::PlaybackController", m_controller);

        mock()
            .expectOneCall("AbrStart")
            .withParameter("session", m_abr_session);

        m_controller->start();
        CHECK_EQUAL(true,          m_controller->is_started());
        CHECK_EQUAL(false,         m_controller->is_paused());
        mock()
            .expectOneCall("AbrPause")
            .withParameter("session", m_abr_session);

        m_controller->pause();
        CHECK_EQUAL(true,          m_controller->is_paused());
        CHECK_EQUAL(true,          m_controller->is_started());
    }

    void teardown()
    {
        delete m_controller;
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(PlaybackControllerPlaybackPaused, playback_cannot_be_started_when_paused)
{
    m_controller->start();
    CHECK_EQUAL(true, m_controller->is_paused());
    CHECK_EQUAL(true, m_controller->is_started());

}

TEST(PlaybackControllerPlaybackPaused, playback_cannot_be_paused_when_already_paused)
{
    m_controller->pause();
    CHECK_EQUAL(true, m_controller->is_paused());
    CHECK_EQUAL(true, m_controller->is_started());
};

TEST(PlaybackControllerPlaybackPaused, playback_can_be_resumed)
{
    mock()
        .expectOneCall("AbrResume")
        .withParameter("session", m_abr_session);

    m_controller->resume();
    CHECK_EQUAL(true, m_controller->is_started());
    CHECK_EQUAL(false, m_controller->is_paused());
};

TEST(PlaybackControllerPlaybackPaused, playback_can_be_stopped)
{
    mock()
        .expectOneCall("AbrStop")
        .withParameter("session", m_abr_session)
        .withParameter("stopMode", ABR_STOP_MOSTLY);

    m_controller->stop();
    CHECK_EQUAL(false, m_controller->is_started());
    CHECK_EQUAL(false, m_controller->is_paused());
};

TEST(PlaybackControllerPlaybackPaused, set_speed_when_started_has_no_effect)
{
    int initial_speed;
    int speed = 16000;

    initial_speed = m_controller->get_speed();
    CHECK_EQUAL(0, initial_speed);

    CHECK_EQUAL(AVCU_API_STATUS_FAILURE, m_controller->set_speed(speed));
    CHECK_EQUAL(0, AbrSetTrickSpeed_fake.call_count);
    CHECK_EQUAL(0, m_controller->get_speed());
}

TEST_GROUP(PlaybackControllerPlaybackStopped)
{
    ABR_SESSION                    m_abr_session;
    AbrWrapper::PlaybackController *m_controller;
    void setup()
    {
        RESET_FAKE(AbrGetCurrentPosition);
        RESET_FAKE(AbrSeek);

        m_abr_session = (void*)0x01020304;
        m_controller = new AbrWrapper::PlaybackController();
        m_controller->set_abr_session(m_abr_session);

        mock().setDataObject("controllerInstance", "AbrWrapper::PlaybackController", m_controller);

        mock()
            .expectOneCall("AbrStart")
            .withParameter("session", m_abr_session);

        m_controller->start();
        CHECK_EQUAL(true,          m_controller->is_started());
        CHECK_EQUAL(false,         m_controller->is_paused());

        mock()
            .expectOneCall("AbrStop")
            .withParameter("session", m_abr_session)
            .ignoreOtherParameters();

        m_controller->stop();
        CHECK_EQUAL(false,          m_controller->is_paused());
        CHECK_EQUAL(false,          m_controller->is_started());
    }

    void teardown()
    {
        delete m_controller;
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(PlaybackControllerPlaybackStopped, playback_can_be_started_when_stopped)
{
    mock()
        .expectOneCall("AbrStart")
        .withParameter("session", m_abr_session);

    m_controller->start();
    CHECK_EQUAL(true, m_controller->is_started());
};

TEST(PlaybackControllerPlaybackStopped, playback_can_t_be_paused_when_stopped)
{
    m_controller->pause();
};

TEST(PlaybackControllerPlaybackStopped, playback_can_t_be_resumed_when_stopped)
{
    m_controller->resume();
};

TEST(PlaybackControllerPlaybackStopped, playback_can_t_be_stopped_when_stopped)
{
    m_controller->stop();
};

TEST(PlaybackControllerPlaybackStopped, playback_can_be_retrieve_position_when_stopped)
{
    int position = m_controller->get_current_position(ABR_POSITION_START_POINT);
    CHECK_EQUAL(1, AbrGetCurrentPosition_fake.call_count);
    CHECK_EQUAL(m_abr_session, AbrGetCurrentPosition_fake.arg0_val);
    CHECK_EQUAL(ABR_POSITION_START_POINT, AbrGetCurrentPosition_fake.arg1_val);
    CHECK_EQUAL(0, position);
};

TEST(PlaybackControllerPlaybackStopped, playback_can_be_retrieve_seek_position_when_stopped)
{
    mock().expectOneCall("AbrGetLastSeekPosition")
        .withParameter("session", m_abr_session)
        .withOutputParameterReturning("clipping", &abr_seek_not_clipped, sizeof(abr_seek_not_clipped))
        .andReturnValue(0);

    enum ABR_SEEK_BOUNDARY_CLIPPING clipping;
    int position = m_controller->get_last_seek_position(&clipping);
    CHECK_EQUAL(0, position);
};

TEST(PlaybackControllerPlaybackStopped, playback_can_be_seek_when_stopped)
{
    mock().expectOneCall("AbrGetLastSeekPosition")
        .withParameter("session", m_abr_session)
        .withOutputParameterReturning("clipping", &abr_seek_not_clipped, sizeof(abr_seek_not_clipped))
        .andReturnValue(0);

    m_controller->seek(10, ABR_POSITION_START_POINT);
    CHECK_EQUAL(1, AbrSeek_fake.call_count);
    CHECK_EQUAL(m_abr_session, AbrSeek_fake.arg0_val);
    CHECK_EQUAL(10, AbrSeek_fake.arg1_val);
    CHECK_EQUAL(ABR_POSITION_START_POINT, AbrSeek_fake.arg2_val);

};

