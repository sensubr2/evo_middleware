/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  parser utils
 *  File Name           :  shim_asf_demux.c
 *  Author              :  Kiran S J
 *  Originated          :  29, Mar, 2011
 *
 *  Description         :  Matroska parser program
 *
 ******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <sys/time.h>
#include <time.h>
#include <math.h>

#include "shim_parser.h"
#include "shim_parser_priv.h"
#include "shim_matroska_demux.h"
#define PARSING_ERROR                   (-1)

#define MAX_ERR_RECOVER_COUNT           100

#define DEMUX_STATE_INITIAL             0
#define DEMUX_STATE_INSIDE_SEGMENT      0x80000000
#define DEMUX_STATE_SEGMENT_INFO_FOUND  0x80000001
#define DEMUX_STATE_TRACK_INFO_FOUND    0x80000002
#define DEMUX_STATE_HDR_OBTAINED        (DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_SEGMENT_INFO_FOUND | DEMUX_STATE_TRACK_INFO_FOUND)

#define DEMUX_STATE_INSIDE_CLUSTER_ID    0x08000000
#define DEMUX_STATE_INSIDE_CLUSTER      (DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_INSIDE_CLUSTER_ID)

#define ip_read(parser, buf, size)          (*parser->ip.read)(parser->ip.user_data, (char*)(buf), (int)(size))
#define ip_seek(parser, offset, whence)     (*parser->ip.seek)(parser->ip.user_data, (long long)(offset), whence)
#define ip_ftell(parser)                    (*parser->ip.seek)(parser->ip.user_data, (long long)0, SEEK_CUR)
#define ip_skip(parser, offset)             (*parser->ip.seek)(parser->ip.user_data, (offset), SEEK_CUR)

#define UNKNOWN_SIZE 0x7FFFFFFF

typedef struct element_s
{
    uint32_t    id;
    int64_t    size;                       /*size of this element*/
    int64_t    end_offset, start_offset;   /*offset in the file the where this element was end*/
}mElement;

typedef struct matroska_cue_information
{
    int64_t time_code;

    /* This is the idx in the cluster_positions array
     * SEEK to position specified at mSeekInfo->cluster_positions[cluster_position_idx]*/
    int64_t cluster_position;

    /* This code is commented just to reduce the size of
     * SeekEntry*/
    /* uint16_t block_number, track_id;*/
}mCue;

typedef struct matroska_seek_information
{
    uint16_t num_of_seek_heads, num_of_cue_points;
    int64_t seek_head_positions[5];
    int64_t cue_positions[5];

    /*Information from CUE Tables*/
    uint32_t num_of_cue_entry, size_of_cue;
    mCue        *cue;

    /* memory shall be allocated for 10 cluster @ a time.
     * to allocate more memory we can we use realloc()*/
    uint16_t num_of_clusters, size_of_cluster_positions;
    int64_t *cluster_positions;
}mSeekInfo;

typedef struct track_s
{

    float       frame_rate;
    uint32_t    stream_type, track_id;
    uint32_t    codec_id, codec_extra_data_size, width, height, codec_tag;
    uint32_t    bit_rate, bits_per_sample, num_channels, sample_rate;
    char        *codec_extra_data;
    char        codec_tag_str[32];
    char        trackName[32];
    char        language[4];
    /* Information about the contents encodings. The contents can be
     * compressed and/Or encrypted. */
    bool        encrypted;                         /*Set to true if encrypted*/
    int         compressSettingsSize;              /*Compression settings data len; See Spec for more details*/
    char        *compressSettings;                 /*Compression settings*/
    MatroskaTrackEncodingCompAlgo compressionAlgo; /*compession Type*/

    int64_t    defaultDuration, scale;
    struct      track_s *next;
}mTrack_t;

typedef struct matroska_packet
{
    char        *data;
    int         size;

    int64_t    pts, dts;
    bool		keyFrame;

    /*Track to which this packet belongs to. This information
     * is useful to find whether the track is encrypted/compressed.*/
    mTrack_t    *track;

    /*Next packet*/
    struct  matroska_packet *next;
}mPacket;



typedef struct matroska_parser
{
    /*Current state of the parser.*/
    uint32_t  demux_state;
    int64_t  scale, duration;

    /* The position of some important elements*/
    mElement  segment, cluster, seek_head;

    /*Some information obainted in cluster*/
    int64_t   cluster_timecode;
    int64_t   reference_block_time_code;
    int64_t  last_known_cluster_position;

    /*List of packets parsed in a block[_group]*/
    mPacket  *pkt_list;
    bool	  simple_block;
    uint32_t  block_duration;

    /*Information useful in seeking. SeekInfo contains the clusters position.
     * This information is useful in error recovery. Cue contains the PTS
     * to cluster mapping and hence used in Seeking*/
    mSeekInfo   *seekInfo;

    /*This offset is added to each cluster offset to get the
     * absolute position of cluster*/
    int64_t  segment_offset;

    /* Stream/track information */
    mTrack_t      *track;
    uint8_t       num_video_track, num_audio_tracks, num_subtitle_tracks;

    /* Header info is stored here which will be sent to ffmpeg_wrap.c*/
    struct media_hdr_info_s     *hdr_info;
    struct demux_input_proto    ip;
    struct demux_output_proto   os;

    /* error variable is set, then we are in irrrecoverable state. error_recovered
     * is set to indicate we have just now recovered from error.*/
    bool error, error_recovered;

    /*Number of times error recovered, If we have recovered more than
     * MAX_ERR_RECOVER_COUNT then we stop recovering and return
     * error to ffmpeg_wrap.c */
    uint16_t   error_count;

    /* Store the pos of the first cluster, so we can be 0th seconds
     * even if the seek table doesn't exist*/
    int64_t pos_first_cluster;
}matroska_parser_t;


/*Functions regstered with shim parser*/
static int matroska_parser_init(void **ctxt, const char *filename);
static int matroska_probe(const char *data, int len);
static int matroska_parser_shutdown(void **ctxt);
static int matroska_demux(const void *ctxt, const unsigned char *data, int data_len);
static int matroska_seek(void *ctxt, int milli_second_seek, int track_id);
static bool matroska_get_media_hdr(const void *ctxt, struct media_hdr_info_s *out_hdr);
static int matroska_register_input_proto(void *ctxt, const struct demux_input_proto *is);
static int matroska_register_output_proto(void *ctxt, const struct demux_output_proto *os);
static int matroska_get_chunk_info(int p_ctxt, enum which_chunk wc, struct parser_chunk_info *chunk_info);

/*Functions used in parsing headers*/
static uint32_t matroska_parse_header(matroska_parser_t*);
static uint32_t parse_ebml_header(const matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_parse_segment_info(matroska_parser_t*, int64_t end_offset);

/*Functions used in parsing simple block/block group*/
static uint32_t matroska_parse_block_group(matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_parse_block(matroska_parser_t*, const int64_t size, const int64_t end_offset, const bool simpleBlock);
static uint32_t matroska_continue_parsing_cluster(matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_continue_parsing_segment(matroska_parser_t*);

/*Gathering seek inforation*/
static uint32_t build_cue_table(matroska_parser_t *parser);
static uint32_t matroska_parse_seek_information(matroska_parser_t*, const int64_t end_offset);
static uint32_t recover_using_seek_table(matroska_parser_t *parser);

/*Functions used in parsing tracks*/
static mTrack_t* matroska_add_new_track(matroska_parser_t *parser, const int64_t end_offset);
static uint32_t matroska_parse_tracks(matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_parse_track_video(mTrack_t*, matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_parse_track_audio(mTrack_t*, matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_parse_track_encodings(mTrack_t*, const matroska_parser_t*, const int64_t end_offset);
static uint32_t matroska_parser_track_encoding_data(mTrack_t*, const matroska_parser_t*, const int64_t end_offset);

/*Basic utilities used in parsing*/
static uint32_t matroska_read_id(const matroska_parser_t *parser);
static int64_t convert_to_platform(char *buffer, int64_t size) ;
static mElement  matroska_read_element(const matroska_parser_t *parser);
static uint32_t matroska_read_number(const matroska_parser_t *parser, int64_t *num);
static uint32_t convert_mkv_codec_tag_to_id(const char *codec_tag);

static uint32_t build_seek_table(matroska_parser_t *parser);
static uint32_t matroska_parse_cues(matroska_parser_t *parser, const int64_t end_offset);
static uint32_t parse_cue_trackposition(const matroska_parser_t *parser, mCue *cue, const int64_t end_offset);
static uint32_t add_packet_to_pkt_list(matroska_parser_t *parser, const int size, const int64_t time_code, const  mTrack_t *track, const bool keyFrame);
static mTrack_t *find_track_by_id(const matroska_parser_t *parser, const uint32_t track_id);


const struct mkv_codec_tags_list mkv_codec_tags[]={
    {"A_AAC"            , AUDIO_CODEC_ID_AAC},
    {"A_AC3"            , AUDIO_CODEC_ID_AC3},
    {"A_EAC3"           , AUDIO_CODEC_ID_EAC3},
    {"A_TTA1"           , AUDIO_CODEC_ID_TTA},
    {"A_MPEG/L2"        , AUDIO_CODEC_ID_MP2},
    {"A_MPEG/L1"        , AUDIO_CODEC_ID_MP2},
    {"A_MPEG/L3"        , AUDIO_CODEC_ID_MP3},
    {"A_VORBIS"         , AUDIO_CODEC_ID_VORBIS},
    {"A_AAC/MPEG2/LC"   , AUDIO_CODEC_ID_AAC},
    {"A_QUICKTIME/QDM2" , AUDIO_CODEC_ID_QDM2},
    {"A_REAL/COOK"      , AUDIO_CODEC_ID_COOK},
    {"A_FLAC"           , AUDIO_CODEC_ID_FLAC},
    {"V_MPEG1"          , VIDEO_CODEC_ID_MPG1},
    {"V_MPEG2"          , VIDEO_CODEC_ID_MPEG2},
    {"V_MPEG4/ISO/ASP"  , VIDEO_CODEC_ID_MP4S},
    {"V_MPEG4/ISO/AP"   , VIDEO_CODEC_ID_MP4S},
    {"V_MPEG4/ISO/SP"   , VIDEO_CODEC_ID_MP4S},
    {"V_MPEG4/ISO/AVC"  , VIDEO_CODEC_ID_AVC},
    {"V_MPEG4/MS/V3"    , VIDEO_CODEC_ID_MSMPEG4_V3},
    {"V_REAL/RV40"      , VIDEO_CODEC_ID_RV40},
    {"V_REAL/RV20"      , VIDEO_CODEC_ID_RV20},
    {"V_THEORA"         , VIDEO_CODEC_ID_THEORA},
    {"S_TEXT/UTF8"      , SUBTITLE_CODEC_ID_TEXT},
    {"S_TEXT/ASCII"     , SUBTITLE_CODEC_ID_TEXT},
    {"S_TEXT/ASS"       , SUBTITLE_CODEC_ID_SSA},
    {"S_TEXT/SSA"       , SUBTITLE_CODEC_ID_SSA},
    {"S_ASS"            , SUBTITLE_CODEC_ID_SSA},
    {"S_SSA"            , SUBTITLE_CODEC_ID_SSA},
    {"S_VOBSUB"         , SUBTITLE_CODEC_ID_DVD_SUBTITLE},
    {"A_DTS"            , AUDIO_CODEC_ID_DTS},
#if 0
    {"A_PCM/FLOAT/IEEE" , CODEC_ID_PCM_F32LE},
    {"A_PCM/FLOAT/IEEE" , CODEC_ID_PCM_F64LE},
    {"A_PCM/INT/BIG"    , CODEC_ID_PCM_S16BE},
    {"A_PCM/INT/BIG"    , CODEC_ID_PCM_S24BE},
    {"A_PCM/INT/BIG"    , CODEC_ID_PCM_S32BE},
    {"A_PCM/INT/LIT"    , CODEC_ID_PCM_S16LE},
    {"A_PCM/INT/LIT"    , CODEC_ID_PCM_S24LE},
    {"A_PCM/INT/LIT"    , CODEC_ID_PCM_S32LE},
    {"A_PCM/INT/LIT"    , CODEC_ID_PCM_U8},
    {"A_REAL/14_4"      , CODEC_ID_RA_144},
    {"A_REAL/28_8"      , CODEC_ID_RA_288},
    {"A_REAL/ATRC"      , CODEC_ID_ATRAC3},
    {"A_WAVPACK4"       , CODEC_ID_WAVPACK},
    {"V_DIRAC"          , CODEC_ID_DIRAC},
    {"V_MJPEG"          , CODEC_ID_MJPEG},
    {"V_REAL/RV10"      , CODEC_ID_RV10},
    {"V_REAL/RV30"      , CODEC_ID_RV30},
    {"V_SNOW"           , CODEC_ID_SNOW},
    {"V_UNCOMPRESSED"   , CODEC_ID_RAWVIDEO},
#endif
    {""                 , 0} /*CODEC_ID_NONE*/
};

uint32_t convert_mkv_codec_tag_to_id(const char *codec_tag)
{
    int i;

    LOG_FN_ENTRY();
    for(i = 0; (mkv_codec_tags[i].codec_id != 0); i++)
    {
        if(strcmp(codec_tag, mkv_codec_tags[i].codec_tag) == 0)
        {
            LOG_INFO( "MAP codec Id : %s", codec_tag);
            LOG_FN_EXIT();
            return  mkv_codec_tags[i].codec_id;
        }
    }

    LOG_ERROR( "Unable to MAP codec Id : %s", codec_tag);
    LOG_FN_EXIT();
    return -1;
}

uint32_t add_packet_to_pkt_list(matroska_parser_t *parser, const int size, const int64_t time_code,
        const  mTrack_t *track, const bool keyFrame)
{
    int offset = 0;
    mPacket *pkt = NULL;

    LOG_FN_ENTRY();
    pkt = (mPacket*)PARSER_MALLOC(sizeof(mPacket));
    if(NULL == pkt)
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

    pkt->size = size;
    /*Check whether the track is compressed*/
    if(track->compressionAlgo == MATROSKA_TRACK_ENCODING_COMP_HEADERSTRIP)
    {
        pkt->size += track->compressSettingsSize;
        offset = track->compressSettingsSize;
    }

    /* REVISIT: What we get is PTS or DTS ?
     * ffmpeg set the pts value and DTS is computed for matroska
     * I am not sure about it.*/
    pkt->pts = time_code;
    pkt->dts = -1;
    pkt->track = (mTrack_t*)track;
    pkt->next = NULL;
    pkt->keyFrame = keyFrame;
    pkt->data = (char*)PARSER_MALLOC(pkt->size);
    if(NULL == pkt->data)
    {
        PARSER_FREE(pkt);
        LOG_ERROR( "PARSER_MALLOC(%d) failed", pkt->size);
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }
    pkt->next = NULL;
    LOG_INFO( "Packet Pos %llu, time_code : %lli, track_id : %d, stream_type : %d",
            ip_ftell(parser), time_code, track->track_id, track->stream_type);

    /*Add the header if the encoding is headerStrip*/
    if(track->compressionAlgo == MATROSKA_TRACK_ENCODING_COMP_HEADERSTRIP)
        memcpy(pkt->data, track->compressSettings, offset);

    if(ip_read(parser, pkt->data+offset, size) != size)
    {
        LOG_ERROR( "ip_read(%d) failed", pkt->size);
        PARSER_FREE(pkt->data);
        PARSER_FREE(pkt);
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

    /*Add the packet to the packet list*/
    if(parser->pkt_list == NULL)
    {
        /*This is the first packet in the packet list*/
        parser->pkt_list = pkt;
    }
    else
    {
        /*Add the packet to the packet list*/
        mPacket *pkt_list = parser->pkt_list;
        while(pkt_list->next != NULL)
            pkt_list = pkt_list->next;
        pkt_list->next = pkt;
    }
    LOG_FN_EXIT();
    return 0;
}

static mTrack_t *find_track_by_id(const matroska_parser_t *parser, const uint32_t track_id)
{
    mTrack_t *track = parser->track;
    LOG_FN_ENTRY();
    while(track != NULL)
    {
        if(track->track_id == track_id)
        {
            LOG_FN_EXIT();
            return track;
        }
        track = track->next;
    }
    LOG_FN_EXIT();
    return NULL;
}

uint32_t matroska_parse_block(matroska_parser_t *parser, const int64_t size, const int64_t end_offset, const bool simpleBlock)
{
    mTrack_t    *track;
    char        buffer[12];
    bool        keyFrame = false;
    short int   time_code;
    uint8_t     flag = 0, num_of_laces = 0;
    uint32_t    track_id = 0, totalSize = 0;
    int64_t    current_offset = ip_ftell(parser), temp, duration = 0;
    int64_t     abs_time; /*absolute time*/

    uint32_t   *size_of_each_lace = NULL, i;

    LOG_FN_ENTRY();

    /*assign it to i so avoid misra warning :(*/
    i = matroska_read_number(parser, &temp);
    i = 0;

    track_id = (uint32_t)temp;

    track = find_track_by_id(parser, track_id);

    if(NULL == track)
    {
        /*Skip this block, as the track_id is not found*/
        LOG_ERROR( "Unknown TrackId : %d", track_id);
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }

        /* LOG_FN_EXIT();
           return success as this is not a failure.
         * The track might be encrypted or compressed using a different algorithm
         * which is not implemented in the current version hence might not be
         * added to this track list*/
        LOG_FN_EXIT();
        return 0;
    }

    if(track->defaultDuration != 0)
        duration = (track->defaultDuration/track->scale);

    /*Read the time code which is relative to cluster time_code*/
    if(ip_read(parser, buffer, 2) != 2)
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }
    time_code = (short int)shim_get_be16((unsigned char*)buffer);
    LOG_INFO( "block_time_code %d, Cluster_Time Code : %lli, duration :%lli, stream_type : %#x (1:V 2:A)", time_code, parser->cluster_timecode,duration, track->stream_type);

    /*Read the flag, which conatins the lacing information and
     * KeyFrame info if it is simple block*/
    if(ip_read(parser, &flag, 1) != 1)
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

    /* Check for keyFrame. If its a simple Block then check in flags, if not
     * check for reference frame, if there is no reference frame then its a keyFrame*/
    if(true == simpleBlock)
        keyFrame = ((flag & 0x80) == 0x80) ? true : false;

    switch(((flag & 0x07) >> 1))
    {
        case LACING_NO:
            {
                num_of_laces = 1;
                size_of_each_lace = (uint32_t*)PARSER_MALLOC(num_of_laces * sizeof(uint32_t));
                totalSize = size_of_each_lace[0]  = (int)(size - (ip_ftell(parser) - current_offset));
            }
            break;
        case LACING_FIXED_SIZE:
            {
                uint32_t s;
                if(ip_read(parser, &num_of_laces, 1) != 1)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                num_of_laces++;
                size_of_each_lace = (uint32_t*)PARSER_MALLOC(num_of_laces * sizeof(uint32_t));
                s = ((int)(size - (ip_ftell(parser) - current_offset)))/num_of_laces;
                for(i = 0; i < num_of_laces; i++)
                {
                    size_of_each_lace[i] = s;
                    totalSize += s;
                }
            }
            break;
        case LACING_XIPH:
            {
                uint32_t laceSize, total_size = 0;
                if(ip_read(parser, &num_of_laces, 1) != 1)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                num_of_laces++;
                size_of_each_lace = (uint32_t*)PARSER_MALLOC(num_of_laces * sizeof(uint32_t));
                for(i = 0; i < (num_of_laces-1); i++)
                {
                    uint8_t tmp = 0;
                    laceSize = 0;
                    do
                    {
                        if(ip_read(parser, &tmp, 1) != 1)
                        {
                            LOG_FN_EXIT();
                            return PARSING_ERROR;
                        }
                        laceSize += tmp;
                    }
                    while(tmp == 0xff);
                    total_size += laceSize;
                    size_of_each_lace[i] = laceSize;
                }
                /*Compute the size of the last lace*/
                size_of_each_lace[i] = (size - (ip_ftell(parser) - current_offset)) - total_size;
                total_size = size_of_each_lace[i];
            }
            break;
        case LACING_EBML:
            {
                int64_t tmp;
                int laceSize, total_size = 0, num;

                if(ip_read(parser, &num_of_laces, 1) != 1)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                num_of_laces++;
                size_of_each_lace = (uint32_t*)PARSER_MALLOC(num_of_laces * sizeof(uint32_t));
                num = matroska_read_number(parser, &tmp);
                total_size = size_of_each_lace[0] = (uint32_t)tmp;;
                for(i = 1; i < (num_of_laces-1); i++)
                {
                    num = matroska_read_number(parser, &tmp);
                    /*Convert unsigned to signed*/
                    tmp = tmp - ((1LL << (7*num - 1)) - 1);
                    laceSize = (int)tmp;
                    size_of_each_lace[i] = size_of_each_lace[i-1] + laceSize;

                    total_size += size_of_each_lace[i];
                }
                /*Compute the size of the last lace*/
                size_of_each_lace[i] = (size - (ip_ftell(parser) - current_offset)) - total_size;
                total_size = size_of_each_lace[i];
            }
            break;
        default:
            break;
    }

    /* Sanity Check, check if all the size of all the laces
     * will reach beyond the block's end_offset */

    if((totalSize + ip_ftell(parser)) > end_offset)
    {
        PARSER_FREE(size_of_each_lace);
        LOG_ERROR( "Might be a corrupted block, skipping this block");
        parser->error_recovered = true;
        /*Seek to a safe position if possible*/
        LOG_FN_EXIT();
        return (ip_seek(parser, end_offset, SEEK_SET) != end_offset) ? PARSING_ERROR : 0;
    }

    /*Compute the absolute time_code of the first lace*/
    abs_time = (long long)((long long)time_code + (long long)parser->cluster_timecode)/track->scale;
    for(i = 0; i < num_of_laces; i++)
    {
        if(PARSING_ERROR == add_packet_to_pkt_list(parser, size_of_each_lace[i], abs_time, track, keyFrame))
        {
            LOG_ERROR("add_packet_to_pkt_list() failed\n");
            PARSER_FREE(size_of_each_lace);
            LOG_FN_EXIT();
            return (ip_seek(parser, end_offset, SEEK_SET) != end_offset) ? PARSING_ERROR : 0;
        }

        /*Compute the absolute time code of the next lace*/
        abs_time = (duration != 0) ? abs_time + duration : -1;
    }

    /*Just for sanity check*/
    if(ip_ftell(parser) != end_offset)
    {
        LOG_FN_EXIT();
        return (ip_seek(parser, end_offset, SEEK_SET) != end_offset) ? PARSING_ERROR : 0;
    }
    PARSER_FREE(size_of_each_lace);
    LOG_FN_EXIT();
    return 0;
}

uint32_t matroska_parse_block_group(matroska_parser_t *parser, const int64_t end_offset)
{
    char     buffer[12];
    mElement element;

    LOG_FN_ENTRY();
    /*Reset block specific values*/
    parser->block_duration = 0;
    parser->reference_block_time_code = 0;

    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if(element.end_offset > end_offset)
        {
            LOG_ERROR( "Might be a corrupted block, skipping this block_group %lli, %lli", end_offset, ip_ftell(parser));
            break;
        }
        switch(element.id)
        {


            case MATROSKA_ID_BLOCK:
                if(PARSING_ERROR == matroska_parse_block(parser, element.size, element.end_offset, false))
                    GOTO END;
                break;

                /*The duration of this block.*/
            case MATROSKA_ID_BLOCKDURATION:
                if(element.size > 8) GOTO END;
                if(ip_read(parser, buffer, element.size) != element.size)
                {
                    GOTO END;
                }
                parser->block_duration = (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO( "Block Duration : %lli",  convert_to_platform(buffer, element.size));
                break;

                /*Reference block is the timecode of the KeyFrame. If this block doesn't exist
                 * then all the frames in this block is are KeyFrames*/
            case MATROSKA_ID_BLOCKREFERENCE:
                if(element.size > 8) GOTO END;
                if(ip_read(parser, buffer, element.size) != element.size)   
                {
                    GOTO END;
                }
                parser->reference_block_time_code = convert_to_platform(buffer, element.size);
                LOG_INFO( "TimeCode of reference block : %lli", parser->reference_block_time_code);
                break;

            case PARSING_ERROR:
                GOTO END;

            default:
                LOG_INFO( "Unknown Id(in block_group) : %#x, size = %lli", element.id, element.size);
                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                    GOTO END;                
				break;
        }
    }
END:
    if(end_offset != ip_ftell(parser))
    {
        parser->error_recovered = true;
        LOG_ERROR( "skipping to %lli, %lli, due to an error", end_offset, ip_ftell(parser));
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }

    LOG_FN_EXIT();
    return 0;

}

uint32_t matroska_continue_parsing_cluster(matroska_parser_t *parser, const int64_t end_offset)
{
    char     buffer[12];
    uint32_t retVal = PARSING_ERROR;
    mElement element;

    LOG_FN_ENTRY();
    LOG_INFO( "Cluster End_offset : %lli, real : %lli", parser->cluster.end_offset, end_offset);
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if((element.size != UNKNOWN_SIZE) && (element.end_offset > end_offset))
        {
            LOG_ERROR( "Error : Element end off:%lli, current off:%lli, start = %lli, id = %#x", element.end_offset, end_offset, element.start_offset, element.id);
            GOTO END;
        }
        switch(element.id)
        {
            case MATROSKA_ID_CLUSTERTIMECODE:
                if(element.size > 8)
                {
                    LOG_ERROR( "TimeCode size is '%lli', might be Corruption in cluster, Skip this cluster", element.size);
                    GOTO END;
                }
                if(ip_read(parser, buffer, element.size) != element.size)
                    GOTO END;
                parser->cluster_timecode = (int64_t)convert_to_platform(buffer, element.size);
                if(parser->cluster_timecode == PARSING_ERROR) GOTO END;
                LOG_INFO( "Cluster TimeCode : %lli", parser->cluster_timecode);
                break;

            case MATROSKA_ID_BLOCKGROUP:
                parser->simple_block = false;
                LOG_INFO( "\n\nStart of a block_group size : %lli", element.size);
                retVal = matroska_parse_block_group(parser, element.end_offset);
                GOTO END;

            case MATROSKA_ID_SIMPLEBLOCK:
                LOG_INFO( "\n\nStart of a simple block %lli", element.size);
                parser->simple_block = true;
                retVal = matroska_parse_block(parser, element.size, element.end_offset, true);
                GOTO END;

            case PARSING_ERROR:
                GOTO END;

            default:
                LOG_INFO( "Unknown Id (in cluster) : %#x, size = %lli", element.id, element.size);
				if(element.size != UNKNOWN_SIZE)
				{
                if(ip_seek(parser, element.end_offset, SEEK_SET) != element.end_offset)
                    GOTO END;
				}
                break;
        }
    }
END:
    if((retVal != 0) || (end_offset <= ip_ftell(parser)))
    {
        /*change the state as we out of a Cluster*/
        parser->demux_state &= ~DEMUX_STATE_INSIDE_CLUSTER_ID;

        if(end_offset != ip_ftell(parser))
            parser->error_recovered = true;
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        LOG_INFO( "End of a cluster");
        retVal = 0;
    }
    LOG_FN_EXIT();
    return retVal;

}

uint32_t parse_cue_trackposition(const matroska_parser_t *parser, mCue *cue, const int64_t end_offset)
{
    char buffer[12];
    mElement element;

    LOG_FN_ENTRY();
    /*Default value for the block Number*/
    /*cue->block_number = 1;*/
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_CUETRACK:
            case MATROSKA_ID_CUECLUSTERPOSITION:
            case MATROSKA_ID_CUEBLOCKNUMBER:
                if(element.size <= 8)
                {
                    int64_t num;
                    if(ip_read(parser, buffer, element.size) != element.size)
                    {
                        LOG_FN_EXIT();
                        return PARSING_ERROR;
                    }
                    num = convert_to_platform(buffer, element.size);
                    switch(element.id)
                    {
                        case MATROSKA_ID_CUETRACK:
                            /*cue->track_id = (uint16_t)num;*/
                            break;
                        case MATROSKA_ID_CUECLUSTERPOSITION:
                            /* Add the segment offset so as the offset are relative
                             * to segment*/
                            cue->cluster_position = num + parser->segment_offset;
                            break;
                        case MATROSKA_ID_CUEBLOCKNUMBER:
                            /*cue->block_number = (uint16_t)num;*/
                            break;
                        default:
                            break;
                    }
                }
                else
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                break;
            default:
                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
        }
    }
    LOG_INFO("\tPosition : %lli",cue->cluster_position);
    LOG_FN_EXIT();
    return 0;
}
uint32_t matroska_parse_cues(matroska_parser_t *parser, const int64_t end_offset)
{
    mElement    element;
    uint32_t    numCue, sizeOfCue;
    uint32_t    retVal = PARSING_ERROR;
    mCue        *cue;

    LOG_FN_ENTRY();
    if(parser->seekInfo == NULL)
    {
        parser->seekInfo = (mSeekInfo*)PARSER_MALLOC(sizeof(mSeekInfo));
        if(NULL == parser->seekInfo)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        memset(parser->seekInfo, 0, sizeof(mSeekInfo));
    }

    if(parser->seekInfo->cue == NULL)
    {
        parser->seekInfo->num_of_cue_entry = 0;
        parser->seekInfo->size_of_cue = 10;
        parser->seekInfo->cue = (mCue*)PARSER_MALLOC(sizeof(mCue)*parser->seekInfo->size_of_cue);
        if(NULL == parser->seekInfo->cue)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        memset(parser->seekInfo->cue, 0, sizeof(mCue) * parser->seekInfo->size_of_cue);
    }
    numCue = parser->seekInfo->num_of_cue_entry;
    sizeOfCue = parser->seekInfo->size_of_cue;
    cue = parser->seekInfo->cue;

    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if(MATROSKA_ID_CUE_POINT ==  element.id)
        {
            int idx = 0;
            char buffer[8];
            mElement e;
            idx = numCue++;

            LOG_INFO( "Cue Point %d", numCue);
            if(numCue == sizeOfCue)
            {
                sizeOfCue += 10;
                cue = (mCue*)PARSER_REALLOC(cue, sizeof(mCue) * sizeOfCue);
                if(NULL == cue)
                {
                    parser->seekInfo->num_of_cue_entry = 0;
                    parser->seekInfo->size_of_cue = 0;
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
            }
            while(element.end_offset > ip_ftell(parser))
            {
                e = matroska_read_element(parser);
                if(MATROSKA_ID_CUETIME == e.id)
                {
                    if(ip_read(parser, buffer, e.size) != e.size) GOTO EXIT;
                    cue[idx].time_code = convert_to_platform(buffer, e.size);
                    LOG_INFO( "\ttimeCode : %lli", cue[idx].time_code);
                }
                else if(MATROSKA_ID_CUETRACKPOSITION == e.id)
                {
                   if(parse_cue_trackposition(parser, &(cue[idx]), e.end_offset) == PARSING_ERROR)
                   {
                       GOTO EXIT;
                   }
                }
                else
                {
                    LOG_ERROR( "\tId : %#x\n", e.id);
                    if(ip_seek(parser, e.size, SEEK_CUR) != e.end_offset)
                        GOTO EXIT;
                }
            }
        }
        else if(PARSING_ERROR == element.id)
        {
            GOTO EXIT;
        }
        else
        {
            if(ip_seek(parser, element.end_offset, SEEK_SET) != element.end_offset)
                GOTO EXIT;
        }
    }
    parser->seekInfo->num_of_cue_entry = numCue;
    parser->seekInfo->size_of_cue = sizeOfCue;
    parser->seekInfo->cue = cue;
    retVal = 0;
EXIT:
    if(end_offset != ip_ftell(parser))
    {
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
            retVal = PARSING_ERROR;
    }
    LOG_FN_EXIT();
    return retVal;
}

uint32_t matroska_continue_parsing_segment(matroska_parser_t *parser)
{
    mElement element;

    LOG_FN_ENTRY();
    /*Loop until we have a cluster*/
    while(1)
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_SEGMENT:
                parser->demux_state |= DEMUX_STATE_INSIDE_SEGMENT;
                memcpy(&parser->segment, &element, sizeof(element));
                break;

            case MATROSKA_ID_CLUSTER:
                parser->cluster.start_offset = element.start_offset;
                parser->cluster.end_offset = element.end_offset;
                parser->cluster.id = element.id;
                parser->cluster.size = element.size;

                LOG_INFO( "Cluster Start Offset : %lli, end_offset : %lli", element.start_offset, element.end_offset);
                LOG_INFO( "Cluster Start Offset : %lli, end_offset : %lli", parser->cluster.start_offset, parser->cluster.end_offset);
                /* Store the pos of the firzt cluster, so when seek to PTS 0
                 * we can seek without the help of seek tables*/
                if(0 == parser->pos_first_cluster)
                    parser->pos_first_cluster = element.start_offset;
                /* save the position where this cluster is found. This information will
                 * be useful in error recovery*/
                parser->last_known_cluster_position = element.start_offset;
                parser->demux_state |= DEMUX_STATE_INSIDE_CLUSTER;
                if(PARSING_ERROR == matroska_continue_parsing_cluster(parser, parser->cluster.end_offset))
                {
                    LOG_ERROR( "matroska_continue_parsing_cluster() failed");
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                GOTO EXIT;

            case MATROSKA_ID_SEEKHEAD:
                /* We should have a pointer to this seek head in seekHead element which is parsed
                 * as a part of header. If there are no seek heads added and add this one into the list*/
                if(0 == parser->seekInfo->num_of_seek_heads)
                {
                    int temp = parser->seekInfo->num_of_seek_heads++;
                    parser->seekInfo->seek_head_positions[temp] = element.start_offset;
                }
                break;

            case MATROSKA_ID_CUES:
                /* We should have a pointer to this CUE in seekHead element which is parsed
                 * as a part of header. If there are no CUE added due to any reason then add this
                 * one into the list*/
                if(parser->seekInfo->num_of_cue_points == 0)
                {
                    int temp = parser->seekInfo->num_of_cue_points++;
                    parser->seekInfo->cue_positions[temp] = element.start_offset;
                }
                break;

            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "unknown ID : %#X, size = %lli, %lli", element.id, element.size, element.start_offset);
                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                break;
        }
    }

EXIT:
    LOG_FN_EXIT();
    return 0;
}
uint32_t build_seek_table(matroska_parser_t *parser)
{
    int i;

    LOG_FN_ENTRY();
    LOG_INFO( "Number of seek heads %d\n", parser->seekInfo->num_of_seek_heads);
    /*Seek to the CUE table entries and parse the cue's*/
    for(i = 0; i < parser->seekInfo->num_of_seek_heads; i++)
    {
        mElement element;
        int64_t offset = parser->seekInfo->seek_head_positions[i];
        LOG_INFO( "SeekHead table location %lli [Given in seek Table]\n", parser->seekInfo->cue_positions[i]);
        if(ip_seek(parser, offset, SEEK_SET) != offset)
        {
            LOG_ERROR( "ip_seek(%lli) failed, unable to build seektable", offset);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        element = matroska_read_element(parser);
        if(MATROSKA_ID_SEEKHEAD  == element.id)
        {
            if(matroska_parse_seek_information(parser, element.end_offset) == PARSING_ERROR)
            {
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
        }
        else
        {
            LOG_ERROR( "SeekHead NOT found @ location %lli\n", parser->seekInfo->cue_positions[i]);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    LOG_FN_EXIT();
    return 0;
}
uint32_t recover_using_seek_table(matroska_parser_t *parser)
{
    int i;

    LOG_FN_ENTRY();
    if(NULL == parser->seekInfo)
    {
        LOG_ERROR( "No SeekTable entry to recover...");
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

    if(parser->seekInfo->num_of_clusters == 0)
    {
        if(build_seek_table(parser) == PARSING_ERROR)
        {
            LOG_ERROR( "build_seek_table() failed, might be a truncated file");
        }
    }
    /* The recovery mechanism use's the following algo.
     * 1. Save last cluster position during parsing.
     * -------- An error accurs --------------
     * 2. load the seek table (if not loaded previously)
     * 3. Check for cluster position beyond the last known cluster position.
     * 4. if found jump to that position and and reset the state.
     * 5. if not found we might be in the last cluster.
     * */
    LOG_ERROR( "Trying to recover from an error... %lli", parser->last_known_cluster_position);
    LOG_INFO( "Last known cluster position: %lli", parser->last_known_cluster_position);
    LOG_INFO( "Number of cluster positions : %lli (in seek table)", parser->seekInfo->num_of_clusters);
    if(MAX_ERR_RECOVER_COUNT <= parser->error_count++)
    {
        LOG_ERROR( "Error Recover Limit reached.");
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }
    for(i = 0; i < parser->seekInfo->num_of_clusters; i++)
    {
        if(parser->seekInfo->cluster_positions[i] > parser->last_known_cluster_position)
        {
            LOG_ERROR( "Cluster after the last known cluster is : %lli", parser->seekInfo->cluster_positions[i]);
            /*Try to jump to that cluster. If the seek fails means we have truncated file.*/
            if(ip_seek(parser, parser->seekInfo->cluster_positions[i], SEEK_SET) != parser->seekInfo->cluster_positions[i])
            {
                LOG_ERROR( "Unable to seek to next cluster @ %lli, (might be truncated file), end of parsing :(", parser->seekInfo->cluster_positions[i]);
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
            parser->demux_state = DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_HDR_OBTAINED;
            parser->last_known_cluster_position = parser->seekInfo->cluster_positions[i];
            LOG_FN_EXIT();
            return 0;
        }
    }

    /* If we are here means we have parsed are the clusters and this should
     * and EOF, hence return a PARSING_ERROR so that parsing stops.*/

    LOG_INFO( "No Cluster found after the last found cluster @ %lli (might be EOF)", parser->seekInfo->cluster_positions[i]);
    LOG_FN_EXIT();
    return PARSING_ERROR;
}

uint32_t build_cue_table(matroska_parser_t *parser)
{
    int i;

    LOG_FN_ENTRY();
    /*Seek to the CUE table entries and parse the cue's*/
    for(i = 0; i < parser->seekInfo->num_of_cue_points; i++)
    {
        mElement element;
        int64_t offset = parser->seekInfo->cue_positions[i];
        LOG_INFO( "Cue table location %lli [Given in seek Table]\n", parser->seekInfo->cue_positions[i]);
        if(ip_seek(parser, offset, SEEK_SET) != offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        element = matroska_read_element(parser);
        if(MATROSKA_ID_CUES == element.id)
        {
            if(matroska_parse_cues(parser, element.end_offset) == PARSING_ERROR)
            {
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
        }
        else
        {
            LOG_ERROR( "Cue NOT found @ location %lli\n", parser->seekInfo->cue_positions[i]);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    LOG_FN_EXIT();
    return 0;
}
int matroska_seek(void *ctxt, int milli_second_seek, int track_id)
{
	long long time_code_seek;
    uint32_t retVal = PARSING_ERROR, i;
    matroska_parser_t *parser = (matroska_parser_t *)ctxt;

    LOG_FN_ENTRY();


    if((0 == milli_second_seek) && (parser->pos_first_cluster != 0))
    {
        if(ip_seek(parser, parser->pos_first_cluster, SEEK_SET) != parser->pos_first_cluster)
        {
            LOG_ERROR( "<SEEK>Jump to Cluster failed %lli", parser->pos_first_cluster);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        parser->demux_state = DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_HDR_OBTAINED;
        parser->last_known_cluster_position = parser->pos_first_cluster;
        retVal = 0;

        while(parser->pkt_list != NULL)
        {            
            mPacket *pkt = parser->pkt_list;
            PARSER_FREE(pkt->data);
            parser->pkt_list = pkt->next;
            PARSER_FREE(pkt);
        }
        parser->error = false;
        LOG_FN_EXIT();
        return 0;
    }

    /*i Check if we have any seek information. If there is no seek
     * information then we quit.*/
    if((NULL == parser->seekInfo) || (0 == parser->seekInfo->num_of_cue_points))
    {
        LOG_ERROR( "(SeekInfo is NULL) || (No Cue Info), available, means we have no way to seek");
        GOTO END;
    }

    /*Check if the CUE table is already built, if not build it now*/
    if(NULL == parser->seekInfo->cue)
    {        
        /*lint -e534*/
        /*Return value need not be checked, if the function fails
         * parser->seekInfo->cue will be set to NULL*/
        build_cue_table(parser);
        /*lint +e534*/
    }

    /*if Cue Information is not available then we can't seek.*/
    if(NULL == parser->seekInfo->cue)
    {
        LOG_ERROR( "Cue table not build %d", parser->seekInfo->num_of_cue_points);
        GOTO END;
    }

	time_code_seek = ((long long)milli_second_seek * (long long)1000000) / parser->scale;
    /*Search in the CUE entry for the requested PTS.*/
    for(i = 0; i < parser->seekInfo->num_of_cue_entry; i++)
    {
        if(time_code_seek <= parser->seekInfo->cue[i].time_code)
        {
            mPacket *pkt;
            mCue *cue = &(parser->seekInfo->cue[i]);
            LOG_INFO( "Seeking to cluster @ %lli with time_code %lli\n", cue->cluster_position, cue->time_code);
            if(ip_seek(parser, cue->cluster_position, SEEK_SET) != cue->cluster_position)
            {
                LOG_ERROR( "<SEEK>Jump to Cluster failed %lli", cue->cluster_position);
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
            parser->demux_state = DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_HDR_OBTAINED;
            parser->last_known_cluster_position = cue->cluster_position;
            parser->error = false;
            retVal = 0;

            while(parser->pkt_list != NULL)
            {
                pkt = parser->pkt_list;
                PARSER_FREE(pkt->data);
                parser->pkt_list = pkt->next;
                PARSER_FREE(pkt);
            }
            break;
        }
    }

END:
    LOG_FN_EXIT();
    return retVal;
}
int matroska_demux(const void *ctxt, const unsigned char *data, int data_len)
{
    uint32_t retVal = PARSING_ERROR, prev_demux_state;
    matroska_parser_t *parser = (matroska_parser_t *)ctxt;

    LOG_FN_ENTRY();
    /* These two lines are added only to avoid 'unused variable'
     * warning*/
    data = NULL;
    data_len = 0;

    /*Save the current state*/
    prev_demux_state = parser->demux_state;
    do
    {
        /*Check if we have to parse the header*/
        if(DEMUX_STATE_INITIAL == parser->demux_state)
        {
            uint32_t ret = matroska_parse_header(parser);
            /* NOTE: Now that we have the headers parsed lets not
             * return now. Let continue and load atleast one packet
             * so we save the first cluster position. This will be useful
             * as MS will do seek to 0 before it reads the first packet. If the file is truncated
             * we won't be able to seek to 0 as the seek table will not be present*/
            if(PARSING_ERROR == ret)
            {
                LOG_FN_EXIT();
                return ret;
            }
        }

        /*If we have some packets in the list then proceed
         * with it. There is no need to parse until we have
         * packets!!*/
        if(parser->pkt_list != NULL)
            break;

        /* If an error has been encountered before return that..
         * the parsing stops here.*/
        if(parser->error)
            GOTO ERROR_EXIT;

        if((parser->demux_state & DEMUX_STATE_INSIDE_CLUSTER) == DEMUX_STATE_INSIDE_CLUSTER)
        {
            if(PARSING_ERROR == matroska_continue_parsing_cluster(parser, parser->cluster.end_offset))
            {
                LOG_WARN( "matroska_continue_parsing_cluster() failed");
                /* Set error to true, so that we don't this error
                 * if we have some packets. We deliver the packets
                 * we have and then report this error*/
                parser->error = true;
                if(parser->pkt_list == NULL)
                    GOTO ERROR_EXIT;
            }
            /* If we have some packets, then break
             * else contiue until we have packets*/
            if(parser->pkt_list != NULL)
                break;
        }
        else if(parser->demux_state & DEMUX_STATE_INSIDE_SEGMENT)
        {
            if(PARSING_ERROR == matroska_continue_parsing_segment(parser))
            {
                LOG_WARN("matroska_continue_parsing_segment() failed\n");
                /* Set error to true, so that we don't this error if we have some packets.
                 * We deliver the packets we have and then report this error*/
                parser->error = true;
                if(NULL == parser->pkt_list)
                    GOTO ERROR_EXIT;
            }
            /* If we have some packets, then break else contiue until we have packets*/
            if(parser->pkt_list != NULL)
                break;
        }
        else
        {
            LOG_ERROR( "unknown state %#x, this should never happen!!", parser->demux_state);
            GOTO ERROR_EXIT;
        }
    }
    /*lint -e506*/
    while(1);
    /*There is no need for a variable here to decide 
     * when the loop should stop since all the cases are
     * handled in the loop*/
    /*lint +e506*/

    if(DEMUX_STATE_INITIAL == prev_demux_state)
    {
        /* This condition is required, the only reason we proceded with parsing the
         * cluster is to get the position of the first cluster. Now that we have it
         * we can return */
        LOG_FN_EXIT();
        return 0;
    }

    if(parser->pkt_list != NULL)
    {
        int flags = 0;
        mPacket *pkt = parser->pkt_list;

        /* If it was a simple_block the keyFrame flag would have already been
         * updated by the flags field in the simple_block*/
        if(parser->simple_block == false)
            pkt->keyFrame = parser->reference_block_time_code ? false : true;

        /* Set the error recoevered bit. Bit Number 16 indicates we have recovered from an error */
        flags = (pkt->keyFrame ? FLAGS_KEY_FRAME : 0) | (parser->error_recovered ? FLAGS_ERROR_RECOVERED : 0 );
        /*Find the write function to be used.*/
        /*lint -e534*/
        /*we can ignore the return value of the write functions
         * as the return value has no effect on the logic*/
        switch(pkt->track->stream_type)
        {
            case MATROSKA_TRACK_TYPE_VIDEO:
                parser->os.write_video (parser->os.user_data, pkt->track->track_id, pkt->data, pkt->size, pkt->pts, pkt->dts, flags);
                break;

            case MATROSKA_TRACK_TYPE_AUDIO:
                parser->os.write_audio (parser->os.user_data, pkt->track->track_id, pkt->data, pkt->size, pkt->pts, pkt->dts, flags);
                break;

            case MATROSKA_TRACK_TYPE_SUBTITLE:
                parser->os.write_data (parser->os.user_data, pkt->track->track_id, pkt->data, pkt->size, pkt->pts, pkt->dts, flags);
                break;

            default:
                /* If the write function doesn't exist, then we should free the data ourself*/
                PARSER_FREE(pkt->data);
                LOG_ERROR( "Known Track type %d, Id : %d", pkt->track->stream_type, pkt->track->track_id);
                break;
        }
        /*lint +e534*/
        parser->pkt_list = pkt->next;
        PARSER_FREE(pkt);
        retVal = 0;
    }
ERROR_EXIT:
    if(0 != retVal)
    {
        /* If we reached here then all the error recovery mechanism has failed.
         * We'll try to recover using the seek tables information*/
        if(0 == (retVal = recover_using_seek_table(parser)))
            parser->error = false;

    }
    LOG_FN_EXIT();
    return retVal;
}

int matroska_parser_init(void **ctxt,const char *filename)
{
    matroska_parser_t **parser = (matroska_parser_t **)ctxt;
    *parser = (matroska_parser_t *)PARSER_MALLOC(sizeof(matroska_parser_t));
    LOG_FN_ENTRY();
    if(!*parser)
    {
        LOG_ERROR("Error allocating memory to parser");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset(*parser, 0, sizeof(matroska_parser_t));
    LOG_FN_EXIT();
    return 0;
}

int matroska_get_chunk_info(int p_ctxt, enum which_chunk wc,
        struct parser_chunk_info *chunk_info)
{
    /* We don't use chunk info to parse. Hence set
     * the necessary flag.*/
    chunk_info->dont_read_flag = true;
    chunk_info->chunk_size = 0;
    chunk_info->chunk_offset = 0;
    return 0;
}

int matroska_parser_shutdown(void **ctxt)
{
    matroska_parser_t **parser = (matroska_parser_t **)ctxt;
    mTrack_t *track = (**parser).track, *tmp;
    LOG_FN_ENTRY();

    /*Free all the unused packets*/
    while((*parser)->pkt_list != NULL)
    {
        mPacket  *pkt;
        pkt = (*parser)->pkt_list;
        PARSER_FREE(pkt->data);
        (*parser)->pkt_list = pkt->next;
        PARSER_FREE(pkt);
    }

    /*free all the tracks data*/
    while(track != NULL)
    {
        tmp = track;
        track = track->next;
        if(NULL != tmp->compressSettings)
            PARSER_FREE(tmp->compressSettings);
        PARSER_FREE(tmp);
    }
    /*free all the seek info*/
    if(NULL != (*parser)->seekInfo)
    {
        if(NULL != (*parser)->seekInfo->cluster_positions)
           PARSER_FREE((*parser)->seekInfo->cluster_positions);
        if(NULL != (*parser)->seekInfo->cue)
            PARSER_FREE((*parser)->seekInfo->cue);

        PARSER_FREE((*parser)->seekInfo);
    }

    if(NULL != (*parser)->hdr_info)
    {
        if(NULL != (*parser)->hdr_info->vid_info)
            PARSER_FREE((*parser)->hdr_info->vid_info);
        if(NULL != (*parser)->hdr_info->aud_info)
            PARSER_FREE((*parser)->hdr_info->aud_info);
        if(NULL != (*parser)->hdr_info->sub_info)
            PARSER_FREE((*parser)->hdr_info->sub_info);

        PARSER_FREE((*parser)->hdr_info);
    }
    
    PARSER_FREE(*parser);
    LOG_FN_EXIT();
    return 0;
}

bool matroska_get_media_hdr(const void *ctxt, struct media_hdr_info_s *out_hdr){
    matroska_parser_t *parser = (matroska_parser_t *)ctxt;
    bool retval = false;
    LOG_FN_ENTRY();

    if((parser->demux_state & DEMUX_STATE_HDR_OBTAINED) == DEMUX_STATE_HDR_OBTAINED){
        memcpy(out_hdr, parser->hdr_info, sizeof(struct media_hdr_info_s));
        retval = true;
    }
    LOG_FN_EXIT();
    return retval;
}

uint32_t matroska_parse_segment_info(matroska_parser_t *parser, int64_t end_offset)
{
    mElement element;

    LOG_FN_ENTRY();
    LOG_INFO( "\nParsing Segment info");
	parser->duration = 0;
    while(end_offset > ip_ftell(parser))
    {
        char *buffer = NULL;
        element = matroska_read_element(parser);

        /*Make some sanity check to confirm the file is not corrupted*/
        if((element.id != PARSING_ERROR) && (element.end_offset <= end_offset))
        {
            buffer = PARSER_MALLOC((uint32_t)(element.size+1));
            if(NULL == buffer)
            {
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
            memset(buffer, 0, (uint32_t)(element.size+1));
        }
        else
            break;
        if(ip_read(parser, buffer, element.size) != element.size)
        {
            PARSER_FREE(buffer);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        switch(element.id)
        {
            case MATROSKA_ID_TIMECODESCALE:
				{
					int64_t tmp;
					tmp = convert_to_platform(buffer,element.size);
					if(0 != parser->duration)
					{
						parser->duration = (parser->duration * tmp)/parser->scale;
					}
					parser->scale = tmp;
                LOG_INFO("TimeCodeScale : %lli", parser->scale);
				}
                break;

            case MATROSKA_ID_DURATION:
                if(element.size == 4)
                {
                    uint32_t d;
                    float f;
                    d = (uint32_t)convert_to_platform(buffer,element.size);
                    memcpy(&f, &d, (uint32_t)(element.size));

                    LOG_INFO( "dur : %f", f);
                    /* convert duration to ms from nano seconds using the time scale */
                    f = (((f * parser->scale)/1000)/1000);
                    parser->duration = (int64_t)(f);
                }
                else if(element.size == 8)
                {
                    int64_t d;
                    double f;
                    d = convert_to_platform(buffer,element.size);
                    memcpy(&f, &d, (uint32_t)element.size);
                    LOG_INFO( "dur : %f", f);
                    /* convert duration to ms from nano seconds using the time scale */
                    f = (((f * parser->scale)/1000)/1000);
                    parser->duration = (int64_t)(f);
                }
                else
                {
                    /*TODO: What should I do if I have a floating point number & its not is 4/8 bytes long*/
                    LOG_ERROR( "Spec tell Duration is float, but size '%lli' bytes, what to do?", element.size);
                    parser->duration = 0;
                }
                LOG_INFO( "Duration: %lli", parser->duration);
                break;

            case MATROSKA_ID_MUXINGAPP:
            case MATROSKA_ID_WRITINGAPP:
                LOG_INFO( "Muxing/writing APP : %s", buffer);
                break;

            case PARSING_ERROR:
                PARSER_FREE(buffer);
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "Unknown Id (segment Info): %#x, size = %lli", element.id, element.size);
                break;
        }
        PARSER_FREE(buffer);
    }

    if(end_offset != ip_ftell(parser))
    {
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    LOG_FN_EXIT();
    return 0;
}
uint32_t matroska_parse_seek_information(matroska_parser_t *parser, const int64_t end_offset)
{
    mElement element;

    LOG_FN_ENTRY();
    LOG_INFO( "\nParsing Segment info");
    if(parser->seekInfo == NULL)
    {
        parser->seekInfo = (mSeekInfo*)PARSER_MALLOC(sizeof(mSeekInfo));
        if(NULL == parser->seekInfo)
        {
            /*Skip this element, as we are unable to allocate memory*/
            LOG_FN_EXIT();
            return ip_seek(parser, end_offset, SEEK_SET) != end_offset ? PARSING_ERROR : 0;
        }
        memset(parser->seekInfo, 0,sizeof(mSeekInfo));
        parser->seekInfo->size_of_cluster_positions = 10;
        parser->seekInfo->cluster_positions = (int64_t*)PARSER_MALLOC(
                parser->seekInfo->size_of_cluster_positions * sizeof(int64_t));
        if(NULL == parser->seekInfo->cluster_positions)
        {
            PARSER_FREE(parser->seekInfo);
            parser->seekInfo = NULL;
            /*Skip this element, as we are unable to allocate memory*/
            LOG_FN_EXIT();
            return ip_seek(parser, end_offset, SEEK_SET) != end_offset ? PARSING_ERROR : 0;
        }
    }
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_SEEKENTRY:
                {
                    uint32_t id = PARSING_ERROR;
                    int64_t offset = PARSING_ERROR;

                    while(element.end_offset > ip_ftell(parser))
                    {
                        char buffer[12];
                        mElement e;
                        e = matroska_read_element(parser);
                        switch(e.id)
                        {
                            case MATROSKA_ID_SEEKID:
                                if(ip_read(parser, buffer, e.size) != e.size)
                                {
                                    LOG_FN_EXIT();
                                    return PARSING_ERROR;

                                }
                                id = (uint32_t)convert_to_platform(buffer, e.size);
                                break;
                            case MATROSKA_ID_SEEKPOSITION:
                                if(ip_read(parser, buffer, e.size) != e.size)
                                {
                                    LOG_FN_EXIT();
                                    return PARSING_ERROR;

                                }

                                /* Add the segment offset as every offset in seek table is relative to
                                 * segment start*/
                                offset = convert_to_platform(buffer, e.size)+ parser->segment_offset;
                                break;

                            case PARSING_ERROR:
                                LOG_FN_EXIT();
                                return PARSING_ERROR;

                            default:
                                LOG_INFO( "Unknown Id : %#x, size = %lli", e.id, e.size);
                                if(ip_seek(parser, e.size, SEEK_CUR) != e.end_offset)
                                {
                                    LOG_FN_EXIT();
                                    return PARSING_ERROR;
                                }
                                break;

                        }
                    }
                    switch(id)
                    {
                        case MATROSKA_ID_CLUSTER:
                            {
                                int temp = parser->seekInfo->num_of_clusters++;
                                if(temp == parser->seekInfo->size_of_cluster_positions)
                                {
                                    int t = parser->seekInfo->size_of_cluster_positions + 10;
                                    parser->seekInfo->cluster_positions = (int64_t*)PARSER_REALLOC(parser->seekInfo->cluster_positions, t * sizeof(int64_t));
                                    if(NULL == parser->seekInfo->cluster_positions)
                                    {
                                        temp--;
                                        parser->seekInfo->num_of_clusters--;
                                    }
                                    else
                                    {
                                        parser->seekInfo->size_of_cluster_positions = t;
                                    }
                                }
                                parser->seekInfo->cluster_positions[temp] = offset;
                                LOG_INFO( "cluster @ Position %lli\n", offset);
                            }
                            break;

                        case MATROSKA_ID_SEEKHEAD:
                            {
                                int temp = parser->seekInfo->num_of_seek_heads++;
                                parser->seekInfo->seek_head_positions[temp] = offset;
                                LOG_INFO( "SeekHead@ Position %lli\n", offset);
                            }
                            break;

                        case MATROSKA_ID_CUES:
                            {
                                int temp = parser->seekInfo->num_of_cue_points++;
                                parser->seekInfo->cue_positions[temp] = offset;
                                LOG_INFO( "Cue@ Position %lli\n", offset);
                            }
                            break;

                        case PARSING_ERROR:
                            LOG_FN_EXIT();
                            return PARSING_ERROR;

                        default:
                            LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                            break;
                    }
                }/*end of case MATROSKA_ID_SEEKENTRY */
                if(element.end_offset != ip_ftell(parser))
                {
                    if(ip_seek(parser, element.end_offset, SEEK_SET) != element.end_offset)
                    {
                        LOG_FN_EXIT();
                        return PARSING_ERROR;
                    }
                }
                break;

            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                /*lint -e534*/
                ip_seek(parser, element.size, SEEK_CUR);
                /*lint +e534*/
                break;
        }
    }

    LOG_INFO( "Number of Clusters   : %d\n",  parser->seekInfo->num_of_clusters);
    LOG_INFO( "Number of SeekHeads  : %d\n",  parser->seekInfo->num_of_seek_heads);
    LOG_INFO( "Number of Cue Points : %d\n",  parser->seekInfo->num_of_cue_points);
    if((end_offset != ip_ftell(parser)) && (end_offset != ip_seek(parser, end_offset, SEEK_SET)))        
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

    LOG_FN_EXIT();
    return 0;
}
uint32_t matroska_parse_header(matroska_parser_t *parser)
{
    uint32_t retVal = PARSING_ERROR;
    mElement element;

    LOG_FN_ENTRY();
    /*Default value for time scale*/
    parser->scale = 1000000;
    
    /*lint -e534 */
    /*this will always succeed*/
    ip_seek(parser, 0, SEEK_SET);
    /*lint +e534 */
    /*read the root element*/
    element = matroska_read_element(parser);
    if(parse_ebml_header(parser, element.end_offset) == PARSING_ERROR)
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

    while(parser->demux_state != DEMUX_STATE_HDR_OBTAINED)
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_SEGMENT:
                parser->demux_state |= DEMUX_STATE_INSIDE_SEGMENT;
                parser->segment = element;
                parser->segment_offset = ip_ftell(parser);
                LOG_INFO( "Segment Id : %#x, size = %lli", element.id, element.size);
                break;

            case MATROSKA_ID_SEEKHEAD:
                /*Save the information on SEEK element. We can parse it later "if necessary" !!*/
                if(matroska_parse_seek_information(parser, element.end_offset) == PARSING_ERROR)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;

                }
                break;

            case MATROSKA_ID_INFO:
                if(matroska_parse_segment_info(parser, element.end_offset) == PARSING_ERROR)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                parser->demux_state |= DEMUX_STATE_SEGMENT_INFO_FOUND;
                break;

            case MATROSKA_ID_TRACKS:
                if(matroska_parse_tracks(parser, element.end_offset) == PARSING_ERROR)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                parser->demux_state |= DEMUX_STATE_TRACK_INFO_FOUND;
                break;

            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                break;
        }
    }
    if(parser->demux_state == DEMUX_STATE_HDR_OBTAINED)
    {
        LOG_INFO( "Header is obtained");
        do
        {
            mTrack_t *track = parser->track;
            parser->hdr_info = (struct media_hdr_info_s *)PARSER_MALLOC(sizeof(struct media_hdr_info_s));
            if(NULL == parser->hdr_info)
            {
                LOG_ERROR( "Unable to allocate memeory");
                break;
            }
            memset(parser->hdr_info, 0, sizeof(struct media_hdr_info_s));

            /*Allocate memory for video track if necessary*/
            if(parser->num_video_track > 0)
            {
                parser->hdr_info->vid_info = (struct media_video_hdr_info_s *)
                    PARSER_MALLOC(parser->num_video_track * sizeof(struct media_video_hdr_info_s));
                if(NULL == parser->hdr_info->vid_info)
                {
                    LOG_ERROR( "Unable to allocate memeory");
                    PARSER_FREE(parser->hdr_info);
                    break;
                }
                memset(parser->hdr_info->vid_info, 0, parser->num_video_track * sizeof(struct media_video_hdr_info_s));
            }

            /*Allocate memory for audio track if necessary*/
            if(parser->num_audio_tracks > 0)
            {
                parser->hdr_info->aud_info = (struct media_audio_hdr_info_s*)
                    PARSER_MALLOC(parser->num_audio_tracks * sizeof(struct media_audio_hdr_info_s));
                if(NULL == parser->hdr_info->aud_info)
                {
                    LOG_ERROR( "Unable to allocate memeory");
                    PARSER_FREE(parser->hdr_info->vid_info);
                    PARSER_FREE(parser->hdr_info);
                    break;
                }
                memset( parser->hdr_info->aud_info,0, parser->num_audio_tracks * sizeof(struct media_audio_hdr_info_s));
            }

            /*Allocate memory for subtitle track if necessary*/
            if(parser->num_subtitle_tracks > 0)
            {
                parser->hdr_info->sub_info = (struct media_subtitle_hdr_info_s*)
                    PARSER_MALLOC(parser->num_subtitle_tracks * sizeof(struct media_subtitle_hdr_info_s));
                if(NULL == parser->hdr_info->sub_info)
                {
                    LOG_ERROR( "Unable to allocate memeory %d", parser->num_subtitle_tracks);
                    PARSER_FREE(parser->hdr_info->vid_info);
                    PARSER_FREE(parser->hdr_info);
                    break;
                }
                memset(parser->hdr_info->sub_info, 0, parser->num_subtitle_tracks * sizeof(struct media_subtitle_hdr_info_s) );
            }
            parser->hdr_info->duration = parser->duration;
            while(track != NULL)
            {
                if (track->defaultDuration != 0)
                {

                    long long t;
                    double tmp;
                    t = track->defaultDuration;
                    tmp = (double)track->defaultDuration;
                    t /= parser->scale;
                    tmp /= parser->scale;
                    if((tmp - t) > 0.5)
                    {
                        t++;
                    }

                    track->defaultDuration = t;
                }
                if(track->scale != 1)
                {
                    LOG_ERROR(" track->scale is not 1, get back with the sample");            
                }
                track->scale = (track->scale * 1000000)/parser->scale;

                switch(track->stream_type)
                {
                    case MATROSKA_TRACK_TYPE_VIDEO:
                        {
                            uint8_t idx = parser->hdr_info->num_video_tracks++;

                            parser->hdr_info->vid_info[idx].height = track->height;
                            parser->hdr_info->vid_info[idx].width = track->width;
                            parser->hdr_info->vid_info[idx].codec_data_size = track->codec_extra_data_size;
                            parser->hdr_info->vid_info[idx].codec_data = track->codec_extra_data;
                            parser->hdr_info->vid_info[idx].track_id = track->track_id;
                            parser->hdr_info->vid_info[idx].track_name = track->trackName;
                            parser->hdr_info->vid_info[idx].frame_rate = track->frame_rate;
                            parser->hdr_info->vid_info[idx].codec_id = track->codec_id;
                            parser->hdr_info->vid_info[idx].codec_tag = track->codec_tag;
                            parser->hdr_info->vid_info[idx].scale = 0;
                            strncpy(parser->hdr_info->vid_info[idx].lang, track->language, 4);
                            parser->hdr_info->duration = parser->duration;
                            /*If default duration is not provided then Compute it.*/
                            if (!track->defaultDuration)
                            {
                                track->defaultDuration = (int64_t)( 1000000000/track->frame_rate);
                            }

                        }
                        break;

                    case MATROSKA_TRACK_TYPE_AUDIO:
                        {
                            uint8_t idx = parser->hdr_info->num_audio_tracks++;

                            parser->hdr_info->aud_info[idx].codec_data_size = (int)track->codec_extra_data_size;
                            parser->hdr_info->aud_info[idx].codec_data = track->codec_extra_data;
                            parser->hdr_info->aud_info[idx].track_id = track->track_id;
                            parser->hdr_info->aud_info[idx].sample_size = track->sample_rate;
                            parser->hdr_info->aud_info[idx].channel_count = track->num_channels;
                            parser->hdr_info->aud_info[idx].track_name = track->trackName;
                            parser->hdr_info->aud_info[idx].codec_id = track->codec_id;
                            parser->hdr_info->aud_info[idx].codec_tag = track->codec_tag;
                            strncpy(parser->hdr_info->aud_info[idx].lang, track->language, 4);
                            /*REVISIT: is bitrate same as bits_per_sample ? */
                            parser->hdr_info->aud_info[idx].bitrate = track->bits_per_sample;
                            parser->hdr_info->aud_info[idx].bps = 0;
                        }
                        break;

                    case MATROSKA_TRACK_TYPE_SUBTITLE:
                        {
                            uint8_t idx = parser->hdr_info->num_subtitle_tracks++;

                            parser->hdr_info->sub_info[idx].codec_data_size = (int)track->codec_extra_data_size;
                            parser->hdr_info->sub_info[idx].codec_data = track->codec_extra_data;
                            parser->hdr_info->sub_info[idx].track_id = track->track_id;
                            parser->hdr_info->sub_info[idx].track_name = track->trackName;
                            parser->hdr_info->sub_info[idx].codec_id = track->codec_id;
                            parser->hdr_info->sub_info[idx].codec_tag = track->codec_tag;
                            strncpy(parser->hdr_info->sub_info[idx].lang, track->language, 4);
                        }
                        break;

                    default:
                        /* If the track is not added to the list then its our
                         * resposibility to free the extra data*/
                        if(NULL != track->codec_extra_data)
                        {
                            PARSER_FREE(track->codec_extra_data);
                            track->codec_extra_data = NULL;
                        }
                        LOG_ERROR( "Unhandled Stream Type : %#x, hence ignoring this Stream", track->stream_type);
                        break;
                }
                track = track->next;
            }
            retVal = 0;
        }
        while(0);
    }
    LOG_FN_EXIT();
    return retVal;
}

static int get_aac_profile(const char *codec_id)
{
    static const char * const aac_profiles[] = { "MAIN", "LC", "SSR" };
    const int size = sizeof(aac_profiles)/sizeof(aac_profiles[0]);
    int profile;

    for (profile=0; profile < size; profile++)
        if (strstr(codec_id, aac_profiles[profile]))
            break;
    return profile + 1;
}

static int compute_aac_sri(int samplerate)
{
    int sri;
    const int sample_rates[16] = {
        96000, 88200, 64000, 48000, 44100, 32000,
        24000, 22050, 16000, 12000, 11025, 8000, 7350
    };
    const int size = sizeof(sample_rates)/sizeof(sample_rates[0]);
    for (sri=0; sri<size; sri++)
        if (sample_rates[sri] == samplerate)
            break;
    return sri;
}
mTrack_t* matroska_add_new_track(matroska_parser_t *parser, const int64_t end_offset)
{
    mTrack_t *track;
    char *buffer = NULL;
    mElement element;

    LOG_FN_ENTRY();
    /*Create a new track element. This element will
     * be added to the list*/
    track = PARSER_MALLOC(sizeof(mTrack_t));
    if(track == NULL)
    {
        LOG_ERROR( "unable to allocate memory");
        /*Skip this track by seeking to the end of the track*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", end_offset);
        }
        LOG_FN_EXIT();
        return NULL;
    }
    memset(track, 0, sizeof(mTrack_t));
    track->scale = 1;
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);

        if((element.id != PARSING_ERROR) && (element.size != PARSING_ERROR) && (element.end_offset <= end_offset))
        {
            buffer = (char*)PARSER_MALLOC((int)(element.size+1));
            if(NULL == buffer)            {
                /*Skip this track insted of failing here...*/
                LOG_ERROR("\n\nAllocating mem to track failed, Skiping this track!!");
                GOTO END;
            }
            memset(buffer, 0, (int)(element.size+1));
        }
        else
        {
            GOTO END;
        }
        if(ip_read(parser, buffer, element.size) != element.size)
        {
            PARSER_FREE(buffer);
            LOG_FN_EXIT();
            return NULL;
        }

        /*lint -e534*/
        /*Return value of seek is not cought because
         * if seek fails then it will be cought in the function 
         * which called this*/
        switch(element.id)
        {
            case MATROSKA_ID_TRACKNUMBER:
                track->track_id = (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO("TrackId : %u", track->track_id);
                break;

            case MATROSKA_ID_TRACKUID:
                LOG_INFO( "TrackUID : %u", (uint32_t)convert_to_platform(buffer, element.size));
                break;

            case MATROSKA_ID_TRACKTYPE:
                track->stream_type = (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO("StreamType : %u", track->stream_type);
                break;

            case MATROSKA_ID_TRACKNAME:
                if(strlen(buffer) > 31)
                    buffer[31] = 0;
                strcpy(track->trackName, buffer);
                LOG_INFO("TrackName : %s", buffer);
                break;

            case MATROSKA_ID_TRACKFLAGENABLED:
                LOG_INFO("TrackEnabled : %u", (uint32_t)convert_to_platform(buffer, element.size));
                break;

            case MATROSKA_ID_TRACKDEFAULTDURATION:
                {
                    int64_t t;
                    t = convert_to_platform(buffer, element.size);
                    track->defaultDuration = t;
                    LOG_INFO( "DefaultDuration : %lli", track->defaultDuration );
                }
                break;

            case MATROSKA_ID_TRACKTIMECODESCALE:
                {
                    uint32_t t;
                    float temp;
                    t = convert_to_platform(buffer, element.size);
                    memcpy(&temp, &t, (uint32_t)element.size);
                    track->scale = (uint32_t)temp;
                    LOG_INFO( "track->scale: %lli, %f, %lli", track->scale, temp, element.size);
                }
                break;

            case MATROSKA_ID_CODECID:
                strcpy(track->codec_tag_str, buffer);
                break;

            case MATROSKA_ID_CODECNAME:
                LOG_INFO( "codec_name: %s", buffer);
                break;

            case MATROSKA_ID_TRACKLANGUAGE:
                LOG_INFO( "language: %s", buffer);
                strncpy(track->language, buffer, 3);
                track->language[3] = '\0';
                break;

            case MATROSKA_ID_TRACKVIDEO:
                /*Jump back as this element is master*/
                LOG_INFO("=====Video Track=====");
                ip_seek(parser, -element.size, SEEK_CUR);
                matroska_parse_track_video(track, parser, element.end_offset);
                break;

            case MATROSKA_ID_TRACKAUDIO:
                /*Jump back as this element is master*/
                LOG_INFO("=====Audio Track=====");
                ip_seek(parser, -element.size, SEEK_CUR);
                matroska_parse_track_audio(track, parser, element.end_offset);
                break;

            case MATROSKA_ID_CODECPRIVATE:
                track->codec_extra_data_size = element.size;
                track->codec_extra_data = buffer;
                buffer = NULL;
                LOG_INFO("codec_private_data size : %lli\n", element.size);
                break;

            case MATROSKA_ID_TRACKCONTENTENCODINGS:
                LOG_INFO("=====Content Encodings=====");
                /*lint -e534 */
                ip_seek(parser, -element.size, SEEK_CUR);
                /*lint +e534 */
                if(matroska_parse_track_encodings(track, parser, element.end_offset) == PARSING_ERROR)
                {
                    LOG_ERROR("matroska_parse_track_encodings() failed");
                }
                break;

            case PARSING_ERROR:
                if(NULL != buffer)
                    PARSER_FREE(buffer);
                PARSER_FREE(track);
                LOG_FN_EXIT();
                return NULL;

            default:
                LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                break;
        }
        /*lint +e534*/
        if(NULL != buffer)
            PARSER_FREE(buffer);
    }
    LOG_INFO("Adding New Track: %d", track->track_id);
    /*Convert the codec_tag_str to codec_tag and codec_id*/
    /*map the Codec Id..*/
    if(!strncmp(track->codec_tag_str, "A_AAC", 5))
    {
        if(!track->codec_extra_data_size)
        {
            uint32_t profile = get_aac_profile(track->codec_tag_str);
            uint32_t sri = compute_aac_sri(track->sample_rate);
            unsigned char *extradata = PARSER_MALLOC(5);
            if (extradata == NULL)
            {
                PARSER_FREE(track);
                LOG_FN_EXIT();
                return NULL;
            }
            extradata[0] = (profile << 3) | ((sri&0x0E) >> 1);
            extradata[1] = ((sri&0x01) << 7) | (track->num_channels<<3);
            if (strstr(track->codec_tag_str, "SBR")) {
                sri = compute_aac_sri(track->sample_rate);
                extradata[2] = 0x56;
                extradata[3] = 0xE5;
                extradata[4] = (unsigned char)(0x80 | (sri<<3));
                track->codec_extra_data_size = 5;
            } else
                track->codec_extra_data_size = 2;
            track->codec_extra_data = (char*)extradata;
        }
        track->codec_id = AUDIO_CODEC_ID_AAC;
    }
    else if (!strcmp(track->codec_tag_str, "V_MS/VFW/FOURCC") && track->codec_extra_data_size >= 40 && track->codec_extra_data != NULL)
    {
        track->codec_tag = shim_get_le32((unsigned char*)(track->codec_extra_data + 16));
        track->codec_id = decoder_find_codec(track->codec_tag);
    }
    else if (!strcmp(track->codec_tag_str, "V_QUICKTIME") && (track->codec_extra_data_size >= 86) && (track->codec_extra_data != NULL))
    {
        track->codec_tag = shim_get_le32((unsigned char*)track->codec_extra_data);
        track->codec_id = decoder_find_codec(track->codec_tag);
    }
    else
    {
        track->codec_id = convert_mkv_codec_tag_to_id(track->codec_tag_str);
    }
    LOG_INFO("codec_str: %s, codec_tag = %#x, codec_id = %#x", track->codec_tag_str, track->codec_tag, track->codec_id);

    if(track->stream_type == MATROSKA_TRACK_TYPE_SUBTITLE)
        parser->num_subtitle_tracks++;
END:
    if(end_offset != ip_ftell(parser))
    {
        PARSER_FREE(track);
        /*Recover from error. The pointer is Past the Element end_offset.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return NULL;
        }
    }

    LOG_FN_EXIT();
    return track;
}
uint32_t matroska_parse_tracks(matroska_parser_t *parser, const int64_t end_offset)
{
    mTrack_t *track;
    mElement element;
    LOG_FN_ENTRY();
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if(!((element.id != PARSING_ERROR) && (element.size != PARSING_ERROR) && (element.end_offset <= end_offset)))
        {
            break;
        }
        switch(element.id)
        {
            case MATROSKA_ID_TRACKENTRY:
                LOG_INFO( "Adding new track", element.id);
                track = matroska_add_new_track(parser, element.end_offset);

                /* TODO: What should we do is if not playable with current implementation?
                 * If the track is encrypted or if the compressino algorithm
                 * is not supported then we don't add such tracks into the track list.
                 * Adding such tracks to the list might lead  unnecessary processing*/
                if(track->encrypted ||
                        !(track->compressionAlgo == MATROSKA_TRACK_ENCODING_NONE ||
                            track->compressionAlgo == MATROSKA_TRACK_ENCODING_COMP_HEADERSTRIP))
                {
                    LOG_ERROR( "Track is either encrypted(%d) || compression algo not supported !(0, 4)", track->encrypted, track->compressionAlgo);
                    PARSER_FREE(track->compressSettings);
                    PARSER_FREE(track);
                    track = NULL;
                }
                if(track != NULL)
                {
                    track->next = parser->track;
                    parser->track = track;
                }
                else
                {
                    LOG_ERROR( "matroska_add_new_track() returned NULL, this should not happen!!");
                    /* We should not return error here, as the other tracks
                     * might be playable. */
                }
                break;
            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;
            default:
                LOG_INFO( "Unknown Id (tracks): %#x, size = %lli", element.id, element.size);
                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                break;
        }
    }
    if(end_offset != ip_ftell(parser))
    {
        /*Recover from error. The pointer is Past the Element end_offset.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }

    LOG_FN_EXIT();
    return 0;
}

uint32_t matroska_parser_track_encoding_data(mTrack_t *track, const matroska_parser_t *parser, const int64_t end_offset)
{
    uint32_t retVal = PARSING_ERROR;
    mElement element;

    LOG_FN_ENTRY();
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_ENCODINGTYPE:
                {
                    int64_t num;

                    /*lint -e534*/
                    matroska_read_number(parser, &num);
                    /*lint +e534*/
                    if(num == 1)
                    {
                        track->encrypted = true;
                    }
                }
                break;

            case  MATROSKA_ID_ENCODINGENCRYPTION:
                track->encrypted = true;
                LOG_ERROR( "Track Encrypted\n");

                /*lint -e534 */
                ip_seek(parser, element.size, SEEK_CUR);
                /*lint +e534 */
                break;

            case MATROSKA_ID_ENCODINGCOMPRESSION:
                {
                    mElement e;
                    while(element.end_offset > ip_ftell(parser))
                    {
                        e = matroska_read_element(parser);
                        switch(e.id)
                        {
                            case MATROSKA_ID_ENCODINGCOMPALGO:
                                {
                                    int num;
                                    char buffer[8];
                                    memset(buffer, 0, 8);
                                    if(ip_read(parser, buffer, e.size) != e.size)
                                    {
                                        LOG_FN_EXIT();
                                        return PARSING_ERROR;
                                    }


                                    /*add 1 as 0 means ENCODING_NONE according to us */
                                    num = convert_to_platform(buffer, e.size)+1;
                                    switch(num)
                                    {
                                        case MATROSKA_TRACK_ENCODING_COMP_ZLIB:
                                        case MATROSKA_TRACK_ENCODING_COMP_LZO:
                                        case MATROSKA_TRACK_ENCODING_COMP_BZLIB:
                                        case MATROSKA_TRACK_ENCODING_COMP_HEADERSTRIP:
                                            LOG_INFO( "compression Algorithm used : %d\n", num);
                                            track->compressionAlgo = (MatroskaTrackEncodingCompAlgo)num;
                                            break;
                                        default:
                                            track->compressionAlgo = MATROSKA_TRACK_ENCODING_LAST ;
                                            LOG_ERROR( "unknown Compression algorithm %lli\n", num);
                                            break;
                                    }
                                }
                                break;
                            case MATROSKA_ID_ENCODINGCOMPSETTINGS:
                                {
                                    track->compressSettings = (char*)PARSER_MALLOC((uint32_t)e.size);
                                    if(NULL != track->compressSettings)
                                    {
                                        track->compressSettingsSize = e.size;
                                        if(ip_read(parser, track->compressSettings, e.size) != e.size)
                                        {
                                            LOG_FN_EXIT();
                                            return PARSING_ERROR;
                                        }
                                        retVal = 0;
                                    }
                                    else
                                    {
                                        /*lint -e534 */
                                        ip_seek(parser, e.size, SEEK_CUR);
                                        /*lint +e534 */
                                    }
                                }
                                break;
                            default:
                                LOG_INFO( "Unknown Id (tracks): %#x, size = %lli", element.id, element.size);
                                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                                {
                                    LOG_ERROR("offset : %lli", ip_ftell(parser));
                                    LOG_FN_EXIT();
                                    return PARSING_ERROR;
                                }
                                break;
                        }
                    }
                } /*End of case MATROSKA_ID_ENCODINGCOMPRESSION */
                break;

                /* FALLTHRU */
            default:
                LOG_INFO( "Unknown Id (tracks): %#x, size = %lli", element.id, element.size);
                if(ip_seek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_ERROR("offset : %lli", ip_ftell(parser));
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
                }
                break;
        }
    }
    if(end_offset != ip_ftell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    retVal = 0;
    LOG_FN_EXIT();
    return retVal;
}
uint32_t matroska_parse_track_encodings(mTrack_t *track, const matroska_parser_t *parser, const int64_t end_offset)
{
    mElement element;

	LOG_FN_ENTRY();
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if(!((element.id != PARSING_ERROR) && (element.size != PARSING_ERROR) && (element.end_offset <= end_offset)))
            break;

        switch(element.id)
        {
            case MATROSKA_ID_TRACKCONTENTENCODING:
                if(matroska_parser_track_encoding_data(track, parser, end_offset) == PARSING_ERROR)
                {
                    LOG_ERROR("matroska_parser_track_encoding_data() failed");
#if 0                    
                    LOG_FN_EXIT();
                    return PARSING_ERROR;
#endif                    
                }
                break;

            default:
                /*lint -e534 */
                ip_seek(parser, element.size, SEEK_CUR);
                /*lint +e534 */
                break;
        }

    }
    if(end_offset != ip_ftell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            return PARSING_ERROR;
        }
    }

    return 0;
}

uint32_t matroska_parse_track_video(mTrack_t *track, matroska_parser_t *parser, const int64_t end_offset)
{
    mElement element;
    char *buffer = NULL;

    LOG_FN_ENTRY();
    parser->num_video_track++;

    track->frame_rate = 25.0f;

    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);

        if((element.id != PARSING_ERROR) && (element.size != PARSING_ERROR) && (element.end_offset <= end_offset))
        {
            buffer = (char*)PARSER_MALLOC((int)(element.size+1));
            if(NULL == buffer)
            {
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
            memset(buffer, 0, (int)(element.size+1));
        }
        else
        {
            break;
        }

        if(ip_read(parser, buffer, element.size) != element.size)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        switch(element.id)
        {
            case MATROSKA_ID_VIDEODISPLAYWIDTH:
                /*track->width =  (uint32_t)convert_to_platform(buffer, element.size);*/
                break;

            case MATROSKA_ID_VIDEODISPLAYHEIGHT:
                /*track->height =  (uint32_t)convert_to_platform(buffer, element.size);*/
                break;

            case MATROSKA_ID_VIDEOPIXELWIDTH:
                track->width =  (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO( "Video width : %u", track->width);
                break;

            case MATROSKA_ID_VIDEOPIXELHEIGHT:
                track->height =  (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO( "Video Height: %u", track->height);
                break;

            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "Unknown Id (vide): %#x, size = %lli", element.id, element.size);
                break;
        }
        if(NULL != buffer)
            PARSER_FREE(buffer);
    }
    if(end_offset != ip_ftell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }

    LOG_FN_EXIT();
    return 0;
}


uint32_t matroska_parse_track_audio(mTrack_t *track, matroska_parser_t *parser, const int64_t end_offset)
{
    mElement element;
    char *buffer = NULL;
    parser->num_audio_tracks++;

    LOG_FN_ENTRY();
    /*Default values*/
    track->sample_rate =  8000;
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if((element.id != PARSING_ERROR) && (element.size != PARSING_ERROR) && (element.end_offset <= end_offset))
        {
            buffer = (char*)PARSER_MALLOC((int)(element.size+1));
            if(NULL == buffer)
            {
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
            memset(buffer, 0, (int)(element.size+1));
        }
        else
            break;

        if(ip_read(parser, buffer, element.size) != element.size)
        {
            LOG_ERROR("ip_read(%llu) failed", element.size);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        switch(element.id)
        {
            case MATROSKA_ID_AUDIOSAMPLINGFREQ:
                {
                    uint32_t temp;
                    float f;
                    temp = (uint32_t)convert_to_platform(buffer, element.size);
                    memcpy(&f, &temp, 4);
                    track->sample_rate = (uint32_t)f;
                    LOG_INFO( "A: sample_rate : %d", track->sample_rate);
                }
                break;

            case MATROSKA_ID_AUDIOCHANNELS:
                track->num_channels =  (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO( "A: num_channels : %u", track->num_channels);
                break;

            case MATROSKA_ID_AUDIOBITDEPTH:
                track->bits_per_sample =  (uint32_t)convert_to_platform(buffer, element.size);
                LOG_INFO( "A: bits_per_sample : %u", track->bits_per_sample);
                break;

            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "Unknown Id (audio) : %#x, size = %lli", element.id, element.size);
                break;
        }
        PARSER_FREE(buffer);
    }

    if(end_offset != ip_ftell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_ERROR("ip_seek(%llu, SEEK_SET) failed", end_offset);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }

    LOG_FN_EXIT();
    return 0;
}

int matroska_register_input_proto(void *ctxt, const struct demux_input_proto *is)
{
    matroska_parser_t *parser = (matroska_parser_t *)ctxt;
    parser->ip = *is ;
    return 0;
}

int matroska_register_output_proto(void *ctxt, const struct demux_output_proto *os)
{
    matroska_parser_t *parser = (matroska_parser_t *)ctxt;
    parser->os = *os;
    return 0;
}

int matroska_probe(const char *data, int len)
{
    uint32_t tmp = (uint32_t)convert_to_platform((char*)data, (int64_t)4);
    return (EBML_ID_HEADER != tmp);
}

/* Reads the element.id and element.size and computes the end_offset
 * and saves the offset from where the element is read.*/
mElement matroska_read_element(const matroska_parser_t *parser)
{
    mElement element;
    LOG_FN_ENTRY();   

    /*store the offset where this element is read*/
    element.start_offset = ip_ftell(parser);
    element.id = matroska_read_id(parser);
    /*lint -e534*/
    matroska_read_number(parser, (int64_t*)&element.size);
    /*lint +e534*/

	LOG_INFO(">tag : 0x%x, size: 0x%x", element.id, element.size);
    /*compute the pos where this element will end*/
    element.end_offset = element.size + ip_ftell(parser);
    return element;
}

/*Parses the EBML header element. */
uint32_t parse_ebml_header(const matroska_parser_t *parser, const int64_t end_offset)
{
    char *buf;
    mElement element;
    LOG_FN_ENTRY();
    while(end_offset > ip_ftell(parser))
    {
        element = matroska_read_element(parser);
        if((element.id != PARSING_ERROR) && (element.size != PARSING_ERROR) && (element.end_offset <= end_offset))
        {
            buf = (char*)PARSER_MALLOC((int)(element.size+1));
            if(NULL == buf)
            {
                LOG_FN_EXIT();
                return PARSING_ERROR;
            }
            memset(buf, 0, (int)(element.size+1));
        }
        else
        {
            /*Try to recover from error that has accured.*/
            break;
        }
        if(ip_read(parser, buf, element.size) != element.size)
        {
            LOG_ERROR("ip_read() failed");
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
        switch(element.id)
        {
            case EBML_ID_DOCTYPE:
                LOG_INFO( "DocType : %s", buf);
                break;

            case EBML_ID_MAXSIZELENGTH:
                LOG_INFO( "MaxSizeLen : %lli", convert_to_platform(buf, element.size));
                break;

            case PARSING_ERROR:
                LOG_FN_EXIT();
                return PARSING_ERROR;

            default:
                LOG_INFO( "Unknown Id (header) : %#x, size = %lli", element.id, element.size);
                break;
        }
        PARSER_FREE(buf);
    }
    if(end_offset != ip_ftell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ip_seek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    LOG_FN_EXIT();
    return 0;
}
/* This API reads a EBML ID which is stored in EBML format.
 * The output is the ID. If a Error is encountered
 * it returns PARSING_ERROR (-1)*/
uint32_t matroska_read_id(const matroska_parser_t *parser)
{
//	int64_t offset = ip_ftell(parser);
    uint8_t size = 1, mask = 0x80;
    unsigned char buf[12];

    LOG_FN_ENTRY();
AGAIN:	
	size = 1;
	mask = 0x80;
	memset(buf, 0, 12);
    if(ip_read(parser, &buf[0], 1) != 1)
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

	if(buf[0] == 0xff)
	{
		LOG_ERROR("invalid size '%#x' of embl id found", buf[0]);
        LOG_FN_EXIT();
		return PARSING_ERROR;
	}

	if(buf[0] == 0)
	{
		LOG_ERROR("mkv doesn't support size more than 8 bytes");
        LOG_FN_EXIT();
		return PARSING_ERROR;
	}
    /*Identify the size of ID by looking at MSB*/
    while((size < 8) && !(buf[0] & mask))
        size++, mask >>= 1;

    /*sanity check*/
    if(size > 4)
    {
		/*Any modification here should be checked with the file
		 * invalid_size.mkv in /var/www/streams/mkv */
        LOG_ERROR( "size '%d' is greater than 4, typically an error in parsing", size);
		goto AGAIN;
    }
	LOG_INFO(">id_Size : %d ", size);
    /*read more data if ncessary*/
    if(size > 1)
    {
        if((size - 1) != ip_read(parser, &buf[1], size-1))
        {
            LOG_ERROR( "ip_read() failed to read %d", size-1);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    LOG_FN_EXIT();
    return (uint32_t)(convert_to_platform((char*)buf, (int64_t)size));
}

/* This API reads a number which is stored in EBML format.
 * The output is the size of the number and the num is stored
 * in 'num' variable.*/
uint32_t matroska_read_number(const matroska_parser_t *parser, int64_t *num)
{
    int tmp;
    uint8_t size = 1, mask = 0x80;
    unsigned char buf[12] = "\0";

    LOG_FN_ENTRY();
    /*Read one byte to find the size*/
    if(ip_read(parser, &buf[0], 1) != 1)
    {
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }

	if(buf[0] == 0xff)
	{
		/* 0xff means the size of the EMBL is unknown,
		 * and this is used for mkv files which are streamed*/
		LOG_INFO("EMBL element which is streamed");
		*num = UNKNOWN_SIZE; 
		return 1;
	}

    /* find the size of the number by looking at the pos of the MSB*/
    while((size < 8) && !(buf[0] & mask))
        size++, mask >>= 1;

    /*sanity check*/
    if(size > 8)
    {
        LOG_ERROR( "size '%d' is greater than 8, typically an error in parsing", size);
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }
    /*reset the MSB, which is used to identify the size of the number*/
    buf[0] &= (~mask);

    /*read more bytes if necessary*/
    if(size > 1)
    {
        tmp = ip_read(parser, &buf[1], size - 1);
        if((size - 1) != tmp)
        {
            LOG_ERROR( "ip_read() failed to read %d", size-1);
            LOG_FN_EXIT();
            return PARSING_ERROR;
        }
    }
    *num = convert_to_platform((char*)buf, (int64_t)size);
    /*convert it from BigEndian to current platform*/
    LOG_FN_EXIT();
    return size;
}

int64_t convert_to_platform(char *buffer, int64_t size)
{
    uint8_t *b = (uint8_t*)buffer;

    LOG_FN_ENTRY();
    if((NULL == buffer) || (size > 8) || (0 == size))
    {
        LOG_ERROR( "buffer '%p' is NULL || size '%d' is invalid", buffer, size);
        LOG_FN_EXIT();
        return PARSING_ERROR;
    }


    switch(size)
    {
        case 1:
                LOG_FN_EXIT();
                return (int64_t)b[0];

        case 2:
                LOG_FN_EXIT();
                return (int64_t)shim_get_be16(b);
        case 3:
                LOG_FN_EXIT();
                return (int64_t)shim_get_be24(b);
        case 4:
                LOG_FN_EXIT();
                return (int64_t)shim_get_be32(b);
        case 5:
        case 6:
        case 7:
                {

                    uint8_t buf[8];
                    memcpy(buf, buffer, (int)size);
                    memmove(buf + (8-size), buf, (int)size);
                    memset(buf, 0, (int)(8 - size));
                    LOG_FN_EXIT();
                    return shim_get_be64(buf);
                }
        case 8:
                LOG_FN_EXIT();
                return shim_get_be64(b);
        default:
                break;
    }
    LOG_FN_EXIT();
    return PARSING_ERROR;
}

struct parser_registry_ctrl_t matroska_demux_ctrl = {
    .mime = "mkv",
    .probe = matroska_probe,
    .init = matroska_parser_init,
    .get_hdr_info = matroska_get_media_hdr,
    .register_input_proto = matroska_register_input_proto,
    .register_output_proto = matroska_register_output_proto,
    .select_track = NULL,
    .get_chunk_info = matroska_get_chunk_info,
    .demux = matroska_demux,
    .shutdown = matroska_parser_shutdown,
    .seek = matroska_seek,
    .error_recovery = NULL,
};
