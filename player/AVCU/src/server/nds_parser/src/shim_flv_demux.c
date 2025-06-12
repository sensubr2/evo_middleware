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
*  File Name           :  flv_demux.c
*  Author              :  Babu Shanmugam
*  Originated          :  28, July, 2009
*
*  Description         :  FLV demux program
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/time.h>
#include <time.h>

#include "parser_debug.h"
#include "shim_parser.h"
#include "shim_parser_priv.h"
#include "shim_flv_demux.h"
#include "parser_debug.h"

#include "shim_parser_priv.h"
/*macros to read data from input protocol */
#define ip_read(parser, buf, size)          (*parser->ip.read)(parser->ip.user_data, (char*)buf, size)
#define ip_seek(parser, offset, whence)     (*parser->ip.seek)(parser->ip.user_data, offset, whence)
#define ip_ftell(parser)                    (*parser->ip.seek)(parser->ip.user_data, 0, SEEK_CUR)
#define ip_skip(parser, offset)             (*parser->ip.seek)(parser->ip.user_data, offset, SEEK_CUR)


#define DEMUX_STATE_INITIAL             0
#define DEMUX_STATE_HEADER_PARSED       1
#define DEMUX_STATE_ENDED               2

#define    FLV_FLAG_HAS_VIDEO     1
#define    FLV_FLAG_HAS_AUDIO     4


typedef struct flv_parser
{
    uint8_t state, start_offset;
    uint32_t scale, duration;
    /* Stream/track information */
    uint8_t num_video_tracks, num_audio_tracks;

    /* Header LOG_INFO is stored here which will be sent to ffmpeg_wrap.c*/
    struct media_video_hdr_info_s *vid_info; /*array of num_video_tracks*/
    struct media_audio_hdr_info_s *aud_info; /*array of num_audio_tracks*/

    struct demux_input_proto    ip;
    struct demux_output_proto   os;
}flv_parser_t;

int is_big_endian(void)
{
    uint32_t tmp = 0x12345678;
    uint8_t *a;
    a = (uint8_t*)tmp;
    if(a[0] == 0x78)
        return 0;
    return 1;
}
static uint32_t flv_get_audio_codec(uint32_t soundFormat, uint32_t bps)
{
    uint32_t codec = 0;

    LOG_FN_ENTRY();
    switch(soundFormat) 
    {
        //no distinction between S16 and S8 PCM codec flags
        case FLV_CODECID_PCM:
            codec = (bps == 8) ? AUDIO_CODEC_ID_PCM_S8 : (is_big_endian()) ? AUDIO_CODEC_ID_PCM_S16BE : AUDIO_CODEC_ID_PCM_S16LE;
            break;
        case FLV_CODECID_PCM_LE:
            codec = (bps == 8) ? AUDIO_CODEC_ID_PCM_S8 : AUDIO_CODEC_ID_PCM_S16LE;
            break;
        case FLV_CODECID_AAC: 
            codec = AUDIO_CODEC_ID_AAC;
            break;
        case FLV_CODECID_ADPCM: 
            codec = AUDIO_CODEC_ID_ADPCM_SWF;
            break;
        case FLV_CODECID_SPEEX:
            codec = AUDIO_CODEC_ID_SPEEX;
            break;
            break;
        case FLV_CODECID_MP3:
            codec = AUDIO_CODEC_ID_MP3; 
            break;
        case FLV_CODECID_NELLYMOSER_8KHZ_MONO:
        case FLV_CODECID_NELLYMOSER_16KHZ_MONO:
        case FLV_CODECID_NELLYMOSER:
            codec = AUDIO_CODEC_ID_NELLYMOSER;
            break;            
        default:
            LOG_ERROR("unsupported codec id");
            break;
    }
    LOG_FN_EXIT();
    return codec;
}
int parseAudioBuffer(flv_parser_t *parser, uint32_t size)
{
    uint32_t soundRates_array[4] = { 5512, 11025, 22050, 44100 };
    uint8_t tmp;
    uint8_t soundFormat, soundRate, soundSize, soundType, aacPacketType;

    LOG_FN_ENTRY();
    if(NULL == parser->aud_info)
    {
        parser->aud_info = (struct media_audio_hdr_info_s *)PARSER_MALLOC(sizeof(struct media_audio_hdr_info_s)); 
        memset(parser->aud_info, 0, sizeof(struct media_audio_hdr_info_s));
    }
    ip_read(parser, &tmp, 1);
    soundFormat = (tmp & 0xF0) >> 4;
    soundRate = (tmp & 0x0C) >> 2;
    soundSize = (tmp & 0x02) >> 1;
    soundType =  tmp & 0x01;

    parser->aud_info->channel_count = (soundType) ? 2 : 1;
    parser->aud_info->sample_rate = soundRates_array[soundRate];
    parser->aud_info->bps = (soundSize) ? 16 : 8;
    parser->aud_info->track_id = 0; /*lets 0 be audio and 1 be video*/
    parser->aud_info->codec_id = flv_get_audio_codec(soundFormat, parser->aud_info->bps);
    if(parser->aud_info->codec_id == 0)
    {
        PARSER_FREE(parser->aud_info);
        parser->aud_info = NULL;
        LOG_ERROR("codec not found");
        LOG_FN_EXIT();
        return 1;
    }
    switch(soundFormat)
    {
        case FLV_CODECID_NELLYMOSER_8KHZ_MONO:
        case FLV_CODECID_MP3_8KHZ:
                 parser->aud_info->sample_rate = 8000;
                 break;
        case FLV_CODECID_NELLYMOSER_16KHZ_MONO:
                 parser->aud_info->sample_rate = 16000;
                 break;        
    }
    ip_read(parser, &aacPacketType, 1);
    
    LOG_INFO("soundFormat = %x, soundRate = %x, soundSize = %x, soundType = %x, aacPacketType = %x",
            soundFormat,
            soundRate,
            soundSize,
            soundType,
            aacPacketType);
    if(aacPacketType == 0)
    {
        parser->aud_info->codec_data_size = size - 2;
        parser->aud_info->codec_data = (char*)PARSER_MALLOC(size); /*Allocate 2 bytes extra*/
        ip_read(parser, parser->aud_info->codec_data, size -2);
        LOG_INFO("audio codec data of size : %d", size - 2); 
    }
    else
    {
        LOG_INFO("audio packet size : %d", size - 2);
    }

    LOG_FN_EXIT();
    return 0;    
}

static int flv_set_video_codec(int flv_codecid) 
{
    int codecid = 0;
    switch(flv_codecid) {
        case FLV_CODECID_H263  : 
             codecid = VIDEO_CODEC_ID_FLV1; 
             break;
#if 0             
        case FLV_CODECID_SCREEN: 
             codecid = CODEC_ID_FLASHSV; 
             break;
        case FLV_CODECID_SCREEN2: 
             codecid = VIDEO_CODEC_ID_FLASHSV2; 
             break;
#endif             
        case FLV_CODECID_VP6: 
             codecid = VIDEO_CODEC_ID_VP6F;
             break;
        case FLV_CODECID_VP6A:
             codecid = VIDEO_CODEC_ID_VP6A;
             break;
        case FLV_CODECID_H264:
             codecid = VIDEO_CODEC_ID_H264;
             break;
    }

    return codecid;
}

int parseVideoBuffer(flv_parser_t *parser, uint32_t size)
{
    uint8_t frameType, codecId, tmp, ret = 1;

    LOG_FN_ENTRY();

    if(NULL == parser->vid_info)
    {
        parser->vid_info = (struct media_video_hdr_info_s *)PARSER_MALLOC(sizeof(struct media_video_hdr_info_s)); 
        memset(parser->vid_info, 0, sizeof(struct media_video_hdr_info_s));
    }

    ip_read(parser, &tmp, 1);
    frameType = (tmp& 0xF0)>> 4;
    codecId = tmp & 0xF;

    parser->vid_info->track_id = 1;
    parser->vid_info->codec_id = flv_set_video_codec(codecId);

    LOG_INFO("frameType : %x. codecId : %x", frameType, codecId);
    if(codecId == FLV_CODECID_H264)
    {
        uint8_t buf[10];
        uint32_t avcPacketType, compositionTime;
        ip_read(parser, buf,  4);
        avcPacketType = shim_get_byte(buf);
        compositionTime = shim_get_be24(buf+1);
        LOG_INFO("avcPacketType : %x, compositionTime : %x", avcPacketType, compositionTime);
        if(frameType == 5)
        {
            LOG_INFO("frameType 5 ????");
        }
        else if(avcPacketType == 0)
        {
           parser->vid_info->codec_data_size = size - 5;
           parser->vid_info->codec_data = (char *)PARSER_MALLOC(size);
           ip_read(parser, parser->vid_info->codec_data, size - 5); 
           LOG_INFO("CodecExtraDataSize : %d", size - 5); 
           ret = 0;
        }
    }    
    else if(codecId == FLV_CODECID_VP6 || codecId == FLV_CODECID_VP6A)
    {
        parser->vid_info->codec_data_size = 1;
        parser->vid_info->codec_data = (char *)PARSER_MALLOC(1);   
        ip_read(parser, parser->vid_info->codec_data, 1); 
        ret = 0;
    }
    else
    {
        parser->vid_info->codec_data_size = 0;
        parser->vid_info->codec_data = NULL;
        ret = 0;
    }

    LOG_FN_EXIT();
    return ret;

}

void parseMetaDataObject(flv_parser_t *parser, uint32_t end_offset)
{
    uint8_t buf[256];
    uint16_t len;

    LOG_FN_ENTRY();

    ip_read(parser, buf, 5);
    len = shim_get_byte(buf);
    LOG_INFO("Type : %d", len);

    len = shim_get_be32(buf+1);
    LOG_INFO("Number of Entries : %d", len);
    while((len > 0) && (ip_ftell(parser) < end_offset))
    {
        char propertyName[32];
        uint32_t property_name_size, type;
        ip_read(parser, buf, 2);
        property_name_size = shim_get_be16(buf);
        ip_read(parser, propertyName, property_name_size);
        propertyName[property_name_size] = 0;
        LOG_INFO("   property : %s", propertyName);
        ip_read(parser, buf, 1);
        type = shim_get_byte(buf);
        LOG_INFO("   Type   : %d", type);
        switch(type)
        {
            case 0: /*NUMBER (float)*/
                {
                    double tmp;
                    long long t;
                    ip_read(parser, buf, 8);
                    t = shim_get_be64(buf);
                    memcpy(&tmp, &t, 8);
                    LOG_INFO("   %f\n", tmp);
                    if(strcmp(propertyName, "width") == 0)
                    {
                        parser->vid_info->width = (uint32_t)tmp;
                    }
                    else if(strcmp(propertyName, "height") == 0)
                    {
                        parser->vid_info->height = (uint32_t)tmp;
                    }
                    else if(strcmp(propertyName, "framerate") == 0)
                    {
                        parser->vid_info->frame_rate= (float)tmp;
                    }
                    else if(strcmp(propertyName, "duration") == 0)
                    {                        
                        parser->duration = (uint32_t)tmp;
                    }
                    else
                    {
                        LOG_INFO("   not saved");
                    }
                    break;
                }
            case 1: /*boolean*/
                {
                    uint8_t tmp; 
                    ip_read(parser, buf, 1);
                    tmp = shim_get_byte(buf);
                    LOG_INFO("   %d\n", tmp);
                    break;
                }
            case 2: /*string*/
                {
                    uint16_t tmp; 
                    ip_read(parser, buf, 2);
                    tmp = shim_get_be16(buf);
                    ip_skip(parser, tmp);
                    break; 
                }
            case 9:
                LOG_FN_EXIT();
                return;
            default:
                LOG_INFO("abort() %d", type);
                abort();
        }
        len--;
    }

    LOG_FN_EXIT();
    return;
}
int parseScriptData(flv_parser_t *parser, uint32_t size)
{
    uint32_t end_offset;
    uint8_t type, buf[32];

    LOG_FN_ENTRY();

    ip_read(parser, &type, 1);
    LOG_INFO("script data %d", type);
    end_offset = ip_ftell(parser) + size;
    switch(type)
    {
        case 2: /*String*/
        {
            uint16_t len;
            ip_read(parser, buf, 2);
            len = (uint16_t)shim_get_be16(buf);
            LOG_INFO("String Len : %d", len);
            ip_read(parser, buf, len);
            buf[len] = 0;
            LOG_INFO("String : %s", buf);
            if(strcmp((char*)buf, "onMetaData") == 0)
            {
                parseMetaDataObject(parser, end_offset);
            }
        }
    }
    LOG_FN_EXIT();
    return 0;
}
int flv_parser_headers(flv_parser_t *parser)
{
    uint32_t len;
    uint8_t buf[32];
    uint32_t returnValue = 1, offset =0, state = 0, current_state = 0;    

    LOG_FN_ENTRY();
    /*Default value for time scale*/
    parser->scale = 1000000;
    ip_seek(parser, 0, SEEK_SET);
    ip_read(parser, buf, 9);

    offset = 4; /*SKIP the initial FLV+version header*/
    state = shim_get_byte(buf+offset);
    offset += 1;
    if(state & FLV_FLAG_HAS_AUDIO)
    {
        parser->aud_info = (struct media_audio_hdr_info_s *)PARSER_MALLOC(sizeof(struct media_audio_hdr_info_s)); 
        memset(parser->aud_info, 0, sizeof(struct media_audio_hdr_info_s));
        parser->num_audio_tracks = 1;
    }
    if(state & FLV_FLAG_HAS_VIDEO)
    {
        parser->vid_info = (struct media_video_hdr_info_s *)PARSER_MALLOC(sizeof(struct media_video_hdr_info_s)); 
        memset(parser->vid_info, 0, sizeof(struct media_video_hdr_info_s));
        parser->num_video_tracks = 1;
    }

    /*Total Length of the headers*/
    len = shim_get_be32(buf+offset);
    LOG_INFO("flag : %x, %x", state,  len);

    /*Skip the header*/
    ip_seek(parser, len, SEEK_SET);
    parser->start_offset = ip_ftell(parser);
    while(current_state != state)
    {
        uint32_t prevTagSize, tagType, size, timeStamp, timeStampEx, streamId, filter, tmp;
        /*Read the packet header*/
        if(15 != ip_read(parser, buf, 15))
        {
            abort();
        }

        offset = ip_ftell(parser);
        prevTagSize = shim_get_be32(buf);

        tmp = shim_get_byte(buf+4);
        filter = (tmp & 0x80) >> 7;
        tagType = tmp & 0x1F;

        size = shim_get_be24(buf+5);
        timeStamp = shim_get_be24(buf+8);
        timeStampEx = shim_get_byte(buf+11);
        streamId = shim_get_be24(buf + 12);
        
        LOG_INFO("\n\nPrevTagSize = %d", prevTagSize);
        LOG_INFO("TagType = %d", tagType);
        LOG_INFO("size = %d", size+11);
        LOG_INFO("TimeStamp = %d", timeStamp);
        LOG_INFO("TimeStampEx = %d", timeStampEx);
        LOG_INFO("stream_id = %d", streamId);
        if(filter == 0)
        {
            switch(tagType)
            {
                case 8:
                    if((current_state & FLV_FLAG_HAS_AUDIO) != FLV_FLAG_HAS_AUDIO)
                    {                        
                        if(0 == parseAudioBuffer(parser, size))

                        current_state |= FLV_FLAG_HAS_AUDIO;
                    }
                    break;
                case 9:
                    if((current_state & FLV_FLAG_HAS_VIDEO) != FLV_FLAG_HAS_VIDEO)
                    {                        
                        if(0 == parseVideoBuffer(parser, size))
                            current_state |= FLV_FLAG_HAS_VIDEO;
                    }
                    break;
                default:
                    parseScriptData(parser, size);
                    break;
            }
        }
        ip_seek(parser, offset + size , SEEK_SET);
        LOG_INFO("state = %x, current_state : %x", state, current_state);
    }

    ip_seek(parser, parser->start_offset , SEEK_SET);
    parser->state = 1;

    LOG_FN_EXIT();
    return returnValue;
}
int getAudioPacket(flv_parser_t *parser, uint32_t size, uint32_t timestamp)
{
    uint8_t tmp;
    uint8_t aacPacketType;    
    uint8_t soundFormat;

    LOG_FN_ENTRY();

    ip_read(parser, &tmp, 1);    


    soundFormat = (tmp & 0xF0) >> 4;

    if(soundFormat == FLV_CODECID_AAC)
    {
        ip_read(parser, &aacPacketType, 1);
        if(aacPacketType == 0)
        {
            parser->aud_info->codec_data_size = size - 2;
            parser->aud_info->codec_data = (char*)PARSER_MALLOC(size); /*Allocate 2 bytes extra*/
            ip_read(parser, parser->aud_info->codec_data, size -2);
            LOG_INFO("audio codec data of size : %d", size - 2); 
        }
        else
        {
            char *data;
            data = (char*)PARSER_MALLOC(size);
            if((size-2) != ip_read(parser, data, size-2))
            {
                LOG_FN_EXIT();
                return -EIO;
            }
            parser->os.write_audio (parser->os.user_data, 0, data, size-2, timestamp, timestamp, 1);
        }
    }
    else
    {
        char *data;
        data = (char*)PARSER_MALLOC(size);
        if((size-1) != ip_read(parser, data, size-1))
        {
            LOG_FN_EXIT();
            return -EIO;
        }
        parser->os.write_audio (parser->os.user_data, 0, data, size-1, timestamp, timestamp, 1);
    }
    LOG_FN_EXIT();
    return 0;    
}

int getVideoPacket(flv_parser_t *parser, uint32_t size, uint32_t timestamp)
{
    uint8_t frameType, codecId, tmp;

    LOG_FN_ENTRY();
    if(NULL == parser->vid_info)
    {
        parser->vid_info = (struct media_video_hdr_info_s *)PARSER_MALLOC(sizeof(struct media_video_hdr_info_s)); 
        memset(parser->vid_info, 0, sizeof(struct media_video_hdr_info_s));
    }

    ip_read(parser, &tmp, 1);
    frameType = (tmp& 0xF0)>> 4;
    codecId = tmp & 0xF;

    parser->vid_info->track_id = 1;
    parser->vid_info->codec_id = flv_set_video_codec(codecId);

    LOG_INFO("frameType : %x. codecId : %x", frameType, codecId);
    if(codecId == FLV_CODECID_H264)
    {
        uint8_t buf[10];
        uint32_t avcPacketType, compositionTime;
        ip_read(parser, buf,  4);
        avcPacketType = shim_get_byte(buf);
        compositionTime = shim_get_be24(buf+1);
        LOG_INFO("avcPacketType : %x, compositionTime : %x", avcPacketType, compositionTime);
        if(frameType == 5)
        {
            LOG_INFO("frameType 5 ????");
        }
        else if(avcPacketType == 1)
        {
           char *data;
           data = (char*)PARSER_MALLOC(size);
           if((size-5) != ip_read(parser, data, size-5))
           {
               LOG_FN_EXIT();
                return -EIO;
           }
           parser->os.write_video (parser->os.user_data, 1, data, size-5, timestamp+compositionTime, timestamp, frameType == 1 ? FLAGS_KEY_FRAME : 0);
        }
    }   
    else
    {
        char *data;
        size--;
        if(codecId == FLV_CODECID_VP6 || codecId == FLV_CODECID_VP6A)
        {
            ip_skip(parser, 1);
            size--;
        }            
        data = (char*)PARSER_MALLOC(size);
        if(size != ip_read(parser, data, size))        
        {
            LOG_FN_EXIT();
            return -EIO;
        }

        parser->os.write_video (parser->os.user_data, 1, data, size, timestamp, timestamp, frameType == 1 ? FLAGS_KEY_FRAME : 0);
    }
    LOG_FN_EXIT();
    return 0;
}

int flv_get_packet(flv_parser_t *parser)
{
    uint8_t ret = 0;
    uint8_t buf[256];
    uint32_t prevTagSize, tagType, size, timeStamp, timeStampEx;
    uint32_t offset, streamId, filter, tmp;

    LOG_FN_ENTRY();
    /*Read the packet header*/
    if(15 != ip_read(parser, buf, 15))    
    {
        LOG_FN_EXIT();
        return -EIO;
    }

    offset = ip_ftell(parser);
    prevTagSize = shim_get_be32(buf);

    tmp = shim_get_byte(buf+4);
    filter = (tmp & 0x80) >> 7;
    tagType = tmp & 0x1F;
    size = shim_get_be24(buf+5);
    timeStamp = shim_get_be24(buf+8);
    timeStampEx = shim_get_byte(buf+11);
    streamId = shim_get_be24(buf + 12);
#if 0    
    LOG_INFO("stream_id = %d", streamId);
    LOG_INFO("size = %d", size+11);
    LOG_INFO("\n\nPrevTagSize = %d", prevTagSize);
    LOG_INFO("TagType = %d", tagType);
    LOG_INFO("TimeStamp = %d", timeStamp);
    LOG_INFO("TimeStampEx = %d", timeStampEx);
#endif    
    if(filter == 0)
    {
        switch(tagType)
        {
            case 8:
                ret = getAudioPacket(parser, size, timeStamp);
                break;
            case 9:
                ret = getVideoPacket(parser, size, timeStamp);
                break;
        }
    }
    ip_seek(parser, offset + size , SEEK_SET);

    LOG_FN_EXIT();
    return ret;
}
int flv_demux(const void *ctxt, const unsigned char *data, int data_len)
{
    int returnValue = 1;
    flv_parser_t *parser = (flv_parser_t*)ctxt;
    if(parser->state == 0)
    {
        returnValue = flv_parser_headers(parser);
    }
    else
    {
        returnValue = flv_get_packet(parser);
    }
    return returnValue;
}

int flv_parser_init(void **ctxt, const char *filename)
{
    flv_parser_t **parser = (flv_parser_t **)ctxt;
    *parser = (flv_parser_t *)PARSER_MALLOC(sizeof(flv_parser_t));

    LOG_FN_ENTRY();
    if(!*parser)
    {
        LOG_ERROR("LOG_ERROR allocating memory to parser");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset(*parser, 0, sizeof(flv_parser_t));
    (*parser)->state = DEMUX_STATE_INITIAL;
    LOG_FN_EXIT();
    return 0;
}

int flv_register_input_proto(void *ctxt, const struct demux_input_proto *is)
{
    flv_parser_t *parser = (flv_parser_t *)ctxt;
    parser->ip = *is ;
    return 0;
}

int flv_register_output_proto(void *ctxt, const struct demux_output_proto *os)
{
    flv_parser_t *parser = (flv_parser_t *)ctxt;
    parser->os = *os;
    return 0;
}
bool flv_get_media_hdr(const void *ctxt, struct media_hdr_info_s *out_hdr)
{    
    flv_parser_t *parser = (flv_parser_t *)ctxt;
    bool retval = true;
    
    LOG_FN_ENTRY();    
    out_hdr->vid_info = parser->vid_info;
    out_hdr->aud_info = parser->aud_info;
    out_hdr->duration = parser->duration * 1000; /*Convert to milli second*/
    out_hdr->num_video_tracks = (parser->vid_info != NULL)  ?  1: 0;
    out_hdr->num_audio_tracks = (parser->aud_info != NULL)  ?  1: 0;
    LOG_FN_EXIT();   
    return retval;
}

int flv_parser_shutdown(void **ctxt)
{
    LOG_FN_ENTRY();
    flv_parser_t **parser = (flv_parser_t **)ctxt;

    PARSER_FREE((*parser)->vid_info);
    PARSER_FREE((*parser)->aud_info);
    PARSER_FREE(*parser);
    LOG_FN_EXIT();   
    return 0;
}
int flv_get_chunk_info(int p_ctxt, enum which_chunk wc, struct parser_chunk_info *chunk_info)
{
    /* We don't use chunk LOG_INFO to parse. Hence set the necessary flag.*/
    chunk_info->dont_read_flag = true;
    chunk_info->chunk_size = 0;
    chunk_info->chunk_offset = 0;

    return 0;
}

int flv_probe(const char *data, int len)
{
    int returnValue = -1;

    LOG_FN_ENTRY();
    if((data[0] == 'F') && (data[1] == 'L') && (data[2] == 'V'))
    {
        LOG_INFO("FLV Version : %d", data[3]);
        returnValue = 0;
    }
    LOG_FN_EXIT();
    return returnValue;
}
struct parser_registry_ctrl_t flv_demux_ctrl = {
    .mime = "flv",
    .probe = flv_probe,
    .init = flv_parser_init,
    .get_hdr_info = flv_get_media_hdr,
    .register_input_proto = flv_register_input_proto,
    .register_output_proto = flv_register_output_proto,
    .get_chunk_info = flv_get_chunk_info,
    .demux = flv_demux,
    .shutdown = flv_parser_shutdown,
    .seek = NULL, /*Seek not supported currently in FLV*/
};

