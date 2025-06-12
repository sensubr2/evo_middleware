extern "C"
{
#include "diag_log.h"
}
#include "dvb.h"
#include "avcu_api.h"

#include "abr_wrapper_common_types.hpp"
#include "abr_wrapper_stream_selector.hpp"
#include "abr_wrapper_utils.hpp"
#include "system_stream_types.h"
#include "abrdiagnostics.h"
#include "avcu_config.h"

extern "C"{
extern AVCU_ABR_DIAGNOSTICS  g_avcu_diagnostics;
}

#define ABR_WRAPPER_MAX_URI_SIZE (4096u)
#define ABR_WRAPPER_STREAM_REFRESH_COND_TIMEOUT (100u) // ms
#ifndef ABR_WRAPPER_STREAM_SELECTION_COND_TIMEOUT
//ABR will timeout in 250msecs, so restrict blocks to safer <250
#define ABR_WRAPPER_STREAM_SELECTION_COND_TIMEOUT (200u) // ms
#endif
#define WAIT_TIME_FOR_QUERY_URI_COMPLETE_IN_MS 2000
#define HTTP_ERROR_CONTENT_NOT_FOUND  (404)
extern DIAG_LOG_uiSegmentId_t gAvcuSegmentId;

static bool comparator(int lhs, int rhs, AVCU_CONFIG_ABR_SUBCHANNEL_FILTER filter);

/* Copy the stream_detail from Source(ABR_STREAM_DETAIL) to destination(AVCU_STREAM_DETAIL).
It will be called from handle_refresh_streams callback.*/
static void copy_stream_info(ABR_STREAM_DETAIL *p_srcStream,int streams_count, porting::vector<AVCU_STREAM_DETAIL> *p_destStreams)
{
    int i=0;
    porting::vector<AVCU_STREAM_DETAIL>::iterator iter;

    p_destStreams->resize(streams_count);
    DIAG_LOG_MIL2(gAvcuSegmentId, ("Source streams_count=%d ",streams_count));
    for(i=0,iter= p_destStreams->begin();i<streams_count;i++,iter++)
    {
        uint32_t stream_id = AVCU_API_STREAM_ID_ILLEGAL;
        //if ABR provides 15-bit stream_id for HLS then As per MPEG standard conversion is required to get 13-bit value.
        //MW has selected pid in range of 13-bit value and same is used to find equivalent abr original pids.
        stream_id = get_ABR_to_MW_StreamId(p_srcStream[i]._id);
        iter->_id = stream_id;
        iter->_type = p_srcStream[i]._type;
        memcpy(iter->_lang,p_srcStream[i]._lang,LANG_SIZE);
        memcpy(iter->_videoCodec,p_srcStream[i]._videoCodec,LANG_SIZE);
        iter->_isSelected = p_srcStream[i]._isSelected;
        iter->_audioCodec = p_srcStream[i]._audioCodec;
        iter->_selectionProperties = p_srcStream[i]._selectionProperties;
        //Unused members _parentGroup,_friendlyName,_extendedLang

        memset(iter->_fullCodecName,'\0',CODEC_NAME_SIZE);
        if(p_srcStream[i]._fullCodecName!=NULL)
        {
            strcpy(iter->_fullCodecName,p_srcStream[i]._fullCodecName);
        }
        DIAG_LOG_MIL2(gAvcuSegmentId, ("info[stream_id(may be changed in src and destination)::stream_type::codec_name::lang] src:ABR[%d::%d::%s::%c%c%c%c] dest:AVCU[%d::%d::%s::%c%c%c%c]"
        ,p_srcStream[i]._id,p_srcStream[i]._type,(p_srcStream[i]._fullCodecName==NULL)?"empty":p_srcStream[i]._fullCodecName,p_srcStream[i]._lang[0],p_srcStream[i]._lang[1],p_srcStream[i]._lang[2],p_srcStream[i]._lang[3]
        ,iter->_id,iter->_type,(iter->_fullCodecName==NULL)?"empty":iter->_fullCodecName,iter->_lang[0],iter->_lang[1],iter->_lang[2],iter->_lang[3]));
    }
}

/* Both Source and destination structures are AVCU_STREAM_DETAIL.
It will be called when new period chunks detected.*/
static void copy_stream_info(porting::vector<AVCU_STREAM_DETAIL> *p_srcStream, porting::vector<AVCU_STREAM_DETAIL> *p_destStreams)
{
    porting::vector<AVCU_STREAM_DETAIL>::iterator iter;
    porting::vector<AVCU_STREAM_DETAIL>::iterator iter2;

    DIAG_LOG_MIL2(gAvcuSegmentId, ("Source streams_count=%d",p_srcStream->size()));
    for(iter= p_srcStream->begin(),iter2=p_destStreams->begin();iter != p_srcStream->end();iter++,iter2++)
    {
        iter2->_id = iter->_id;
        iter2->_type = iter->_type;
        memcpy(iter2->_lang,iter->_lang,LANG_SIZE);
        memcpy(iter2->_videoCodec,iter->_videoCodec,LANG_SIZE);
        iter2->_isSelected = iter->_isSelected;
        iter2->_audioCodec = iter->_audioCodec;
        iter2->_selectionProperties = iter->_selectionProperties;
        //Unused members _parentGroup,_friendlyName,_extendedLang

        memset(iter2->_fullCodecName,'\0',CODEC_NAME_SIZE);
        if(iter->_fullCodecName!=NULL)
        {
            strcpy(iter2->_fullCodecName,iter->_fullCodecName);
        }
        DIAG_LOG_MIL2(gAvcuSegmentId, ("info[stream_id(may be changed in src and destination)::stream_type::codec_name::lang] src:ABR[%d::%d::%s::%c%c%c%c] dest:AVCU[%d::%d::%s::%c%c%c%c]"
        ,iter->_id,iter->_type,(iter->_fullCodecName==NULL)?"empty":iter->_fullCodecName,iter->_lang[0],iter->_lang[1],iter->_lang[2],iter->_lang[3]
        ,iter2->_id,iter2->_type,(iter2->_fullCodecName==NULL)?"empty":iter2->_fullCodecName,iter2->_lang[0],iter2->_lang[1],iter2->_lang[2],iter2->_lang[3]));

    }
}


static void convert_avcu_video_encoding_2_codec(AVCU_API_STREAM_ENCODING_TYPE encoding_type, char* codec)
{
    DIAG_DECLARE_FUNCTION("convert_avcu_video_encoding_2_codec");

    switch(encoding_type)
    {
        case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
            porting::memcpy(codec, "avc1", 4);
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_API_STREAM_ENCODING_TYPE_V_AVC translated to %s",codec));
        break;

        case AVCU_API_STREAM_ENCODING_TYPE_V_HEVC:
            porting::memcpy(codec, "hvc1", 4);
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_API_STREAM_ENCODING_TYPE_V_HEVC translated to %s",codec));
        break;

        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid encoding type %d for video",encoding_type));
        break;
    }
}

static void convert_avcu_audio_encoding_2_codec(AVCU_API_STREAM_ENCODING_TYPE encoding_type, uint32_t* codec)
{
    DIAG_DECLARE_FUNCTION("convert_avcu_audio_encoding_2_codec");

    switch(encoding_type)
    {
        case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
            *codec = CODEC_AUDIO_MPEG1_LAYER2;
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_API_STREAM_ENCODING_TYPE_A_AAC translated to 0x%X",*codec));
        break;

        case AVCU_API_STREAM_ENCODING_TYPE_A_EAC3:
            *codec = CODEC_AUDIO_AC3_1;
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_API_STREAM_ENCODING_TYPE_A_EAC3 translated to 0x%X",*codec));
        break;

        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid encoding type %d for audio",encoding_type));
        break;
    }
}

static AVCU_API_STREAM_ENCODING_TYPE convert_2_avcu_subtitle_codec(const char *subtitleCodec)
{
    AVCU_API_STREAM_ENCODING_TYPE codec = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;

    /* FourCC length is only 4 chars by definition. we're allocating another byte for null terminator */
    char fourcc_string[5];

    DIAG_DECLARE_FUNCTION("convert_2_avcu_subtitle_codec");

    porting::memcpy(&fourcc_string, subtitleCodec, 4);

    /* adding null terminator */
    fourcc_string[4] = '\0';

    if (strcmp(fourcc_string,"stpp") == 0)
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_S_TTML;
    }
    else if (strcmp(fourcc_string,"wvtt") == 0)
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_S_WEBVTT;
    }
    else
    {
        /* By default STB supports only TTML. TODO: enhance in future if needed, */
        codec = AVCU_API_STREAM_ENCODING_TYPE_S_TTML;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("Stream subtitle codec %s translated to %u", fourcc_string, codec));

    return codec;
}
static AVCU_API_STREAM_ENCODING_TYPE convert_2_avcu_video_codec(const char *videoCodec)
{
    AVCU_API_STREAM_ENCODING_TYPE codec = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;

    /* FourCC length is only 4 chars by definition. we're allocating another byte for null terminator */
    char fourcc_string[5];

    DIAG_DECLARE_FUNCTION("convert_2_avcu_video_codec");

    porting::memcpy(&fourcc_string, videoCodec, 4);

    /* adding null terminator */
    fourcc_string[4] = '\0';

    if ((strcmp(fourcc_string,"avc3") == 0) || (strcmp(fourcc_string, "avc1") == 0))
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_V_AVC;
    }
    else if ((strcmp(fourcc_string,"hvc1") == 0) || (strcmp(fourcc_string,"hev1") == 0))
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_V_HEVC;
    }
    else
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("Stream video codec %s translated to %u", fourcc_string, codec));

    return codec;
}

static AVCU_API_STREAM_ENCODING_TYPE convert_2_avcu_audio_codec(const char *audioCodec)
{
    AVCU_API_STREAM_ENCODING_TYPE codec = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("convert_2_avcu_audio_codec");

    /* FourCC length is only 4 chars by definition. we're allocating another byte for null terminator */
    char fourcc_string[5];

    porting::memcpy(&fourcc_string, audioCodec, 4);

    /* adding null terminator */
    fourcc_string[4] = '\0';

    // Various different flavours of AAC
    if ((strcmp(audioCodec, "mp4a.40.2") == 0) ||
            (strcmp(audioCodec, "mp4a.40.5") == 0) ||
            (strcmp(audioCodec, "mp4a.40.29") == 0))
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_A_AAC;
    }
    else if (strcmp(audioCodec, "mp4a.40.34") == 0)
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_A_MP3;
    }
    else if (strcmp(fourcc_string, "ac-3") == 0)
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_A_AC3;
    }
    else if (strcmp(fourcc_string, "ec-3") == 0)
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_A_EAC3;
    }
    else
    {
        codec = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("Stream audio codec %s translated to %u", audioCodec, codec));

    return codec;
}

static uint32_t convert_2_audio_system_stream_type(const char *audioCodec)
{
    uint32_t codec = SYSTEM_STREAM_TYPE_ENC_UNDEF;

    DIAG_DECLARE_FUNCTION("convert_2_audio_system_stream_type");

    /* FourCC length is only 4 chars by definition. we're allocating another byte for null terminator */
    char fourcc_string[5];

    porting::memcpy(&fourcc_string, audioCodec, 4);

    /* adding null terminator */
    fourcc_string[4] = '\0';

    // Various different flavours of AAC
    if ((strcmp(audioCodec, "mp4a.40.2") == 0) ||
            (strcmp(audioCodec, "mp4a.40.5") == 0) ||
            (strcmp(audioCodec, "mp4a.40.29") == 0))
    {
        codec = SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS;
    }
    else if (strcmp(audioCodec, "mp4a.40.34") == 0)
    {
        codec = SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO;
    }
    else if (strcmp(fourcc_string, "ac-3") == 0)
    {
        codec = SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3;
    }
    else if (strcmp(fourcc_string, "ec-3") == 0)
    {
        codec = SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3_PLUS;
    }
    else
    {
        codec = SYSTEM_STREAM_TYPE_ENC_UNDEF;
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("Stream audio codec %s translated to %u", audioCodec, codec));

    return codec;

}

static uint32_t convert_2_video_system_stream_type(const char *videoCodec)
{
    uint32_t stream_type = SYSTEM_STREAM_TYPE_ENC_UNDEF;

    /* FourCC length is only 4 chars by definition. we're allocating another byte for null terminator */
    char fourcc_string[5];

    DIAG_DECLARE_FUNCTION("convert_2_video_system_stream_type");

    porting::memcpy(&fourcc_string, videoCodec, 4);
    /* adding null terminator */
    fourcc_string[4] = '\0';

    if ((porting::strcmp(fourcc_string,"avc3") == 0) || (porting::strcmp(fourcc_string, "avc1") == 0))
    {
        stream_type = SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC;
    }
    else if ((porting::strcmp(fourcc_string,"hvc1") == 0) || (porting::strcmp(fourcc_string, "hev1") == 0))
    {
        stream_type = SYSTEM_STREAM_TYPE_VIDEO_ENC_HEVC;
    }
    else
    {
        stream_type = SYSTEM_STREAM_TYPE_ENC_UNDEF;
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("ABR video codec %s translated to %u", videoCodec, stream_type));

    return stream_type;
}

static ABR_STREAM_TYPE convert_ts_2_abr_stream_type(uint16_t ts_stream_type)
{
    ABR_STREAM_TYPE stream_type = ABR_STREAM_TYPE_MAX;

    DIAG_DECLARE_FUNCTION("convert_ts_2_abr_stream_type");

    switch(ts_stream_type)
    {
        case MPEG_1_AUDIO:
        case MPEG_2_AUDIO:
        case MPEG_2_AAC_AUDIO:
        case MPEG_4_AUDIO:
        case MPEG_4_AAC_AUDIO:
            stream_type = ABR_STREAM_AUDIO;
        break;

        case MPEG_1_VIDEO:
        case MPEG_2_VIDEO:
        case MPEG_4_VIDEO:
        case MPEG_4_PART2_VIDEO:
        case HEVC_VIDEO:
            stream_type = ABR_STREAM_VIDEO;
        break;

        default:
        break;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("ts_stream_type %d translated to ABR_STREAM_TYPE %u", ts_stream_type, stream_type));

    return stream_type;
}

/*
 * Used to copy already stored secondary struct ABR stream details to AVCU primary stream struct.
 * This will be used only when dash multiperiod adaptation order changed usecases.
 */
static void populate_stream_info(AVCU_API_STREAM_INFO* streams_info, porting::vector<AVCU_STREAM_DETAIL> *p_streams)
{
    DIAG_DECLARE_FUNCTION("populate_stream_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    int i=0;
    streams_info->contextCaps = AVCU_API_CONTEXT_CAPS_TM_SEEK_BEFORE_START |
                                AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK |
                                AVCU_API_CONTEXT_CAPS_HTTP_STALL |
                                AVCU_API_CONTEXT_CAPS_TM_PAUSE |
                                AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED |
                                AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED |
                                AVCU_API_CONTEXT_CAPS_TM_I_FRAME |
                                AVCU_API_CONTEXT_CAPS_FREEZE_FRAME_ON_UNDERFLOW;

    streams_info->esNumber = 0;
    for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = p_streams->begin() ; iter != p_streams->end() ; ++iter)
    {
        streams_info->esNumber++;
        AVCU_API_ES_PARAMS* esi = & streams_info->esArray[i];
        esi->streamId = iter->_id;
        switch(iter->_type)
        {
            case ABR_STREAM_AUDIO:
                esi->streamType   = AVCU_API_STREAM_TYPE_AUDIO;
                esi->encodingType = convert_2_avcu_audio_codec(iter->_fullCodecName);
                break;
            case ABR_STREAM_VIDEO:
                esi->streamType = AVCU_API_STREAM_TYPE_VIDEO;
                esi->encodingType = convert_2_avcu_video_codec(iter->_fullCodecName);
                // width / height ???
                break;

            case ABR_STREAM_SUBTITLE:
                esi->streamType = AVCU_API_STREAM_TYPE_SUBTITLE;
                esi->encodingType = convert_2_avcu_subtitle_codec(iter->_fullCodecName);

                DIAG_LOG_INFO(gAvcuSegmentId, ("Stream subtitle codec %u selected", esi->encodingType));
                break;
            default:
                break;
        }
        porting::memcpy(esi->language, iter->_lang, AVCU_API_LANG_CODE_SIZE);
        i++;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

/*Used to copy ABR stream details received from ABR to AVCU primary stream struct.*/
static void populate_stream_info(AVCU_API_STREAM_INFO* streams_info, AVCU_STREAM_DETAIL *p_streams, int streams_count)
{
    DIAG_DECLARE_FUNCTION("populate_stream_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    uint8_t iso_lang[AVCU_API_LANG_CODE_SIZE];

    streams_info->contextCaps = AVCU_API_CONTEXT_CAPS_TM_SEEK_BEFORE_START |
                                AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK |
                                AVCU_API_CONTEXT_CAPS_HTTP_STALL |
                                AVCU_API_CONTEXT_CAPS_TM_PAUSE |
                                AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED |
                                AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED |
                                AVCU_API_CONTEXT_CAPS_TM_I_FRAME |
                                AVCU_API_CONTEXT_CAPS_FREEZE_FRAME_ON_UNDERFLOW;

    streams_info->esNumber = 0;

    for (int i = 0 ; i < streams_count ; ++i)
    {
        memset(iso_lang, 0, AVCU_API_LANG_CODE_SIZE);
        streams_info->esNumber++;
        AVCU_API_ES_PARAMS* esi = & streams_info->esArray[i];
        esi->streamId = get_ABR_to_MW_StreamId(p_streams[i]._id);
        switch(p_streams[i]._type)
        {
            case ABR_STREAM_AUDIO:
                esi->streamType   = AVCU_API_STREAM_TYPE_AUDIO;
                esi->encodingType = convert_2_avcu_audio_codec(p_streams[i]._fullCodecName);
                break;
            case ABR_STREAM_VIDEO:
                esi->streamType = AVCU_API_STREAM_TYPE_VIDEO;
                esi->encodingType = convert_2_avcu_video_codec(p_streams[i]._fullCodecName);
                // width / height ???
                break;

            case ABR_STREAM_SUBTITLE:
                esi->streamType = AVCU_API_STREAM_TYPE_SUBTITLE;
                esi->encodingType = convert_2_avcu_subtitle_codec(p_streams[i]._fullCodecName);
                DIAG_LOG_INFO(gAvcuSegmentId, ("Stream subtitle codec %u selected", esi->encodingType));
                break;
            default:
                // ARTHUNG
                break;
        }

        AbrWrapper::Utils::convert_to_iso639_2_code( (uint8_t*)p_streams[i]._lang, iso_lang);
        porting::memcpy(esi->language, iso_lang, AVCU_API_LANG_CODE_SIZE);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

/*This function only for debug purpose.*/
#ifdef DIAG_LOG_MIL
static void populate_print_stream_info(ABR_STREAM_DETAIL *p_streams, int streams_count)
{
    DIAG_DECLARE_FUNCTION("populate_print_stream_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    for (int i = 0 ; i < streams_count ; ++i)
    {
        switch(p_streams[i]._type)
        {
            case ABR_STREAM_AUDIO:
                DIAG_LOG_MIL(gAvcuSegmentId, ("[i=%d][Selected=%u]Audio_id=%d :type=%d :lang=%c%c%c",i,p_streams[i]._isSelected,p_streams[i]._id,p_streams[i]._type,
                p_streams[i]._lang[0],
                p_streams[i]._lang[1],
                p_streams[i]._lang[2]));
            break;
            case ABR_STREAM_VIDEO:
                DIAG_LOG_MIL(gAvcuSegmentId, ("[i=%d][Selected=%u]Video_id=%d :type=%d",i,p_streams[i]._isSelected,p_streams[i]._id,p_streams[i]._type));
            break;
            case ABR_STREAM_SUBTITLE:
                DIAG_LOG_MIL(gAvcuSegmentId, ("[i=%d][Selected=%u]Subtitle_id=%d :type=%d :lang=%c%c%c",i,p_streams[i]._isSelected,p_streams[i]._id,p_streams[i]._type,
                p_streams[i]._lang[0],
                p_streams[i]._lang[1],
                p_streams[i]._lang[2]));
            break;
            default:
                DIAG_LOG_MIL(gAvcuSegmentId, ("[i=%d][Selected=%u]Invalid_id=%d :type=%d",i,p_streams[i]._isSelected,p_streams[i]._id,p_streams[i]._type));
            break;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}
#endif
static bool validate_stream_info(ABR_STREAM_DETAIL *p_streams, int streams_count)
{
    DIAG_DECLARE_FUNCTION("validate_stream_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    bool audio_found = false;
    bool video_found = false;

    DIAG_LOG_MIL2(gAvcuSegmentId, ("abr_streams_count=%d",streams_count));
    for (int i = 0 ; i < streams_count ; ++i)
    {
        switch(p_streams[i]._type)
        {
            case ABR_STREAM_AUDIO:
                audio_found = true;
                break;
            case ABR_STREAM_VIDEO:
                video_found = true;
                break;
            default:
                break;
        }
        DIAG_LOG_MIL2(gAvcuSegmentId, ("streamindex[%d] type:%d id:%d audiofound:%u videofound:%u",i,p_streams[i]._type,p_streams[i]._id ,audio_found,video_found));
    }
    /* subtitles are not mandatory for all contents, so restricting only for audio and video check */
    return (audio_found && video_found);
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::StreamSelector::populate_stream_info_from_pmt(AVCU_PMT_DATA pmt_stream_info)
{
    DIAG_DECLARE_FUNCTION("populate_stream_info_from_pmt");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    ABR_STREAM_DETAIL* abr_streams=NULL;

    DIAG_LOG_MIL2(gAvcuSegmentId, ("num_es_data:%d",pmt_stream_info.num_es_data));
    if(pmt_stream_info.num_es_data > 0)
    {
        abr_streams = (ABR_STREAM_DETAIL*)AVCU_MEM_malloc(sizeof(ABR_STREAM_DETAIL) * pmt_stream_info.num_es_data);
        if(NULL != abr_streams)
        {
            if (NULL != m_stream_info)
            {
                for (int i = 0 ; i < pmt_stream_info.num_es_data; ++i)
                {
                    /* TODO HLS_TS, m_stream_details[i]._isSelected has selected for all available streams in
                    populate_stream_info_from_pmt. This has to modified properly when multi_audio or subtitle
                    supported.*/
                    abr_streams[i]._isSelected = 1;
                    abr_streams[i]._id = pmt_stream_info.es_data[i].es_pid;
                    abr_streams[i]._type = convert_ts_2_abr_stream_type(pmt_stream_info.es_data[i].stream_type);
                    if(ABR_STREAM_AUDIO == abr_streams[i]._type)
                    {
                        convert_avcu_audio_encoding_2_codec(pmt_stream_info.es_data[i].encodingType,&abr_streams[i]._audioCodec);
                    }
                    if(ABR_STREAM_VIDEO == abr_streams[i]._type)
                    {
                        convert_avcu_video_encoding_2_codec(pmt_stream_info.es_data[i].encodingType,abr_streams[i]._videoCodec);
                    }
                }

                m_stream_info->contextCaps = AVCU_API_CONTEXT_CAPS_TM_SEEK_BEFORE_START |
                                            AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK |
                                            AVCU_API_CONTEXT_CAPS_HTTP_STALL |
                                            AVCU_API_CONTEXT_CAPS_TM_PAUSE |
                                            AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED |
                                            AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED |
                                            AVCU_API_CONTEXT_CAPS_TM_I_FRAME |
                                            AVCU_API_CONTEXT_CAPS_FREEZE_FRAME_ON_UNDERFLOW;

                m_stream_info->esNumber = 0;

                m_stream_details.resize(pmt_stream_info.num_es_data);

                for (int i = 0 ; i < pmt_stream_info.num_es_data ; ++i)
                {
                    m_stream_info->esNumber++;
                    AVCU_API_ES_PARAMS* esi = & m_stream_info->esArray[i];

                    esi->streamId = abr_streams[i]._id;

                    m_stream_details[i]._isSelected = abr_streams[i]._isSelected;
                    m_stream_details[i]._id = abr_streams[i]._id;

                    switch(abr_streams[i]._type)
                    {
                        case ABR_STREAM_AUDIO:
                            m_stream_details[i]._type = abr_streams[i]._type;
                            m_stream_details[i]._audioCodec = abr_streams[i]._audioCodec;
                            esi->streamType   = AVCU_API_STREAM_TYPE_AUDIO;
                            esi->encodingType = pmt_stream_info.es_data[i].encodingType;
                            break;
                        case ABR_STREAM_VIDEO:
                            m_stream_details[i]._type = abr_streams[i]._type;
                            memcpy(m_stream_details[i]._videoCodec,abr_streams[i]._videoCodec,4);
                            esi->streamType = AVCU_API_STREAM_TYPE_VIDEO;
                            esi->encodingType = pmt_stream_info.es_data[i].encodingType;
                            break;
                        case ABR_STREAM_SUBTITLE:
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("Need to handle for HLS TS Subtitle"));
                            break;
                        default:
                            break;
                    }
                }
            }

            AVCU_MEM_free(abr_streams);
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("populate_stream_info_from_pmt failed - No stream information available"));
    }
    Utils::Lock::ScopedLock lock(m_lock);
    if (m_pending_on_stream_refresh)
    {
        m_cond_stream_refresh.signal();
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

AbrWrapper::StreamSelector::StreamSelector(uint32_t     avcu_session,const char* const p_manifest_uri)
    : m_abr_session(NULL),
    m_stream_info(NULL),
    m_is_streaming(false),
    m_initial_position(0),
    m_initial_position_type(ABR_POSITION_START_POINT),
    m_can_trigger_stream_refresh(false),
    m_trigger_stream_refresh_on_seek(false),
    m_pending_on_stream_refresh(false),
    m_subchannel_restriction(NO_RESTRICTION),
    m_select_all_streams(false),
    m_stream_change_status(false),
    m_avcu_session(avcu_session),
    m_index_error_listener(NULL),
    m_index_error_listener_ex(NULL),
    m_new_period_async_stream_select_cb(NULL),
    m_new_period_sync_stream_select_cb(NULL),
    m_new_period_count(0),
    m_new_period_refresh_triggered(false),
    m_new_period_stream_update_cb(NULL),
    m_block_refresh_stream_cb(false),
    m_last_period_len(0),
    m_is_first_period_received(false)
{
    DIAG_DECLARE_FUNCTION("StreamSelector");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    update_manifest_uri(p_manifest_uri);
    m_selected_streams.audioStreamId = AVCU_API_STREAM_ID_ILLEGAL;
    m_selected_streams.videoStreamId = AVCU_API_STREAM_ID_ILLEGAL;
    m_selected_streams.subtitleStreamId = AVCU_API_STREAM_ID_ILLEGAL;

    m_new_period_selected.audioStreamId = AVCU_API_STREAM_ID_ILLEGAL;
    m_new_period_selected.videoStreamId = AVCU_API_STREAM_ID_ILLEGAL;
    m_new_period_selected.subtitleStreamId = AVCU_API_STREAM_ID_ILLEGAL;

    m_video_selection_cap.video_h_res = -1;
    m_video_selection_cap.video_v_res = -1;
    m_video_selection_cap.bitrate_cap = 0;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

AbrWrapper::StreamSelector::~StreamSelector()
{
    DIAG_DECLARE_FUNCTION("~StreamSelector");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::StreamSelector::update_manifest_uri(const char* const p_manifest_uri)
{
    DIAG_DECLARE_FUNCTION("update_manifest_uri");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (NULL != p_manifest_uri)
    {
        m_manifest_uri = porting::string(p_manifest_uri);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

SYSTEM_STATUS AbrWrapper::StreamSelector::get_stream_info(AVCU_API_STREAM_INFO *p_stream_info)
{
    DIAG_DECLARE_FUNCTION("read_stream_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    if (m_stream_details.empty())
    {
        status = AVCU_API_STATUS_IO_ERROR;
    }
    else
    {
        populate_stream_info(p_stream_info, &m_stream_details[0], m_stream_details.size());
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AbrWrapper::StreamSelector::read_stream_info(AVCU_API_STREAM_INFO *p_stream_info)
{
    DIAG_DECLARE_FUNCTION("read_stream_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    m_stream_info = p_stream_info;
    // We just set the URI at this point, as we don't want to
    // go and download a shedload of data until we know which
    // streams we actually want.
    {
        Utils::Lock::ScopedLock lock(m_lock);
        m_pending_on_stream_refresh = true;

        DIAG_LOG_MIL2(gAvcuSegmentId, ("m_initial_position: %d m_initial_position_type: %s" ,m_initial_position,abr_wrapper_get_abr_position_to_string(m_initial_position_type)));
        AbrSetSourceURI(m_abr_session, m_manifest_uri.c_str(), m_initial_position, m_initial_position_type);
        m_is_streaming = true;                //moved from begin_stream()
        m_can_trigger_stream_refresh = true;  // Triggers AbrTriggerStreamRefresh() call when streams are selected from PMT
        m_cond_stream_refresh.timed_wait(lock,AVCU_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION);
        m_pending_on_stream_refresh = false;
        m_trigger_stream_refresh_on_seek = false;
    }
    m_stream_info = NULL;

    // If we didn't get back any stream data this indicates a failure
    // to download the manifest
    if (m_stream_details.empty())
    {
        status = AVCU_API_STATUS_IO_ERROR;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AbrWrapper::StreamSelector::handle_eof()
{
    DIAG_DECLARE_FUNCTION("handle_eof");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    m_can_trigger_stream_refresh = false;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0u);
}

void AbrWrapper::StreamSelector::handle_seek()
{
    DIAG_DECLARE_FUNCTION("handle_seek");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_lock);
    m_can_trigger_stream_refresh = true;

    if (m_trigger_stream_refresh_on_seek)
    {
        m_pending_on_stream_refresh = true;
        AbrTriggerStreamRefresh(m_abr_session);
        m_cond_stream_refresh.wait(lock);
        m_pending_on_stream_refresh = false;
        m_trigger_stream_refresh_on_seek = false;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0u);
}

SYSTEM_STATUS AbrWrapper::StreamSelector::trigger_stream_refresh(const AVCU_API_SELECTED_STREAM *p_selected_streams)
{
    DIAG_DECLARE_FUNCTION("trigger_stream_refresh");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    DIAG_LOG_MIL(gAvcuSegmentId, ("NewlySelectedStreams for video = %d  ,audio = %d ,subtitle = %d ,m_can_trigger_stream_refresh:%u ,m_block_refresh_stream_cb:%u"
            ,p_selected_streams->videoStreamId,p_selected_streams->audioStreamId,p_selected_streams->subtitleStreamId,m_can_trigger_stream_refresh,m_block_refresh_stream_cb));

    porting::memcpy(&m_selected_streams, p_selected_streams, sizeof(AVCU_API_SELECTED_STREAM));

    // If we're not streaming then we won't get a callback from the ABR library (as it will
    // be in the idle state) so no need to make the call to trigger a stream refresh.
    if (m_can_trigger_stream_refresh)
    {
        if(m_block_refresh_stream_cb)
        {
            Utils::Lock::ScopedLock lock_refresh_stream_cb(m_lock_refresh_stream_cb);
            DIAG_LOG_INFO(gAvcuSegmentId, ("abr_refresh_stream cond_wait signalled from trigger_stream_refresh"));
            m_cond_block_refresh_stream_cb.signal();
        }
        else
        {
            Utils::Lock::ScopedLock lock(m_lock);
            m_pending_on_stream_refresh = true;
            AbrTriggerStreamRefresh(m_abr_session);
            // Conditional lock will timeout to prevent blocking if stream refresh occurs while paused
            if (m_cond_stream_refresh.timed_wait(lock, ABR_WRAPPER_STREAM_REFRESH_COND_TIMEOUT))
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Conditional timed-out"));
            }
            m_pending_on_stream_refresh = false;
        }
        m_trigger_stream_refresh_on_seek = false;
    }
    else
    {
        m_trigger_stream_refresh_on_seek = true;
    }
    status = AVCU_API_STATUS_OK;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AbrWrapper::StreamSelector::store_new_period_selected_streams(const AVCU_API_SELECTED_STREAM *p_selected_streams)
{
    DIAG_DECLARE_FUNCTION("store_new_period_selected_streams");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    m_new_period_selected.videoStreamId = p_selected_streams->videoStreamId;
    m_new_period_selected.audioStreamId = p_selected_streams->audioStreamId;
    m_new_period_selected.subtitleStreamId = p_selected_streams->subtitleStreamId;

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: NewlySelectedStreams for download video = %d audio = %d subtitle = %d"
            ,p_selected_streams->videoStreamId,p_selected_streams->audioStreamId,p_selected_streams->subtitleStreamId));

    status = AVCU_API_STATUS_OK;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}


void AbrWrapper::StreamSelector::reset_multiperiod_metadata(void)
{
    uint32_t loop;
    DIAG_DECLARE_FUNCTION("reset_multiperiod_metadata");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL(gAvcuSegmentId, ("resetting Period metadata : m_new_period_count %d",m_new_period_count));
    for(loop = 0; loop < m_new_period_count; loop++)
    {
        porting::memset(&m_new_selected_streams[loop],0xFFFF, sizeof(AVCU_API_SELECTED_STREAM));
        m_new_stream_details[loop].clear();
    }
    m_new_period_count = 0;
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

/*
 * This function as of now not used. This needs to be used while async based
 * stream_components handling.
 * If async supports done. We have to remove this comments.
 */
SYSTEM_STATUS AbrWrapper::StreamSelector::trigger_stream_refresh_new_period()
{
    DIAG_DECLARE_FUNCTION("trigger_stream_refresh_new_period");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    Utils::Lock::ScopedLock lock(m_lock);

    m_selected_streams.videoStreamId = m_new_period_selected.videoStreamId;
    m_selected_streams.audioStreamId = m_new_period_selected.audioStreamId;
    m_selected_streams.subtitleStreamId = m_new_period_selected.subtitleStreamId;
    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: trigger_refresh_new_period_AfterPesEmpty currentperiod[v=%d a=%d s=%d] newperiod[v=%d a=%d s=%d]",m_selected_streams.videoStreamId,m_selected_streams.audioStreamId,m_selected_streams.subtitleStreamId
        ,m_new_period_selected.videoStreamId,m_new_period_selected.audioStreamId,m_new_period_selected.subtitleStreamId));
    m_stream_change_status = false;
    m_new_period_refresh_triggered = true;

    // If we're not streaming then we won't get a callback from the ABR library (as it will
    // be in the idle state) so no need to make the call to trigger a stream refresh.
    if (m_can_trigger_stream_refresh) {
        m_pending_on_stream_refresh = true;
        AbrTriggerStreamRefresh(m_abr_session);
        // Conditional lock will timeout to prevent blocking if stream refresh occurs while paused
        if (m_cond_stream_refresh.timed_wait(lock, ABR_WRAPPER_STREAM_REFRESH_COND_TIMEOUT)) {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Conditional timed-out"));
        }
        m_pending_on_stream_refresh = false;
        m_trigger_stream_refresh_on_seek = false;
    }
    else
    {
        m_trigger_stream_refresh_on_seek = true;
    }
    status = AVCU_API_STATUS_OK;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AbrWrapper::StreamSelector::set_subchannel_restriction(SUBCHANNEL_RESTRICTION subchannel_restriction)
{
    m_subchannel_restriction = subchannel_restriction;
}

void AbrWrapper::StreamSelector::set_preferred_video_param(AVCU_API_VIDEO_SELECTION_CAP videoSelectionCap)
{
    memcpy(&m_video_selection_cap,&videoSelectionCap,sizeof(AVCU_API_VIDEO_SELECTION_CAP));
}

void AbrWrapper::StreamSelector::select_all_streams(bool all_streams)
{
    m_select_all_streams = all_streams;
}

void AbrWrapper::StreamSelector::set_session_type(STREAM_SESSION_FORMAT stream_session_format)
{
    m_stream_session_format = stream_session_format;
}

bool comparator(int lhs, int rhs, AVCU_CONFIG_ABR_SUBCHANNEL_FILTER filter) {
    bool result = false;
    if (filter & AVCU_SUBCHANNEL_FILTER_EQ) {
        result |= (lhs == rhs);
    }
    if (filter & AVCU_SUBCHANNEL_FILTER_LT) {
        result |= (lhs < rhs);
    }
    if (filter & AVCU_SUBCHANNEL_FILTER_GT) {
        result |= (lhs > rhs);
    }
    return result;
}

#if (DIAG_DEBUG_LEVEL >= 3) || defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF) // MIL
porting::string toString(AVCU_CONFIG_ABR_SUBCHANNEL_FILTER filter);
porting::string toString(AVCU_CONFIG_ABR_SUBCHANNEL_FILTER filter) {
    porting::stringstream os;

    if (filter == 0) {
        os << "None. Every subchannel ignored.";
    } else {
        os << "subchannel ";
        if ((filter & AVCU_SUBCHANNEL_FILTER_BOTH) == AVCU_SUBCHANNEL_FILTER_BOTH) {
            os << "Res & BR";
        } else if (filter & AVCU_SUBCHANNEL_FILTER_RES) {
            os << "Resolution";
        } else if (filter & AVCU_SUBCHANNEL_FILTER_BR) {
            os << "Bitrate";
        }
        os << " ";
        if (filter & AVCU_SUBCHANNEL_FILTER_LT) {
            os << "<";
        }
        if (filter & AVCU_SUBCHANNEL_FILTER_GT) {
            os << ">";
        }
        if (filter & AVCU_SUBCHANNEL_FILTER_EQ) {
            os << "=";
        }
        os << " that of cap param";
    }

    return os.str();
}
#endif

void AbrWrapper::StreamSelector::handle_refresh_sub_channels(ABR_SUBCHANNEL_DETAIL *subchannels,
                                                             const int              subchannels_count,
                                                             const unsigned long    chunk_duration_ms)
{
    DIAG_DECLARE_FUNCTION("handle_refresh_sub_channels");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    AVCU_CONFIG_ABR_SUBCHANNEL_FILTER subchannel_filter_mode = (AVCU_CONFIG_ABR_SUBCHANNEL_FILTER)
        (AVCU_SUBCHANNEL_FILTER_BR | AVCU_SUBCHANNEL_FILTER_LT | AVCU_SUBCHANNEL_FILTER_EQ);
    unsigned long highest_bitrate = 0UL;
    bool highest_bitrate_selected = false;

    AVCU_CONFIG_GetSubchannelFilterParamModeConfig(&subchannel_filter_mode);
    m_subchannels.resize(subchannels_count);

    // First pass is to copy all the subchannels and set them as un-selectable
    for(int i = 0 ; i < subchannels_count ; ++i)
    {
        m_subchannels[i].bitrateKbps = subchannels[i]._bitrate;
        m_subchannels[i].horizontalRes =  subchannels[i]._horizontalRes;
        m_subchannels[i].verticalRes = subchannels[i]._verticalRes;

        // check for null otherwise in case value is not set then it will cause crash
        if(subchannels[i]._name != NULL ){
              m_subchannels[i].name = subchannels[i]._name;
        }else{
            DIAG_LOG_INFO(gAvcuSegmentId, ("subchannel_is_null"));
        }

        if ((subchannels[i]._bitrate > highest_bitrate) &&
                (subchannels[i]._verticalRes != 0))
        {
            highest_bitrate = subchannels[i]._bitrate;
        }

        subchannels[i]._canBeSelected = false;
        m_subchannels[i].canBeSelected =false;
        DIAG_LOG_MIL2(gAvcuSegmentId, ("FIRSTPASS subchannels_count=%d [%d] select[%u] resolution[ver=%d hor=%d bitrate=%u] highbitrate=%u",subchannels_count,i,subchannels[i]._canBeSelected
        ,subchannels[i]._verticalRes,subchannels[i]._horizontalRes
        ,subchannels[i]._bitrate,highest_bitrate));
    }

    DIAG_LOG_MIL2(gAvcuSegmentId, ("video_h_resolution = %d  video_v_resolution = %d bitrate = %d  restriction = %d",
                                   m_video_selection_cap.video_h_res ,
                                   m_video_selection_cap.video_v_res,
                                   m_video_selection_cap.bitrate_cap,
                                   m_subchannel_restriction));
    // Second pass is to select the desired subchannels.
    for(int i = 0 ; i < subchannels_count ; ++i)
    {
         switch (m_subchannel_restriction) {
            case NO_RESTRICTION:
                subchannels[i]._canBeSelected = true;
                m_subchannels[i].canBeSelected = true;
                break;
            case VIDEO_NOT_UHD:
                // If we are restricted to non-UHD subchannels then we will not allow the
                // ABR client to select subchannels that have a UHD resolution.
                if (subchannels[i]._verticalRes >= 2160) {
                    subchannels[i]._canBeSelected = false;
                    m_subchannels[i].canBeSelected = false;
                    DIAG_LOG_WARN(gAvcuSegmentId, ("SubChannel %d cannot be selected as content not flagged as UHD (verticalRes = %d)",
                                subchannels[i]._bitrate, subchannels[i]._verticalRes));
                } else {
                    subchannels[i]._canBeSelected = true;
                    m_subchannels[i].canBeSelected = true;
                }
                break;
            case VIDEO_HIGHEST_BITRATE_ONLY:
                // For video subchannels (where a resolution is indicated) we will
                // only allow one subchannel to be selected, and that one will have to
                // match the highest bitrate which was determined in the previous loop
                // through the subchannels.
                if (subchannels[i]._verticalRes != 0) {
                    if ((subchannels[i]._bitrate == highest_bitrate) &&
                            (!highest_bitrate_selected)) {
                        subchannels[i]._canBeSelected = true;
                        m_subchannels[i].canBeSelected = true;
                        highest_bitrate_selected  = true;
                    } else {
                        subchannels[i]._canBeSelected = false;
                        m_subchannels[i].canBeSelected = false;
                    }
                } else {
                    // If we don't have a resolution indicated we will allow the
                    // subchannel to be selected.
                    subchannels[i]._canBeSelected = true;
                    m_subchannels[i].canBeSelected = true;
                }
                break;
            case VIDEO_PARAM_CAPPED:
            {
                bool canBeSelected = ((subchannel_filter_mode & AVCU_SUBCHANNEL_FILTER_BOTH) != 0); // Init to false if nothing is set.
                if (subchannel_filter_mode & AVCU_SUBCHANNEL_FILTER_BR) {
                    canBeSelected &= comparator((int) subchannels[i]._bitrate, (int) m_video_selection_cap.bitrate_cap, subchannel_filter_mode);
                }
                if (subchannel_filter_mode & AVCU_SUBCHANNEL_FILTER_RES) {
                    canBeSelected &= comparator((int) subchannels[i]._horizontalRes, (int) m_video_selection_cap.video_h_res, subchannel_filter_mode);
                    canBeSelected &= comparator((int) subchannels[i]._verticalRes, (int) m_video_selection_cap.video_v_res, subchannel_filter_mode);
                }
                DIAG_LOG_MIL(gAvcuSegmentId, ("Subchannel filter mode = %s, cap=(h=%d, v=%d, br=%d), subch[%d]=(h=%d, v=%d, br=%d) [%c]",
                                              toString(subchannel_filter_mode).c_str(),
                                              m_video_selection_cap.video_h_res, m_video_selection_cap.video_v_res, m_video_selection_cap.bitrate_cap,
                                              i, subchannels[i]._horizontalRes,  subchannels[i]._verticalRes,
                                              subchannels[i]._bitrate, canBeSelected ? '*' : ' '));
                // Select sub channels by preference applicable for auto video preview feature
                subchannels[i]._canBeSelected = canBeSelected;
                m_subchannels[(size_t)i].canBeSelected = canBeSelected;
            }
            break;
            default:
                break;
        }
        DIAG_LOG_MIL2(gAvcuSegmentId, ("SECONDPASS subchannels_count=%d [%d] select[%u] resolution [ver=%d hor=%d bitrate=%u] highest bitrate=%u",
                                       subchannels_count, i, subchannels[i]._canBeSelected,
                                       subchannels[i]._verticalRes, subchannels[i]._horizontalRes,
                                       subchannels[i]._bitrate, highest_bitrate));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

porting::vector<AbrWrapper::Subchannel> AbrWrapper::StreamSelector::get_subchannels(void) const
{
    return m_subchannels;
}

void AbrWrapper::StreamSelector::handle_refresh_streams(ABR_STREAM_DETAIL *p_streams,
                                                        const int          streams_count)
{
    DIAG_DECLARE_FUNCTION("handle_refresh_streams");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    bool video_selected = false;
    bool is_signal_needed = true;
    int *p_isSelectedNoMatch = NULL;
    AVCU_API_STREAM_INFO loc_streams_info={0};
    bool stream_change_status = false;
    porting::vector<AVCU_STREAM_DETAIL> stream_new;
    AVCU_API_SELECTED_STREAM *p_selected_streams = NULL;

    if(m_stream_session_format == STREAM_SESSION_FORMAT_HLS)
    {
        /* In case the HLS-Fragments mp4 content,  m_stream_info_complete will be always true.
         * For HLS-TS, if the EXT_MEDIA tag is not signalled in manifest ABR has no means to send the 
         * stream details via refresh stream callback, in this case AVCU needs to rely on PMT information
         * signalled in start_chunk.
         */
        m_stream_info_complete = validate_stream_info(p_streams,streams_count);
    }
    else
    {
        m_stream_info_complete = true;
    }

    DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: handle_refresh_streams received for m_stream_session_format:%d m_stream_info_complete=%u new_period_count=%u",m_stream_session_format,m_stream_info_complete,m_new_period_count));

    if(m_stream_info_complete)
    {
        if (NULL != m_stream_info)
        {
            /* set this only very first refreshStreams callback. To do synchronous abr_stream_selection,
            also to avoid AbrTriggerStreamRefresh.*/
            m_block_refresh_stream_cb = true;
            copy_stream_info(p_streams,streams_count,&stream_new);
            populate_stream_info(m_stream_info, &stream_new[0], streams_count);
        }
        else
        {
            if(m_new_period_count!=0)
            {
                /*
                * Both the comparison streams are from secondary struct.
                * eg: 2nd period(still playback not started, only download data available) and
                * 3rd period comparison.
                */
                stream_change_status = is_stream_details_changed(&m_new_stream_details[m_new_period_count-1],p_streams,streams_count);
            }
            else
            {
                /*
                * comparison streams one from primary struct another from secondary struct.
                * eg: 1st period(active playback ongoing period) and 2nd period
                */
                stream_change_status = is_stream_details_changed(&m_stream_details,p_streams,streams_count);
            }

            /* m_new_period_sync_stream_select_cb will be triggered only when if new period stream_details changed.*/
            if(m_new_period_sync_stream_select_cb != NULL && stream_change_status == true)
            {
                AVCU_API_SELECTED_STREAM loc_selected_streams = {0xFFFF};
                DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: selection_callback_triggered. Because stream details changed"));

                /*Coping the ABR_STREAM_DETAIL to AVCU_STREAM_DETAIL.*/
                copy_stream_info(p_streams,streams_count,&stream_new);
                populate_stream_info(&loc_streams_info,&stream_new[0],streams_count);
                /*New period sync based stream selection for download. StreamIds will be selected by core.*/
                m_new_period_sync_stream_select_cb(m_avcu_session, &loc_streams_info,&loc_selected_streams);

                /*
                * add the new period abr stream details to secondary struct. This will be processed
                * before when new period first packet going to deliver
                * from AVCU(copy_samples_to_cm_device) to MS.
                */
                add_new_period_streams_to_secondary_struct(p_streams,streams_count,&loc_selected_streams);

                /*This is for debug purpose*/
#ifdef DIAG_LOG_MIL
                populate_print_stream_info(p_streams,streams_count);
#endif
                return;
            }
            else
            {
                DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: No period changed for this handle_refresh_streams CB"));
            }
        }
        /* Before signalling m_cond_stream_refresh, p_streams has to be copied in m_stream_details.
        For HLSTS m_stream_details has already copied from populate_stream_info_from_pmt.
        So no needs to overwrite again. As of now we cant identify HLS_TS streamtype, So we are overwritting
        the m_stream_details. Under STREAM_SESSION_FORMAT_HLS both HLS_TS and HLS_MP4 will come.
        Note :
        For HLS_TS, m_stream_details[i]._isSelected has selected for all available streams in
        populate_stream_info_from_pmt.
        TODO: to be modified properly when multi_audio or subtitle supported.
        */
        copy_stream_info(p_streams,streams_count,&m_stream_details);

        {
            // AVCU_ReadStreamInfo cond_wait Signalled.
            Utils::Lock::ScopedLock lock(m_lock);
            if (m_pending_on_stream_refresh)
            {
                m_cond_stream_refresh.signal();
            }
        }

        // m_block_refresh_stream_cb will be true only for DASH and HLS_fMP4. HLS_TS this will be false.
        if(m_block_refresh_stream_cb)
        {
            DIAG_LOG_MIL2(gAvcuSegmentId, ("cond_wait Enabled for handle_refresh_streams of ABR."));
            // this callback signalled from, first trigger_stream_refresh receives from mediastreamer.
            Utils::Lock::ScopedLock lock_refresh_stream_cb(m_lock_refresh_stream_cb);
            if (m_cond_block_refresh_stream_cb.timed_wait(lock_refresh_stream_cb,ABR_WRAPPER_STREAM_SELECTION_COND_TIMEOUT))
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Cond_block_refresh_stream_abr timed-out"));
            }
            /* Once Signal received or timeout occur we can reset m_block_refresh_stream_cb.
            This will allow to trigger further AbrTriggerStreamRefresh.
            Note : Except HLS_TS, all nonts playback this is applicable.
            */
            m_block_refresh_stream_cb = false;
            DIAG_LOG_MIL2(gAvcuSegmentId, ("cond_wait of handle_refresh_streams signalled from trigger_stream_refresh"));
        }

        /*If period change is seen without stream data changed then use last selected streams from last received period*/
        if(m_new_period_count > 0)
        {
            p_selected_streams = &m_new_selected_streams[m_new_period_count-1];
        }
        else
        {
            p_selected_streams = &m_selected_streams;
        }
        DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: p_selectstreams->video = %u p_selectstreams->Audio = %d p_selectstreams->subtitle = %d",
                                      p_selected_streams->videoStreamId,p_selected_streams->audioStreamId,p_selected_streams->subtitleStreamId));
        apply_stream_selection(p_streams,streams_count,p_selected_streams);
        #ifdef DIAG_LOG_MIL
            populate_print_stream_info(p_streams,streams_count);
        #endif
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::StreamSelector::register_index_error_listener(AVCU_ABR_WRAPPER_API_IndexErrorListener listener)
{
     m_index_error_listener = listener;
}

void AbrWrapper::StreamSelector:: register_index_error_listener_ex(AVCU_ABR_WRAPPER_API_IndexErrorListenerEx listener)
{
    m_index_error_listener_ex = listener;
}

void AbrWrapper::StreamSelector::register_new_period_sync_stream_select_cb(AVCU_ABR_WRAPPER_API_NewPeriodSyncStreamSelection callback)
{
    m_new_period_sync_stream_select_cb = callback;
}

void AbrWrapper::StreamSelector::register_new_period_async_stream_select_cb(AVCU_ABR_WRAPPER_API_NewPeriodAsyncStreamSelection callback)
{
    m_new_period_async_stream_select_cb = callback;
}

void AbrWrapper::StreamSelector::register_new_period_stream_update_cb(AVCU_ABR_WRAPPER_API_NewPeriodStreamUpdate callback)
{
    m_new_period_stream_update_cb = callback;
}

enum RETRIEVAL_ERROR_ACTION AbrWrapper::StreamSelector::handle_index_error(const enum ABR_STATUS status_code, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo)
{
    RETRIEVAL_ERROR_ACTION action = ABR_RETRY;
    SYSTEM_STATUS avcu_error_status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("handle_index_error");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if ((NULL == m_index_error_listener) && (NULL == m_index_error_listener_ex))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Index error received but no listener registered"));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("status_code [%d]", status_code));
        switch(status_code)
        {
        /*Other specific error can be added*/
             default:
                 avcu_error_status = AVCU_API_STATUS_INDEX_RETRIEVAL_ERROR;
             break;
        }
        if ((m_index_error_listener_ex != NULL) && (downloadStatusInfo != NULL)) {
            AVCU_API_ERROR_STATUS error_status;
            error_status.status = avcu_error_status;
            error_status.error_code = downloadStatusInfo->_statusCode; // http status code
            DIAG_LOG_INFO(gAvcuSegmentId, ("http status code [%d]", error_status.error_code));
            if(error_status.error_code==HTTP_ERROR_CONTENT_NOT_FOUND)
            {
                Utils::Lock::ScopedLock lock(m_lock);
                if (m_pending_on_stream_refresh)
                {
                    m_cond_stream_refresh.signal();
                }
            }
            m_index_error_listener_ex(m_avcu_session, &error_status);
        }
        else if (m_index_error_listener != NULL) {
            m_index_error_listener(m_avcu_session,avcu_error_status);
        }
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, action);
    return action;
}


//Stream Mapper implementation

SYSTEM_STATUS AbrWrapper::StreamSelector::find_subchannel_resolution(uint32_t  bitrate,
                                                                     uint32_t *p_vertical_res,
                                                                     uint32_t *p_horizontal_res) const
{
    DIAG_DECLARE_FUNCTION("find_subchannel_resolution");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    *p_vertical_res = 0U;
    *p_horizontal_res = 0U;

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    for (porting::vector<Subchannel>::const_iterator iter = m_subchannels.begin() ; iter != m_subchannels.end() ; ++iter)
    {
        if (iter->bitrateKbps == bitrate)
        {
            *p_vertical_res = iter->verticalRes;
            *p_horizontal_res = iter->horizontalRes;
            status = AVCU_API_STATUS_OK;
            break;
        }
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("bitrate: %u, vertical_res: %u, horizontal_res: %u", bitrate, *p_vertical_res, *p_horizontal_res));

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AbrWrapper::StreamSelector::find_stream_type(uint32_t stream_id, uint32_t *p_stream_type) const
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("find_stream_type");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = m_stream_details.begin() ; iter != m_stream_details.end() ; ++iter)
    {
        if (stream_id == iter->_id)
        {
            switch(iter->_type)
            {
                case ABR_STREAM_VIDEO:
                    *p_stream_type = convert_2_video_system_stream_type(iter->_fullCodecName);
                    DIAG_LOG_INFO(gAvcuSegmentId, ("stream_id: %u, fullCodecName: %s, stream_type: %u", stream_id, iter->_fullCodecName, *p_stream_type));
                    status = AVCU_API_STATUS_OK;
                    break;

                case ABR_STREAM_AUDIO:
                    *p_stream_type = convert_2_audio_system_stream_type(iter->_fullCodecName);
                    DIAG_LOG_INFO(gAvcuSegmentId, ("stream_id: %u, fullCodecName: %s, stream_type: %u", stream_id, iter->_fullCodecName, *p_stream_type));
                    status = AVCU_API_STATUS_OK;
                    break;

                case ABR_STREAM_SUBTITLE:
                    // DASH subtitles can only support TTML encoding
                    *p_stream_type = SYSTEM_STREAM_TYPE_SUBTITLE_ENC_TTML;
                    DIAG_LOG_INFO(gAvcuSegmentId, ("stream_id: (subtitle) %u, stream_type: %u", stream_id, *p_stream_type));
                    status = AVCU_API_STATUS_OK;
                    break;

                default:
                    break;
            }
            break;
        }
    }


    if(status != AVCU_API_STATUS_OK && m_new_period_count > 0)
    {
        for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = m_new_stream_details[0].begin() ; iter != m_new_stream_details[0].end() ; ++iter)
        {
            if (stream_id == iter->_id)
            {
                switch(iter->_type)
                {
                    case ABR_STREAM_VIDEO:
                        *p_stream_type = convert_2_video_system_stream_type(iter->_fullCodecName);
                        DIAG_LOG_INFO(gAvcuSegmentId, ("stream_id: %u, fullCodecName: %s, stream_type: %u", stream_id, iter->_fullCodecName, *p_stream_type));
                        status = AVCU_API_STATUS_OK;
                        break;

                    case ABR_STREAM_AUDIO:
                        *p_stream_type = convert_2_audio_system_stream_type(iter->_fullCodecName);
                        DIAG_LOG_INFO(gAvcuSegmentId, ("stream_id: %u, fullCodecName: %s, stream_type: %u", stream_id, iter->_fullCodecName, *p_stream_type));
                        status = AVCU_API_STATUS_OK;
                        break;

                    case ABR_STREAM_SUBTITLE:
                        // DASH subtitles can only support TTML encoding
                        *p_stream_type = SYSTEM_STREAM_TYPE_SUBTITLE_ENC_TTML;
                        DIAG_LOG_INFO(gAvcuSegmentId, ("stream_id: (subtitle) %u, stream_type: %u", stream_id, *p_stream_type));
                        status = AVCU_API_STATUS_OK;
                        break;

                    default:
                        break;
                }
                break;
            }
        }

    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AbrWrapper::StreamSelector::find_stream_type(uint32_t stream_id, ABR_STREAM_TYPE *p_stream_type) const
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("find_stream_type");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = m_stream_details.begin() ; iter != m_stream_details.end() ; ++iter)
    {
        if (stream_id == iter->_id)
        {
            *p_stream_type = iter->_type;
            status = AVCU_API_STATUS_OK;
            break;
        }
    }

    if(status != AVCU_API_STATUS_OK && m_new_period_count > 0)
    {
        for(int i = 0; m_new_period_count > i; i++)
        {
            for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = m_new_stream_details[i].begin() ; iter != m_new_stream_details[i].end() ; ++iter)
            {
                if (stream_id == iter->_id)
                {
                    *p_stream_type = iter->_type;
                    status = AVCU_API_STATUS_OK;
                    DIAG_LOG_MIL(gAvcuSegmentId,("stream type found in new period id = %d",i));
                    break;
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AbrWrapper::StreamSelector::begin_streaming()
{
    DIAG_DECLARE_FUNCTION("begin_streaming");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    /* For this Jira IPDTH-27527,we removed AbrQuerySourceUri and we used only AbrSetSourceURI for
    all type of playback.(DASH and HLS)*/
    /* Note : Based on download session requirement,we can remove this begin_streaming*/
    DIAG_LOG_ERROR(gAvcuSegmentId, ("If you face playback issues in DOWNLOAD_SESSION. Please check this function."));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

bool AbrWrapper::StreamSelector::get_stream_change_status()
{
    return m_stream_change_status;
}

bool AbrWrapper::StreamSelector::is_stream_details_changed(porting::vector<AVCU_STREAM_DETAIL> *psrc_streams,ABR_STREAM_DETAIL *prec_streams,
                                                        const int          streams_count)
{
    DIAG_DECLARE_FUNCTION("is_stream_details_changed");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    int compared_stream_details_count = 0;
    uint32_t stream_id = AVCU_API_STREAM_ID_ILLEGAL;

    if(psrc_streams->size() == streams_count)
    {
        for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = psrc_streams->begin(); iter != psrc_streams->end(); ++iter)
        {
            /*We are comparing with newly received stream_details to last received stream details. If anything order changed(stream_info order)
            or codec(audio,video) or languages(audio,subtitle) not available in new stream_details. Then we will denote, new period has different
            order of stream_info.
            */
            stream_id = get_ABR_to_MW_StreamId(prec_streams->_id);
            DIAG_LOG_MIL(gAvcuSegmentId, ("[multiperiod_dbgs]using pid mapping ,stream_id=%u",stream_id));
            if((prec_streams->_type == iter->_type && stream_id == iter->_id)
                && ((prec_streams->_type == ABR_STREAM_AUDIO && iter->_audioCodec == prec_streams->_audioCodec && strcmp(prec_streams->_lang, iter->_lang)==0)
                || (prec_streams->_type == ABR_STREAM_VIDEO && strcmp(prec_streams->_videoCodec, iter->_videoCodec)==0)
                || (prec_streams->_type == ABR_STREAM_SUBTITLE && strcmp(prec_streams->_lang, iter->_lang)==0)))
            {
                compared_stream_details_count++;
                prec_streams++;
                continue;
            }
            else
            {
                break;
            }
        }
    }
    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: is_stream_details_changed=%s",(compared_stream_details_count != streams_count)?"true":"false"));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);

    return (compared_stream_details_count != streams_count);
}

bool AbrWrapper::StreamSelector::add_new_period_streams_to_secondary_struct(ABR_STREAM_DETAIL *p_streams,
                                                        const int          streams_count,AVCU_API_SELECTED_STREAM  *p_selectstreams)

{
    DIAG_DECLARE_FUNCTION("add_new_period_streams_to_secondary_struct");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    /*add the new period streams to secondary struct index at m_new_period_count(0 or 1 or 2 or 3)*/
    m_new_stream_details[m_new_period_count].resize(streams_count);
    DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: Going to add in index=%d current_received_new_period_streams=%d",m_new_period_count,streams_count));
    copy_stream_info(p_streams,streams_count,&m_new_stream_details[m_new_period_count]);

    /*add the new period selected(sync based selection from core) streams to secondary struct index at m_new_period_count(0 or 1 or 2 or 3)*/
    porting::memcpy(&m_new_selected_streams[m_new_period_count],p_selectstreams, sizeof(AVCU_API_SELECTED_STREAM));

    /*
    * Update the selected streamIds in abr stream struct for the download.
    * All this done from handle_refresh_stream callback stack.
    */
    apply_stream_selection(p_streams,streams_count,&m_new_selected_streams[m_new_period_count]);

    m_new_period_count++;

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: TotalAvailableNewperiodcount=%d current_received_new_period_streams=%d",m_new_period_count,streams_count));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

/*
 * Update the abr struct for download, based on new selected streamIDs
 */
void AbrWrapper::StreamSelector::apply_stream_selection(ABR_STREAM_DETAIL *p_streams,
                                                        const int          streams_count,AVCU_API_SELECTED_STREAM  *p_selectstreams)
{
    bool video_selected = false;
    int *p_isSelectedNoMatch = NULL;

    for(int i = 0 ; i < streams_count ; ++i)
    {
        uint32_t stream_id = AVCU_API_STREAM_ID_ILLEGAL;
        //if ABR provides 15-bit stream_id for HLS then As per MPEG standard conversion is required to get 13-bit value.
        //MW has selected pid in range of 13-bit value and same is used to find equivalent abr original pids.
        stream_id = get_ABR_to_MW_StreamId(p_streams[i]._id);
        p_streams[i]._isSelected = false;
        switch(p_streams[i]._type)
        {
            case ABR_STREAM_AUDIO:
                p_streams[i]._isSelected = m_select_all_streams;
                if (AVCU_API_STREAM_ID_ILLEGAL != p_selectstreams->audioStreamId)
                {
                    if (p_selectstreams->audioStreamId == stream_id)
                    {
                        p_streams[i]._isSelected = true;
                    }
                }
                break;
            case ABR_STREAM_VIDEO:
                if (AVCU_API_STREAM_ID_ILLEGAL != p_selectstreams->videoStreamId )
                {
                    if (p_selectstreams->videoStreamId == stream_id)
                    {
                        p_streams[i]._isSelected = video_selected = true;
                    }
                }
                if (!p_isSelectedNoMatch)
                {
                    p_isSelectedNoMatch = &p_streams[i]._isSelected;
                }
                break;

            case ABR_STREAM_SUBTITLE:
                p_streams[i]._isSelected = (AVCU_API_STREAM_ENCODING_TYPE_S_TTML == convert_2_avcu_subtitle_codec(p_streams[i]._fullCodecName)) && m_select_all_streams;
                if (AVCU_API_STREAM_ID_ILLEGAL != p_selectstreams->subtitleStreamId )
                {
                    if (p_selectstreams->subtitleStreamId == stream_id)
                    {
                        p_streams[i]._isSelected = true;
                    }
                }
                break;
            default:
                // Unknow stream type;
                break;
        }
    }
    /*if none of the video selected, Select the first video available in the array.*/
    if (!video_selected && p_isSelectedNoMatch && m_select_all_streams)
    {
        *p_isSelectedNoMatch = true;
    }

    /*This is for debug purpose*/
#ifdef DIAG_LOG_MIL
    DIAG_LOG_MIL(gAvcuSegmentId, ("AVCUSelectedStreams[Audio=%d Video=%d Subtitle=%d] for below ABR_STREAM_DETAIL. abr_streams_count=%d",p_selectstreams->audioStreamId,p_selectstreams->videoStreamId,p_selectstreams->subtitleStreamId,streams_count));
#endif
}

/*This function only for debug purpose for adaptationset change diagnostics.*/
#ifdef DIAG_LOG_MIL
void print_adaptation_set_info()
{
    bool isVideoAdaptationSetChanged = false,isAudioAdaptationSetChanged = false,isSubtAdaptationSetChanged = false;
    uint32_t periodIndex = 0U, streamIndex;
    uint32_t srcStreamID=ILLEGAL_STREAM_ID, destStreamID=ILLEGAL_STREAM_ID;
    porting::stringstream src_stream_id_str, dest_stream_id_str;
    char srcStreamCodec[MAX_CODEC_SIZE] = {0}, destStreamCodec[MAX_CODEC_SIZE] = {0};
    char srcStreamLang[MAX_LANG_SIZE] = {0}, destStreamLang[MAX_LANG_SIZE] = {0};

    /* Print period ID for last recvd stream and newly recvd stream */
    DIAG_LOG_MIL2(gAvcuSegmentId, ("info[periodId] P1[%s]  P2[%s]"
    , g_avcu_diagnostics.streamChangeInfo[periodIndex].periodId
    , g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].periodId));


    /* Print video change info for last recvd stream and newly recvd stream */
    for(streamIndex = 0U; streamIndex < MAX_NO_OF_VIDEO; ++streamIndex)
    {
        srcStreamID = g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_video_stream_info[streamIndex].streamId;
        destStreamID = g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_video_stream_info[streamIndex].streamId;
        src_stream_id_str << srcStreamID;
        dest_stream_id_str << destStreamID;
        memset(srcStreamCodec, 0, MAX_CODEC_SIZE);
        memset(destStreamCodec, 0, MAX_CODEC_SIZE);
        memcpy(srcStreamCodec, g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_video_stream_info[streamIndex].codecName, MAX_CODEC_SIZE);
        memcpy(destStreamCodec, g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_video_stream_info[streamIndex].codecName, MAX_CODEC_SIZE);

        if( (srcStreamID == ILLEGAL_STREAM_ID) &&
            (destStreamID == ILLEGAL_STREAM_ID) )
        {
            /* NOTHING TO PRINT */
        }
        else
        {
            isVideoAdaptationSetChanged = true;
            DIAG_LOG_MIL2(gAvcuSegmentId, ("info[streamType::streamID::codecName] P1[%s::%s::%s]   P2[%s::%s::%s]"
            ,"Video", (srcStreamID == ILLEGAL_STREAM_ID ? "empty" : src_stream_id_str.str().c_str()), (srcStreamCodec == NULL ? "empty" : srcStreamCodec)
            ,"Video", (destStreamID == ILLEGAL_STREAM_ID ? "empty" : dest_stream_id_str.str().c_str()), (destStreamCodec == NULL ? "empty" : destStreamCodec)));
        }
    }

    /* Print audio change info for last recvd stream and newly recvd stream */
    for(streamIndex = 0U; streamIndex < MAX_NO_OF_AUDIO; ++streamIndex)
    {
        srcStreamID = g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].streamId;
        destStreamID = g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_audio_stream_info[streamIndex].streamId;
        src_stream_id_str << srcStreamID;
        dest_stream_id_str << destStreamID;
        memset(srcStreamCodec, 0, MAX_CODEC_SIZE);
        memset(destStreamCodec, 0, MAX_CODEC_SIZE);
        memcpy(srcStreamCodec, g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].codecName, MAX_CODEC_SIZE);
        memcpy(destStreamCodec, g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_audio_stream_info[streamIndex].codecName, MAX_CODEC_SIZE);
        memset(srcStreamLang, 0, MAX_LANG_SIZE);
        memset(destStreamLang, 0, MAX_LANG_SIZE);
        memcpy(srcStreamLang, g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].language, MAX_LANG_SIZE);
        memcpy(destStreamLang, g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_audio_stream_info[streamIndex].language, MAX_LANG_SIZE);

        if( (srcStreamID == ILLEGAL_STREAM_ID) &&
            (destStreamID == ILLEGAL_STREAM_ID) )
        {
            /* NOTHING TO PRINT */
        }
        else
        {
            isAudioAdaptationSetChanged = true;
            DIAG_LOG_MIL2(gAvcuSegmentId, ("info[streamType::streamID::codecName::Language] P1[%s::%s::%s::%s]   P2[%s::%s::%s::%s]"
            ,"Audio",(srcStreamID == ILLEGAL_STREAM_ID ? "empty" : src_stream_id_str.str().c_str()), (srcStreamCodec == NULL ? "empty" : srcStreamCodec), (srcStreamLang == NULL ? "empty" : srcStreamLang)
            ,"Audio",(destStreamID == ILLEGAL_STREAM_ID ? "empty" : dest_stream_id_str.str().c_str()), (destStreamCodec == NULL ? "empty" : destStreamCodec), (destStreamLang == NULL ? "empty" : destStreamLang)));
        }
    }


    /* Print subtitle change info for last recvd stream and newly recvd stream */
    for(streamIndex = 0U; streamIndex < MAX_NO_OF_SUBTITLE; ++streamIndex)
    {
        srcStreamID = g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].streamId;
        destStreamID = g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_subtitle_stream_info[streamIndex].streamId;
        src_stream_id_str << srcStreamID;
        dest_stream_id_str << destStreamID;
        memset(srcStreamCodec, 0, MAX_CODEC_SIZE);
        memset(destStreamCodec, 0, MAX_CODEC_SIZE);
        memcpy(srcStreamCodec, g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].codecName, MAX_CODEC_SIZE);
        memcpy(destStreamCodec, g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_subtitle_stream_info[streamIndex].codecName, MAX_CODEC_SIZE);
        memset(srcStreamLang, 0, MAX_LANG_SIZE);
        memset(destStreamLang, 0, MAX_LANG_SIZE);
        memcpy(srcStreamLang, g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].language, MAX_LANG_SIZE);
        memcpy(destStreamLang, g_avcu_diagnostics.streamChangeInfo[periodIndex+1U].avcu_subtitle_stream_info[streamIndex].language, MAX_LANG_SIZE);

        if( (srcStreamID == ILLEGAL_STREAM_ID) &&
            (destStreamID == ILLEGAL_STREAM_ID) )
        {
            /* NOTHING TO PRINT */
        }
        else
        {
            isSubtAdaptationSetChanged = true;
            DIAG_LOG_MIL2(gAvcuSegmentId, ("info[streamType::streamID::Language] P1[%s::%s::%s::%s]   P2[%s::%s::%s::%s]"
            ,"Subtitle",(srcStreamID == ILLEGAL_STREAM_ID ? "empty" : src_stream_id_str.str().c_str()), (srcStreamCodec == NULL ? "empty" : srcStreamCodec), (srcStreamLang == NULL ? "empty" : srcStreamLang)
            ,"Subtitle",(destStreamID == ILLEGAL_STREAM_ID ? "empty" : dest_stream_id_str.str().c_str()), (destStreamCodec == NULL ? "empty" : destStreamCodec), (destStreamLang == NULL ? "empty" : destStreamLang)));
        }
    }

    if (!isVideoAdaptationSetChanged && !isAudioAdaptationSetChanged && !isSubtAdaptationSetChanged)
    {
        DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: NO CHANGE in adaptationset during period transition."));
    }
}
#endif//DIAG_LOG_MIL

void AbrWrapper::StreamSelector::remove_new_period_streams_from_secondary_struct()
{
    DIAG_DECLARE_FUNCTION("remove_new_period_streams_from_secondary_struct");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    int loop = 0;

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: current period_count = %d ",m_new_period_count));

    AVCU_LockDiagnosticsMutex();

    /* Reset existing global avcu adaptationset diag struct while new period has arrived.*/
    reset_adaptation_set_info();

    AVCU_UnlockDiagnosticsMutex();

    /* Store all adaptation set info to the global avcu adaptationset diag struct */
    store_adaptation_set_info();
#ifdef DIAG_LOG_MIL
    /* JUST FOR DEBUGGING PURPOSE */
    print_adaptation_set_info();
#endif

    if(m_new_period_count==0)
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: new_period_count is zero "));
        return;
    }

    /*clearing avcu primary stream struct. Because all old period data delivered.*/
    m_stream_details.clear();
    m_stream_details.resize(m_new_stream_details[0].size());
    DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: Primary stream struct Cleared."));

    /*coping new period stream details to avcu primary stream struct.*/
    copy_stream_info(&m_new_stream_details[0],&m_stream_details);

    porting::memset(&m_selected_streams,0xFFFF, sizeof(AVCU_API_SELECTED_STREAM));
    porting::memcpy(&m_selected_streams,&m_new_selected_streams[0], sizeof(AVCU_API_SELECTED_STREAM));

    /*coping new period stream details to avcu primary stream struct.*/
    if(m_new_period_stream_update_cb != NULL )
    {
        AVCU_API_STREAM_INFO loc_streams_info={0};
        populate_stream_info(&loc_streams_info,&m_stream_details);
        DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: Call NewPeriodStreamUpdate callback to MS. ES_count = %d video = %d audio = %d subtitle = %d",loc_streams_info.esNumber,m_selected_streams.videoStreamId
        ,m_selected_streams.audioStreamId,m_selected_streams.subtitleStreamId));
        /*
        * Notify the new period stream details to MS. Because new period delivery started 
        * in AVCU.*/
        m_new_period_stream_update_cb(m_avcu_session, m_selected_streams, &loc_streams_info);
    }

    /*clearing first index. Its moved to primary struct*/
    m_new_stream_details[0].clear();
    m_new_period_count--;

    /*Move all other new periods streams to previous index. Because first index cleared.*/
    for(loop=0;loop<m_new_period_count;loop++)
    {
        copy_stream_info(&m_new_stream_details[loop+1], &m_new_stream_details[loop]);
        porting::memset(&m_new_selected_streams[loop],0xFFFF, sizeof(AVCU_API_SELECTED_STREAM));
        porting::memcpy(&m_new_selected_streams[loop],&m_new_selected_streams[loop+1], sizeof(AVCU_API_SELECTED_STREAM));
    }

    /*clearing last index.*/
    m_new_stream_details[loop].clear();
    porting::memset(&m_new_selected_streams[loop],0xFFFF, sizeof(AVCU_API_SELECTED_STREAM));

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: after_removal total new periods count = %d",m_new_period_count));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);

}

void AbrWrapper::StreamSelector::new_period_received(void)
{
    DIAG_DECLARE_FUNCTION("new_period_received");
    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: New period data received."));
    remove_new_period_streams_from_secondary_struct();
}

void AbrWrapper::StreamSelector::abr_asset_info_received(void)
{
    DIAG_DECLARE_FUNCTION("abr_asset_info_received");
}

//this function is not in use.
bool AbrWrapper::StreamSelector::is_stream_details_changed(ABR_STREAM_DETAIL *p_streams,
                                                        const int          streams_count)

{
    DIAG_DECLARE_FUNCTION("is_stream_details_changed");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    int compared_stream_details_count = 0;

    if(m_stream_details.size() == 0)
    {
        return false;
    }

    if(m_stream_details.size() == streams_count)
    {
        for (porting::vector<AVCU_STREAM_DETAIL>::const_iterator iter = m_stream_details.begin(); iter != m_stream_details.end(); ++iter)
        {
/*We are comparing with newly received stream_details to last received stream details. If anything order changed(stream_info order)
or codec(audio,video) or languages(audio,subtitle) not available in new stream_details. Then we will denote, new period has different
order of stream_info.
*/
            if((p_streams->_type == iter->_type && p_streams->_id == iter->_id)
                && ((p_streams->_type == ABR_STREAM_AUDIO && iter->_audioCodec == p_streams->_audioCodec && strcmp(p_streams->_lang, iter->_lang)==0)
                || (p_streams->_type == ABR_STREAM_VIDEO && strcmp(p_streams->_videoCodec, iter->_videoCodec)==0)
                || (p_streams->_type == ABR_STREAM_SUBTITLE && strcmp(p_streams->_lang, iter->_lang)==0)))
            {
                compared_stream_details_count++;
                p_streams++;
                continue;
            }
            else
            {
                break;
            }
        }
    }
    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: is_stream_details_changed=%s",(compared_stream_details_count != streams_count)?"true":"false"));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);

    return (compared_stream_details_count != streams_count);
}


/* NOTE::: All below functions are used for capturing adaptation set info between last
   received period and newly received period and these info will be used to display
   on player diagnostics screen under "MultiPeriod AdaptationSet Info" section.

   Function Name:
     1. store_period_id
     2. store_adaptation_set_info
     3. reset_adaptation_set_info
     4. copy_src_stream_adaptation_set_info
     5. copy_dest_stream_adaptation_set_info
 */
void AbrWrapper::StreamSelector::store_period_id(uint8_t *period_id, uint32_t period_id_len)
{
    DIAG_DECLARE_FUNCTION("store_period_id");


    /* During 1st period, "m_current_period_id" will be as 0 and input new period_id will be copied
       to "m_new_period_id".

       After 1st period received everytime during period change, previous "m_new_period_id" will be 
       stored to "m_current_period_id" and new input period_id will be stored as "m_new_period_id".

       Also m_last_period_len will be updated accordingly based on new input period_id length.
    */
    if(!m_is_first_period_received)
    {
        memset(&m_current_period_id, 0, AVCU_DASH_PERIOD_ID_SIZE);
        memset(&m_new_period_id, 0, AVCU_DASH_PERIOD_ID_SIZE);
        memcpy(m_new_period_id, period_id, period_id_len);

        m_is_first_period_received = true;
    }
    else
    {
        memset(&m_current_period_id, 0, AVCU_DASH_PERIOD_ID_SIZE);
        memcpy(m_current_period_id, m_new_period_id, m_last_period_len);

        memset(&m_new_period_id, 0, AVCU_DASH_PERIOD_ID_SIZE);
        memcpy(m_new_period_id, period_id, period_id_len);
    }
    m_last_period_len = period_id_len;
}

void AbrWrapper::StreamSelector::reset_adaptation_set_info()
{
    DIAG_DECLARE_FUNCTION("reset_adaptation_set_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    uint32_t periodIndex, streamIndex;

    /* Reset global struct array */
    for(periodIndex = 0U; periodIndex < MAX_PERIOD_TO_CHECK_STREAM_CHANGES; ++periodIndex)
    {
        memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].periodId, 0, MAX_PERIOD_ID_SIZE);
        for(streamIndex = 0U; streamIndex < MAX_NUM_VIDEO_STREAMS; ++streamIndex)
        {
            g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_video_stream_info[streamIndex].streamId = ILLEGAL_STREAM_ID;
            memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_video_stream_info[streamIndex].codecName, 0, MAX_CODEC_SIZE);
        }
        for(streamIndex = 0U; streamIndex < MAX_NUM_AUDIO_STREAMS; ++streamIndex)
        {
            g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].streamId = ILLEGAL_STREAM_ID;
            memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].codecName, 0, MAX_CODEC_SIZE);
            memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].language, 0, MAX_LANG_SIZE);
        }
        for(streamIndex = 0U; streamIndex < MAX_NUM_SUBTITLE_STREAMS; ++streamIndex)
        {
            g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].streamId = ILLEGAL_STREAM_ID;
            memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].codecName, 0, MAX_CODEC_SIZE);
            memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].language, 0, MAX_LANG_SIZE);
        }
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::StreamSelector::copy_src_stream_adaptation_set_info()
{
    DIAG_DECLARE_FUNCTION("copy_src_stream_adaptation_set_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    uint32_t streamIndx = 0U, videoIndx = 0U, audioIndx = 0U, subtIndx = 0U;
    uint32_t streamId = AVCU_API_STREAM_ID_ILLEGAL;

    for(streamIndx = 0U; streamIndx < m_stream_details.size(); ++streamIndx)
    {
        streamId = get_ABR_to_MW_StreamId(m_stream_details[streamIndx]._id);
        if(m_stream_details[streamIndx]._type == ABR_STREAM_VIDEO)
        {
            g_avcu_diagnostics.streamChangeInfo[0].avcu_video_stream_info[videoIndx].streamId = streamId;
            memcpy(g_avcu_diagnostics.streamChangeInfo[0].avcu_video_stream_info[videoIndx].codecName, m_stream_details[streamIndx]._fullCodecName, CODEC_NAME_SIZE);
            ++ videoIndx;
        }
        else if(m_stream_details[streamIndx]._type == ABR_STREAM_AUDIO)
        {
            g_avcu_diagnostics.streamChangeInfo[0].avcu_audio_stream_info[audioIndx].streamId = streamId;
            memcpy(g_avcu_diagnostics.streamChangeInfo[0].avcu_audio_stream_info[audioIndx].codecName, m_stream_details[streamIndx]._fullCodecName, CODEC_NAME_SIZE);
            memcpy(g_avcu_diagnostics.streamChangeInfo[0].avcu_audio_stream_info[audioIndx].language, m_stream_details[streamIndx]._lang, LANG_SIZE);
            ++ audioIndx;
        }
        else if(m_stream_details[streamIndx]._type == ABR_STREAM_SUBTITLE)
        {
            g_avcu_diagnostics.streamChangeInfo[0].avcu_subtitle_stream_info[subtIndx].streamId = streamId;
            memcpy(g_avcu_diagnostics.streamChangeInfo[0].avcu_subtitle_stream_info[subtIndx].codecName, m_stream_details[streamIndx]._fullCodecName, CODEC_NAME_SIZE);
            memcpy(g_avcu_diagnostics.streamChangeInfo[0].avcu_subtitle_stream_info[subtIndx].language, m_stream_details[streamIndx]._lang, LANG_SIZE);
            ++ subtIndx;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::StreamSelector::copy_dest_stream_adaptation_set_info(porting::vector<AVCU_STREAM_DETAIL> dest_stream_details)
{
    DIAG_DECLARE_FUNCTION("copy_dest_stream_adaptation_set_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    uint32_t streamIndx = 0U, videoIndx = 0U, audioIndx = 0U, subtIndx = 0U;
    uint32_t streamId = AVCU_API_STREAM_ID_ILLEGAL;

    for(streamIndx = 0U; streamIndx < dest_stream_details.size(); ++streamIndx)
    {
        streamId = get_ABR_to_MW_StreamId(dest_stream_details[streamIndx]._id);
        if(dest_stream_details[streamIndx]._type == ABR_STREAM_VIDEO)
        {
            g_avcu_diagnostics.streamChangeInfo[1].avcu_video_stream_info[videoIndx].streamId = streamId;
            memcpy(g_avcu_diagnostics.streamChangeInfo[1].avcu_video_stream_info[videoIndx].codecName, dest_stream_details[streamIndx]._fullCodecName, CODEC_NAME_SIZE);
            ++ videoIndx;
        }
        else if(dest_stream_details[streamIndx]._type == ABR_STREAM_AUDIO)
        {
            g_avcu_diagnostics.streamChangeInfo[1].avcu_audio_stream_info[audioIndx].streamId = streamId;
            memcpy(g_avcu_diagnostics.streamChangeInfo[1].avcu_audio_stream_info[audioIndx].codecName, dest_stream_details[streamIndx]._fullCodecName, CODEC_NAME_SIZE);
            memcpy(g_avcu_diagnostics.streamChangeInfo[1].avcu_audio_stream_info[audioIndx].language, dest_stream_details[streamIndx]._lang, LANG_SIZE);
            ++ audioIndx;
        }
        else if(dest_stream_details[streamIndx]._type == ABR_STREAM_SUBTITLE)
        {
            g_avcu_diagnostics.streamChangeInfo[1].avcu_subtitle_stream_info[subtIndx].streamId = streamId;
            memcpy(g_avcu_diagnostics.streamChangeInfo[1].avcu_subtitle_stream_info[subtIndx].codecName, dest_stream_details[streamIndx]._fullCodecName, CODEC_NAME_SIZE);
            memcpy(g_avcu_diagnostics.streamChangeInfo[1].avcu_subtitle_stream_info[subtIndx].language, dest_stream_details[streamIndx]._lang, LANG_SIZE);
            ++ subtIndx;
        }
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::StreamSelector::store_adaptation_set_info()
{
    DIAG_DECLARE_FUNCTION("store_adaptation_set_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    /* Copy period ID to to global struct. */
    memcpy(g_avcu_diagnostics.streamChangeInfo[0].periodId, m_current_period_id, sizeof(m_current_period_id));
    memcpy(g_avcu_diagnostics.streamChangeInfo[1].periodId, m_new_period_id, sizeof(m_new_period_id));

    /* Copy all elementary source stream (i.e. video/audio/subtitle) info to global struct. */
    copy_src_stream_adaptation_set_info();

    /* Copy all elementary destination stream (i.e. video/audio/subtitle) info to global struct. */
    if(m_new_period_count == 0)
    {
        /* This is applicable when there is only period ID got changed without any adaptation set change.
           In that case, source and destination adaptationset info is same, otherwise both are different.
        */
        copy_dest_stream_adaptation_set_info(m_stream_details);
    }
    else
    {
        copy_dest_stream_adaptation_set_info(m_new_stream_details[0]);
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

