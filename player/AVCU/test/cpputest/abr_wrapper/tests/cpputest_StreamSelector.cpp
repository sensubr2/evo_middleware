#include "abr_wrapper_stream_selector.hpp"
#include "CppUTest/TestHarness.h"
#include <cstring>  // for memcpy

#include "systemutil_api.fff.h"
#include "abr_api.fff.h"
#include "abr_wrapper_stream_selector_adapter.hpp"
#include "abr_wrapper_utils.hpp"
#include "system_stream_types.h"

#define AUDIO_1 (0xA)
#define AUDIO_2 (0xB)
#define VIDEO_1 (0xC)
#define VIDEO_2 (0xD)
#define VIDEO_3 (0xE)
#define SUBTS_1 (0x6)
#define SUBTS_2 (0x7)
#define SUBTS_3 (0x8)
#define SUBTS_4 (0x9)

template<typename Tag, typename Tag::type M>
struct AccessPrivates {
    friend typename Tag::type get(Tag) {
        return M;
    }
};

struct Selector_cvar_stream_refresh {
    typedef AbrWrapper::Utils::Condition AbrWrapper::StreamSelector::*type;
    friend type get(Selector_cvar_stream_refresh);
};

template struct AccessPrivates<Selector_cvar_stream_refresh, &AbrWrapper::StreamSelector::m_cond_stream_refresh>;

struct Utils_cvar {
    typedef SYSTEMUTIL_SYNC_Cond_t AbrWrapper::Utils::Condition::*type;
    friend type get(Utils_cvar);
};

template struct AccessPrivates<Utils_cvar, &AbrWrapper::Utils::Condition::m_condition>;

SYSTEMUTIL_SYNC_Cond_t *f_cvar = NULL;
uint32_t f_cvar_calls_count = 0u;

static SYSTEM_STATUS mem_SYSTEMUTIL_SYNC_CondSignal(SYSTEMUTIL_SYNC_Cond_t* cond)
{
    if (f_cvar == cond)
    {
        f_cvar_calls_count ++;
    }
    return SYSTEMUTIL_STATUS_OK;
}

class TEST_GROUP_CppUTestGroupStreamSelector* testInstance;

TEST_GROUP(StreamSelector)
{
    friend class AbrWrapper::StreamSelector;

    ABR_SESSION                     m_abr_session;
    AbrWrapper::StreamSelector      *m_selector;

    uint32_t m_numStreams;
    ABR_STREAM_DETAIL *m_inStreams;

    int m_selectedVideo;
    int m_selectedAudio;

    int m_expect_n_cvar_signals;

    void setup()
    {
        SYSTEMUTIL_SYNC_CondSignal_fake.custom_fake = mem_SYSTEMUTIL_SYNC_CondSignal;
        f_cvar_calls_count = 0u;

        m_abr_session = (void*)0x01020304;

        m_selectedVideo = VIDEO_1;
        m_selectedAudio = AUDIO_1;

        m_selector = new AbrWrapper::StreamSelector("dummy_URI");
        m_selector->set_abr_session(m_abr_session);

        m_numStreams = 9;

        m_inStreams = (ABR_STREAM_DETAIL *)calloc(9, sizeof(ABR_STREAM_DETAIL));
        m_inStreams[0]._id = VIDEO_1;
        m_inStreams[0]._type = ABR_STREAM_VIDEO;
        m_inStreams[0]._fullCodecName = "avc1.4d401e";
        m_inStreams[1]._id = VIDEO_2;
        m_inStreams[1]._type = ABR_STREAM_VIDEO;
        m_inStreams[1]._fullCodecName = "avc1.64401f";
        m_inStreams[2]._id = AUDIO_1;
        m_inStreams[2]._type = ABR_STREAM_AUDIO;
        m_inStreams[2]._fullCodecName = "mp4a.40.2";
        memcpy(m_inStreams[2]._lang, "eng", 3 * sizeof(char));
        m_inStreams[3]._id = AUDIO_2;
        m_inStreams[3]._type = ABR_STREAM_AUDIO;
        m_inStreams[3]._fullCodecName = "ac-3";
        memcpy(m_inStreams[3]._lang, "ger", 3 * sizeof(char));
        m_inStreams[4]._id = SUBTS_1;
        m_inStreams[4]._type = ABR_STREAM_SUBTITLE;
        m_inStreams[4]._fullCodecName = "stpp";
        memcpy(m_inStreams[4]._lang, "eng", 3 * sizeof(char));
        m_inStreams[5]._id = SUBTS_2;
        m_inStreams[5]._type = ABR_STREAM_SUBTITLE;
        m_inStreams[5]._fullCodecName = "wvtt";
        memcpy(m_inStreams[5]._lang, "eng", 3 * sizeof(char));
        m_inStreams[6]._id = SUBTS_3;
        m_inStreams[6]._type = ABR_STREAM_SUBTITLE;
        m_inStreams[6]._fullCodecName = "stpp";
        memcpy(m_inStreams[6]._lang, "ger", 3 * sizeof(char));
        m_inStreams[7]._id = SUBTS_4;
        m_inStreams[7]._type = ABR_STREAM_SUBTITLE;
        m_inStreams[7]._fullCodecName = "wvtt";
        memcpy(m_inStreams[7]._lang, "ger", 3 * sizeof(char));
        m_inStreams[8]._id = VIDEO_3;
        m_inStreams[8]._type = ABR_STREAM_VIDEO;
        m_inStreams[8]._fullCodecName = "avc1.78201f";

        AbrWrapper::Utils::Condition &cond = m_selector->*get(Selector_cvar_stream_refresh());
        SYSTEMUTIL_SYNC_Cond_t &sysutl_cvar = cond.*get(Utils_cvar());
        f_cvar = &sysutl_cvar;

        m_expect_n_cvar_signals = 1;

        testInstance = this;

        RESET_FAKE(AbrTriggerStreamRefresh);
        RESET_FAKE(AbrSetSourceURI);
        RESET_FAKE(AbrQuerySourceUri);
    }

    void teardown()
    {
        free(m_inStreams);

        delete m_selector;
    }

    void call_and_check_stream_refresh()
    {
        int numAudioSelected = 0,numVideoSelected = 0;
        int selectedAudio = 0xFF, selectedVideo = 0xFF;

        m_selector->handle_refresh_streams(m_inStreams, m_numStreams);

        LONGS_EQUAL(m_expect_n_cvar_signals, f_cvar_calls_count);

        for(uint32_t i = 0 ; i < m_numStreams; ++i)
        {
            if (m_inStreams[i]._isSelected)
            {
                if (m_inStreams[i]._type == ABR_STREAM_AUDIO)
                {
                    numAudioSelected++;
                    selectedAudio = m_inStreams[i]._id;
                }

                if (m_inStreams[i]._type == ABR_STREAM_VIDEO)
                {
                    numVideoSelected++;
                    selectedVideo = m_inStreams[i]._id;
                }
            }
        }

        if (m_selectedAudio == -1) {
            LONGS_EQUAL(0, numAudioSelected);
        } else {
            LONGS_EQUAL(1, numAudioSelected);
            LONGS_EQUAL(m_selectedAudio, selectedAudio);
        }

        if (m_selectedVideo == -1) {
            LONGS_EQUAL(0, numVideoSelected);
        } else {
            LONGS_EQUAL(1, numVideoSelected);
            LONGS_EQUAL(m_selectedVideo, selectedVideo);
        }

    }

    void call_and_check_stream_refresh_for_abr_download()
    {
        int numAudioSelected = 0,numVideoSelected = 0,numSubtitleSelected = 0;
        int selectedVideo = 0xFF;

        m_selector->select_all_streams(true);
        m_selector->handle_refresh_streams(m_inStreams, m_numStreams);

        LONGS_EQUAL(m_expect_n_cvar_signals, f_cvar_calls_count);

        for(uint32_t i = 0 ; i < m_numStreams; ++i)
        {
            if (m_inStreams[i]._isSelected)
            {
                if (m_inStreams[i]._type == ABR_STREAM_AUDIO)
                {
                    numAudioSelected++;
                }

                if (m_inStreams[i]._type == ABR_STREAM_VIDEO)
                {
                    numVideoSelected++;
                    selectedVideo = m_inStreams[i]._id;
                }

                if (m_inStreams[i]._type == ABR_STREAM_SUBTITLE)
                {
                    numSubtitleSelected++;
                }
            }
        }
        LONGS_EQUAL(2, numAudioSelected);
        LONGS_EQUAL(1, numVideoSelected);
        if (m_selectedVideo == -1) {
            LONGS_EQUAL(VIDEO_1, selectedVideo);
        }
        else {
            LONGS_EQUAL(m_selectedVideo, selectedVideo);
        }
        LONGS_EQUAL(2, numSubtitleSelected);
    }

    void call_and_check_get_stream_info_for_abr_download()
    {
        int numAudioSelected = 0,numVideoSelected = 0,numSubtitleSelected = 0;
        AVCU_API_STREAM_INFO stream_info;

        m_selector->select_all_streams(true);
        m_selector->handle_refresh_streams(m_inStreams, m_numStreams);

        m_selector->get_stream_info(&stream_info);

        verify_stream_info(&stream_info);
    }

    void verify_stream_info(AVCU_API_STREAM_INFO * streamInfo)
    {
        LONGS_EQUAL(m_numStreams, streamInfo->esNumber);

        CHECK_EQUAL(VIDEO_1, streamInfo->esArray[0].streamId);
        CHECK_EQUAL(AVCU_API_STREAM_TYPE_VIDEO, streamInfo->esArray[0].streamType);
        CHECK_EQUAL(AVCU_API_STREAM_ENCODING_TYPE_V_AVC, streamInfo->esArray[0].encodingType);

        CHECK_EQUAL(VIDEO_2, streamInfo->esArray[1].streamId);
        CHECK_EQUAL(AVCU_API_STREAM_TYPE_VIDEO, streamInfo->esArray[1].streamType);
        CHECK_EQUAL(AVCU_API_STREAM_ENCODING_TYPE_V_AVC, streamInfo->esArray[1].encodingType);

        CHECK_EQUAL(AUDIO_1, streamInfo->esArray[2].streamId);
        CHECK_EQUAL(AVCU_API_STREAM_TYPE_AUDIO, streamInfo->esArray[2].streamType);
        CHECK_EQUAL(AVCU_API_STREAM_ENCODING_TYPE_A_AAC, streamInfo->esArray[2].encodingType);

        CHECK_EQUAL(AUDIO_2, streamInfo->esArray[3].streamId);
        CHECK_EQUAL(AVCU_API_STREAM_TYPE_AUDIO, streamInfo->esArray[3].streamType);
        CHECK_EQUAL(AVCU_API_STREAM_ENCODING_TYPE_A_AC3, streamInfo->esArray[3].encodingType);
    }
};

void TestTriggerStreamRefresh(ABR_SESSION session)
{
    testInstance->call_and_check_stream_refresh();
}

int TestSetSourceURI(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode)
{
    testInstance->call_and_check_stream_refresh();
    return 1;
}

int TestQuerySourceURI(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode)
{
    testInstance->call_and_check_stream_refresh();
    return 1;
}


TEST(StreamSelector, check_codec_conversion_to_avcu_types)
{
    std::vector<std::pair<AVCU_API_STREAM_ENCODING_TYPE, const char *> >video_codec_pairs;

    video_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_V_AVC, "avc1.4d401e"));
    video_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_V_AVC, "avc3"));
    video_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_V_HEVC, "hev1"));
    video_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_V_HEVC, "hvc1"));
    video_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_UNDEF, "dum1"));

    for (std::vector<std::pair<AVCU_API_STREAM_ENCODING_TYPE, const char *> >::const_iterator iter = video_codec_pairs.begin();
            iter != video_codec_pairs.end();
            ++iter)
    {
       CHECK_EQUAL(iter->first, CallPrivate_convert_2_avcu_video_codec(iter->second));
    }

    std::vector<std::pair<AVCU_API_STREAM_ENCODING_TYPE, const char *> >audio_codec_pairs;

    audio_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_A_AAC, "mp4a.40.2"));
    audio_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_A_AAC, "mp4a.40.5"));
    audio_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_A_AAC, "mp4a.40.29"));
    audio_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_A_AC3, "ac-3"));
    audio_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_A_MP3, "mp4a.40.34"));
    audio_codec_pairs.push_back(std::make_pair(AVCU_API_STREAM_ENCODING_TYPE_UNDEF, "dum1"));

    for (std::vector<std::pair<AVCU_API_STREAM_ENCODING_TYPE, const char *> >::const_iterator iter = audio_codec_pairs.begin();
            iter != audio_codec_pairs.end();
            ++iter)
    {
       CHECK_EQUAL(iter->first, CallPrivate_convert_2_avcu_audio_codec(iter->second));
    }
}


TEST(StreamSelector, check_codec_conversion_to_system_stream_types)
{
    std::vector<std::pair<uint32_t, const char *> >video_codec_pairs;

    video_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC, "avc1.4d401e"));
    video_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC, "avc3"));
    video_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_VIDEO_ENC_HEVC, "hev1"));
    video_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_VIDEO_ENC_HEVC, "hvc1"));
    video_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_ENC_UNDEF, "dum1"));

    for (std::vector<std::pair<uint32_t, const char *> >::const_iterator iter = video_codec_pairs.begin();
            iter != video_codec_pairs.end();
            ++iter)
    {
       CHECK_EQUAL(iter->first, CallPrivate_convert_2_video_system_stream_type(iter->second));
    }

    std::vector<std::pair<uint32_t, const char *> >audio_codec_pairs;

    audio_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS, "mp4a.40.2"));
    audio_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS, "mp4a.40.5"));
    audio_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS, "mp4a.40.29"));
    audio_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3, "ac-3"));
    audio_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO, "mp4a.40.34"));
    audio_codec_pairs.push_back(std::make_pair(SYSTEM_STREAM_TYPE_ENC_UNDEF, "dum1"));

    for (std::vector<std::pair<uint32_t, const char *> >::const_iterator iter = audio_codec_pairs.begin();
            iter != audio_codec_pairs.end();
            ++iter)
    {
       CHECK_EQUAL(iter->first, CallPrivate_convert_2_audio_system_stream_type(iter->second));
    }
}

TEST(StreamSelector, check_population_of_stream_info_structure)
{
    AVCU_API_STREAM_INFO outStreams;

    CallPrivate_populate_stream_info(&outStreams, m_inStreams, m_numStreams);

    verify_stream_info(&outStreams);
}

TEST(StreamSelector, check_stream_refresh_with_nothing_selected)
{
    m_selectedAudio = -1;
    m_selectedVideo = -1;
    // Conditional variable will not be signalled because code will not be
    // in a position to wait on it
    m_expect_n_cvar_signals = 0u;

    call_and_check_stream_refresh();

}

TEST(StreamSelector, check_stream_refresh_for_abr_download_with_nothing_selected)
{
    m_selectedAudio = -1;
    m_selectedVideo = -1;
    // Conditional variable will not be signalled because code will not be
    // in a position to wait on it
    m_expect_n_cvar_signals = 0u;

    call_and_check_stream_refresh_for_abr_download();
}

TEST(StreamSelector, check_stream_refresh_for_abr_download_with_streams_selected)
{
    AVCU_API_SELECTED_STREAM selectedStreams = {AUDIO_2, VIDEO_2, 0x00};
    m_selectedAudio = AUDIO_2;
    m_selectedVideo = VIDEO_2;

    AbrTriggerStreamRefresh_fake.custom_fake = TestTriggerStreamRefresh;

    for(uint32_t i = 0 ; i < m_numStreams; ++i)
    {
        m_inStreams[i]._isSelected = false;
    }
    m_expect_n_cvar_signals = 1u;

    m_selector->begin_streaming();
    m_selector->trigger_stream_refresh(&selectedStreams);

    call_and_check_stream_refresh_for_abr_download();
}


TEST(StreamSelector, check_get_stream_info_for_abr_download_with_streams_selected)
{
    AVCU_API_SELECTED_STREAM selectedStreams = {AUDIO_2, VIDEO_2, 0x00};
    m_selectedAudio = AUDIO_2;
    m_selectedVideo = VIDEO_2;

    AbrTriggerStreamRefresh_fake.custom_fake = TestTriggerStreamRefresh;

    for(uint32_t i = 0 ; i < m_numStreams; ++i)
    {
        m_inStreams[i]._isSelected = false;
    }
    m_expect_n_cvar_signals = 1u;

    m_selector->begin_streaming();
    m_selector->trigger_stream_refresh(&selectedStreams);

    call_and_check_get_stream_info_for_abr_download();
}


TEST(StreamSelector, check_stream_refresh_with_streams_selected)
{
    AVCU_API_SELECTED_STREAM selectedStreams = {AUDIO_2, VIDEO_3, 0x00};

    m_selectedAudio = AUDIO_2;
    m_selectedVideo = VIDEO_3;

    AbrTriggerStreamRefresh_fake.custom_fake = TestTriggerStreamRefresh;

    for(uint32_t i = 0 ; i < m_numStreams; ++i)
    {
        m_inStreams[i]._isSelected = false;
    }

    m_expect_n_cvar_signals = 1u;

    m_selector->begin_streaming();
    m_selector->trigger_stream_refresh(&selectedStreams);

    LONGS_EQUAL(1, AbrTriggerStreamRefresh_fake.call_count);

    m_selectedAudio = AUDIO_1;
    selectedStreams.audioStreamId = AUDIO_1;

    for(uint32_t i = 0 ; i < m_numStreams; ++i)
    {
        m_inStreams[i]._isSelected = false;
    }

    m_expect_n_cvar_signals = 2u;
    m_selector->trigger_stream_refresh(&selectedStreams);

    LONGS_EQUAL(2, AbrTriggerStreamRefresh_fake.call_count);
}

TEST(StreamSelector, check_stream_selection_preserved_until_streaming_begins)
{
    AVCU_API_SELECTED_STREAM selectedStreams = {AUDIO_2, VIDEO_2, 0x00};

    m_selectedAudio = AUDIO_2;
    m_selectedVideo = VIDEO_2;

    AbrTriggerStreamRefresh_fake.custom_fake = TestTriggerStreamRefresh;

    for(uint32_t i = 0 ; i < m_numStreams; ++i)
    {
        m_inStreams[i]._isSelected = false;
    }

    // Conditional variable will not be signalled because code will not have
    // waited on it in the initial trigger_stream_refresh call
    m_expect_n_cvar_signals = 0u;

    m_selector->trigger_stream_refresh(&selectedStreams);

    LONGS_EQUAL(0, AbrTriggerStreamRefresh_fake.call_count);

    selectedStreams.audioStreamId = AUDIO_1;

    m_selector->begin_streaming();
    call_and_check_stream_refresh();
}



TEST(StreamSelector, check_read_stream_info)
{
    AVCU_API_STREAM_INFO streamInfo;

    AbrQuerySourceUri_fake.custom_fake = TestQuerySourceURI;
    m_selectedAudio = -1;
    m_selectedVideo = -1;

    m_selector->read_stream_info(&streamInfo);

    verify_stream_info(&streamInfo);

    uint32_t systemCodecType;
    ABR_STREAM_TYPE ABRStreamType;

    m_selector->find_stream_type(VIDEO_1, &systemCodecType);
    m_selector->find_stream_type(VIDEO_1, &ABRStreamType);
    CHECK_EQUAL(SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC, systemCodecType);
    CHECK_EQUAL(ABR_STREAM_VIDEO, ABRStreamType);
    m_selector->find_stream_type(VIDEO_2, &systemCodecType);
    CHECK_EQUAL(SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC, systemCodecType);
    m_selector->find_stream_type(AUDIO_1, &systemCodecType);
    m_selector->find_stream_type(AUDIO_1, &ABRStreamType);
    CHECK_EQUAL(SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS, systemCodecType);
    CHECK_EQUAL(ABR_STREAM_AUDIO, ABRStreamType);
    m_selector->find_stream_type(AUDIO_2, &systemCodecType);
    CHECK_EQUAL(SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3, systemCodecType);
}

TEST(StreamSelector, check_initial_seek_position_passed_to_ABR)
{
    m_selector->set_initial_seek_position(10000, ABR_POSITION_START_POINT);

    m_selector->begin_streaming();

    LONGS_EQUAL(10000, AbrSetSourceURI_fake.arg2_val);
    LONGS_EQUAL(ABR_POSITION_START_POINT, AbrSetSourceURI_fake.arg3_val);
}

TEST(StreamSelector, check_stream_refresh_on_seek)
{
    AbrTriggerStreamRefresh_fake.custom_fake = TestTriggerStreamRefresh;

    m_selectedAudio = AUDIO_2;
    m_selectedVideo = VIDEO_2;

    /* Streaming hits end of content. */
    m_selector->begin_streaming();
    m_selector->handle_eof();

    /* Stream selection changes - ABR hit EOF, so stream refresh is not getting called. */
    AVCU_API_SELECTED_STREAM selectedStreams = {AUDIO_2, VIDEO_2, 0x00};
    m_selector->trigger_stream_refresh(&selectedStreams);

    LONGS_EQUAL(0, AbrTriggerStreamRefresh_fake.call_count);

    /* Seek triggers stream refresh. */
    m_selector->handle_seek();

    LONGS_EQUAL(1, AbrTriggerStreamRefresh_fake.call_count);
}

TEST_GROUP(SubChannelSelectionWithHDRestriction)
{
    friend class AbrWrapper::StreamSelector;

    ABR_SESSION                     m_abr_session;
    AbrWrapper::StreamSelector      *m_selector;

    ABR_SUBCHANNEL_DETAIL subchannels[3];

    void setup()
    {
        subchannels[0]._verticalRes = 480;
        subchannels[0]._name = "low";
        subchannels[0]._bitrate = 1000;
        subchannels[1]._verticalRes = 1080;
        subchannels[1]._name = "med";
        subchannels[1]._bitrate = 2000;
        subchannels[2]._verticalRes = 2160;
        subchannels[2]._name = "high";
        subchannels[2]._bitrate = 3000;

    }

    void teardown()
    {
        delete m_selector;
    }

};

TEST(SubChannelSelectionWithHDRestriction, content_flagged_as_hd_constrained_will_not_allow_UHD_resolution_subchannels)
{
    m_selector = new AbrWrapper::StreamSelector("http://dummy_URI");

    m_selector->set_subchannel_restriction(AbrWrapper::StreamSelector::VIDEO_NOT_UHD);

    m_selector->handle_refresh_sub_channels(subchannels, sizeof(subchannels)/sizeof(ABR_SUBCHANNEL_DETAIL), 1000);

    CHECK_TRUE(subchannels[0]._canBeSelected);
    CHECK_TRUE(subchannels[1]._canBeSelected);
    CHECK_FALSE(subchannels[2]._canBeSelected);
}

TEST(SubChannelSelectionWithHDRestriction, content_not_flagged_as_hd_constrained_will_allow_UHD_resolution_subchannels)
{
    m_selector = new AbrWrapper::StreamSelector("http://dummy_URI");

    m_selector->handle_refresh_sub_channels(subchannels, sizeof(subchannels)/sizeof(ABR_SUBCHANNEL_DETAIL), 1000);

    CHECK_TRUE(subchannels[0]._canBeSelected);
    CHECK_TRUE(subchannels[1]._canBeSelected);
    CHECK_TRUE(subchannels[2]._canBeSelected);
}

TEST(SubChannelSelectionWithHDRestriction, selector_can_be_forced_to_choose_highest_bitrate_only)
{
    m_selector = new AbrWrapper::StreamSelector("http://dummy_URI");

    // Restrict selection to the highest bitrate only
    m_selector->set_subchannel_restriction(AbrWrapper::StreamSelector::VIDEO_HIGHEST_BITRATE_ONLY);

    m_selector->handle_refresh_sub_channels(subchannels, sizeof(subchannels)/sizeof(ABR_SUBCHANNEL_DETAIL), 1000);

    CHECK_FALSE(subchannels[0]._canBeSelected);
    CHECK_FALSE(subchannels[1]._canBeSelected);
    CHECK_TRUE(subchannels[2]._canBeSelected);

    // Set two subchannels to have the same highest bitrate
    subchannels[1]._bitrate = subchannels[2]._bitrate;
    // Refresh again and expect only the first subchannel with the highest bitrate to be selected.
    m_selector->handle_refresh_sub_channels(subchannels, sizeof(subchannels)/sizeof(ABR_SUBCHANNEL_DETAIL), 1000);

    CHECK_FALSE(subchannels[0]._canBeSelected);
    CHECK_TRUE(subchannels[1]._canBeSelected);
    CHECK_FALSE(subchannels[2]._canBeSelected);

    // Lift the restrictions
    m_selector->set_subchannel_restriction(AbrWrapper::StreamSelector::NO_RESTRICTION);

    m_selector->handle_refresh_sub_channels(subchannels, sizeof(subchannels)/sizeof(ABR_SUBCHANNEL_DETAIL), 1000);

    CHECK_TRUE(subchannels[0]._canBeSelected);
    CHECK_TRUE(subchannels[1]._canBeSelected);
    CHECK_TRUE(subchannels[2]._canBeSelected);
}

