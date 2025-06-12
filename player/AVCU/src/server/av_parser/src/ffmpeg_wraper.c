#ifdef SHIM_PARSER_LOG_DEBUG
#include <stdio.h>
#endif /* SHIM_PARSER_LOG_DEBUG */
#include <errno.h>
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "config.h"
#endif
#include "av_parser.h"
#include "av_parser_priv.h"
#include "av_codec.h"
#include "parser_debug.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "mem.h"
#endif
#include "avformat.h"
#include "avcodec.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "internal.h"
#endif


#define __UNUSED_VARIABLE(x) (void)(x)

bool ff_is_eof(void *user_data);
int ff_is_url_streamed(void *user_data);
int ff_read(void *user_data, unsigned char *buffer, int size);
long long  ff_seek(void *user_data, long long offset, int mode);

void* ff_malloc(unsigned int size);
void* ff_realloc(void *ptr, unsigned int size);
void ff_free(void *ptr);
#if LIBAVCODEC_VERSION_MAJOR >= 58
enum AVCodecID parser_ffmpeg_map_codec_id(enum AVCodecID p_codec_id);
#else
enum CodecID parser_ffmpeg_map_codec_id(enum CodecID p_codec_id);
#endif
int ff_dup_input(const char *filename, struct demux_input_protocol *ip);
int ff_close_input(void *user_data);

int parser_ffmpeg_probe_mp4(AVProbeData *pd);
int parser_ffmpeg_probe_asf(AVProbeData *pd);
int parser_ffmpeg_probe_mkv(AVProbeData *pd);
int parser_ffmpeg_read_header(struct AVFormatContext *s);
int parser_ffmpeg_read_packet(struct AVFormatContext *s, AVPacket *pkt);
int parser_ffmpeg_shutdown(struct AVFormatContext *s);
int parser_ffmpeg_seek(struct AVFormatContext *s, int stream_index, int64_t timestamp, int flags);

int map_av_error_code(int ret);

int map_av_error_code(int ret)
{
    int retVal = -1;
    switch(ret)
    {
        case AV_SUCCESS:
            retVal = 0;
            break;
        case AV_FAILURE:
            retVal = -1;
            break;
        case ERROR_EOF:
            retVal = AVERROR_EOF;
            break;
        case ERROR_IO:
            retVal = AVERROR(EIO);
            break;
        case ERROR_NOMEM:
            retVal = AVERROR(ENOMEM);
            break;
        case ERROR_INVAL:
            retVal = AVERROR(EINVAL);
            break;
        case ERROR_NOENTRY:
            retVal = AVERROR(ENOENT);
            break;
        default:
            retVal = -1;
            break;
    }
    return retVal;
}

/*lint -e923*/
/* lint error "cast from pointer to unsigned int" is unavoidable here
 * as this file is used as a translation layer between ffmpeg and av_parsers*/
void* ff_malloc(unsigned int size)
{
    return (void*)av_malloc(size);
}

void* ff_realloc(void *ptr, unsigned int size)
{
    return (void*)av_realloc(ptr, size);
}

void ff_free(void *ptr)
{
    if(ptr != NULL)
    {
        av_free(ptr);
    }
}

long long  ff_seek(void *user_data, long long offset, int mode)
{
    AVIOContext *pb =  (AVIOContext *)user_data;
    return (long long)avio_seek(pb, (int64_t)offset, mode);
}

int ff_read(void *user_data, unsigned char *buffer, int size)
{
    AVIOContext *pb =  (AVIOContext *)user_data;
    return avio_read(pb, buffer, size);
}

int ff_is_url_streamed(void *user_data)
{
    AVIOContext *pb =  (AVIOContext *)user_data;
    return !pb->seekable; 
}

bool ff_is_eof(void *user_data)
{
    AVIOContext *pb =  (AVIOContext *)user_data;
    return url_feof(pb);
}
void av_parser_framework_init(void)
{
    /*lint -e534*/
    /* No need to check the return value as this function
     * always passes since the arguments passed are function pointers*/
    av_register_mem_functions(ff_malloc, ff_realloc, ff_free);
    /*lint +e534*/
}

int ff_close_input(void *user_data)
{
    int ret = 0;
    AVIOContext *pb =  (AVIOContext *)user_data;
    LOG_FN_ENTRY();
    if((ret = avio_close(pb)) != 0)
    {
        LOG_ERROR("avio_close() function failed");
    }
    LOG_FN_EXIT();
    return ret;
}

int ff_dup_input(const char *filename, struct demux_input_protocol *ip)
{
    int rc = -1;
    AVIOContext   *pb;

    LOG_FN_ENTRY();
    memset(ip, 0, sizeof(struct demux_input_protocol));
    /*Open and set buffer size to 32K*/
    rc = avio_open(&pb, filename, AVIO_FLAG_READ);
    if (rc < 0)
    {
        LOG_ERROR( "Failed opening a new AVIOContext\n");
        LOG_FN_EXIT();
        return rc;
    }

    ip->user_data = pb;
    ip->seek = ff_seek;
    ip->read = ff_read;
    ip->is_eof = ff_is_eof;
    ip->is_url_streamed = ff_is_url_streamed;
    ip->dup_input = ff_dup_input;
    ip->close_input = ff_close_input;
    LOG_FN_EXIT();
    return 0;
}

/*Convert the SHIM codec ID to FFMPEG's codec ID for audio*/
#if LIBAVCODEC_VERSION_MAJOR >= 58
enum AVCodecID parser_ffmpeg_map_codec_id(enum AVCodecID p_codec_id)
{
    enum AVCodecID codec_id = AV_CODEC_ID_NONE;
    LOG_FN_ENTRY();
    switch(p_codec_id)
    {
        /* Audio Codecs */
        case AUDIO_CODEC_ID_AAC:
            codec_id = AV_CODEC_ID_AAC;
            break;
        case AUDIO_CODEC_ID_AC3:
            codec_id = AV_CODEC_ID_AC3;
            break;
        case AUDIO_CODEC_ID_PCM_S8:
            codec_id = AV_CODEC_ID_PCM_S8;
            break;
        case AUDIO_CODEC_ID_PCM_S32BE:
            codec_id = AV_CODEC_ID_PCM_S32BE;
            break;
        case AUDIO_CODEC_ID_PCM_S32LE:
            codec_id = AV_CODEC_ID_PCM_S32LE;
            break;
        case AUDIO_CODEC_ID_PCM_S24BE:
            codec_id = AV_CODEC_ID_PCM_S24BE;
            break;
        case AUDIO_CODEC_ID_PCM_S24LE:
            codec_id = AV_CODEC_ID_PCM_S24LE;
            break;
        case AUDIO_CODEC_ID_PCM_S16LE:
            codec_id = AV_CODEC_ID_PCM_S16LE;
            break;
        case AUDIO_CODEC_ID_PCM_S16BE:
            codec_id = AV_CODEC_ID_PCM_S16BE;
            break;
        case AUDIO_CODEC_ID_WMA_PRO:
            codec_id = AV_CODEC_ID_WMAPRO;
            break;
        case AUDIO_CODEC_ID_WMA_V2:
            codec_id = AV_CODEC_ID_WMAV2;
            break;
        case AUDIO_CODEC_ID_MP3:
            codec_id = AV_CODEC_ID_MP3;
            break;
        case AUDIO_CODEC_ID_DTS:
        codec_id = AV_CODEC_ID_DTS;
            break;
        case AUDIO_CODEC_ID_VORBIS:
            codec_id = AV_CODEC_ID_VORBIS;
            break;
        case AUDIO_CODEC_ID_TTA:
            codec_id =  AV_CODEC_ID_TTA;
            break;
        case AUDIO_CODEC_ID_MP1:
            codec_id =  AV_CODEC_ID_MP1;
            break;
        case AUDIO_CODEC_ID_MP2:
            codec_id =  AV_CODEC_ID_MP2;
            break;
        case AUDIO_CODEC_ID_EAC3:
            codec_id =  AV_CODEC_ID_EAC3;
            break;
        case AUDIO_CODEC_ID_WMA_V1:
            codec_id =  AV_CODEC_ID_WMAV1;
            break;
        case AUDIO_CODEC_ID_WMA_LOSSLESS:
            codec_id =  AV_CODEC_ID_WMALOSSLESS;
            break;
        case AUDIO_CODEC_ID_WMA2:
            codec_id =  AV_CODEC_ID_WMAV2;
            break;
        case AUDIO_CODEC_ID_AMR_NB:
            codec_id =   AV_CODEC_ID_AMR_NB;
            break;
        case AUDIO_CODEC_ID_COOK:
            codec_id =  AV_CODEC_ID_COOK;
            break;
        case AUDIO_CODEC_ID_FLAC:
            codec_id =  AV_CODEC_ID_FLAC;
            break;
        case AUDIO_CODEC_ID_QDM2:
            codec_id =  AV_CODEC_ID_QDM2;
            break;
        case AUDIO_CODEC_ID_ADPCM_SWF:
            codec_id =  AV_CODEC_ID_ADPCM_SWF;
            break;
        case AUDIO_CODEC_ID_SPEEX:
            codec_id =  AV_CODEC_ID_SPEEX;
            break;
        case AUDIO_CODEC_ID_NELLYMOSER:
            codec_id =  AV_CODEC_ID_NELLYMOSER;
            break;

        /* Video codecs */
        case VIDEO_CODEC_ID_MPEG1VIDEO:
            codec_id =  AV_CODEC_ID_MPEG1VIDEO;
            break;
        case VIDEO_CODEC_ID_MPEG2VIDEO:
            codec_id =  AV_CODEC_ID_MPEG2VIDEO;
            break;
        case VIDEO_CODEC_ID_MPEG2:
            codec_id =  AV_CODEC_ID_MPEG2VIDEO;
            break;
        case VIDEO_CODEC_ID_MPEG2_DVR_MS:
            codec_id =  AV_CODEC_ID_MPEG2VIDEO;
            break;
        case VIDEO_CODEC_ID_MPG1:
            codec_id =  AV_CODEC_ID_MPEG1VIDEO;
            break;
        case VIDEO_CODEC_ID_MPG2:
            codec_id =  AV_CODEC_ID_MPEG2VIDEO;
            break;
        case VIDEO_CODEC_ID_RV40:
            codec_id =  AV_CODEC_ID_RV40;
            break;
        case VIDEO_CODEC_ID_RV20:
            codec_id =  AV_CODEC_ID_RV20;
            break;
        case VIDEO_CODEC_ID_FLV1:
            codec_id =  AV_CODEC_ID_FLV1;
            break;
        case VIDEO_CODEC_ID_VP6F:
            codec_id =  AV_CODEC_ID_VP6F;
            break;
        case VIDEO_CODEC_ID_VP6A:
            codec_id =  AV_CODEC_ID_VP6A;
            break;
        case VIDEO_CODEC_ID_CINEPAK:
            codec_id =  AV_CODEC_ID_CINEPAK;
            break;
        case VIDEO_CODEC_ID_MSMPEG4_V1:
            codec_id = AV_CODEC_ID_MSMPEG4V1;
            break;
        case VIDEO_CODEC_ID_MSMPEG4_V2:
            codec_id = AV_CODEC_ID_MSMPEG4V2;
            break;
        case VIDEO_CODEC_ID_MSMPEG4_V3:
            codec_id = AV_CODEC_ID_MSMPEG4V3;
            break;
        case VIDEO_CODEC_ID_THEORA:
            codec_id = AV_CODEC_ID_THEORA;
            break;
        case VIDEO_CODEC_ID_MPEG4:
            codec_id = AV_CODEC_ID_MPEG4;
            break;
        case VIDEO_CODEC_ID_H264:
        case VIDEO_CODEC_ID_AVC:
            codec_id = AV_CODEC_ID_H264;
            break;
        case VIDEO_CODEC_ID_VC1:
            codec_id = AV_CODEC_ID_VC1;
            break;
        case VIDEO_CODEC_ID_WMV1:
            codec_id = AV_CODEC_ID_WMV1;
            break;
        case VIDEO_CODEC_ID_WMV2:
            codec_id = AV_CODEC_ID_WMV2;
            break;
        case VIDEO_CODEC_ID_WMV3:
            codec_id = AV_CODEC_ID_WMV3;
            break;
        case VIDEO_CODEC_ID_MP4S:
            codec_id = AV_CODEC_ID_MPEG4;
            break;
        case VIDEO_CODEC_ID_DVVIDEO:
            codec_id = AV_CODEC_ID_DVVIDEO;
            break;

        /* Subtitle codecs */
        case SUBTITLE_CODEC_ID_MP4S:
            codec_id = AV_CODEC_ID_DVD_SUBTITLE;
            break;
        case SUBTITLE_CODEC_ID_SSA:
            codec_id =  AV_CODEC_ID_SSA;
            break;
        case SUBTITLE_CODEC_ID_TEXT:
            codec_id =  AV_CODEC_ID_TEXT;
            break;
        case SUBTITLE_CODEC_ID_MOV_TEXT:
            codec_id =  AV_CODEC_ID_MOV_TEXT;
            break;
        case SUBTITLE_CODEC_ID_DVD_SUBTITLE:
            codec_id =  AV_CODEC_ID_DVD_SUBTITLE;
            break;
        default:
            LOG_ERROR( "parser_ffmpeg_map_codec_id(%#x) failed\n", p_codec_id);
            codec_id = AV_CODEC_ID_NONE;
            break;
    }

    LOG_FN_EXIT();
    return codec_id;
}
#else
enum CodecID parser_ffmpeg_map_codec_id(enum CodecID p_codec_id)
{
    enum CodecID codec_id = CODEC_ID_NONE;
    LOG_FN_ENTRY();
    switch(p_codec_id)
    {
        /* Audio Codecs */
        case AUDIO_CODEC_ID_AAC:
            codec_id = CODEC_ID_AAC;
            break;
        case AUDIO_CODEC_ID_AC3:
            codec_id = CODEC_ID_AC3;
            break;
        case AUDIO_CODEC_ID_PCM_S8:
            codec_id = CODEC_ID_PCM_S8;
            break;
        case AUDIO_CODEC_ID_PCM_S32BE:
            codec_id = CODEC_ID_PCM_S32BE;
            break;
        case AUDIO_CODEC_ID_PCM_S32LE:
            codec_id = CODEC_ID_PCM_S32LE;
            break;
        case AUDIO_CODEC_ID_PCM_S24BE:
            codec_id = CODEC_ID_PCM_S24BE;
            break;
        case AUDIO_CODEC_ID_PCM_S24LE:
            codec_id = CODEC_ID_PCM_S24LE;
            break;
        case AUDIO_CODEC_ID_PCM_S16LE: 
            codec_id = CODEC_ID_PCM_S16LE;
            break;
        case AUDIO_CODEC_ID_PCM_S16BE:
            codec_id = CODEC_ID_PCM_S16BE;
            break;
        case AUDIO_CODEC_ID_WMA_PRO:
            codec_id = CODEC_ID_WMAPRO;
            break;           
        case AUDIO_CODEC_ID_WMA_V2:
            codec_id = CODEC_ID_WMAV2;
            break;
        case AUDIO_CODEC_ID_MP3:
            codec_id = CODEC_ID_MP3;
            break;
        case AUDIO_CODEC_ID_DTS:
            codec_id = CODEC_ID_DTS;
            break;
		case AUDIO_CODEC_ID_VORBIS:
			codec_id = CODEC_ID_VORBIS;
			break;
        case AUDIO_CODEC_ID_TTA:
            codec_id =  CODEC_ID_TTA;
            break;
        case AUDIO_CODEC_ID_MP1:
            codec_id =  CODEC_ID_MP1;
            break;            
        case AUDIO_CODEC_ID_MP2:
            codec_id =  CODEC_ID_MP2;
            break;            
        case AUDIO_CODEC_ID_EAC3:
            codec_id =  CODEC_ID_EAC3;
            break;            
        case AUDIO_CODEC_ID_WMA_V1:
            codec_id =  CODEC_ID_WMAV1;
            break;            
        case AUDIO_CODEC_ID_WMA_LOSSLESS:
            codec_id =  CODEC_ID_WMALOSSLESS;
            break;            
        case AUDIO_CODEC_ID_WMA2:       
            codec_id =  CODEC_ID_WMAV2;
            break;            
        case AUDIO_CODEC_ID_AMR_NB:
            codec_id =   CODEC_ID_AMR_NB;
            break;            
        case AUDIO_CODEC_ID_COOK: 
            codec_id =  CODEC_ID_COOK;
            break;            
        case AUDIO_CODEC_ID_FLAC:
            codec_id =  CODEC_ID_FLAC;
            break;            
        case AUDIO_CODEC_ID_QDM2:
            codec_id =  CODEC_ID_QDM2;
            break;            
        case AUDIO_CODEC_ID_ADPCM_SWF:
            codec_id =  CODEC_ID_ADPCM_SWF;
            break;            
        case AUDIO_CODEC_ID_SPEEX:
            codec_id =  CODEC_ID_SPEEX;
            break;            
        case AUDIO_CODEC_ID_NELLYMOSER:
            codec_id =  CODEC_ID_NELLYMOSER;
            break;

        /* Video codecs */
        case VIDEO_CODEC_ID_MPEG1VIDEO:
            codec_id =  CODEC_ID_MPEG1VIDEO;
            break;          
        case VIDEO_CODEC_ID_MPEG2VIDEO:
            codec_id =  CODEC_ID_MPEG2VIDEO;
            break;
        case VIDEO_CODEC_ID_MPEG2:
            codec_id =  CODEC_ID_MPEG2VIDEO;
            break;            
        case VIDEO_CODEC_ID_MPEG2_DVR_MS:
            codec_id =  CODEC_ID_MPEG2VIDEO;
            break;            
        case VIDEO_CODEC_ID_MPG1:
            codec_id =  CODEC_ID_MPEG1VIDEO;
            break;            
        case VIDEO_CODEC_ID_MPG2:
            codec_id =  CODEC_ID_MPEG2VIDEO;
            break;
        case VIDEO_CODEC_ID_RV40:
            codec_id =  CODEC_ID_RV40;
            break;
        case VIDEO_CODEC_ID_RV20:
            codec_id =  CODEC_ID_RV20;
            break;            
        case VIDEO_CODEC_ID_FLV1:
            codec_id =  CODEC_ID_FLV1;
            break;            
        case VIDEO_CODEC_ID_VP6F:
            codec_id =  CODEC_ID_VP6F;
            break;            
        case VIDEO_CODEC_ID_VP6A:
            codec_id =  CODEC_ID_VP6A;
            break;            
        case VIDEO_CODEC_ID_CINEPAK:
            codec_id =  CODEC_ID_CINEPAK;
            break;		
	    case VIDEO_CODEC_ID_MSMPEG4_V1:
            codec_id = CODEC_ID_MSMPEG4V1;
            break;
        case VIDEO_CODEC_ID_MSMPEG4_V2:
            codec_id = CODEC_ID_MSMPEG4V2;
            break;
        case VIDEO_CODEC_ID_MSMPEG4_V3:
            codec_id = CODEC_ID_MSMPEG4V3;
            break;		
		case VIDEO_CODEC_ID_THEORA:
			codec_id = CODEC_ID_THEORA;
			break;
        case VIDEO_CODEC_ID_MPEG4:
            codec_id = CODEC_ID_MPEG4;
            break;
        case VIDEO_CODEC_ID_H264:
        case VIDEO_CODEC_ID_AVC:
            codec_id = CODEC_ID_H264;
            break;
        case VIDEO_CODEC_ID_VC1:
            codec_id = CODEC_ID_VC1;
            break;
        case VIDEO_CODEC_ID_WMV1:
            codec_id = CODEC_ID_WMV1;
            break;
        case VIDEO_CODEC_ID_WMV2:
            codec_id = CODEC_ID_WMV2;
            break;
        case VIDEO_CODEC_ID_WMV3:
            codec_id = CODEC_ID_WMV3;
            break;           
        case VIDEO_CODEC_ID_MP4S:
            codec_id = CODEC_ID_MPEG4;
            break;
        case VIDEO_CODEC_ID_DVVIDEO:
            codec_id = CODEC_ID_DVVIDEO;
            break;

        /* Subtitle codecs */
        case SUBTITLE_CODEC_ID_MP4S:
            codec_id = CODEC_ID_DVD_SUBTITLE;
            break;
        case SUBTITLE_CODEC_ID_SSA:
            codec_id =  CODEC_ID_SSA;
            break;            
        case SUBTITLE_CODEC_ID_TEXT:
            codec_id =  CODEC_ID_TEXT;
            break;            
        case SUBTITLE_CODEC_ID_MOV_TEXT:
            codec_id =  CODEC_ID_MOV_TEXT;
            break;            
        case SUBTITLE_CODEC_ID_DVD_SUBTITLE: 
            codec_id =  CODEC_ID_DVD_SUBTITLE;
            break;
        default:
            LOG_ERROR( "parser_ffmpeg_map_codec_id(%#x) failed\n", p_codec_id);
            codec_id = CODEC_ID_NONE;
            break;
    }

    LOG_FN_EXIT();
    return codec_id;
}

#endif

/*lint -e818*/
/* lint error "pointer could be declared as const" cannnot be done here
 * as these are ffmpeg prototypes and cannot be changed by us*/
int parser_ffmpeg_read_header(struct AVFormatContext *s)
{
    int ret = AV_SUCCESS;
    format_ctx parser_ctxt = NULL;
    struct parser_hdr_info  hdr;
    struct track_info_s     *tmp;
    LOG_FN_ENTRY();

    struct demux_input_protocol ip =
    {
        .user_data = s->pb,
        .seek = ff_seek,
        .read = ff_read,
        .is_eof = ff_is_eof,
        .is_url_streamed = ff_is_url_streamed,
        .dup_input = ff_dup_input,
        .close_input = ff_close_input,
    };


    ret = av_parser_init_ctxt(&parser_ctxt, s->filename, (char*)s->iformat->name, &ip);
    if(AV_SUCCESS != ret)
    {
        *(int32_t *)s->priv_data = 0;
        LOG_ERROR("av_parser_init_ctxt() failed with error code %d", ret);
        LOG_FN_EXIT();
        return map_av_error_code(ret);
    }

    *(format_ctx *)s->priv_data = parser_ctxt;

    if((ret = av_parser_get_header(parser_ctxt, &hdr)) != AV_SUCCESS)
    {
        LOG_ERROR("av_parser_get_header() failed with %d", ret);
        LOG_FN_EXIT();
        return map_av_error_code(ret);
    }
    LOG_INFO("got headers");
#if CONFIG_EXPOSE_INDEX_EXISTANCE
    if(hdr.container_seekable == true)
    {
        s->iformat->flags |= AVFMT_SEEK_ENABLED;
    }
#endif
	if((hdr.duration != 0) && (hdr.timescale != 0))
	{
		s->duration = (int64_t)((hdr.duration * AV_TIME_BASE)/hdr.timescale);
	}
	else
	{
    s->duration = AV_NOPTS_VALUE;
	} 
    tmp = hdr.tracks;
    while(NULL != tmp)
    {
        AVStream *st;
#if LIBAVCODEC_VERSION_MAJOR >= 58
        enum AVCodecID codec_id;
#else
        enum CodecID codec_id;
#endif

        print_track_info(tmp);

        codec_id = parser_ffmpeg_map_codec_id(tmp->codec_id);
#if LIBAVCODEC_VERSION_MAJOR >= 58
        if(codec_id != AV_CODEC_ID_NONE)
#else
        if(codec_id != CODEC_ID_NONE)
#endif
        {
        st = avformat_new_stream(s, NULL);
        st->id = tmp->track_id;
        LOG_INFO("track_id : %u", tmp->track_id);
        if(NULL != st)
        {
            avpriv_set_pts_info(st, 32, 1, tmp->timescale);

            st->duration = tmp->duration ;
            st->codec->bit_rate = tmp->bitrate;
				st->codec->codec_id = codec_id;
            st->codec->codec_tag = tmp->codec_tag;
            st->codec->extradata_size = tmp->extra_data_size;
            st->codec->extradata = NULL;
            if(0 != tmp->extra_data_size)
            {
                st->codec->extradata = (uint8_t*)ff_malloc(tmp->extra_data_size);
                if(NULL == st->codec->extradata)
                {
                    LOG_ERROR("ff_malloc(%u) failed", tmp->extra_data_size);
                    LOG_FN_EXIT();
                    return AVERROR(ENOMEM);
                }
                memcpy(st->codec->extradata, tmp->extra_data, tmp->extra_data_size);
            }
            st->codec->bit_rate = tmp->bitrate;
            if(strlen(tmp->lang) > 0)
            {
                if(strcmp(tmp->lang, "und") != 0)
            {
                if(av_dict_set(&st->metadata, "language", tmp->lang, 0) != 0)
                {
                    LOG_ERROR("av_dict_set() failed");
                }
            }
            }
            switch(tmp->track_type)
            {
                case TRACK_TYPE_VIDEO:
                    {
                        st->codec->codec_type = AVMEDIA_TYPE_VIDEO;
                        st->codec->height = tmp->u.vid.height;
                        st->codec->width  = tmp->u.vid.width;
                        st->codec->bits_per_coded_sample = tmp->u.vid.bits_per_coded_sample;
                        if(0 != (int)tmp->u.vid.frame_rate)
                        {
                            st->avg_frame_rate.num = (int)(tmp->u.vid.frame_rate*1000);
                            st->avg_frame_rate.den = (int)1000;
                        }
                        break;
                    }
                case TRACK_TYPE_AUDIO:
                    {
                        st->codec->codec_type = AVMEDIA_TYPE_AUDIO;
                        st->codec->channels = tmp->u.aud.channel_count;
                        st->codec->block_align = tmp->u.aud.block_alignment;
                        /* FIXME: what is frame size ? what should its value be? Hard coded to 1 currently*/
                        st->codec->frame_size = 1;
                        st->codec->sample_rate = tmp->u.aud.sample_rate;
                        st->codec->bits_per_coded_sample = tmp->u.aud.sample_size;

                        break;
                    }
                case TRACK_TYPE_SUBTITLE:
                    {
                        st->codec->codec_type = AVMEDIA_TYPE_SUBTITLE;
                        break;
                    }
                default:
                    {
                        /* Since this track is not supported we set it to discard all the
                         * packets of this track*/
                        st->discard = AVDISCARD_ALL;
                        LOG_ERROR("unhandled track type : %#x", tmp->track_type);
                        break;
                    }
            }
        }
        else
        {
            LOG_ERROR("av_new_stream() returned NULL");
        }
		}
		else
	    {
			/* Since the codec_id is set to CODEC_ID_NONE, we shouldnt add the streams */		
		    LOG_ERROR("Codec id un-identified. Hence skipping it.");
		}
        tmp = tmp->next;
    }

    LOG_FN_EXIT();
    return map_av_error_code(ret);
}

int parser_ffmpeg_read_packet(struct AVFormatContext *s, AVPacket *pkt)
{
    int ret = AV_SUCCESS;
    unsigned int i;
    struct media_packet packet;
    format_ctx parser_ctxt = *(format_ctx *)s->priv_data;

    LOG_FN_ENTRY();

    do
    {
        if((ret = av_parser_demux(parser_ctxt, &packet)) != AV_SUCCESS)
        {
            LOG_ERROR("av_parser_demux(%d) failed", ret);
            if(url_feof(s->pb) != 0)
            {
                if(s->pb->error) 
                {
                    ret = s->pb->error;
                    
                    LOG_ERROR("parser_ffmpeg_read_packet (%d) failed", ret);
                }
                else 
                {
                ret = AVERROR_EOF;
            }
            }
            else 
            {
                ret = map_av_error_code(ret);
            }
            LOG_FN_EXIT();
            return ret;
        }


        ret = AV_FAILURE;
        for(i = 0; i< s->nb_streams;i++)
        {
            if(packet.track_id == s->streams[i]->id)
            {
                ret = AV_SUCCESS;
                pkt->stream_index = i;
                pkt->dts =   (int64_t)((packet.dts < 0) ? (int64_t)AV_NOPTS_VALUE : packet.dts);
                pkt->pts =   (int64_t)((packet.pts < 0) ? (int64_t)AV_NOPTS_VALUE : packet.pts);
                pkt->data =  (uint8_t*)packet.packet_data;
                pkt->pos =   (int64_t)packet.pos;
                pkt->size =  (int)packet.packet_size;
                pkt->flags = (int)packet.flags;
#if LIBAVCODEC_VERSION_MAJOR >= 58
//TODO FFMPEG-4.2.2 does not have destruct member in AVPacket
#else
                pkt->destruct = av_destruct_packet;
#endif
                break;
            }
        }
        if(ret == AV_FAILURE)
        {
            LOG_WARN("track_id %u  doesn't belong to any stream idx", packet.track_id);
            ff_free(packet.packet_data);
        }
        /* This loop is necessary as some time we might get a packet whose
         * track_id would be corrupted. Hence we should discard such packet and 
         * continue trying to get the next packet*/
    }
    while(ret == AV_FAILURE);

    LOG_FN_EXIT();
    return ret;
}


int parser_ffmpeg_shutdown(struct AVFormatContext *s)
{
    int ret = AV_SUCCESS;
    format_ctx parser_ctxt = *(format_ctx *)s->priv_data;
    LOG_FN_ENTRY();
    if((ret = av_parser_shutdown(parser_ctxt)) < 0)
    {
        LOG_ERROR("av_parser_shutdown(%d) failed", ret);
    }
    else
    {
        *(int *)s->priv_data = 0;
    }

    LOG_FN_EXIT();
    return map_av_error_code(ret);
}

int parser_ffmpeg_seek(struct AVFormatContext *s, int stream_index, int64_t timestamp, int flags)
{
    int ret = AV_SUCCESS; 
    format_ctx parser_ctxt = *(format_ctx *)s->priv_data;
    long long time_in_msec = (long long)timestamp ;
    LOG_FN_ENTRY();

    if(s->streams == NULL)
    {
        LOG_ERROR("s->streams is NULL");
        LOG_FN_EXIT();
        return AVERROR(EINVAL);
    }

    if(timestamp < 0)
    {
        LOG_ERROR("trying to seek to a negative value");
        LOG_FN_EXIT();
        return AVERROR(EINVAL);
    }

    time_in_msec = (long long )((double)((timestamp * 1000.0) * s->streams[stream_index]->time_base.num) / s->streams[stream_index]->time_base.den);
    if((ret = av_parser_seek(parser_ctxt, time_in_msec, flags)) != 0)
    {
        LOG_ERROR("av_parser_seek(%lli) failed", time_in_msec);
    }
    LOG_FN_EXIT();
    return map_av_error_code(ret);
}

int parser_ffmpeg_probe_mp4(AVProbeData *pd)
{
    char *ptr = NULL;
    int retval = 0;

    LOG_FN_ENTRY();

    LOG_INFO("filename = %s\n", pd->filename);

	av_parser_framework_init();
    ptr = av_parser_probe((char *)pd->buf, pd->buf_size);
    if(ptr)
    {
        if(strcmp(ptr, "mp4") == 0)
    {
        retval = AVPROBE_SCORE_MAX;
    }
    }
    LOG_FN_EXIT();
    return retval;
}
int parser_ffmpeg_probe_asf(AVProbeData *pd)
{
    char *ptr = NULL;
    int retval = 0;

    LOG_FN_ENTRY();
    LOG_INFO("filename = %s\n", pd->filename);

	av_parser_framework_init();
    ptr = av_parser_probe((char *)pd->buf, pd->buf_size);
    if(ptr)
    {
        if(strcmp(ptr, "asf") == 0)
    {
        retval = AVPROBE_SCORE_MAX;
    }
    }
    LOG_FN_EXIT();
    return retval;
}

int parser_ffmpeg_probe_mkv(AVProbeData *pd)
{
    char *ptr = NULL;
    int retval = 0;

    LOG_FN_ENTRY();
    LOG_INFO("filename = %s\n", pd->filename);

	av_parser_framework_init();
    ptr = av_parser_probe((char *)pd->buf, pd->buf_size);
    if(ptr)
    {
        if(strcmp(ptr, "mkv") == 0)
    {
        retval = AVPROBE_SCORE_MAX;
    }
    }
    LOG_FN_EXIT();
    return retval;
}
/*lint +e818*/
/*lint +e923*/
AVInputFormat nds_mp4_demuxer =
{
    .name = "mp4",
    .long_name = "mp4 format",
    .flags = 0,
    .extensions = NULL,
    .codec_tag = NULL,
    .priv_class = NULL,
    .next = NULL,
    .raw_codec_id = 0,
    .priv_data_size = sizeof(int),
    .read_probe = parser_ffmpeg_probe_mp4,
    .read_header = parser_ffmpeg_read_header,
    .read_packet = parser_ffmpeg_read_packet,
    .read_close = parser_ffmpeg_shutdown,
    .read_seek = parser_ffmpeg_seek,
    .read_timestamp = NULL,
    .read_play = NULL,
    .read_pause = NULL,
    .read_seek2 = NULL
};
AVInputFormat nds_asf_demuxer =
{
    .name = "asf",
    .long_name = "asf format",
    .flags = 0,
    .extensions = NULL,
    .codec_tag = NULL,
    .priv_class = NULL,
    .next = NULL,
    .raw_codec_id = 0,
    .priv_data_size = sizeof(int),
    .read_probe = parser_ffmpeg_probe_asf,
    .read_header = parser_ffmpeg_read_header,
    .read_packet = parser_ffmpeg_read_packet,
    .read_close = parser_ffmpeg_shutdown,
    .read_seek = parser_ffmpeg_seek,
    .read_timestamp = NULL,
    .read_play = NULL,
    .read_pause = NULL,
    .read_seek2 = NULL
};

AVInputFormat nds_matroska_demuxer = 
{
    .name = "mkv",
    .long_name = "mkv format",
    .flags = 0,
    .extensions = NULL,
    .codec_tag = NULL,
    .priv_class = NULL,
    .next = NULL,
    .raw_codec_id = 0,
    .priv_data_size = sizeof(int),
    .read_probe = parser_ffmpeg_probe_mkv,
    .read_header = parser_ffmpeg_read_header,
    .read_packet = parser_ffmpeg_read_packet,
    .read_close = parser_ffmpeg_shutdown,
    .read_seek = parser_ffmpeg_seek,
    .read_timestamp = NULL,
    .read_play = NULL,
    .read_pause = NULL,
    .read_seek2 = NULL
};
