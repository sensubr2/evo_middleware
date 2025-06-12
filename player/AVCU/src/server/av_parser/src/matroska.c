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
#include <stdbool.h>
#include <math.h>
#include "avformat.h"

#include "av_parser.h"
#include "av_parser_priv.h"
#include "av_codec.h"
#include "parser_debug.h"
#include "matroska.h"

#define MAX_ERR_RECOVER_COUNT           100

#define DEMUX_STATE_INITIAL             0
#define DEMUX_STATE_INSIDE_SEGMENT      0x80000000U
#define DEMUX_STATE_SEGMENT_INFO_FOUND  0x80000001U
#define DEMUX_STATE_TRACK_INFO_FOUND    0x80000002U
#define DEMUX_STATE_HDR_OBTAINED        (DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_SEGMENT_INFO_FOUND | DEMUX_STATE_TRACK_INFO_FOUND)

#define DEMUX_STATE_INSIDE_CLUSTER_ID    0x08000000U
#define DEMUX_STATE_INSIDE_CLUSTER      (DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_INSIDE_CLUSTER_ID)

#define ip_read(parser, buf, size)          (ip_read_n_bytes(&((parser)->ip), (uint8_t*)(buf), (unsigned int)(size)))
#define ipSeek(parser, offset, whence)      (ip_seek(&((parser)->ip), (offset), (whence)))
#define ipFtell(parser)                    (ip_ftell(&((parser)->ip)))


#define UNKNOWN_SIZE 0x7FFFFFFF

typedef struct element_s
{
    uint32_t     id;
    long long    size;                       /*size of this element*/
    long long    end_offset, start_offset;   /*offset in the file the where this element was end*/
}mElement;

typedef struct matroska_cue_information
{
    long long time_code;

    /* This is the idx in the cluster_positions array
     * SEEK to position specified at mSeekInfo->cluster_positions[cluster_position_idx]*/
    long long cluster_position;

    /* This code is commented just to reduce the size of
     * SeekEntry*/
    uint16_t track_id; /* block_number */
}mCue;

typedef struct matroska_seek_information
{
    uint16_t num_of_seek_heads, num_of_cue_points;
    long long seek_head_positions[5];
    long long cue_positions[5];

    /*Information from CUE Tables*/
    uint32_t num_of_cue_entry, size_of_cue;
    mCue        *cue;

    /* memory shall be allocated for 10 cluster @ a time.
     * to allocate more memory we can we use realloc()*/
    uint16_t num_of_clusters, size_of_cluster_positions;
    long long *cluster_positions;
}mSeekInfo;

typedef struct track_s
{

    float       frame_rate;
    uint32_t    stream_type, track_id;
    uint32_t    codec_id, codec_extra_data_size, width, height, codec_tag;
    uint32_t    bits_per_sample, num_channels, sample_rate;
    uint8_t     *codec_extra_data;
    char        codec_tag_str[32];
    char        *trackName;
    char        language[4];
    /* Information about the contents encodings. The contents can be
     * compressed and/Or encrypted. */
    bool        encrypted;                         /*Set to true if encrypted*/
    int         compressSettingsSize;              /*Compression settings data len; See Spec for more details*/
    char        *compressSettings;                 /*Compression settings*/
    MatroskaTrackEncodingCompAlgo compressionAlgo; /*compession Type*/

    long long    defaultDuration;
    float       scale;
    struct      track_s *next;
}mTrack_t;

typedef struct matroska_packet
{
    char        *data;
    int         size;

    long long    pts, dts;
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

    /* The position of some important elements*/
    mElement  segment, cluster, seek_head;

    /*Some information obainted in cluster*/
    long long   cluster_timecode;
    long long   reference_block_time_code;
    long long  last_known_cluster_position;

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
    long long  segment_offset;

    /* Stream/track information */
    mTrack_t      *track;
    uint8_t       num_video_track, num_audio_tracks, num_subtitle_tracks;

    /* error variable is set, then we are in irrrecoverable state. error_recovered
     * is set to indicate we have just now recovered from error.*/
    bool error, error_recovered;

    /*Number of times error recovered, If we have recovered more than
     * MAX_ERR_RECOVER_COUNT then we stop recovering and return
     * error to ffmpeg_wrap.c */
    uint16_t   error_count;

    /* Store the pos of the first cluster, so we can be 0th seconds
     * even if the seek table doesn't exist*/
    long long pos_first_cluster;

    struct demux_input_protocol    ip;
    char                            filename[256];
    uint32_t                        scale;
    long long                       duration;
    /* Header info is stored here which will be sent to ffmpeg_wrap.c*/
    struct parser_hdr_info     *hdr_info;
    
    /* Flag that shall be set to true when the next given packet shall be keyframe only */
    bool skip_until_keyframe;
    uint16_t skip_until_trackid;
    uint16_t vid_track_id;
    unsigned long long seek_point;
/*    uint16_t blocks_to_skip; */
}matroska_parser_t;


/*Functions regstered with shim parser*/
int matroska_parser_init(void **ctxt, const char *filename, const struct demux_input_protocol *ip);
static int matroska_probe(const char *data, int len);
static int matroska_parser_shutdown(void **ctxt);
int  matroska_get_hdr(void *p_ctxt, struct parser_hdr_info *hdr);

/*Functions used in parsing headers*/
static uint32_t matroska_parse_header(matroska_parser_t *parser);
static uint32_t parse_ebml_header(const matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_parse_segment_info(matroska_parser_t *parser, long long end_offset);

/*Functions used in parsing simple block/block group*/
static uint32_t matroska_parse_block_group(matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_parse_block(matroska_parser_t *parser, const long long size, const long long end_offset, const bool simpleBlock);
static uint32_t matroska_continue_parsing_cluster(matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_continue_parsing_segment(matroska_parser_t *parser);

/*Gathering seek inforation*/
static bool is_mkv_seekable(const matroska_parser_t *parser);
static uint32_t build_cue_table(matroska_parser_t *parser);
static uint32_t matroska_parse_seek_information(matroska_parser_t *parser, const long long end_offset);
static uint32_t recover_using_seek_table(matroska_parser_t *parser);

/*Functions used in parsing tracks*/
static mTrack_t* matroska_add_new_track(matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_parse_tracks(matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_parse_track_video(mTrack_t *track, matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_parse_track_audio(mTrack_t *track, matroska_parser_t *parser, const long long end_offset);
static uint32_t matroska_parse_track_encodings(mTrack_t *track, const matroska_parser_t *parser, long long end_offset);
static uint32_t matroska_parser_track_encoding_data(mTrack_t *track,const matroska_parser_t *parser, const long long end_offset);

int matroska_demux(void *p_ctxt, struct media_packet *m_pkt);
int matroska_seek(void *p_ctxt, long long milli_second_seek, uint32_t flags);
/*Basic utilities used in parsing*/
static uint32_t matroska_read_id(const matroska_parser_t *parser);
static long long convert_to_platform(char *buffer, long long size) ;
static mElement  matroska_read_element(const matroska_parser_t *parser);
static uint32_t matroska_read_number(const matroska_parser_t *parser, long long *num);
static uint32_t convert_mkv_codec_tag_to_id(const char *codec_tag);

static uint32_t build_seek_table(matroska_parser_t *parser);
static uint32_t matroska_parse_cues(matroska_parser_t *parser, const long long end_offset);
static uint32_t parse_cue_trackposition(const matroska_parser_t *parser, mCue *cue, long long end_offset);
static uint32_t add_packet_to_pkt_list(matroska_parser_t *parser, const int size, const long long time_code, const  mTrack_t *track, const bool keyFrame);
static mTrack_t *find_track_by_id(const matroska_parser_t *parser, const uint32_t track_id);
static int get_aac_profile(const char *codec_tag);

struct mkv_codec_tags_list
{
    const char *codec_tag;
    unsigned int codec_id;
};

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
    {"V_MPEG4/ISO/ASP"  , VIDEO_CODEC_ID_MP4S},
    {"V_MPEG4/ISO/AP"   , VIDEO_CODEC_ID_MP4S},
    {"V_MPEG4/ISO/SP"   , VIDEO_CODEC_ID_MP4S},
    {"A_DTS"            , AUDIO_CODEC_ID_DTS},
#if 0    
    {"S_VOBSUB"         , SUBTITLE_CODEC_ID_DVD_SUBTITLE},    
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
    {""                 , INVALID_CODEC} 
};

static uint32_t convert_mkv_codec_tag_to_id(const char *codec_tag)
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
    return INVALID_CODEC;
}

static uint32_t add_packet_to_pkt_list(matroska_parser_t *parser, const int size, const long long time_code, const  mTrack_t *track, const bool keyFrame)
{
    int offset = 0;
    mPacket *pkt = NULL;

    LOG_FN_ENTRY();
    pkt = (mPacket*)parser_malloc(sizeof(mPacket));
    if(NULL == pkt)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }
    memset(pkt, 0, sizeof(mPacket));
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
    pkt->data = (char*)parser_malloc(pkt->size);
    if(NULL == pkt->data)
    {
        parser_free(pkt);
        LOG_ERROR( "parser_malloc(%d) failed", pkt->size);
        LOG_FN_EXIT();
        return AV_FAILURE;
    }
    LOG_INFO( "Packet Pos %llu, time_code:%lli, track_id : %d, stream_type : %d", ipFtell(parser), time_code, track->track_id, track->stream_type);

    /*Add the header if the encoding is headerStrip*/
    if(track->compressionAlgo == MATROSKA_TRACK_ENCODING_COMP_HEADERSTRIP)
    {
        memcpy(pkt->data, track->compressSettings, offset);
    }

    if(ip_read(parser, pkt->data+offset, size) != size)
    {
        LOG_ERROR( "ip_read(%d) failed", pkt->size);
        parser_free(pkt->data);
        parser_free(pkt);
        LOG_FN_EXIT();
        return AV_FAILURE;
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
        {
            pkt_list = pkt_list->next;
        }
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

static uint32_t matroska_parse_block(matroska_parser_t *parser, const long long size, const long long end_offset, const bool simpleBlock)
{
    mTrack_t    *track;
    char        buffer[12];
    bool        keyFrame = false;
    short int   time_code;
    uint8_t     flag = 0, num_of_laces = 0;
    uint32_t    track_id = 0, totalSize = 0;
    long long   current_offset = ipFtell(parser), temp, duration = 0;
    long long   abs_time; /*absolute time*/

    uint32_t   *size_of_each_lace = NULL, i;

    LOG_FN_ENTRY();
    /*assign it to 'i' to avoid misra warning*/
    i = matroska_read_number(parser, &temp);
    i = 0;
    track_id = (uint32_t)temp;

    track = find_track_by_id(parser, track_id);

    if(NULL == track)
    {
        /*Skip this block, as the track_id is not found*/
        LOG_ERROR( "Unknown TrackId : %d", track_id);
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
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
    {
        duration = (long long)((track->defaultDuration));
    }

    /*Read the time code which is relative to cluster time_code*/
    if(ip_read(parser, buffer, 2) != 2)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }
    time_code = (short int)mem_get_be16((unsigned char*)buffer);

    LOG_INFO( "block_time_code %d, Cluster_Time Code : %lli, duration :%lli, stream_type : %#x (1:V 2:A)", time_code, parser->cluster_timecode,duration, track->stream_type);

    /*Read the flag, which conatins the lacing information and
     * KeyFrame info if it is simple block*/
    if(ip_read(parser, &flag, 1) != 1)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    if ((time_code + parser->cluster_timecode) < parser->seek_point)
    {
        ipSeek(parser, end_offset, SEEK_SET) ;
        return 0;
    }
    

    /* Check for keyFrame. If its a simple Block then check in flags, if not
     * check for reference frame, if there is no reference frame then its a keyFrame*/
    if(true == simpleBlock)
    {
        keyFrame = ((flag & (uint8_t)0x80) == 0x80) ? true : false;
    }
    else
    {
        keyFrame = parser->reference_block_time_code ? false : true;
    }
#if 0    
    if (parser->blocks_to_skip > 0)
    {
        ipSeek(parser, end_offset, SEEK_SET) ;
        return 0;
    }
#endif
    if ((parser->skip_until_keyframe == true) && (parser->skip_until_trackid != track_id))
    {
        ipSeek(parser, end_offset, SEEK_SET) ;
        return 0;
    }
    
    if ((parser->skip_until_keyframe == true) && (keyFrame == false)) 
    
    {
        ipSeek(parser, end_offset, SEEK_SET) ;
        return 0;
    }
    else if (parser->skip_until_keyframe == true)
    {
        parser->skip_until_keyframe = false;
    }


    switch(((flag & (uint8_t)0x07) >> 1))
    {
        case LACING_NO:
            {
                num_of_laces = 1;
                size_of_each_lace = (uint32_t*)parser_malloc(num_of_laces * sizeof(uint32_t));
                totalSize = size_of_each_lace[0]  = (int)(size - (ipFtell(parser) - current_offset));
            }
            break;
        case LACING_FIXED_SIZE:
            {
                uint32_t s;
                if(ip_read(parser, &num_of_laces, 1) != 1)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                num_of_laces++;
                size_of_each_lace = (uint32_t*)parser_malloc(num_of_laces * sizeof(uint32_t));
                s = ((int)(size - (ipFtell(parser) - current_offset)))/num_of_laces;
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
                    return AV_FAILURE;
                }
                num_of_laces++;
                size_of_each_lace = (uint32_t*)parser_malloc(num_of_laces * sizeof(uint32_t));
                for(i = 0; i < (num_of_laces-1); i++)
                {
                    uint8_t tmp = 0;
                    laceSize = 0;
                    do
                    {
                        if(ip_read(parser, &tmp, 1) != 1)
                        {
                            LOG_FN_EXIT();
                            return AV_FAILURE;
                        }
                        laceSize += tmp;
                    }
                    while(tmp == 0xff);
                    total_size += laceSize;
                    size_of_each_lace[i] = laceSize;
                }
                /*Compute the size of the last lace*/
                size_of_each_lace[i] = (size - (ipFtell(parser) - current_offset)) - total_size;
                total_size = size_of_each_lace[i];
            }
            break;
        case LACING_EBML:
            {
                long long tmp;
                unsigned long long tmp_shift;
                int laceSize, total_size = 0, num;

                if(ip_read(parser, &num_of_laces, 1) != 1)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                num_of_laces++;
                size_of_each_lace = (uint32_t*)parser_malloc(num_of_laces * sizeof(uint32_t));
                num = matroska_read_number(parser, &tmp);
                total_size = size_of_each_lace[0] = (uint32_t)tmp;
                for(i = 1; i < (num_of_laces-1); i++)
                {
                    num = matroska_read_number(parser, &tmp);
                    /*Convert unsigned to signed*/
                    tmp_shift = (1LLU << (7*num - 1));
                    tmp = tmp - (tmp_shift - 1);
                    laceSize = (int)tmp;
                    size_of_each_lace[i] = size_of_each_lace[i-1] + laceSize;

                    total_size += size_of_each_lace[i];
                }
                /*Compute the size of the last lace*/
                size_of_each_lace[i] = (size - (ipFtell(parser) - current_offset)) - total_size;
                total_size = size_of_each_lace[i];
            }
            break;
        default:
            break;
    }

    /* Sanity Check, check if all the size of all the laces
     * will reach beyond the block's end_offset */

    if((totalSize + ipFtell(parser)) > end_offset)
    {
        parser_free(size_of_each_lace);
        LOG_ERROR( "Might be a corrupted block, skipping this block");
        parser->error_recovered = true;
        /*Seek to a safe position if possible*/
        LOG_FN_EXIT();
        return (ipSeek(parser, end_offset, SEEK_SET) != end_offset) ? AV_FAILURE : 0;
    }

    /*Compute the absolute time_code of the first lace*/
    abs_time = (long long)(((long long)time_code + (long long)parser->cluster_timecode));
    for(i = 0; i < num_of_laces; i++)
    {
        if(AV_FAILURE == add_packet_to_pkt_list(parser, size_of_each_lace[i], abs_time, track, keyFrame))
        {
            LOG_ERROR("add_packet_to_pkt_list() failed\n");
            parser_free(size_of_each_lace);
            LOG_FN_EXIT();
            return (ipSeek(parser, end_offset, SEEK_SET) != end_offset) ? AV_FAILURE : 0;
        }

        /*Compute the absolute time code of the next lace*/
        abs_time = (duration != 0) ? abs_time + duration : -1;
    }

    /*Just for sanity check*/
    if(ipFtell(parser) != end_offset)
    {
        LOG_FN_EXIT();
        return (ipSeek(parser, end_offset, SEEK_SET) != end_offset) ? AV_FAILURE : 0;
    }
    parser_free(size_of_each_lace);
    LOG_FN_EXIT();
    return 0;
}

static uint32_t matroska_parse_block_group(matroska_parser_t *parser, const long long end_offset)
{
    char     buffer[12];
    mElement element;

    LOG_FN_ENTRY();
    /*Reset block specific values*/
    parser->block_duration = 0;
    parser->reference_block_time_code = 0;

    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        if(element.end_offset > end_offset)
        {
            LOG_ERROR( "Might be a corrupted block, skipping this block_group %lli, %lli", end_offset, ipFtell(parser));
            break;
        }
        switch(element.id)
        {


            case MATROSKA_ID_BLOCK:
                if(AV_FAILURE == matroska_parse_block(parser, element.size, element.end_offset, false))
                {
                    GOTO END;
                }
                break;

                /*The duration of this block.*/
            case MATROSKA_ID_BLOCKDURATION:
                if(element.size > 8) { GOTO END; }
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
                if(element.size > 8) { GOTO END; }
                if(ip_read(parser, buffer, element.size) != element.size)   
                {
                    GOTO END;
                }
                parser->reference_block_time_code = convert_to_platform(buffer, element.size);
                LOG_INFO( "TimeCode of reference block : %lli", parser->reference_block_time_code);
                break;

            case AV_FAILURE:
                GOTO END;

            default:
                LOG_INFO( "Unknown Id(in block_group) : %#x, size = %lli", element.id, element.size);
                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    GOTO END;
                }
                break;
        }
    }
END:
    if(end_offset != ipFtell(parser))
    {
        parser->error_recovered = true;
        LOG_ERROR( "skipping to %lli, %lli, due to an error", end_offset, ipFtell(parser));
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }

    LOG_FN_EXIT();
    return 0;

}


static uint32_t matroska_continue_parsing_cluster(matroska_parser_t *parser, const long long end_offset)
{
    char     buffer[12];
    uint32_t retVal = AV_FAILURE;
    mElement element;

    LOG_FN_ENTRY();
    LOG_INFO( "Cluster End_offset : %lli, real : %lli", parser->cluster.end_offset, end_offset);
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        if((element.size != UNKNOWN_SIZE) && (element.end_offset > end_offset))
        {
            LOG_ERROR( "Error : Element end off:%lli, current off:%lli, start = %lli, id = %#x\
                    ", element.end_offset, end_offset, element.start_offset, element.id);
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
                {
                    GOTO END;
                }
                parser->cluster_timecode = (long long)convert_to_platform(buffer, element.size);
                if(parser->cluster_timecode == AV_FAILURE) 
                {
                    GOTO END;
                }
                LOG_INFO( "Cluster TimeCode : %lli", parser->cluster_timecode);
                break;

            case MATROSKA_ID_BLOCKGROUP:
                parser->simple_block = false;
                LOG_INFO( "\n\nStart of a block_group size : %lli", element.size);
#if 0
                if (parser->blocks_to_skip > 0)
                {
                    parser->blocks_to_skip--;
                }
#endif                
                retVal = matroska_parse_block_group(parser, element.end_offset);
                
                GOTO END;

            case MATROSKA_ID_SIMPLEBLOCK:
                LOG_INFO( "\n\nStart of a simple block %lli", element.size);
                parser->simple_block = true;

#if 0                
                if (parser->blocks_to_skip > 0)
                {
                    parser->blocks_to_skip--;
                }
#endif                
                retVal = matroska_parse_block(parser, element.size, element.end_offset, true);
                GOTO END;

            case AV_FAILURE:
                GOTO END;

            default:
                LOG_INFO( "Unknown Id (in cluster) : %#x, size = %lli", element.id, element.size);
                if(element.size != UNKNOWN_SIZE)
                {
                    if(ipSeek(parser, element.end_offset, SEEK_SET) != element.end_offset)
                    {
                        GOTO END;
                    }
                }
                break;
        }
    }
END:
    if((retVal != 0) || (end_offset <= ipFtell(parser)))
    {
        /*change the state as we out of a Cluster*/
        parser->demux_state &= ~DEMUX_STATE_INSIDE_CLUSTER_ID;

        if(end_offset != ipFtell(parser))
        {
            parser->error_recovered = true;
        }
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        LOG_INFO( "End of a cluster");
        retVal = 0;
    }
    LOG_FN_EXIT();
    return retVal;

}

static uint32_t parse_cue_trackposition(const matroska_parser_t *parser, mCue *cue, long long end_offset)
{
    char buffer[12];
    mElement element;

    LOG_FN_ENTRY();
    /*Default value for the block Number*/
    /* cue->block_number = 1; */
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_CUETRACK:
            case MATROSKA_ID_CUECLUSTERPOSITION:
            case MATROSKA_ID_CUEBLOCKNUMBER:
                if(element.size <= 8)
                {
                    long long num;
                    if(ip_read(parser, buffer, element.size) != element.size)
                    {
                        LOG_FN_EXIT();
                        return AV_FAILURE;
                    }
                    num = convert_to_platform(buffer, element.size);
                    switch(element.id)
                    {
                        case MATROSKA_ID_CUETRACK:
                            cue->track_id = (uint16_t)num;
                            break;
                        case MATROSKA_ID_CUECLUSTERPOSITION:
                            /* Add the segment offset so as the offset are relative
                             * to segment*/
                            cue->cluster_position = num + parser->segment_offset;
                            break;
                        case MATROSKA_ID_CUEBLOCKNUMBER:
                            /* cue->block_number = (uint16_t)num; */
                            break;
                        default:
                            break;
                    }
                }
                else
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                break;
            default:
                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                break;
        }
    }
    LOG_INFO("\tPosition : %lli",cue->cluster_position);
    LOG_FN_EXIT();
    return 0;
}
static uint32_t matroska_parse_cues(matroska_parser_t *parser, const long long end_offset)
{
    mElement    element;
    uint32_t    numCue, sizeOfCue;
    uint32_t    retVal = AV_SUCCESS;
    mCue        *cue;

    LOG_FN_ENTRY();
    if(parser->seekInfo == NULL)
    {
        parser->seekInfo = (mSeekInfo*)parser_malloc(sizeof(mSeekInfo));
        if(NULL == parser->seekInfo)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        memset(parser->seekInfo, 0, sizeof(mSeekInfo));
    }

    if(parser->seekInfo->cue == NULL)
    {
        parser->seekInfo->num_of_cue_entry = 0;
        parser->seekInfo->size_of_cue = 10;
        parser->seekInfo->cue = (mCue*)parser_malloc(sizeof(mCue)*parser->seekInfo->size_of_cue);
        if(NULL == parser->seekInfo->cue)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        memset(parser->seekInfo->cue, 0, sizeof(mCue) * parser->seekInfo->size_of_cue);
    }
    numCue = parser->seekInfo->num_of_cue_entry;
    sizeOfCue = parser->seekInfo->size_of_cue;
    cue = parser->seekInfo->cue;

    while(end_offset > ipFtell(parser))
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
                cue = (mCue*)parser_realloc(cue, sizeof(mCue) * sizeOfCue);
                if(NULL == cue)
                {
                    parser->seekInfo->num_of_cue_entry = 0;
                    parser->seekInfo->size_of_cue = 0;
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
            }
            while(element.end_offset > ipFtell(parser))
            {
                e = matroska_read_element(parser);
                if(MATROSKA_ID_CUETIME == e.id)
                {
                    if(ip_read(parser, buffer, e.size) != e.size) {  GOTO EXIT; }
                    cue[idx].time_code = convert_to_platform(buffer, e.size);
                    LOG_INFO( "\ttimeCode : %lli, %u", cue[idx].time_code, parser->scale);
                }
                else if(MATROSKA_ID_CUETRACKPOSITION == e.id)
                {
                   if(parse_cue_trackposition(parser, &(cue[idx]), e.end_offset) == AV_FAILURE)
                   {
                       GOTO EXIT;
                   }
                }
                else
                {
                    LOG_ERROR( "\tId : %#x\n", e.id);
                    if(ipSeek(parser, e.size, SEEK_CUR) != e.end_offset)
                    {
                        GOTO EXIT;
                    }
                }
            }
        }
        else if(AV_FAILURE == element.id)
        {
            GOTO EXIT;
        }
        else
        {
            if(ipSeek(parser, element.end_offset, SEEK_SET) != element.end_offset)
            {
                GOTO EXIT;
            }
        }
    }
    parser->seekInfo->num_of_cue_entry = numCue;
    parser->seekInfo->size_of_cue = sizeOfCue;
    parser->seekInfo->cue = cue;
EXIT:
    if(end_offset != ipFtell(parser))
    {
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            retVal = AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return retVal;
}

static uint32_t matroska_continue_parsing_segment(matroska_parser_t *parser)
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
                {
                    parser->pos_first_cluster = element.start_offset;
                }
                /* save the position where this cluster is found. This information will
                 * be useful in error recovery*/
                parser->last_known_cluster_position = element.start_offset;
                parser->demux_state |= DEMUX_STATE_INSIDE_CLUSTER;
                if(AV_FAILURE == matroska_continue_parsing_cluster(parser, parser->cluster.end_offset))
                {
                    LOG_ERROR( "matroska_continue_parsing_cluster() failed");
                    LOG_FN_EXIT();
                    return AV_FAILURE;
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

            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "unknown ID : %#X, size = %lli, %lli", element.id, element.size, element.start_offset);
                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                break;
        }
    }

EXIT:
    LOG_FN_EXIT();
    return 0;
}
static uint32_t build_seek_table(matroska_parser_t *parser)
{
    int i;

    LOG_FN_ENTRY();
    LOG_INFO( "Number of seek heads %d\n", parser->seekInfo->num_of_seek_heads);
    /*Seek to the CUE table entries and parse the cue's*/
    for(i = 0; i < parser->seekInfo->num_of_seek_heads; i++)
    {
        mElement element;
        long long offset = parser->seekInfo->seek_head_positions[i];
        LOG_INFO( "SeekHead table location %lli [Given in seek Table]\n", parser->seekInfo->cue_positions[i]);
        if(ipSeek(parser, offset, SEEK_SET) != offset)
        {
            LOG_ERROR( "ipSeek(%lli) failed, unable to build seektable", offset);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        element = matroska_read_element(parser);
        if(MATROSKA_ID_SEEKHEAD  == element.id)
        {
            if(matroska_parse_seek_information(parser, element.end_offset) == AV_FAILURE)
            {
                LOG_FN_EXIT();
                return AV_FAILURE;
            }
        }
        else
        {
            LOG_ERROR( "SeekHead NOT found @ location %lli\n", parser->seekInfo->cue_positions[i]);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return 0;
}
static uint32_t recover_using_seek_table(matroska_parser_t *parser)
{
    int i;

    LOG_FN_ENTRY();
    if(NULL == parser->seekInfo)
    {
        LOG_ERROR( "No SeekTable entry to recover...");
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    if(parser->seekInfo->num_of_clusters == 0)
    {
        if(build_seek_table(parser) == AV_FAILURE)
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
    LOG_INFO( "Number of cluster positions : %u (in seek table)", parser->seekInfo->num_of_clusters);
    if(MAX_ERR_RECOVER_COUNT <= parser->error_count++)
    {
        LOG_ERROR( "Error Recover Limit reached.");
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    if(parser->seekInfo->cluster_positions == NULL)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    for(i = 0; i < parser->seekInfo->num_of_clusters; i++)
    {
        if(parser->seekInfo->cluster_positions[i] > parser->last_known_cluster_position)
        {
            LOG_ERROR( "Cluster after the last known cluster is : %lli", parser->seekInfo->cluster_positions[i]);
            /*Try to jump to that cluster. If the seek fails means we have truncated file.*/
            if(ipSeek(parser, parser->seekInfo->cluster_positions[i], SEEK_SET) != parser->seekInfo->cluster_positions[i])
            {
                LOG_ERROR( "Unable to seek to next cluster @ %lli, (might be truncated file), end of parsing :(", parser->seekInfo->cluster_positions[i]);
                LOG_FN_EXIT();
                return AV_FAILURE;
            }
            parser->demux_state = DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_HDR_OBTAINED;
            parser->last_known_cluster_position = parser->seekInfo->cluster_positions[i];
            LOG_FN_EXIT();
            return 0;
        }
    }

    /* If we are here means we have parsed are the clusters and this should
     * and EOF, hence return a AV_FAILURE so that parsing stops.*/
    LOG_FN_EXIT();
    return AV_FAILURE;
}

static uint32_t build_cue_table(matroska_parser_t *parser)
{
    int i;

    LOG_FN_ENTRY();
    /*Seek to the CUE table entries and parse the cue's*/
    for(i = 0; i < parser->seekInfo->num_of_cue_points; i++)
    {
        mElement element;
        long long offset = parser->seekInfo->cue_positions[i];
        LOG_ERROR( "Cue table location %lli [Given in seek Table]\n", parser->seekInfo->cue_positions[i]);
        if(ipSeek(parser, offset, SEEK_SET) != offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        element = matroska_read_element(parser);
        if(MATROSKA_ID_CUES == element.id)
        {
            if(matroska_parse_cues(parser, element.end_offset) != AV_SUCCESS)
            {
                LOG_ERROR("matroska_parse_cues() failed");
            }
        }
        else
        {
            LOG_ERROR( "Cue NOT found @ location %lli, id = %#x, %#x\n", parser->seekInfo->cue_positions[i], MATROSKA_ID_CUES, element.id);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return AV_SUCCESS;
}
int matroska_seek(void *p_ctxt, long long milli_second_seek, uint32_t flags)
{
	long long time_code_seek;
    bool idx_found = false;
    uint32_t retVal = AV_FAILURE, seek_index;
    matroska_parser_t *parser = (matroska_parser_t *)p_ctxt;
    uint32_t start, end;

    LOG_FN_ENTRY();


    if((0 == milli_second_seek) && (parser->pos_first_cluster != 0))
    {
        if(ipSeek(parser, parser->pos_first_cluster, SEEK_SET) != parser->pos_first_cluster)
        {
            LOG_ERROR( "<SEEK>Jump to Cluster failed %lli", parser->pos_first_cluster);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        parser->demux_state = DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_HDR_OBTAINED;
        parser->last_known_cluster_position = parser->pos_first_cluster;
        retVal = 0;

        while(parser->pkt_list != NULL)
        {            
            mPacket *pkt = parser->pkt_list;
            parser_free(pkt->data);
            parser->pkt_list = pkt->next;
            parser_free(pkt);
        }
        parser->error = false;
        parser->seek_point = 0;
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
        if(build_cue_table(parser) != AV_SUCCESS)
        {
            LOG_ERROR("build_cue_table() failed");
        }
    }

    /*if Cue Information is not available then we can't seek.*/
    if(NULL == parser->seekInfo->cue)
    {
        LOG_ERROR( "Cue table not build %d", parser->seekInfo->num_of_cue_points);
        GOTO END;
    }


	time_code_seek = (long long) ((milli_second_seek * parser->scale)/1000);
	LOG_ERROR("time_code_seek : %lli, %lli ", time_code_seek, milli_second_seek);
    /*Search in the CUE entry for the requested PTS.*/
    
#if 0
    for(i = 0; i < parser->seekInfo->num_of_cue_entry; i++)
    {

	LOG_ERROR("Cue : %lli , %u, %u", parser->seekInfo->cue[i].time_code, parser->seekInfo->cue[i].block_number, parser->seekInfo->cue[i].track_id);

    
        if (time_code_seek == parser->seekInfo->cue[i].time_code)
        {
            idx_found = true;
            break;
        }
        else if ((flags & (uint32_t)AVSEEK_FLAG_BACKWARD) &&  (i<(parser->seekInfo->num_of_cue_entry-1)) &&
                (time_code_seek < parser->seekInfo->cue[i+1].time_code) &&
                (time_code_seek > parser->seekInfo->cue[i].time_code))
        {
            idx_found = true;
            break;
        }
        else if (((flags & (uint32_t)AVSEEK_FLAG_BACKWARD) == 0) &&
                (time_code_seek <= parser->seekInfo->cue[i].time_code))
        {
            idx_found = true;
            break;
        }
        
    }
#endif
    start = 0;
    end = parser->seekInfo->num_of_cue_entry-1;
    seek_index = end;
    while(start <= end)
    {
        uint32_t half = start + ((end - start)>>1);
        uint32_t tmp, tmp1;

        if(half == 0)
        {
            if (flags & (uint32_t)AVSEEK_FLAG_BACKWARD)
            {
                seek_index = half;
            }
            else
            {
                seek_index = end;
            }
            idx_found = true;
            break;
        }

        tmp = parser->seekInfo->cue[half].time_code;
        tmp1 = parser->seekInfo->cue[half-1].time_code;
        if((time_code_seek <= tmp) && (time_code_seek > tmp1))
        {
            if (time_code_seek == tmp)
            {
                seek_index = half;
            }
            else if (flags & (uint32_t)AVSEEK_FLAG_BACKWARD)
            {
                seek_index = half-1;
            }
            else
            {
                seek_index = half;
            }
            idx_found = true;
            break;
        }
        else  if(time_code_seek > tmp)
        {
            start = half+1;
        }
        else
        {
            end = half-1;
        }
    }
    
    if (idx_found == true)
        {
            mPacket *pkt;
        mCue *cue = &(parser->seekInfo->cue[seek_index]);
            LOG_INFO( "Seeking to cluster @ %lli with time_code %lli\n", cue->cluster_position, cue->time_code);
        
        if(ipSeek(parser, cue->cluster_position, SEEK_SET) != cue->cluster_position)
        {
            LOG_ERROR( "<SEEK>Jump to Cluster failed %lli", cue->cluster_position);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        parser->demux_state = DEMUX_STATE_INSIDE_SEGMENT | DEMUX_STATE_HDR_OBTAINED;
        parser->last_known_cluster_position = cue->cluster_position;
        parser->error = false;
        parser->skip_until_keyframe = (flags & (uint32_t)AVSEEK_FLAG_ANY) ? false : true ;

	 if ((flags & (uint32_t)AVSEEK_FLAG_ANY) == 0)
        {
            /* parser->blocks_to_skip = cue->block_number; */
            parser->seek_point = cue->time_code;/*cue point time*/
            parser->skip_until_trackid = cue->track_id;
            if((parser->skip_until_keyframe == true ) && (parser->vid_track_id != 0xFFFF))
            {
                parser->skip_until_trackid = parser->vid_track_id;
            }
        }
        else
            {
            parser->seek_point = time_code_seek;  
            }

            retVal = 0;

            while(parser->pkt_list != NULL)
            {
                pkt = parser->pkt_list;
                parser_free(pkt->data);
                parser->pkt_list = pkt->next;
                parser_free(pkt);
            }
    }
END:
    LOG_FN_EXIT();
    return retVal;
}
int matroska_demux(void *p_ctxt, struct media_packet *m_pkt)
{
    uint32_t retVal = AV_FAILURE, prev_demux_state;
    matroska_parser_t *parser = (matroska_parser_t *)p_ctxt;

    LOG_FN_ENTRY();

AGAIN:
    retVal = AV_FAILURE;
    /*Save the current state*/
    prev_demux_state = parser->demux_state;
    do
    {

        /*If we have some packets in the list then proceed
         * with it. There is no need to parse until we have
         * packets!!*/
        if(parser->pkt_list != NULL)
        {
            break;
        }

        /* If an error has been encountered before return that..
         * the parsing stops here.*/
        if(parser->error)
        {
            GOTO ERROR_HANDLING;
        }

        if((parser->demux_state & DEMUX_STATE_INSIDE_CLUSTER) == DEMUX_STATE_INSIDE_CLUSTER)
        {
            if(AV_FAILURE == matroska_continue_parsing_cluster(parser, parser->cluster.end_offset))
            {
                LOG_WARN( "matroska_continue_parsing_cluster() failed");
                /* Set error to true, so that we don't this error
                 * if we have some packets. We deliver the packets
                 * we have and then report this error*/
                parser->error = true;
                if(parser->pkt_list == NULL)
                {
                    GOTO ERROR_HANDLING;
                }
            }
            /* If we have some packets, then break
             * else contiue until we have packets*/
            if(parser->pkt_list != NULL)
            {
                break;
            }
        }
        else if(parser->demux_state & DEMUX_STATE_INSIDE_SEGMENT)
        {
            if(AV_FAILURE == matroska_continue_parsing_segment(parser))
            {
                LOG_WARN("matroska_continue_parsing_segment() failed\n");
                /* Set error to true, so that we don't this error if we have some packets.
                 * We deliver the packets we have and then report this error*/
                parser->error = true;
                if(NULL == parser->pkt_list)
                {
                    GOTO ERROR_HANDLING;
                }
            }
            /* If we have some packets, then break else contiue until we have packets*/
            if(parser->pkt_list != NULL)
            {
                break;
            }
        }
        else
        {
            LOG_ERROR( "unknown state %#x, this should never happen!!", parser->demux_state);
            GOTO ERROR_HANDLING;
        }
    }
    /*lint -e506*/
    /*not a problem here to have while(1) as 
     * all the edge cases are handled within the loop*/
    while(1);
    /*lint +e506*/

    if(DEMUX_STATE_INITIAL == prev_demux_state)
    {
        /* This condition is required, the only reason we proceded with parsing the
         * cluster is to get the position of the first cluster. Now that we have it
         * we can return */
        LOG_FN_EXIT();
        return 0;
    }

    if ((parser->skip_until_keyframe == true) && (parser->reference_block_time_code != 0)) 
    {
        
        while(parser->pkt_list != NULL)
        {
            mPacket *pkt = parser->pkt_list;
            parser_free(pkt->data);
            parser->pkt_list = pkt->next;
            parser_free(pkt);
        }
        GOTO AGAIN;
    }

    if(parser->pkt_list != NULL)
    {
        int flags = 0;
        mPacket *pkt = parser->pkt_list;

        /* If it was a simple_block the keyFrame flag would have already been
         * updated by the flags field in the simple_block*/
        if(parser->simple_block == false)
        {
            pkt->keyFrame = parser->reference_block_time_code ? false : true;
        }

        /* Set the error recoevered bit. Bit Number 16 indicates we have recovered from an error */
        flags = (pkt->keyFrame ? PKT_FLAGS_KEY_FRAME : 0) | (parser->error_recovered ? PKT_FLAGS_ERROR_RECOVERED : 0 );

        m_pkt->dts = pkt->dts;
        m_pkt->pts = pkt->pts;
        m_pkt->packet_data = (unsigned char *)pkt->data;
        m_pkt->packet_size = pkt->size;
        m_pkt->track_id = pkt->track->track_id;
        m_pkt->flags = flags;

        parser->pkt_list = pkt->next;
        memset(pkt, 0, sizeof(mPacket));
        parser_free(pkt);
        retVal = 0;
    }
ERROR_HANDLING:
    if(0 != retVal)
    {
        memset(m_pkt, 0, sizeof(struct media_packet));
        /* If we reached here then all the error recovery mechanism has failed.
         * We'll try to recover using the seek tables information*/
        if(0 == (retVal = recover_using_seek_table(parser)))
        {
            parser->error = false;
            /*now we have recovered from error,so we try again
             * to see if we get any packets*/
            GOTO AGAIN;
        }
        retVal = ERROR_EOF;
    }
    LOG_FN_EXIT();
    return retVal;
}

int matroska_parser_init(void **ctxt, const char *filename, const struct demux_input_protocol *ip)
{
    matroska_parser_t **parser = (matroska_parser_t **)ctxt;

    LOG_FN_ENTRY();
    *parser = (matroska_parser_t *)parser_malloc(sizeof(matroska_parser_t));
    if(!*parser)
    {
        LOG_ERROR("Error allocating memory to parser");
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    memset(*parser, 0, sizeof(matroska_parser_t));
    memcpy(&((*parser)->ip), ip, sizeof(struct demux_input_protocol));
    if(snprintf((*parser)->filename, 256, "%s", filename) >= 255)
    {
        (*parser)->filename[255] = '\0';
    }

    (*parser)->skip_until_trackid = 0xFFFF;
    (*parser)->vid_track_id = 0xFFFF;
    LOG_FN_EXIT();
    return AV_SUCCESS;
}


static int matroska_parser_shutdown(void **ctxt)
{
    matroska_parser_t **parser = (matroska_parser_t **)ctxt;
    mTrack_t *track = (**parser).track, *tmp;
    LOG_FN_ENTRY();

    /*Free all the unused packets*/
    while((*parser)->pkt_list != NULL)
    {
        mPacket  *pkt;
        pkt = (*parser)->pkt_list;
        parser_free(pkt->data);
        (*parser)->pkt_list = pkt->next;
        parser_free(pkt);
    }

    /*free all the tracks data*/
    while(track != NULL)
    {
        tmp = track;
        track = track->next;
        if(NULL != tmp->compressSettings)
        {
            parser_free(tmp->compressSettings);
        }
        parser_free(tmp);
    }
    /*free all the seek info*/
    if(NULL != (*parser)->seekInfo)
    {
        if(NULL != (*parser)->seekInfo->cluster_positions)
        {
           parser_free((*parser)->seekInfo->cluster_positions);
        }
        if(NULL != (*parser)->seekInfo->cue)
        {
            parser_free((*parser)->seekInfo->cue);
        }
    }
    parser_free((*parser)->seekInfo);

    if((NULL != (*parser)->hdr_info) && (NULL != (*parser)->hdr_info->tracks))
    {
        struct track_info_s *tk = (*parser)->hdr_info->tracks, *tmp1;
        while(NULL != tk)
        {
            tmp1 = tk->next;
            delete_track_info(&tk);
            tk = tmp1;
        }
    }
    parser_free((*parser)->hdr_info);

    parser_free(*parser);
    LOG_FN_EXIT();
    return 0;
}

static bool is_mkv_seekable(const matroska_parser_t *parser)
{
    bool seekable = false;
    if (parser->seekInfo != NULL)
    {
        if (parser->seekInfo->num_of_cue_points > 0)
        {
            seekable = true;
        }
    }

    return seekable;
}

int  matroska_get_hdr(void *p_ctxt, struct parser_hdr_info *hdr)
{
    matroska_parser_t *parser = (matroska_parser_t *)p_ctxt;
    int retval = AV_FAILURE;
    LOG_FN_ENTRY();

    int ret = (int)matroska_parse_header(parser);

    /* NOTE: Now that we have the headers parsed lets not
     * return now. Let continue and load atleast one packet
     * so we save the first cluster position. This will be useful
     * as MS will do seek to 0 before it reads the first packet. If the file is truncated
     * we won't be able to seek to 0 as the seek table will not be present*/
    if(AV_FAILURE == ret)
    {
        LOG_FN_EXIT();
        return ret;
    }

    if((parser->demux_state & DEMUX_STATE_HDR_OBTAINED) == DEMUX_STATE_HDR_OBTAINED)
    {
        hdr->duration = parser->hdr_info->duration;
        hdr->timescale = parser->hdr_info->timescale;
        hdr->tracks = parser->hdr_info->tracks;
        retval = AV_SUCCESS;
    }

    if((parser->demux_state & DEMUX_STATE_INSIDE_CLUSTER) != DEMUX_STATE_INSIDE_CLUSTER)
    {
        /* continue to parse the segment to get the position of the first
         * cluster*/
        if(AV_FAILURE == matroska_continue_parsing_segment(parser))
        {
            LOG_WARN("matroska_continue_parsing_segment() failed\n");
        }
    }

    hdr->container_seekable = is_mkv_seekable(parser);

    LOG_FN_EXIT();
    return retval;
}

static uint32_t matroska_parse_segment_info(matroska_parser_t *parser, long long end_offset)
{
    mElement element;

    LOG_FN_ENTRY();
    LOG_INFO( "\nParsing Segment info");

	parser->duration = 0;
    while(end_offset > ipFtell(parser))
    {
        char *buffer = NULL;
        element = matroska_read_element(parser);

        /*Make some sanity check to confirm the file is not corrupted*/
        if((element.id != AV_FAILURE) && (element.end_offset <= end_offset))
        {
            buffer = parser_malloc((uint32_t)((uint32_t)element.size+ (uint32_t)1));
            if(NULL == buffer)
            {
                LOG_FN_EXIT();
                return AV_FAILURE;
            }
            memset(buffer, 0, (size_t)((size_t)element.size+ (size_t)1));
        }
        else
        {
            break;
        }
        if(ip_read(parser, buffer, element.size) != element.size)
        {
            parser_free(buffer);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        switch(element.id)
        {
            case MATROSKA_ID_TIMECODESCALE:
				{
                parser->scale = (uint32_t)convert_to_platform(buffer,element.size);
                    LOG_INFO( "timecodescale is %u", parser->scale);
                    parser->scale = (1000000000/parser->scale) ;
				}
                break;

            case MATROSKA_ID_DURATION:
                if(element.size == 4)
                {
                    uint32_t d;
                    float f;
                    d = (uint32_t)convert_to_platform(buffer,element.size);
                    memcpy(&f, &d, (size_t)(element.size));
                    LOG_INFO( "dur : %f", f);

                    parser->duration = (long long)(f);
                }
                else if(element.size == 8)
                {
                    long long d;
                    double f;
                    d = convert_to_platform(buffer,element.size);
                    memcpy(&f, &d, (size_t)element.size);
                    LOG_INFO( "dur : %f", f);

                    parser->duration = (long long)(f);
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

            case AV_FAILURE:
                parser_free(buffer);
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "Unknown Id (segment Info): %#x, size = %lli", element.id, element.size);
                break;
        }
        parser_free(buffer);
    }

    if(end_offset != ipFtell(parser))
    {
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }


	
    LOG_FN_EXIT();
    return 0;
}
static uint32_t matroska_parse_seek_information(matroska_parser_t *parser, const long long end_offset)
{
    mElement element;

    LOG_FN_ENTRY();
    LOG_INFO( "\nParsing Segment info");
    if(parser->seekInfo == NULL)
    {
        parser->seekInfo = (mSeekInfo*)parser_malloc(sizeof(mSeekInfo));
        if(NULL == parser->seekInfo)
        {
            /*Skip this element, as we are unable to allocate memory*/
            LOG_FN_EXIT();
            return ipSeek(parser, end_offset, SEEK_SET) != end_offset ? AV_FAILURE : 0;
        }
        memset(parser->seekInfo, 0,sizeof(mSeekInfo));
        parser->seekInfo->size_of_cluster_positions = 10;
        parser->seekInfo->cluster_positions = (long long*)parser_malloc(parser->seekInfo->size_of_cluster_positions * sizeof(long long));
        if(NULL == parser->seekInfo->cluster_positions)
        {
            parser_free(parser->seekInfo);
            parser->seekInfo = NULL;
            /*Skip this element, as we are unable to allocate memory*/
            LOG_FN_EXIT();
            return ipSeek(parser, end_offset, SEEK_SET) != end_offset ? AV_FAILURE : 0;
        }
    }
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_SEEKENTRY:
                {
                    uint32_t id = AV_FAILURE;
                    long long offset = AV_FAILURE;

                    while(element.end_offset > ipFtell(parser))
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
                                    return AV_FAILURE;
                                }
                                id = (uint32_t)convert_to_platform(buffer, e.size);
                                break;
                            case MATROSKA_ID_SEEKPOSITION:
                                if(ip_read(parser, buffer, e.size) != e.size)
                                {
                                    LOG_FN_EXIT();
                                    return AV_FAILURE;
                                }

                                /* Add the segment offset as every offset in seek table is relative to
                                 * segment start*/
                                offset = convert_to_platform(buffer, e.size)+ parser->segment_offset;
                                break;

                            case AV_FAILURE:
                                LOG_FN_EXIT();
                                return AV_FAILURE;

                            default:
                                LOG_INFO( "Unknown Id : %#x, size = %lli", e.id, e.size);
                                if(ipSeek(parser, e.size, SEEK_CUR) != e.end_offset)
                                {
                                    LOG_FN_EXIT();
                                    return AV_FAILURE;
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
                                    parser->seekInfo->cluster_positions = (long long*)parser_realloc(parser->seekInfo->cluster_positions, t * sizeof(long long));
                                    if(NULL == parser->seekInfo->cluster_positions)
                                    {
                                        temp = 0;
                                        parser->seekInfo->num_of_clusters = 0;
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

                        case AV_FAILURE:
                            LOG_FN_EXIT();
                            return AV_FAILURE;

                        default:
                            LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                            break;
                    }
                }/*end of case MATROSKA_ID_SEEKENTRY */
                if(element.end_offset != ipFtell(parser))
                {
                    if(ipSeek(parser, element.end_offset, SEEK_SET) != element.end_offset)
                    {
                        LOG_ERROR("ipSeek(%lli)  failed",element.end_offset);
                        LOG_FN_EXIT();
                        return AV_FAILURE;
                    }
                }
                break;

            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                if(ipSeek(parser, element.end_offset, SEEK_SET) != element.end_offset)
                {
                    LOG_ERROR("ipSeek(%lli)  failed",element.end_offset);
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                break;
        }
    }

    LOG_INFO( "Number of Clusters   : %d\n",  parser->seekInfo->num_of_clusters);
    LOG_INFO( "Number of SeekHeads  : %d\n",  parser->seekInfo->num_of_seek_heads);
    LOG_INFO( "Number of Cue Points : %d\n",  parser->seekInfo->num_of_cue_points);
    if(end_offset != ipFtell(parser))
    {
        if(end_offset != ipSeek(parser, end_offset, SEEK_SET))
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }
    }

    LOG_FN_EXIT();
    return 0;
}
static uint32_t matroska_parse_header(matroska_parser_t *parser)
{
    uint32_t retVal = AV_FAILURE;
    mElement element;

    LOG_FN_ENTRY();
    /*Default value for time scale*/
    parser->scale = 1000;

    /*read the root element*/
    element = matroska_read_element(parser);
    if(parse_ebml_header(parser, element.end_offset) == AV_FAILURE)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    while(parser->demux_state != DEMUX_STATE_HDR_OBTAINED)
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_SEGMENT:
                parser->demux_state |= DEMUX_STATE_INSIDE_SEGMENT;
                parser->segment = element;
                parser->segment_offset = ipFtell(parser);
                LOG_INFO( "Segment Id : %#x, size = %lli", element.id, element.size);
                break;

            case MATROSKA_ID_SEEKHEAD:
                /*Save the information on SEEK element. We can parse it later "if necessary" !!*/
                if(matroska_parse_seek_information(parser, element.end_offset) == AV_FAILURE)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;

                }
                break;

            case MATROSKA_ID_INFO:
                if(matroska_parse_segment_info(parser, element.end_offset) == AV_FAILURE)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                parser->demux_state |= DEMUX_STATE_SEGMENT_INFO_FOUND;
                break;

            case MATROSKA_ID_TRACKS:
                if(matroska_parse_tracks(parser, element.end_offset) == AV_FAILURE)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                parser->demux_state |= DEMUX_STATE_TRACK_INFO_FOUND;
                break;

            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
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
            parser->hdr_info = (struct parser_hdr_info *)parser_malloc(sizeof(struct parser_hdr_info));
            if(NULL == parser->hdr_info)
            {
                LOG_ERROR( "Unable to allocate memeory");
                break;
            }
            memset(parser->hdr_info, 0, sizeof(struct parser_hdr_info));

            parser->hdr_info->duration = parser->duration;
            parser->hdr_info->timescale = parser->scale;
            while(track != NULL)
            {
                struct track_info_s *tk= new_track_info();
                if(NULL == tk)
                {
                    LOG_ERROR("new_track_info() failed. Unable to create new track");
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }

                if (track->defaultDuration !=0)
                {
                    long long t;
                    double tmp;
                    t   = track->defaultDuration *parser->scale;
                    tmp = (double)t;                
                    t   /= 1000000000;
                    tmp /= 1000000000;
                    if((tmp - t) > 0.5)
                    {
                        t++;
                    }
                    track->defaultDuration = t;
                }

                tk->track_id = track->track_id;
                tk->codec_id = track->codec_id;
                tk->codec_tag = track->codec_tag;
				tk->timescale =  track->scale * parser->scale;
                tk->track_name = track->trackName;
                tk->extra_data_size = track->codec_extra_data_size;
                tk->extra_data = track->codec_extra_data;
                tk->duration = parser->duration;

                /*what;s the bitrate in mkv?*/
                tk->bitrate = 0;

                strncpy(tk->lang, track->language, 4);

                switch(track->stream_type)
                {
                    case MATROSKA_TRACK_TYPE_VIDEO:
                        {
                            tk->track_type = TRACK_TYPE_VIDEO;
                            tk->u.vid.height = track->height;
                            tk->u.vid.width = track->width;                            
                            parser->vid_track_id = (uint16_t)tk->track_id;

                            /*If default duration is not provided then Compute it.*/
                            if (!track->defaultDuration)
                            {
                                if(0 != (int)track->frame_rate)
                                {
                                    track->defaultDuration = (long long)(tk->timescale/track->frame_rate);
                                    LOG_INFO("Default duration, as calculated from frame rate : %lli",track->defaultDuration);
                                }
                            }
                            else if(0 == (int)track->frame_rate)
                            {
                                track->frame_rate = (float)(tk->timescale)/track->defaultDuration;
                                LOG_INFO("Frame rate as calculated from Default duration : %lf",track->frame_rate);
                            }

                            tk->u.vid.frame_rate = track->frame_rate;

                        }
                        break;

                    case MATROSKA_TRACK_TYPE_AUDIO:
                        {
                            tk->track_type = TRACK_TYPE_AUDIO;
                            tk->u.aud.sample_size = track->bits_per_sample;
                            tk->u.aud.channel_count = track->num_channels;
                            tk->u.aud.sample_rate = track->sample_rate; 
                        }
                        break;

                    case MATROSKA_TRACK_TYPE_SUBTITLE:
                        {
                            tk->track_type = TRACK_TYPE_SUBTITLE;
                        }
                        break;

                    default:
                        /* If the track is not added to the list then its our
                         * resposibility to free the extra data*/
                        if(NULL != track->codec_extra_data)
                        {
                            parser_free(track->codec_extra_data);
                            track->codec_extra_data = NULL;
                        }
                        LOG_ERROR( "Unhandled Stream Type : %#x, hence ignoring this Stream", track->stream_type);
                        break;
                }
                if(NULL == parser->hdr_info->tracks)
                {
                    parser->hdr_info->tracks = tk;
                }
                else
                {
                    struct track_info_s *tmp = parser->hdr_info->tracks;
                    while(tmp->next != NULL)
                    {
                        tmp = tmp->next;
                    }
                    tmp->next = tk;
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

static int get_aac_profile(const char *codec_tag)
{
    static const char * const aac_profiles[] = { "MAIN", "LC", "SSR" };
    const int size = sizeof(aac_profiles)/sizeof(aac_profiles[0]);
    int profile;

    for (profile=0; profile < size; profile++)
    {
        if (strstr(codec_tag, aac_profiles[profile]))
        {
            break;
        }
    }
    return profile + 1;
}

static int compute_aac_sri(int samplerate)
{
    int sri;
    const int sample_rates[16] = {
        96000, 88200, 64000, 48000, 44100, 32000,
        24000, 22050, 16000, 12000, 11025, 8000, 7350,0,0,0
    };
    const int size = sizeof(sample_rates)/sizeof(sample_rates[0]);
    for (sri=0; sri<size; sri++)
    {
        if (sample_rates[sri] == samplerate)
        {
            break;
        }
    }
    return sri;
}
static mTrack_t* matroska_add_new_track(matroska_parser_t *parser, const long long end_offset)
{
    mTrack_t *track;
    char *buffer = NULL;
    mElement element;

    LOG_FN_ENTRY();
    /*Create a new track element. This element will
     * be added to the list*/
    track = parser_malloc(sizeof(mTrack_t));
    if(track == NULL)
    {
        LOG_ERROR( "unable to allocate memory");
        /*Skip this track by seeking to the end of the track*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_ERROR("ipSeek(%lli) failed", end_offset);
        }
        LOG_FN_EXIT();
        return NULL;
    }
    memset(track, 0, sizeof(mTrack_t));
	track->scale = 1.0;

    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);

        if((element.id != AV_FAILURE) && (element.size != AV_FAILURE) && (element.end_offset <= end_offset))
        {
            buffer = (char*)parser_malloc((int)(element.size+1));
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
            parser_free(buffer);
            LOG_FN_EXIT();
            return NULL;
        }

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
                {
                    track->stream_type = (uint32_t)convert_to_platform(buffer, element.size);
                    LOG_INFO("StreamType : %u", track->stream_type);                
                }

                break;

            case MATROSKA_ID_TRACKNAME:
                {
                    int len = strlen(buffer);
                    track->trackName = (char*)parser_malloc(len+1);
                    memset(track->trackName, 0, len+1);
                    strcpy(track->trackName, buffer);
                    LOG_INFO("TrackName : %s", buffer);
                }
                break;

            case MATROSKA_ID_TRACKFLAGENABLED:
                LOG_INFO("TrackEnabled : %u", (uint32_t)convert_to_platform(buffer, element.size));
                break;

            case MATROSKA_ID_TRACKDEFAULTDURATION:
                {
                    long long t;
                    t = convert_to_platform(buffer, element.size);
                    track->defaultDuration = t;
                    LOG_INFO( "DefaultDuration : %lli", track->defaultDuration);
                }
                break;

            case MATROSKA_ID_TRACKTIMECODESCALE:
                {
                    uint32_t t;
                    float temp;
                    t = convert_to_platform(buffer, element.size);
                    memcpy(&temp, &t, (size_t)element.size);
                    track->scale = temp;
                    LOG_INFO( "track->scale: %f, %f, %lli", track->scale, temp, element.size);
                }
                break;

            case MATROSKA_ID_CODECID:
                strncpy(track->codec_tag_str, buffer,31);
                track->codec_tag_str[31] = 0;
                break;

            case MATROSKA_ID_CODECNAME:
                LOG_INFO( "codec_name: %s", buffer);
                break;

            case MATROSKA_ID_TRACKLANGUAGE:
                LOG_INFO( "language: %s", buffer);
                strncpy(track->language, buffer, 3);
                track->language[3] = 0;
                break;

            case MATROSKA_ID_TRACKVIDEO:
                /*Jump back as this element is master*/
                LOG_INFO("=====Video Track=====");
                /*lint -e534*/
                /*we cannot verify the return value here. */
                ipSeek(parser, -element.size, SEEK_CUR);
                /*lint +e534*/
                if(matroska_parse_track_video(track, parser, element.end_offset)!= AV_SUCCESS)
                {
                    LOG_ERROR("matroska_parse_track_video() failed");
                }
                break;

            case MATROSKA_ID_TRACKAUDIO:
                /*Jump back as this element is master*/
                LOG_INFO("=====Audio Track=====");

                /*lint -e534*/
                /*we cannot verify the return value here. */
                ipSeek(parser, -element.size, SEEK_CUR);
                /*lint +e534*/
                if(matroska_parse_track_audio(track, parser, element.end_offset) != AV_SUCCESS)
                {
                    LOG_ERROR("matroska_parse_track_audio() failed");
                }
                break;

            case MATROSKA_ID_CODECPRIVATE:
                track->codec_extra_data_size = element.size;
                track->codec_extra_data = (uint8_t *)parser_malloc((int)(element.size+1));
                if(NULL == track->codec_extra_data)
                {
                    /*Skip this track insted of failing here...*/
                    LOG_ERROR("\n\nAllocating mem to track failed, Skiping this track!!");
                    GOTO END;
                }
                memcpy(track->codec_extra_data,buffer,element.size);
                LOG_INFO("codec_private_data size : %lli\n", element.size);
                break;

            case MATROSKA_ID_TRACKCONTENTENCODINGS:
                LOG_INFO("=====Content Encodings=====");
                /*lint -e534*/
                ipSeek(parser, -element.size, SEEK_CUR);
                /*lint +e534 */
                if(matroska_parse_track_encodings(track, parser, element.end_offset) == AV_FAILURE)
                {
                    LOG_ERROR("matroska_parse_track_encodings() failed");
                }
                break;

            case AV_FAILURE:
                if(NULL != buffer)
                {
                    parser_free(buffer);
                }
                parser_free(track);
                LOG_FN_EXIT();
                return NULL;

            default:
                LOG_INFO( "Unknown Id : %#x, size = %lli", element.id, element.size);
                break;
        }
        if(NULL != buffer)
        {
            parser_free(buffer);
        }
    }
    LOG_INFO("Adding New Track: %d", track->track_id);
    /*Convert the codec_tag_str to codec_tag and codec_id*/
    /*map the Codec Id..*/
    if(!strncmp(track->codec_tag_str, "A_AAC", 5))
    {
        if(!track->codec_extra_data_size)
        {
            uint32_t profile = get_aac_profile(track->codec_tag_str);
            unsigned int sri = compute_aac_sri(track->sample_rate);
            unsigned char *extradata = parser_malloc(5);
            if (extradata == NULL)
            {
                parser_free(track);
                LOG_FN_EXIT();
                return NULL;
            }
            extradata[0] = (unsigned char)(profile << 3U) | ((sri&0x0EU) >> 1U);
            extradata[1] = (unsigned char)((sri&0x01U) << 7U) | (track->num_channels<<3U);
            if (strstr(track->codec_tag_str, "SBR")) 
            {
                sri = compute_aac_sri(track->sample_rate);
                extradata[2] = 0x56;
                extradata[3] = 0xE5;
                extradata[4] = 0x80U | (sri<<3U);
                track->codec_extra_data_size = 5;
            } 
            else
            {
                track->codec_extra_data_size = 2;
            }
            track->codec_extra_data = (uint8_t*)extradata;
        }
        track->codec_id = AUDIO_CODEC_ID_AAC;
    }
    else if (!strcmp(track->codec_tag_str, "V_MS/VFW/FOURCC") && track->codec_extra_data_size >= 40 && track->codec_extra_data != NULL)
    {
        track->codec_tag = mem_get_le32((unsigned char*)(track->codec_extra_data + 16));
        switch(track->stream_type)
        {
            case MATROSKA_TRACK_TYPE_VIDEO:
                track->codec_id = find_video_codec_id(track->codec_tag);
                break;
            case MATROSKA_TRACK_TYPE_AUDIO:
                track->codec_id = find_audio_codec_id(track->codec_tag);
                break;
             case MATROSKA_TRACK_TYPE_SUBTITLE:
                track->codec_id = find_subtitle_codec_id(track->codec_tag);
                break;
            default:
                track->codec_id = INVALID_CODEC;
                break;
        }
        if(track->codec_extra_data_size > 40U)
        {
            track->codec_extra_data_size -= 40U;
            memcpy(track->codec_extra_data,track->codec_extra_data+40, track->codec_extra_data_size);
        }
        else
        {
            track->codec_extra_data_size = 0U;
        }

    }
    else if (!strcmp(track->codec_tag_str, "V_QUICKTIME") && (track->codec_extra_data_size >= 86) && (track->codec_extra_data != NULL))
    {
        track->codec_tag = mem_get_le32((unsigned char*)track->codec_extra_data);
        switch(track->stream_type)
        {
            case MATROSKA_TRACK_TYPE_VIDEO:
                track->codec_id = find_video_codec_id(track->codec_tag);
                break;
            case MATROSKA_TRACK_TYPE_AUDIO:
                track->codec_id = find_audio_codec_id(track->codec_tag);
                break;
            case MATROSKA_TRACK_TYPE_SUBTITLE:
                track->codec_id = find_subtitle_codec_id(track->codec_tag);
                break;
            default:
                track->codec_id = INVALID_CODEC;
                break;
        }
    }
    else
    {
        track->codec_id = convert_mkv_codec_tag_to_id(track->codec_tag_str);
    }
    LOG_INFO("codec_str: %s, codec_tag = %#x, codec_id = %#x", track->codec_tag_str, track->codec_tag, track->codec_id);

    if(track->stream_type == MATROSKA_TRACK_TYPE_SUBTITLE)
    {
        parser->num_subtitle_tracks++;
    }
END:
    if(end_offset != ipFtell(parser))
    {
        parser_free(track);
        /*Recover from error. The pointer is Past the Element end_offset.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return NULL;
        }
    }

    LOG_FN_EXIT();
    return track;
}
static uint32_t matroska_parse_tracks(matroska_parser_t *parser, const long long end_offset)
{
    mTrack_t *track;
    mElement element;
    LOG_FN_ENTRY();
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        if(!((element.id != AV_FAILURE) && (element.size != AV_FAILURE) && (element.end_offset <= end_offset)))
        {
            break;
        }
        switch(element.id)
        {
            case MATROSKA_ID_TRACKENTRY:
                LOG_INFO( "Adding new track_id : %u", element.id);
                track = matroska_add_new_track(parser, element.end_offset);

                /* TODO: What should we do is if not playable with current implementation?
                 * If the track is encrypted or if the compressino algorithm
                 * is not supported then we don't add such tracks into the track list.
                 * Adding such tracks to the list might lead  unnecessary processing*/
                if(track->encrypted ||
                        !(track->compressionAlgo == MATROSKA_TRACK_ENCODING_NONE ||
                            track->compressionAlgo == MATROSKA_TRACK_ENCODING_COMP_HEADERSTRIP))
                {
                    LOG_ERROR( "Track is either encrypted(%d) || compression algo not supported %u, !(0, 4)", track->encrypted, track->compressionAlgo);
                    parser_free(track->compressSettings);
                    parser_free(track);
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
            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;
            default:
                LOG_INFO( "Unknown Id (tracks): %#x, size = %lli", element.id, element.size);
                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                break;
        }
    }
    if(end_offset != ipFtell(parser))
    {
        /*Recover from error. The pointer is Past the Element end_offset.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }

    LOG_FN_EXIT();
    return 0;
}

static uint32_t matroska_parser_track_encoding_data(mTrack_t *track, const matroska_parser_t *parser, const long long end_offset)
{
    uint32_t retVal = AV_FAILURE;
    mElement element;

    LOG_FN_ENTRY();
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        switch(element.id)
        {
            case MATROSKA_ID_ENCODINGTYPE:
                {
                    long long num, tmp;
                    tmp = matroska_read_number(parser, &num);

                    if(num == 1)
                    {
                        track->encrypted = true;
                    }
                }
                break;

            case  MATROSKA_ID_ENCODINGENCRYPTION:
                track->encrypted = true;
                LOG_ERROR( "Track Encrypted\n");
                /*lint -e534*/
                /*we cant verify the return value on seek here.
                 * If something fails then the calling function
                 * will find it and start recovery*/
                ipSeek(parser, element.size, SEEK_CUR);
                /*lint +e534*/
                break;

            case MATROSKA_ID_ENCODINGCOMPRESSION:
                {
                    mElement e;
                    while(element.end_offset > ipFtell(parser))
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
                                        return AV_FAILURE;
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
                                            LOG_ERROR( "unknown Compression algorithm %u\n", num);
                                            break;
                                    }
                                }
                                break;
                            case MATROSKA_ID_ENCODINGCOMPSETTINGS:
                                {
                                    track->compressSettings = (char*)parser_malloc((int)e.size);
                                    if(NULL != track->compressSettings)
                                    {
                                        track->compressSettingsSize = e.size;
                                        if(ip_read(parser, track->compressSettings, e.size) != e.size)
                                        {
                                            LOG_FN_EXIT();
                                            return AV_FAILURE;
                                        }
                                        retVal = AV_SUCCESS;
                                    }
                                    else
                                    {
                                        /*lint -e534*/
                                        ipSeek(parser, e.size, SEEK_CUR);
                                        /*lint +e534*/
                                    }
                                }
                                break;
                            default:
                                LOG_INFO( "Unknown Id (tracks): %#x, size = %lli", element.id, element.size);
                                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                                {
                                    LOG_FN_EXIT();
                                    return AV_FAILURE;
                                }
                                break;
                        }
                    }
                } /*End of case MATROSKA_ID_ENCODINGCOMPRESSION */
                /* FALLTHRU */
                break;
            default:
                LOG_ERROR( "Unknown Id (tracks): %#x, size = %lli trackid: %u", element.id, element.size,track->track_id);
                if(ipSeek(parser, element.size, SEEK_CUR) != element.end_offset)
                {
                    LOG_FN_EXIT();
                    return AV_FAILURE;
                }
                break;
        }
    }
    if(end_offset != ipFtell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return retVal;
}
static uint32_t matroska_parse_track_encodings(mTrack_t *track, const matroska_parser_t *parser,long long end_offset)
{
    mElement element;
    LOG_FN_ENTRY();
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        if(!((element.id != AV_FAILURE) && (element.size != AV_FAILURE) && (element.end_offset <= end_offset)))
        {
            break;
        }

        switch(element.id)
        {
            case MATROSKA_ID_TRACKCONTENTENCODING:
                if(matroska_parser_track_encoding_data(track, parser, end_offset)  != 0)
                {
                    LOG_ERROR("matroska_parser_track_encoding_data() failed");
                }
                break;

            default:
                /*lint -e534*/
                ipSeek(parser, element.size, SEEK_CUR);
                /*lint +e534*/
                break;
        }

    }
    if(end_offset != ipFtell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            return AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return 0;
}

static uint32_t matroska_parse_track_video(mTrack_t *track, matroska_parser_t *parser, const long long end_offset)
{
    mElement element;
    char *buffer = NULL;

    LOG_FN_ENTRY();
    parser->num_video_track++;

    track->frame_rate = 0.0f;

    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);

        if((element.id != AV_FAILURE) && (element.size != AV_FAILURE) && (element.end_offset <= end_offset))
        {
            buffer = (char*)parser_malloc((int)(element.size+1));
            if(NULL == buffer)
            {
                LOG_FN_EXIT();
                return AV_FAILURE;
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
            return AV_FAILURE;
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
            case MATROSKA_ID_VIDEOFRAMERATE:
                {
                    uint32_t temp;
                    temp = (uint32_t)convert_to_platform(buffer, element.size);
                    memcpy(&track->frame_rate, &temp, 4);
                    LOG_INFO( "A: frame_rate : %f", track->frame_rate);
                }
                break;
            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "Unknown Id (vide): %#x, size = %lli", element.id, element.size);
                break;
        }
        if(NULL != buffer)
        {
            parser_free(buffer);
        }
    }
    if(end_offset != ipFtell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }

    LOG_FN_EXIT();
    return AV_SUCCESS;
}


static uint32_t matroska_parse_track_audio(mTrack_t *track, matroska_parser_t *parser, const long long end_offset)
{
    mElement element;
    char *buffer = NULL;
    parser->num_audio_tracks++;

    LOG_FN_ENTRY();
    /*Default values*/
    track->sample_rate =  8000;
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        if((element.id != AV_FAILURE) && (element.size != AV_FAILURE) && (element.end_offset <= end_offset))
        {
            buffer = (char*)parser_malloc((int)(element.size+1));
            if(NULL == buffer)
            {
                LOG_FN_EXIT();
                return AV_FAILURE;
            }
            memset(buffer, 0, (int)(element.size+1));
        }
        else
        {
            break;
        }

        if(ip_read(parser, buffer, element.size) != element.size)
        {
            LOG_ERROR("ip_read(%llu) failed", element.size);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
        switch(element.id)
        {
            case MATROSKA_ID_AUDIOSAMPLINGFREQ:
                {
                    float temp1;
                    uint32_t temp;
                    temp = (uint32_t)convert_to_platform(buffer, element.size);
                    memcpy(&temp1, &temp, 4);
                    track->sample_rate = (uint32_t)temp1;
                    LOG_ERROR( "A: sample_rate : %u, size: %lli", track->sample_rate, element.size);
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

            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "Unknown Id (audio) : %#x, size = %lli", element.id, element.size);
                break;
        }
        parser_free(buffer);
    }

    if(end_offset != ipFtell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_ERROR("ipSeek(%llu, SEEK_SET) failed", end_offset);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

static int matroska_probe(const char *data, int len)
{
    uint32_t tmp = (uint32_t)convert_to_platform((char *)data, (long long) 4);
    return (EBML_ID_HEADER == tmp) ? AV_SUCCESS : AV_FAILURE;
}

/* Reads the element.id and element.size and computes the end_offset
 * and saves the offset from where the element is read.*/
static mElement matroska_read_element(const matroska_parser_t *parser)
{
    mElement element;
    /*store the offset where this element is read*/
    element.start_offset = ipFtell(parser);
    element.id = matroska_read_id(parser);
    /*lint -e534*/
    /*Return value capture is not necessary here*/
    matroska_read_number(parser, &element.size);
    /*lint +e534*/
    /*compute the pos where this element will end*/
    element.end_offset = element.size + ipFtell(parser);
    return element;
}

/*Parses the EBML header element. */
static uint32_t parse_ebml_header(const matroska_parser_t *parser, const long long end_offset)
{
    char *buf;
    mElement element;
    LOG_FN_ENTRY();
    while(end_offset > ipFtell(parser))
    {
        element = matroska_read_element(parser);
        if((element.id != AV_FAILURE) && (element.size != AV_FAILURE) && (element.end_offset <= end_offset))
        {
            buf = (char*)parser_malloc((int)(element.size+1));
            if(NULL == buf)
            {
                LOG_FN_EXIT();
                return AV_FAILURE;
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
            return AV_FAILURE;
        }
        switch(element.id)
        {
            case EBML_ID_DOCTYPE:
                LOG_INFO( "DocType : %s", buf);
                break;

            case EBML_ID_MAXSIZELENGTH:
                LOG_INFO( "MaxSizeLen : %lli", convert_to_platform(buf, element.size));
                break;

            case AV_FAILURE:
                LOG_FN_EXIT();
                return AV_FAILURE;

            default:
                LOG_INFO( "Unknown Id (header) : %#x, size = %lli", element.id, element.size);
                break;
        }
        parser_free(buf);
    }
    if(end_offset != ipFtell(parser))
    {
        /*Recover from error. The pointer is Past the Header Element.*/
        if(ipSeek(parser, end_offset, SEEK_SET) != end_offset)
        {
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return 0;
}
/* This API reads a EBML ID which is stored in EBML format.
 * The output is the ID. If a Error is encountered
 * it returns AV_FAILURE (-1)*/
static uint32_t matroska_read_id(const matroska_parser_t *parser)
{
    uint8_t  mask = 0x80;
    uint32_t size = 1;
    unsigned char buf[12];

    LOG_FN_ENTRY();
AGAIN:
	size = 1;
	mask = 0x80;
    if(ip_read(parser, &buf[0], 1) != 1)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

	if(buf[0] == 0xff)
	{
		LOG_ERROR("invalid size of embl id found");
		return AV_FAILURE;
	}

	if(buf[0] == 0)
	{
		LOG_ERROR("mkv doesn't support size more than 8 bytes");
        LOG_FN_EXIT();
		return AV_FAILURE;
	}
    /*Identify the size of ID by looking at MSB*/
    while((size < 8) && !(buf[0] & mask))
	{
        size++;mask >>= 1;
	}
    /*sanity check*/
    if(size >= 5)
    {
        LOG_ERROR( "size '%d' is greater than 4, typically an error in parsing", size);
		goto AGAIN;
    }
    /*read more data if ncessary*/
    if(size > 1)
    {
        if((size - 1) != ip_read(parser, &buf[1], (size-1)))
        {
            LOG_ERROR( "ip_read() failed to read %d", size-1);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }
    LOG_FN_EXIT();
    return (uint32_t)(convert_to_platform((char*)buf, (long long)size));
}

/* This API reads a number which is stored in EBML format.
 * The output is the size of the number and the num is stored
 * in 'num' variable.*/
static uint32_t matroska_read_number(const matroska_parser_t *parser, long long *num)
{
    int tmp;
    uint8_t  mask = 0x80, mask_inv;
    uint32_t size = 1;
    uint8_t buf[12] = "\0";

    LOG_FN_ENTRY();
    /*Read one byte to find the size*/
    if(ip_read(parser, &buf[0], 1) != 1)
    {
        LOG_FN_EXIT();
        return AV_FAILURE;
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
    {
        size++; mask >>= 1;
    }

    /*sanity check*/
    if(size > 8)
    {
        LOG_ERROR( "size '%d' is greater than 8, typically an error in parsing", size);
        LOG_FN_EXIT();
        return AV_FAILURE;
    }
    /*reset the MSB, which is used to identify the size of the number*/
    mask_inv = ~mask;
    buf[0] &= mask_inv;

    /*read more bytes if necessary*/
    if(size > 1)
    {
        tmp = ip_read(parser, &buf[1],(size - 1));
        if((size - 1) != tmp)
        {
            LOG_ERROR( "ip_read() failed to read %d", size-1);
            LOG_FN_EXIT();
            return AV_FAILURE;
        }
    }
    *num = convert_to_platform((char*)buf, (long long)size);
    /*convert it from BigEndian to current platform*/
    LOG_FN_EXIT();
    return size;
}

static long long convert_to_platform(char *buffer, long long size)
{
    uint8_t *b = (uint8_t*)buffer;

    LOG_FN_ENTRY();
    if((NULL == buffer) || (size > 8) || (0 == size))
    {
        LOG_ERROR( "buffer '%p' is NULL || size '%llu' is invalid", buffer, size);
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    switch(size)
    {
        case 1:
                LOG_FN_EXIT();
                return (long long)b[0];

        case 2:
                LOG_FN_EXIT();
                return (long long)mem_get_be16(b);
        case 3:
                LOG_FN_EXIT();
                return (long long)mem_get_be24(b);
        case 4:
                LOG_FN_EXIT();
                return (long long)mem_get_be32(b);
        case 5:
        case 6:
        case 7:
                {

                    uint8_t buf[8];
                    memcpy(buf, buffer, (int)size);
                    memmove(buf + (8-size), buf, (int)size);
                    memset(buf, 0, (8 - (int)size));
                    LOG_FN_EXIT();
                    return mem_get_be64(buf);
                }
        case 8:
                LOG_FN_EXIT();
                return mem_get_be64(b);
        default:
                break;
    }
    LOG_FN_EXIT();
    return 0;
}

struct av_parser_registry_ctrl_t matroska_demux_ctrl =
{
    .mime = {'m','k','v','\0'},
    .probe = matroska_probe,
    .init = matroska_parser_init,
    .get_hdr = matroska_get_hdr,
    .demux = matroska_demux,
    .shutdown = matroska_parser_shutdown,
    .seek = matroska_seek
};

