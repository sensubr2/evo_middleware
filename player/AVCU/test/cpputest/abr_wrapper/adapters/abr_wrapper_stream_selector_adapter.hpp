
AVCU_API_STREAM_ENCODING_TYPE CallPrivate_convert_2_avcu_video_codec(const char *videoCodec);
AVCU_API_STREAM_ENCODING_TYPE CallPrivate_convert_2_avcu_audio_codec(const char *audioCodec);


uint32_t CallPrivate_convert_2_audio_system_stream_type(const char *audioCodec);
uint32_t CallPrivate_convert_2_video_system_stream_type(const char *videoCodec);

void CallPrivate_populate_stream_info(AVCU_API_STREAM_INFO* streams_info, ABR_STREAM_DETAIL *p_streams, int streams_count);
