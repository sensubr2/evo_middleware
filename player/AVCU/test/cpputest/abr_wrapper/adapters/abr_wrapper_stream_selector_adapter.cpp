#include "abr_wrapper_stream_selector.cpp"


AVCU_API_STREAM_ENCODING_TYPE CallPrivate_convert_2_avcu_video_codec(const char *videoCodec)
{
    return convert_2_avcu_video_codec(videoCodec);

}

AVCU_API_STREAM_ENCODING_TYPE CallPrivate_convert_2_avcu_audio_codec(const char * audioCodec)
{
    return convert_2_avcu_audio_codec(audioCodec);
}

uint32_t CallPrivate_convert_2_audio_system_stream_type(const char *audioCodec)
{
    return convert_2_audio_system_stream_type(audioCodec);
}

uint32_t CallPrivate_convert_2_video_system_stream_type(const char *videoCodec)
{
    return convert_2_video_system_stream_type(videoCodec);
}

void CallPrivate_populate_stream_info(AVCU_API_STREAM_INFO* streams_info, ABR_STREAM_DETAIL *p_streams, int streams_count)
{
    populate_stream_info(streams_info, p_streams, streams_count);
}
