#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include "parser_debug.h"
#include "config.h"
#include "mem.h"
#include "libavutil/common.h"
#include "libavutil/internal.h"
#include "libavcodec/avcodec.h"
#include "libavformat/avformat.h"
#include "shim_ctxt_wrappers.h"
#include "shim_parser.h"

#define SHIM_PARSER_DUP_INPUT_BUF_SIZE (32768)

fnCreateContext     gfnCreateContext    = NULL;
fnDestroyContext    gfnDestroyContext   = NULL;
fnRead              gfnRead             = NULL; 
fnSeek              gfnSeek             = NULL;

#ifdef printf
#undef printf
#endif

#define IS_CHUNK_SIZE_PRIMITIVE(s) (s <= 8)
typedef struct parser_output_handler_s{
    int	 tr_id;
    char	*data;
    int	 size;
    long long pts;
    long long dts;
    uint32_t flags;
}parser_output_handler_t;

void* parser_malloc(size_t size);
void* parser_realloc(void *ptr, size_t size);
void parser_free(void *ptr);
int fn_dup_input(char *filename, int *ctxt_handle, int *new_user_data);
int fn_close_input(int ctxt_handle, int user_data);
long long fn_seek(int user_data, long long offset, int mode);
int fn_read(int user_data, char *buffer, int size);
long long fn_skip(int user_data, long long offset);

int parser_ffmpeg_seek(struct AVFormatContext *s, int stream_index, int64_t timestamp, int flags);
#ifdef SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS
unsigned char fn_read_byte(int user_data);
unsigned int fn_read_le16(int user_data);
unsigned int fn_read_le24(int user_data);
unsigned int fn_read_le32(int user_data);
unsigned long long  fn_read_le64(int user_data);
unsigned int fn_read_be16(int user_data);
unsigned int fn_read_be24(int user_data);
unsigned int fn_read_be32(int user_data);
unsigned long long fn_read_be64(int user_data);
#endif /* SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS */
void* parser_malloc(size_t size)
{
    return (void*)av_malloc(size);
}

void* parser_realloc(void *ptr, size_t size)
{
    return (void*)av_realloc(ptr, size);
}

void parser_free(void *ptr)
{
    if(ptr != NULL)
        av_free(ptr);
}

void shim_parser_register_context_funcs(fnCreateContext p_fnCreateContext,
        fnDestroyContext  p_fnDestroyContext,
        fnRead            p_fnRead, 
        fnSeek            p_fnSeek)
{
    /*Copy the function pointers.*/
    gfnCreateContext    = p_fnCreateContext;
    gfnDestroyContext   = p_fnDestroyContext;
    gfnRead             = p_fnRead;
    gfnSeek             = p_fnSeek;

    return;

}

/*Convert the SHIM codec ID to FFMPEG's codec ID for audio*/
static enum CodecID parser_ffmpeg_map_audio_codec_id(int p_codec_id)
{
    LOG_FN_ENTRY();
    switch(p_codec_id)
    {

        case AUDIO_CODEC_ID_PCM_S32BE:return CODEC_ID_PCM_S32BE;
        case AUDIO_CODEC_ID_PCM_S32LE:return CODEC_ID_PCM_S32LE;
        case AUDIO_CODEC_ID_PCM_S24BE:return CODEC_ID_PCM_S24BE;
        case AUDIO_CODEC_ID_PCM_S24LE:return CODEC_ID_PCM_S24LE;

        case AUDIO_CODEC_ID_TTA:
            return CODEC_ID_TTA;
        case AUDIO_CODEC_ID_AAC:
            return CODEC_ID_AAC;
        case AUDIO_CODEC_ID_MP1:
            return CODEC_ID_MP1;
        case AUDIO_CODEC_ID_MP2:
            return CODEC_ID_MP2;
        case AUDIO_CODEC_ID_AC3:
            return CODEC_ID_AC3;
        case AUDIO_CODEC_ID_EAC3:
            return CODEC_ID_EAC3;
        case AUDIO_CODEC_ID_MP3:
            return CODEC_ID_MP3;
        case AUDIO_CODEC_ID_PCM_S16LE:
            return CODEC_ID_PCM_S16LE;
        case AUDIO_CODEC_ID_PCM_S16BE:
            return CODEC_ID_PCM_S16BE;
        case AUDIO_CODEC_ID_WMA_V1:
            return CODEC_ID_WMAV1;
        case AUDIO_CODEC_ID_WMA_V2:
            return CODEC_ID_WMAV2;
        case AUDIO_CODEC_ID_WMA_PRO:
            return CODEC_ID_WMAPRO;
        case AUDIO_CODEC_ID_WMA_LOSSLESS:
            return CODEC_ID_WMALOSSLESS;
        case AUDIO_CODEC_ID_VORBIS:
            return CODEC_ID_VORBIS;
        case AUDIO_CODEC_ID_WMA2:       
            return CODEC_ID_WMAV2;
        case AUDIO_CODEC_ID_AMR_NB:
            return  CODEC_ID_AMR_NB;
        case AUDIO_CODEC_ID_COOK: 
            return CODEC_ID_COOK;
        case AUDIO_CODEC_ID_FLAC:
            return CODEC_ID_FLAC;
        case AUDIO_CODEC_ID_QDM2:
            return CODEC_ID_QDM2; 
        case AUDIO_CODEC_ID_PCM_S8:
            return CODEC_ID_PCM_S8;
        case AUDIO_CODEC_ID_ADPCM_SWF:
            return CODEC_ID_ADPCM_SWF;
        case AUDIO_CODEC_ID_SPEEX:
            return CODEC_ID_SPEEX;
        case AUDIO_CODEC_ID_NELLYMOSER:
            return CODEC_ID_NELLYMOSER;
        case AUDIO_CODEC_ID_DTS:
                                      return CODEC_ID_DTS;
        default:
            break;
    }
    
    LOG_ERROR( "parser_ffmpeg_map_audio_codec_id(%#x) failed\n", p_codec_id);
    LOG_FN_EXIT();
    return CODEC_ID_NONE;
}

static enum CodecID parser_ffmpeg_map_subtitle_codec_id(int p_codec_id)
{
    LOG_FN_ENTRY();
    switch(p_codec_id)
    {
        case SUBTITLE_CODEC_ID_SSA:
            return CODEC_ID_SSA;
        case SUBTITLE_CODEC_ID_TEXT:
            return CODEC_ID_TEXT;
        case SUBTITLE_CODEC_ID_MOV_TEXT:
            return CODEC_ID_MOV_TEXT;
        case SUBTITLE_CODEC_ID_MP4S:
            return CODEC_ID_DVD_SUBTITLE;
        case SUBTITLE_CODEC_ID_DVD_SUBTITLE: 
            return CODEC_ID_DVD_SUBTITLE;
        default:
            break;
    }
    LOG_ERROR( "\nparser_ffmpeg_map_subtitle_codec_id(%#x) failed, %#x \n", p_codec_id, SUBTITLE_CODEC_ID_MOV_TEXT);
    LOG_FN_EXIT();
    return CODEC_ID_NONE;
}
/*Convert the SHIM codec ID to FFMPEG's codec ID for video*/
static enum CodecID parser_ffmpeg_map_video_codec_id(int p_codec_id)
{
    LOG_FN_ENTRY();
    switch(p_codec_id){
        case VIDEO_CODEC_ID_MPEG1VIDEO:
            return CODEC_ID_MPEG1VIDEO;            
        case VIDEO_CODEC_ID_MPEG2VIDEO:
            return CODEC_ID_MPEG2VIDEO;
        case VIDEO_CODEC_ID_MSMPEG4_V1:
            return CODEC_ID_MSMPEG4V1;
        case VIDEO_CODEC_ID_MSMPEG4_V2:
            return CODEC_ID_MSMPEG4V2;
        case VIDEO_CODEC_ID_MSMPEG4_V3:
            return CODEC_ID_MSMPEG4V3;
        case VIDEO_CODEC_ID_H264:
        case VIDEO_CODEC_ID_AVC:
            return CODEC_ID_H264;
        case VIDEO_CODEC_ID_MPEG2:
            return CODEC_ID_MPEG2VIDEO;
        case VIDEO_CODEC_ID_MPEG2_DVR_MS:
            return CODEC_ID_MPEG2VIDEO;
        case VIDEO_CODEC_ID_THEORA:
            return CODEC_ID_THEORA;
        case VIDEO_CODEC_ID_VC1:
            return CODEC_ID_VC1;
        case VIDEO_CODEC_ID_MPG1:
            return CODEC_ID_MPEG1VIDEO;
        case VIDEO_CODEC_ID_MPG2:
            return CODEC_ID_MPEG2VIDEO;
        case VIDEO_CODEC_ID_WMV1:
            return CODEC_ID_WMV1;
        case VIDEO_CODEC_ID_WMV2:
            return CODEC_ID_WMV2;
        case VIDEO_CODEC_ID_WMV3:
            return CODEC_ID_WMV3;
        case VIDEO_CODEC_ID_MP4S:
            return CODEC_ID_MPEG4;
        case VIDEO_CODEC_ID_RV40:
            return CODEC_ID_RV40;            
        case VIDEO_CODEC_ID_RV20:
            return CODEC_ID_RV20;
        case VIDEO_CODEC_ID_MPEG4:
            return CODEC_ID_MPEG4;
        case VIDEO_CODEC_ID_DVVIDEO:
            return CODEC_ID_DVVIDEO;
        case VIDEO_CODEC_ID_FLV1:
            return CODEC_ID_FLV1;
        case VIDEO_CODEC_ID_VP6F:
            return CODEC_ID_VP6F;
        case VIDEO_CODEC_ID_VP6A:
            return CODEC_ID_VP6A;
        case VIDEO_CODEC_ID_CINEPAK:
            return CODEC_ID_CINEPAK;          
        default:
            break;
    }
    LOG_ERROR( "\nparser_ffmpeg_map_video_codec_id(%#x) failed\n", p_codec_id);

    LOG_FN_EXIT();
    return CODEC_ID_NONE;
}

/*lint -e923*/
/* lint warning number 923 "cast from int to pointer" is unavoidable in our case
 * as we convert values from our framework to ffmpeg framework. (pointer conversion
 * is unavoidable)*/
/*Copy the video data to FFMPEG's buffer*/
static int parser_ffmpeg_write_video(int user_data, int track_id, char *buf, int size, long long pts, long long dts, int flags){
    parser_output_handler_t *oh = (parser_output_handler_t *)user_data;

    if(oh){
        oh->data = buf;
        oh->size = size;
        oh->dts = dts;
        oh->pts = pts;
        oh->tr_id = track_id;
        oh->flags = flags;
    }
    return 0;
}

/*Copy the audio data to FFMPEG's buffer*/

static int parser_ffmpeg_write_audio(int user_data, int track_id, char *buf,
        int size, long long pts, long long dts, int flags){

    parser_output_handler_t *oh = (parser_output_handler_t *)user_data;

    if(oh){
        oh->data = buf;
        oh->size = size;
        oh->dts = dts;
        oh->pts = pts;
        oh->tr_id = track_id;
        oh->flags = flags;
    }
    return 0;
}
/*Copy the audio data to FFMPEG's buffer*/

static int parser_ffmpeg_write_data(int user_data, int track_id, char *buf,
        int size, long long pts, long long dts, int flags){
    parser_output_handler_t *oh = (parser_output_handler_t *)user_data;
    if(oh){
        oh->data = buf;
        oh->size = size;
        oh->dts = dts;
        oh->pts = pts;
        oh->tr_id = track_id;
        oh->flags = flags;
    }
    return 0;
}

/*FIXME: Offset is int. move it to size_t or int64*/

int fn_dup_input(char *filename, int *ctxt_handle, int *new_user_data)
{
    int rc = 0;

    LOG_FN_ENTRY();

    /*global registered function overrides any local functions.*/
    if (ctxt_handle == NULL || new_user_data == NULL)
    {
        LOG_ERROR( "Invalid input to duplicate input\n");
        LOG_FN_EXIT();
        return 1;
    }

    LOG_ERROR("opening a new context");
    /*lint -e740*/
    /* lint warning 740 "unusual pointer cast" is unavoidable our case 
     *when we convert pointer from our context to ffmpeg context*/
    if (gfnCreateContext)
    {
        rc = (*gfnCreateContext)(filename, (void *)new_user_data, (ByteIOContext  **)ctxt_handle);
        if (rc < 0)
        {
            LOG_ERROR( "Error creating a new ByteIOContext\n");
            LOG_FN_EXIT();
            return rc;
        }
    }
    else
    {
        int buf_size = SHIM_PARSER_DUP_INPUT_BUF_SIZE;
        /*Open and set buffer size to 32K*/
        rc = url_fopen(((ByteIOContext **)new_user_data), filename, URL_RDONLY);
        if (rc < 0)
        {
            LOG_ERROR( "Failed opening a new ByteIOContext\n");
            LOG_FN_EXIT();
            return rc;
        }
        *ctxt_handle = *new_user_data;

        rc = url_setbufsize((ByteIOContext  *)*new_user_data, buf_size);
        if (rc < 0)
        {
            LOG_ERROR( "Error creating a new ByteIOContext\n");
            /*lint -e534*/
            /* lint what should i do with tht return value?*/
            url_fclose((ByteIOContext  *)*new_user_data);
            /*lint +e534*/
            LOG_FN_EXIT();
            return rc;
        }
    }
    /*lint +e740*/
    LOG_INFO("new ByteIO context created");
    LOG_INFO( "Reopened a ByteIOContext = %lu \n", *new_user_data);
    LOG_FN_EXIT();
    return 0;
}


int fn_close_input(int ctxt_handle, int user_data)
{
    int rc = 0;

    LOG_FN_ENTRY();
    if (gfnDestroyContext)
    {
        rc = gfnDestroyContext((void *)user_data);
        if (rc < 0)
        {
            LOG_ERROR( "Failed opening a new ByteIOContext\n");
        }
    }
    else
    {
        /*lint -e534*/
        url_fclose((ByteIOContext  *)ctxt_handle);
        /*lint +e534*/
    }
    LOG_INFO( "Closed the existing ByteIOContext = %lu \n", ctxt_handle);
    LOG_FN_EXIT();
    return rc;
}


long long fn_seek(int user_data, long long offset, int mode)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return (long long)url_fseek(pb, (int64_t)offset, mode);
}

int fn_read(int user_data, char *buffer, int size)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_buffer(pb, (unsigned char *)buffer, size);
}

long long fn_skip(int user_data, long long offset)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return (long long)url_fseek(pb, (int64_t)offset, SEEK_CUR);
}

#ifdef SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS
unsigned char fn_read_byte(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_byte(pb);
}


unsigned int fn_read_le16(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_le16(pb);
}

unsigned int fn_read_le24(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_le24(pb);
}

unsigned int fn_read_le32(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_le32(pb);
}

unsigned long long fn_read_le64(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_le64(pb);
}

unsigned int fn_read_be16(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_be16(pb);
}

unsigned int fn_read_be24(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_be24(pb);
}

unsigned int fn_read_be32(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_be32(pb);
}

unsigned long long fn_read_be64(int user_data)
{
    ByteIOContext *pb =  (ByteIOContext   *)user_data;
    return get_be64(pb);
}
#endif /* SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS */
/*lint -e818*/
/* cannot be declared as const as the ffmpeg call this function 
 * the prototype of ffmpeg function doesn't expect const ehre*/
static int parser_ffmpeg_read_header(AVFormatContext *s, AVFormatParameters *ap){
    int retval = 0;
    int parser_ctxt = 0;
    unsigned int es_codec_id = CODEC_ID_NONE;
    struct demux_input_proto is = { 
        .user_data      =  (int)(s->pb),
        .dup_input      =  fn_dup_input,
        .close_input    =  fn_close_input,
        .seek           =  fn_seek, 
        .read           =  fn_read,
        .skip           =  fn_skip,
#ifdef SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS
        .read_byte      =  fn_read_byte,
        .read_le16      =  fn_read_le16,
        .read_le24      =  fn_read_le24,
        .read_le32      =  fn_read_le32,
        .read_le64      =  fn_read_le64,
        .read_be16      =  fn_read_be16,
        .read_be24      =  fn_read_be24,
        .read_be32      =  fn_read_be32,
        .read_be64      =  fn_read_be64
#endif /* SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS */
    };

    struct demux_output_proto os = {
        .user_data = 0,
        .write_video = parser_ffmpeg_write_video,
        .write_audio = parser_ffmpeg_write_audio,
        .write_data  = parser_ffmpeg_write_data
    };

    LOG_FN_ENTRY();
    LOG_INFO("iformat_name = %s\n", s->iformat->name);

    is.is_streamed = url_is_streamed(s->pb);
    LOG_WARN("seek supported: %s", is.is_streamed ? "NO" : "YES");
    do{
        if(shim_parser_init_ctxt(&parser_ctxt, s->filename, (char*)s->iformat->name) < 0){
            LOG_ERROR( "shim_parser_init_ctxt returned error\n");
            retval = -1;
            break;
        }
        *(int *)s->priv_data = (int)parser_ctxt;
        if(shim_parser_register_ip_proto(parser_ctxt, &is) < 0){
            LOG_ERROR( "shim_parser_register_ip_proto returned error\n");
            retval = -1;
            break;
        }
        if(shim_parser_register_op_proto(parser_ctxt, &os) < 0){
            LOG_ERROR( "shim_parser_register_op_proto returned error\n");
            retval = -1;
            break;
        }
        while(1){
            int rc = 0;
            struct parser_chunk_info ci;
            char *buf;
            char fixed_buf[8]; /*To support upto long long*/
            bool hdr_obtained = false;
            long long file_offset = url_ftell(s->pb);

            memset(&ci, 0, sizeof(struct parser_chunk_info));
            if(shim_parser_get_chunk_info(parser_ctxt, CHUNK_INFO_NEXT_CHUNK, &ci) < 0)
            {
                LOG_FN_EXIT();
                return -1;
            }
            if(false == ci.dont_read_flag)
            {
                if(file_offset != ci.chunk_offset)
                {
                    if(url_fseek(s->pb, ci.chunk_offset, SEEK_SET) != ci.chunk_offset) 
                    { 
                        LOG_ERROR("url_fseek(%lli) failed", ci.chunk_offset);
                        LOG_FN_EXIT();
                        return -EIO;
                    }
                    file_offset = ci.chunk_offset;
                }
                if(IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size)){
                    buf = fixed_buf;
                }else{
                    buf = av_malloc((unsigned int)ci.chunk_size);
                    if(NULL == buf) {
                        LOG_ERROR( "av_malloc(%lli) failed\n", ci.chunk_size);
                        retval = -ENOMEM;
                        break;
                    }
                }
                rc = get_buffer(s->pb, (unsigned char *)buf, ci.chunk_size);
                if(rc <= 0){
                    if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size)){
                        av_free(buf);
                    }
                    LOG_ERROR( "get_buffer returned error\n");
                    retval = -1;
                    break;
                }
            }
            else
            {
                buf = NULL;
            }
            rc = ci.chunk_size;
            if(shim_parser_demux(parser_ctxt, (char *)buf, rc) < 0)
            {
                if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size) && (NULL != buf))
                    av_free(buf);
                LOG_ERROR( "shim_parser_demux() failed\n");
                LOG_FN_EXIT();
                return -1;
            }
            if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size) && (NULL != buf))
                av_free(buf);
            if(!hdr_obtained){
                struct media_hdr_info_s hdr;
                int sel_audio_track = 0, sel_video_track = 0;
                AVStream *st;
                memset(&hdr, 0, sizeof(hdr));
                rc = shim_parser_get_hdr_info(parser_ctxt, &hdr_obtained, &hdr);
                if(hdr_obtained){
                    int i = 0;                    
                    LOG_INFO( "\n ----- Header obtained ----- \n");
                    LOG_INFO( "\n"
                            "Duration	   = %f (mins)\n"
                            "bitrate		= %d b/s\n"
                            "Media hdr size = %d\n"
                            "Media hdr start= %d\n"
                            "Media fourcc   = 0x%x\n"
                            "Num audio traks= %d\n"
                            "Num video traks= %d\n",
                            (double)hdr.duration/(60*1000), /*First convert it to seconds from msec and then to minutes*/
                            hdr.bit_rate,
                            hdr.media_hdr_size, hdr.media_hdr_start,
                            hdr.media_fourcc, hdr.num_audio_tracks, hdr.num_video_tracks);

                    ap->audio_codec_id = CODEC_ID_NONE;
                    ap->channels	   = 0;
                    s->duration = hdr.duration;
                    while(i < hdr.num_audio_tracks){
                        LOG_INFO( "\n--- Audio Track # %d --- \n", i);
                        LOG_INFO( "\n"
                                "Channel count  = %d\n"
                                "Track id	   = %d\n"
                                "Codec id	   = 0x%x\n"
                                "Sample size	= %d\n"
                                "Track name	 = %s\n"
                                "Sample Rate = %d\n",
                                hdr.aud_info[i].channel_count,
                                hdr.aud_info[i].track_id,
                                hdr.aud_info[i].codec_id,
                                hdr.aud_info[i].sample_size,
                                (NULL == hdr.aud_info[i].track_name) ? "NULL": hdr.aud_info[i].track_name,
                                hdr.aud_info[i].sample_rate);

                        /* we should use codec_id for conversion as the shim_parser has
                         * already converted codec_tag to codec_id in shim_asf_demux.c file */
                        es_codec_id = parser_ffmpeg_map_audio_codec_id(hdr.aud_info[i].codec_id);

                        if(es_codec_id != CODEC_ID_NONE)
                        {
	                        st = av_new_stream(s, hdr.aud_info[i].track_id);

	                        if(NULL != st)
	                        {
	                            av_set_pts_info(st, 32,1, 1000);
	                            st->codec->channels = hdr.aud_info[i].channel_count;
	                            st->codec->bit_rate = hdr.aud_info[i].bitrate;

	                            st->codec->block_align = hdr.aud_info[i].block_alignment;
	                            /* FIXME: what is frame size ? what should its value be?
	                             * Hard coded to 1 currently*/
	                            st->codec->frame_size = 1;
	                            st->codec->sample_rate = hdr.aud_info[i].sample_rate;
	                            st->codec->bits_per_coded_sample = hdr.aud_info[i].bps;
	                            st->codec->codec_tag = hdr.aud_info[i].codec_tag;
	                            /* we should use codec_id for conversion as the shim_parser has
	                             * already converted codec_tag to codec_id in shim_asf_demux.c file */
	                                st->codec->codec_id = es_codec_id;
	                            st->codec->extradata = (uint8_t *)hdr.aud_info[i].codec_data;
	                            st->codec->extradata_size = hdr.aud_info[i].codec_data_size;
	                            st->codec->codec_type = CODEC_TYPE_AUDIO;
	                            st->duration = hdr.duration ;

	                            if(strcmp(hdr.aud_info[i].lang, "und") && (strlen(hdr.aud_info[i].lang) != 0))
	                            {
	                                /*lint -e534*/
	                                /*return value is not needed here. Because if the call fails
	                                 * there is nothing we can do*/
	                                av_metadata_set2(&st->metadata, "language", hdr.aud_info[i].lang, 0);
	                                /*lint +e534*/
	                            }
	                        }
	                        else
	                        {
	                            LOG_ERROR("av_new_stream() returned NULL");
	                            if(NULL != hdr.aud_info[i].codec_data)
	                            {
	                                PARSER_FREE(hdr.aud_info[i].codec_data);
	                            }
	                        }
                        }
                        else
                        {
                            LOG_ERROR("Codec ID un-identified. Hence Skipping it");
                            if(NULL != hdr.aud_info[i].codec_data)
                            {
                                PARSER_FREE(hdr.aud_info[i].codec_data);
                            }

                        }
                        i++;
                    }
                    sel_audio_track = i - 1;
                    i = 0;
                    while(i < hdr.num_video_tracks){
                        LOG_INFO( "\n--- Video Track # %d ---\n", i);

                        LOG_INFO( "\n"
                                "Video width	= %d\n"
                                "Track id	   = %d\n"
                                "Codec id	   = 0x%x\n"
                                "Video height   = %d\n"
                                "Frame Rate	 = %f\n"
                                "Track name	 = %s\n",
                                hdr.vid_info[i].width,
                                hdr.vid_info[i].track_id,
                                hdr.vid_info[i].codec_id,
                                hdr.vid_info[i].height,
                                hdr.vid_info[i].frame_rate,
                                hdr.vid_info[i].track_name);

                        /* we should use codec_id for conversion as the shim _parser has
                         * already convertedi codec_tag to codec_id in shim_asf_demux.c file */
                        es_codec_id = parser_ffmpeg_map_video_codec_id(hdr.vid_info[i].codec_id);

                        if(es_codec_id != CODEC_ID_NONE)
                        {					

	                        st = av_new_stream(s, hdr.vid_info[i].track_id);
	                        if(NULL != st)
	                        {
	                            av_set_pts_info(st, 32,1, 1000);
	                            st->codec->codec_tag = hdr.vid_info[i].codec_tag; /*Add the codec tag from the file.*/
	                            st->codec->height = hdr.vid_info[i].height;
	                            st->codec->width  = hdr.vid_info[i].width;


	                            st->avg_frame_rate.num = (uint32_t)hdr.vid_info[i].frame_rate*1000;
	                            st->avg_frame_rate.den = 1000;

	                            /* we should use codec_id for conversion as the shim _parser has
	                             * already convertedi codec_tag to codec_id in shim_asf_demux.c file */
	                                st->codec->codec_id = es_codec_id;
	                            st->codec->extradata_size = hdr.vid_info[i].codec_data_size;
	                            st->codec->extradata = (uint8_t *)hdr.vid_info[i].codec_data;
	                            st->codec->codec_type = CODEC_TYPE_VIDEO;
	                            st->duration = hdr.duration  ;
	                            /* REVISIT: current understanding is bits_per_coded_sample
	                             * will is considered as bits/pixel in case of video*/
	                            st->codec->bits_per_coded_sample = hdr.vid_info[i].bpp;

	                            /*ffmpeg hack required for handling -> DVR-MS files*/
	                            if (hdr.vid_info[i].codec_id == VIDEO_CODEC_ID_MPEG2_DVR_MS)
	                            {
	                                st->need_parsing = AVSTREAM_PARSE_FULL;
	                            }

	                            if(strcmp(hdr.vid_info[i].lang, "und") && (strlen(hdr.vid_info[i].lang) != 0))
	                            {
	                                /*lint -e534*/
	                                /*return value is not needed here. Because if the call fails
	                                 * there is nothing we can do*/
	                                av_metadata_set2(&st->metadata, "language", hdr.vid_info[i].lang, 0);
	                                /*lint +e534*/
	                            }
	                        }
	                        else
	                        {
	                            LOG_ERROR("av_new_stream() returned NULL");
	                            if(NULL != hdr.vid_info[i].codec_data)
	                            {
	                                PARSER_FREE(hdr.vid_info[i].codec_data);
	                            }
	                        }
                        }
                        else
                        {
                            LOG_ERROR("Codec ID un-identified. Hence Skipping it");
                            if(NULL != hdr.vid_info[i].codec_data)
                            {
                                PARSER_FREE(hdr.vid_info[i].codec_data);
                            }                           
                        }					
                        i++;
                    }
                    sel_video_track = i - 1;

                    i = 0;
                    while(i < hdr.num_subtitle_tracks){

                        es_codec_id = parser_ffmpeg_map_subtitle_codec_id(hdr.sub_info[i].codec_id);
                        if(es_codec_id != CODEC_ID_NONE) 
                        {
	                        st = av_new_stream(s, hdr.sub_info[i].track_id);
	                        if(NULL != st)
	                        {                            
	                            /*Set the pts is 32 bits and time is measured in ms*/                        
	                            av_set_pts_info(st, 32,1, 1000);

	                            st->codec->codec_tag = hdr.sub_info[i].codec_tag; /*Add the codec tag from the file.*/
	                            /* we should use codec_id for conversion as the shim _parser has
	                             * already convertedi codec_tag to codec_id in shim_asf_demux.c file */
	                                st->codec->codec_id = es_codec_id;
	                            st->codec->extradata_size = hdr.sub_info[i].codec_data_size;
	                            st->codec->extradata = (uint8_t *)hdr.sub_info[i].codec_data;
	                            st->codec->codec_type = CODEC_TYPE_SUBTITLE;
	                            st->duration = hdr.duration  ;

	                            if(strcmp(hdr.sub_info[i].lang, "und") && (strlen(hdr.sub_info[i].lang) != 0))
	                            {
	                                /*lint -e534*/
	                                /*return value is not needed here. Because if the call fails
	                                 * there is nothing we can do*/
	                                av_metadata_set2(&st->metadata, "language", hdr.sub_info[i].lang, 0);
	                                /*lint +e534*/
	                            }
	                        }
	                        else
	                        {
	                            LOG_ERROR("av_new_stream() returned NULL");
	                            if(NULL != hdr.sub_info[i].codec_data)
	                            {
	                                PARSER_FREE(hdr.sub_info[i].codec_data);
	                            }
	                        }
                        }
                        else
                        {
                            LOG_ERROR("Codec ID un-identified. Hence Skipping it");
                            if(NULL != hdr.sub_info[i].codec_data)
                            {
                                PARSER_FREE(hdr.sub_info[i].codec_data);
                            }                           
                        }					
                        i++;
                    }
                    if (sel_audio_track >= 0){
                        /* we should use codec_id for conversion as the shim_parser has
                         * already converted codec_tag to codec_id in shim_asf_demux.c file */
                        ap->audio_codec_id = parser_ffmpeg_map_audio_codec_id(hdr.aud_info[sel_audio_track].codec_id);
                        ap->channels = hdr.aud_info[sel_audio_track].channel_count;
                        ap->sample_rate = hdr.aud_info[sel_audio_track].sample_rate;
                    }
                    if (sel_video_track >= 0){
                        ap->channel  = sel_video_track;
                        ap->height = hdr.vid_info[sel_video_track].height;
                        /* we should use codec_id for conversion as the shim_parser has
                         * already converted codec_tag to codec_id in shim_asf_demux.c file */
                        ap->video_codec_id = parser_ffmpeg_map_video_codec_id(hdr.vid_info[sel_video_track].codec_id);
                        ap->width = hdr.vid_info[sel_video_track].width;
                    }
                    break;
                }
            }
        }
        if(retval)break;

    }while(0);
    LOG_FN_EXIT();
    return retval;
}

static int parser_ffmpeg_read_packet(AVFormatContext *s, AVPacket *pkt){
    int parser_ctxt = *(int *)s->priv_data;
    int retval		= 0;
    parser_output_handler_t oh = {0, 0, 0, 0, 0, 0};
    struct demux_output_proto os = {
        .user_data = (int)&oh,
        .write_video = parser_ffmpeg_write_video,
        .write_audio = parser_ffmpeg_write_audio,
        .write_data  = parser_ffmpeg_write_data
    };
    
    struct demux_input_proto is = { 
        .user_data      =  (int)(s->pb),
        .dup_input      =  fn_dup_input,
        .close_input    =  fn_close_input,
        .seek           =  fn_seek, 
        .read           =  fn_read,
        .skip           =  fn_skip,
#ifdef SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS
        .read_byte      =  fn_read_byte,
        .read_le16      =  fn_read_le16,
        .read_le24      =  fn_read_le24,
        .read_le32      =  fn_read_le32,
        .read_le64      =  fn_read_le64,
        .read_be16      =  fn_read_be16,
        .read_be24      =  fn_read_be24,
        .read_be32      =  fn_read_be32,
        .read_be64      =  fn_read_be64
#endif /* SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS */
    };

    LOG_FN_ENTRY();

    if(url_feof(s->pb) != 0)
    {
        LOG_ERROR("EOF reached");
        LOG_FN_EXIT();
        return AVERROR_EOF;
    }


    do{
        char fixed_buf[8]; /*To support upto long long*/
        struct parser_chunk_info ci;
        char *buf = NULL;
        /*lint -e534*/
        /*there is no need to capture the return value here*/
        shim_parser_register_ip_proto(parser_ctxt, &is);
        shim_parser_register_op_proto(parser_ctxt, &os);
        /*lint +e534*/
        memset(&ci, 0, sizeof(struct parser_chunk_info));
        while(!oh.data){
            int rc = 0;            
            long long file_offset = url_ftell(s->pb);
            memset(&ci, 0, sizeof(struct parser_chunk_info));
            rc = shim_parser_get_chunk_info(parser_ctxt, CHUNK_INFO_NEXT_CHUNK, &ci);
            if( rc < 0)
            {
                if (rc == AVERROR_EOF)
                {
                    LOG_FN_EXIT();
                    return rc;
                }
                else
            {
                LOG_FN_EXIT();
                return -1;
            }
            }

            if(ci.dont_read_flag == false)
            {
                if(file_offset != ci.chunk_offset)
                {
                    if(ci.chunk_expected_offset == ci.chunk_offset)
                    {
                        LOG_ERROR( "Expected Offset : %lli, current Offset : %lli\n", ci.chunk_expected_offset, file_offset);
                        if(shim_parser_handle_error(parser_ctxt, file_offset) < 0)
                        {
                            LOG_ERROR("shim_parser_handle_error() failed");
                            LOG_FN_EXIT();
                            return -1;
                        }
                        continue;
                    }
                    LOG_INFO( "Jump to Offset : %lli", ci.chunk_offset);
                    if(ci.chunk_offset != url_fseek(s->pb, ci.chunk_offset, SEEK_SET))
                    {
                        LOG_ERROR( "url_fseek() failed to seek to %llu\n", ci.chunk_offset);
                        retval = -1;
                        break;
                    }
                    file_offset = ci.chunk_offset;
                }

                if(IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size)){
                    buf = fixed_buf;
                }else{
                    buf = av_malloc((unsigned int)ci.chunk_size);
                    if(NULL == buf)
                    {
                        LOG_ERROR( "av_malloc(%d) failed\n", ci.chunk_size);
                        retval = -1;
                        break;
                    }
                }

                rc = get_buffer(s->pb, (unsigned char *)buf, ci.chunk_size);
                if(rc < 0){
                    if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size))
                    {
                        av_free(buf);
                        buf = NULL;
                    }
                    retval = -EIO;
                    break;
                }
            }
            else
            {
                buf = NULL;
            }

            rc = ci.chunk_size;

            if(shim_parser_demux(parser_ctxt, (char *)buf, rc) < 0){
                if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size) && (NULL != buf))
                {
                    av_free(buf);
                    buf = NULL;
                }
                if(url_feof(s->pb) != 0)
                {
                    LOG_ERROR("EOF reached");
                    retval =AVERROR_EOF;
                }
                else
                {
                LOG_ERROR( "shim_parser_dmx returned error\n");
                retval = -EIO;
                }
                break;
            }

            if(oh.data){
                int loop = 0;
                while(loop < s->nb_streams){
                    if(s->streams[loop]->id == oh.tr_id){
                        if(s->streams[loop]->discard == AVDISCARD_ALL){
                            av_free(oh.data);
                            oh.data = NULL;
                        }else{
                            pkt->stream_index = loop;
                        }
                        break;
                    }
                    loop++;
                }
                if(loop >= s->nb_streams)
                {
                    LOG_ERROR("track_id %u doesnt belong to any stream idx",oh.tr_id);
                    if(oh.data)
                    {    
                        av_free(oh.data);
                        oh.data = NULL;
                    }
                }
            }
            if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size) && (NULL != buf))
            {
                av_free(buf);
                buf = NULL;
            }
        }
        if(!IS_CHUNK_SIZE_PRIMITIVE(ci.chunk_size) && (NULL != buf))
        {
            av_free(buf);
        }
        if(retval < 0){
            if(oh.data)
                av_free(oh.data);

            break;
        }

        pkt->data = (uint8_t *)oh.data;
        if(-1 != oh.dts)
            pkt->dts = (int64_t)oh.dts;
        if(-1 != oh.pts)
            pkt->pts = (int64_t)oh.pts;
        pkt->size = oh.size;
        pkt->flags |= (oh.flags & FLAGS_KEY_FRAME) ? PKT_FLAG_KEY : 0;
        pkt->flags |= (oh.flags & FLAGS_ERROR_RECOVERED) ? 0x8000 : 0;
        pkt->destruct = av_destruct_packet;

    }while(0);

    LOG_FN_EXIT();
    return retval;
}

static int parser_ffmpeg_shutdown(AVFormatContext *s)
{
    int parser_ctxt = *(int *)s->priv_data;

    LOG_FN_ENTRY();
    shim_parser_shutdown(&parser_ctxt);
    LOG_FN_EXIT();
    return 0;
}

int parser_ffmpeg_seek(struct AVFormatContext *s, int stream_index, int64_t timestamp, int flags)
{
    int parser_ctxt = *(int *)s->priv_data;
    int returnValue = 0;
    LOG_FN_ENTRY();
    returnValue = shim_parser_seek(parser_ctxt,  (unsigned int)timestamp, stream_index);
    if(returnValue >= 0)
    {
        s->pb->eof_reached = 0;      
    }
    LOG_FN_EXIT();
    return returnValue;
}

/*FFMPEG probe function. This function call's the shim_parser probe function
 * and then return the status*/
static int parser_ffmpeg_probe_asf(AVProbeData *pd)
{
    char *ret_mime;
    int retval = 0;

    LOG_FN_ENTRY();
    LOG_INFO("filename = %s\n", pd->filename);
    shim_parser_register_mem_functions(&parser_malloc, &parser_realloc, &parser_free);

    if((ret_mime = shim_parser_probe((char *)pd->filename, (char *)pd->buf, pd->buf_size, "asf")) != 0){
        retval = AVPROBE_SCORE_MAX;
    }

    LOG_FN_EXIT();
    return retval;
}
static int parser_ffmpeg_probe_matroska(AVProbeData *pd)
{
    char *ret_mime;
    int retval = 0;

    LOG_FN_ENTRY();
    LOG_INFO("filename = %s\n", pd->filename);
    shim_parser_register_mem_functions(&parser_malloc, &parser_realloc, &parser_free);

    if((ret_mime = shim_parser_probe((char *)pd->filename, (char *)pd->buf, pd->buf_size, "mkv")) != 0){
        retval = AVPROBE_SCORE_MAX;
    }

    LOG_FN_EXIT();
    return retval;
}

static int parser_ffmpeg_probe_mp4(AVProbeData *pd)
{
    char *ret_mime;
    int retval = 0;

    LOG_FN_ENTRY();
    LOG_INFO("filename = %s\n", pd->filename);

    shim_parser_register_mem_functions(&parser_malloc, &parser_realloc, &parser_free);

    if((ret_mime = shim_parser_probe((char *)pd->filename, (char *)pd->buf, pd->buf_size, "mp4")) != 0){
        retval = AVPROBE_SCORE_MAX;
    }

    LOG_FN_EXIT();
    return retval;
}

static int parser_ffmpeg_probe_flv(AVProbeData *pd)
{
    char *ret_mime;
    int retval = 0;

    LOG_FN_ENTRY();
    LOG_INFO("filename = %s\n", pd->filename);

    shim_parser_register_mem_functions(&parser_malloc, &parser_realloc, &parser_free);

    if((ret_mime = shim_parser_probe((char *)pd->filename, (char *)pd->buf, pd->buf_size, "flv")) != 0){
        retval = AVPROBE_SCORE_MAX;
    }

    LOG_FN_EXIT();
    return retval;
}
/*lint +e818*/
/*lint +e923*/
AVInputFormat nds_asf_demuxer = {
    "asf",
    NULL_IF_CONFIG_SMALL("asf format"),
    sizeof(int),
    parser_ffmpeg_probe_asf,
    parser_ffmpeg_read_header,
    parser_ffmpeg_read_packet,
    parser_ffmpeg_shutdown,
    parser_ffmpeg_seek, /*seek*/
    NULL, /*read_ptr*/
};


AVInputFormat nds_matroska_demuxer = {
    "mkv",
    NULL_IF_CONFIG_SMALL("mkv format"),
    sizeof(int),
    parser_ffmpeg_probe_matroska,
    parser_ffmpeg_read_header,
    parser_ffmpeg_read_packet,
    parser_ffmpeg_shutdown,
    parser_ffmpeg_seek, /*seek*/
    NULL, /*read_ptr*/
};

AVInputFormat nds_mp4_demuxer = {
    "mp4",
    NULL_IF_CONFIG_SMALL("mp4 format"),
    sizeof(int),
    parser_ffmpeg_probe_mp4,
    parser_ffmpeg_read_header,
    parser_ffmpeg_read_packet,
    parser_ffmpeg_shutdown,
    parser_ffmpeg_seek, /*seek*/
    NULL, /*read_ptr*/
};

AVInputFormat nds_flv_demuxer = {
    "flv",
    NULL_IF_CONFIG_SMALL("flv format"),
    sizeof(int),
    parser_ffmpeg_probe_flv,
    parser_ffmpeg_read_header,
    parser_ffmpeg_read_packet,
    parser_ffmpeg_shutdown,
    parser_ffmpeg_seek, /*seek*/
    NULL, /*read_ptr*/
};
