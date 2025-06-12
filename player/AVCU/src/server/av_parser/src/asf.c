#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "av_parser.h"
#include "av_parser_priv.h"
#include "av_codec.h"
#include "parser_debug.h"
#include "avformat.h"


#define HUN_NANO_SEC    10000000
#ifdef INJECT_STRUCT_B_FRAME_RATE
#define INJECT_STRUCT_B_SIZE   40
#else 
#define INJECT_STRUCT_B_SIZE   0
#endif 

#if defined(SHIM_PARSER_EXTENDED_DBG) || defined(SHIM_PARSER_LOG_DEBUG)
/* This macro compiles the actual value to spec value. This value can be very useful to find is the file
 * has some values which are not according to the spec*/
#define CHECK_FOR_NON_COMPLIANCE(actual_value, spec_value) if(actual_value != spec_value) { LOG_ERROR(#actual_value " is '%#x' not according to spec value '%#x'. Parsing Could Fail. Please report back with sample", actual_value, spec_value); }
#else
#define CHECK_FOR_NON_COMPLIANCE(actual_value, spec_value)
#endif

typedef uint8_t ASF_Guid[16];

const ASF_Guid ASF_Header_Object            = { 0x30, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11, 0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C };
const ASF_Guid ASF_File_Properties_Object   = { 0xA1, 0xDC, 0xAB, 0x8C, 0x47, 0xA9, 0xCF, 0x11, 0x8E, 0xE4, 0x00, 0xC0, 0x0C, 0x20, 0x53, 0x65 };
const ASF_Guid ASF_Stream_Properties_Object = { 0x91, 0x07, 0xDC, 0xB7, 0xB7, 0xA9, 0xCF, 0x11, 0x8E, 0xE6, 0x00, 0xC0, 0x0C, 0x20, 0x53, 0x65 };
const ASF_Guid ASF_Header_Ext_guid          = { 0xb5, 0x03, 0xBF, 0x5F, 0x2E, 0xA9, 0xCF, 0x11, 0x8E, 0xE3, 0x00, 0xC0, 0x0c, 0x20, 0x53, 0x65 };
const ASF_Guid ASF_Ext_Stream_Object        = { 0xCB, 0xA5, 0xE6, 0x14, 0x72, 0xC6, 0x32, 0x43, 0x83, 0x99, 0xA9, 0x69, 0x52, 0x06, 0x5B, 0x5A };

const ASF_Guid ASF_Audio_Stream             = { 0x40, 0x9E, 0x69, 0xF8, 0x4D, 0x5B, 0xCF, 0x11, 0xA8, 0xFD, 0x00, 0x80, 0x5F, 0x5C, 0x44, 0x2B };
const ASF_Guid ASF_Video_Stream             = { 0xC0, 0xEF, 0x19, 0xBC, 0x4D, 0x5B, 0xCF, 0x11, 0xA8, 0xFD, 0x00, 0x80, 0x5F, 0x5C, 0x44, 0x2B };
const ASF_Guid ASF_Data_Object              = { 0x36, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11, 0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C };

const ASF_Guid ASF_Simple_Index_Object      = { 0x90, 0x08, 0x00, 0x33, 0xB1, 0xE5, 0xCF, 0x11, 0x89, 0xF4, 0x00, 0xA0, 0xC9, 0x03, 0x49, 0xCB };

typedef struct
{
    ASF_Guid obj_guid;
    unsigned long long obj_size;

    unsigned long long start_offset, end_offset;
}Guid_Object;

/*ASF_File_Properties_Object Structure. See spec*/
typedef struct
{
    unsigned long long data_pkt_count;

    /*These values are read in 100nano second units but are converted
     * to milli seconds before saving them in the below variable*/
    unsigned long long play_duration, send_duration;

    /*preroll is in milli seconds*/
    unsigned long long preroll;

    bool     flag_brodcast, flag_seekable;

    /*These 2 values should be same. if they are not max_data_pkt_size will
     * be used when necessary*/
    uint32_t min_data_pkt_size, max_data_pkt_size;

    uint32_t max_bitrate;
}FilePropertiesObject;

typedef struct asf_packet_s
{
    bool                    keyFrame, discarded;
    uint8_t                *data, stream_number;
    uint32_t                packet_size, presentation_time;
    uint32_t                media_object_number, current_offset;
    long long                 position;
    struct asf_packet_s    *next, *prev;
}asf_packet_t;

typedef struct asf_seek_index
{
    int64_t pos;
    int64_t timestamp;     
}asf_seek_index_t;


typedef struct asf_seek_info
{
    uint32_t num_entries;
    unsigned long long time_interval;
    asf_seek_index_t *index_entries;
}asf_seek_info_t;

typedef struct
{
    char                            filename[256];
    struct demux_input_protocol     ip;
    struct track_info_s             *tracks;
    uint32_t                        timescale;
    long long                         duration;

    FilePropertiesObject            *filePropertiesObject;

    Guid_Object                     data_object;
    long long                         data_offset;

    asf_packet_t                    *packet_list, *last_packet;

    asf_seek_info_t                 *seekInfo;   
#ifdef INJECT_STRUCT_B_FRAME_RATE
    unsigned long long               avg_time_per_frame[128]; //128 streams are supported
#endif
}asf_parser_t;


int  asf_seek(void *p_ctxt, long long milli_second_seek, uint32_t flags);
int asf_shutdown(void **p_ctxt);
static void free_packetlist(asf_parser_t *parser);
int  asf_demux(void *p_ctxt, struct media_packet *pkt);
static int check_if_packet_complete(const asf_packet_t  *pkt);
int get_next_packet(asf_parser_t *parser);
int parse_packet_header(const asf_parser_t *parser, uint8_t *flags);
static uint32_t read_len_on_type(const asf_parser_t *parser, uint8_t type);
int  asf_get_hdr(void *p_ctxt, struct parser_hdr_info *hdr);
static int parseSimpleIndexObject(asf_parser_t *parser);
static int parseStreamPropertiesObject(asf_parser_t *parser);
static int parseFilePropertiesObject(asf_parser_t *parser);
Guid_Object get_guid_object(const asf_parser_t *parser);
void read_guid(const asf_parser_t *parser, ASF_Guid guid);
void print_guid_object(Guid_Object guid);
int asf_init(void **ctxt, const char *filename, const struct demux_input_protocol *ip);
static asf_packet_t* asf_new_packet(void);
static asf_packet_t* asf_get_packet(asf_parser_t *parser, uint32_t stream_number, uint32_t media_object_number);
static int asf_probe(const char *data, int length);
static int GuidCompare(const void *guid1, const void *guid2);
static void asf_free_packet(asf_packet_t *pkt);
static bool is_asf_seekable(const asf_parser_t *parser);

static asf_packet_t* asf_new_packet(void)
{
    asf_packet_t *packet;
    LOG_FN_ENTRY();
    packet = parser_malloc(sizeof(asf_packet_t));
    if(NULL == packet)
    {
        LOG_ERROR("malloc(%u) failed", sizeof(asf_packet_t));
    }
    else
    {
        memset(packet, 0, sizeof(asf_packet_t));
    }
    LOG_FN_EXIT();
    return packet;
}

static asf_packet_t* asf_get_packet(asf_parser_t *parser, uint32_t stream_number, uint32_t media_object_number)
{
    asf_packet_t *packet = parser->last_packet;
    LOG_FN_ENTRY();

    if(NULL == packet || (-1 == media_object_number))
    {
        /* media_object_number is -1 when the packet is part of compressed packet
         * as compressed packet doesnt have media_object_number.*/
        packet = asf_new_packet();

        /*Could be the first packet in the list*/
        if(parser->packet_list == NULL)
        {
            parser->last_packet = parser->packet_list = packet;
        }
        else
        {
            parser->last_packet->next = packet;
            packet->prev = parser->last_packet;
            parser->last_packet = packet;
        }
    }
    else
    {
        while(NULL != packet)
        {
            if((packet->stream_number == stream_number) && (packet->media_object_number == media_object_number))
            {
                LOG_FN_EXIT();
                return packet;
            }
            packet = packet->prev;
        }

        packet = asf_new_packet();
        if(NULL != packet)
        {
            parser->last_packet->next = packet;
            packet->prev = parser->last_packet;
            parser->last_packet = packet;
        }
    }

    if(NULL != packet)
    {
        packet->stream_number = stream_number;
        packet->media_object_number = media_object_number;
    }
    LOG_FN_EXIT();
    return packet;
}

static void asf_free_packet(asf_packet_t *pkt)
{
    if(NULL != pkt->data)
    {
        parser_free(pkt->data);
    }

    if(NULL != pkt)
    {
        parser_free(pkt);
    }
    pkt = NULL;
}

static int GuidCompare(const void *guid1, const void *guid2)
{
    return memcmp(guid1, guid2, sizeof(ASF_Guid));
}




/*lint -e818*/
/*data cannot be declared as const*/
static int asf_probe(const char *data, int length)
{
    int retValue = AV_FAILURE;

    if (length >= 16)
    {
        if(0 == GuidCompare(data, &ASF_Header_Object))
    {
        retValue = AV_SUCCESS;
    }
    }
    return retValue;
}
/*lint +e818*/

int asf_init(void **ctxt, const char *filename, const struct demux_input_protocol *ip)
{
    asf_parser_t **parser = (asf_parser_t **)ctxt;

    LOG_FN_ENTRY();
    *parser = (asf_parser_t *)parser_malloc(sizeof(asf_parser_t));
    if(!*parser)
    {
        LOG_ERROR("Error allocating memory to parser");
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    memset(*parser, 0, sizeof(asf_parser_t));
    memcpy(&((*parser)->ip), ip, sizeof(struct demux_input_protocol));
    if(snprintf((*parser)->filename, 256, "%s", filename) >= 255)
    {
        (*parser)->filename[255] = '\0';
    }
    LOG_FN_EXIT();
    return 0;
}


void print_guid_object(Guid_Object guid)
{
    LOG_FN_ENTRY();

    LOG_INFO("Guid: %#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x",
            guid.obj_guid[0], guid.obj_guid[1], guid.obj_guid[2], guid.obj_guid[3],
            guid.obj_guid[4], guid.obj_guid[5], guid.obj_guid[6], guid.obj_guid[7],
            guid.obj_guid[8], guid.obj_guid[9], guid.obj_guid[10], guid.obj_guid[11],
            guid.obj_guid[12], guid.obj_guid[13], guid.obj_guid[14], guid.obj_guid[15]);
    LOG_INFO("Guid_Size: %llu", guid.obj_size);
    LOG_FN_EXIT();
    return;
}

void read_guid(const asf_parser_t *parser, ASF_Guid guid)
{
    int i;
    /*Read the GUID, 4 bytes at a time*/
    for(i = 0; i < 4; i++)
    {
        uint32_t tmp = ip_read_le32(&parser->ip);
        memcpy(&guid[i*4], &tmp, 4);
    }
    return ;
}
Guid_Object get_guid_object(const asf_parser_t *parser)
{
    Guid_Object obj;

    obj.start_offset = ip_ftell(&parser->ip);

    read_guid(parser, obj.obj_guid);
    obj.obj_size = ip_read_le64(&parser->ip);
    obj.end_offset = obj.obj_size + obj.start_offset;

    print_guid_object(obj);
    return obj;
}

/*lint -e534*/
/*return value of ip_skip is not caught as it cannot be verified*/

static int parseFilePropertiesObject(asf_parser_t *parser)
{
    uint32_t flags;

    LOG_FN_ENTRY();
    LOG_INFO("parsing ASF_File_Properties_Object");
    /*Skip FileId(16)+FileSize(8)+CreationDate(8)*/
    ip_skip(&parser->ip, 32);

    parser->filePropertiesObject = (FilePropertiesObject*)parser_malloc(sizeof(FilePropertiesObject));
    if(NULL == parser->filePropertiesObject)
    {
        LOG_ERROR("malloc(%u) failed", sizeof(FilePropertiesObject));
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    parser->filePropertiesObject->data_pkt_count = ip_read_le64(&parser->ip);

    /*Convert the duration to milli seconds and save it*/
    parser->filePropertiesObject->play_duration  = ip_read_le64(&parser->ip)*1000/HUN_NANO_SEC;
    parser->filePropertiesObject->send_duration  = ip_read_le64(&parser->ip)*1000/HUN_NANO_SEC;
    parser->filePropertiesObject->preroll        = ip_read_le64(&parser->ip);

    flags = ip_read_le32(&parser->ip);
    parser->filePropertiesObject->flag_brodcast = ((flags & (uint32_t)1) == 1) ? true : false;
    parser->filePropertiesObject->flag_seekable = ((flags & (uint32_t)2) == 2) ? true : false;


    parser->filePropertiesObject->min_data_pkt_size = ip_read_le32(&parser->ip);
    parser->filePropertiesObject->max_data_pkt_size = ip_read_le32(&parser->ip);
    parser->filePropertiesObject->max_bitrate       = ip_read_le32(&parser->ip);

    if(parser->filePropertiesObject->min_data_pkt_size != parser->filePropertiesObject->max_data_pkt_size)
    {
        LOG_ERROR("min_data_pkt_size != max_data_pkt_size, using max_data_pkt_size as data_pkt size");
        parser->filePropertiesObject->min_data_pkt_size = parser->filePropertiesObject->max_data_pkt_size;
    }

    LOG_INFO("data_pkt_count : %llu",  parser->filePropertiesObject->data_pkt_count);
    LOG_INFO("play_duration  : %llu ms", parser->filePropertiesObject->play_duration);
    LOG_INFO("send_duration  : %llu ms", parser->filePropertiesObject->send_duration);
    LOG_INFO("preroll        : %llu ms", parser->filePropertiesObject->preroll);
    LOG_INFO("pkt_size       : %u",    parser->filePropertiesObject->max_data_pkt_size);
    LOG_INFO("max_bit_rate   : %u",    parser->filePropertiesObject->max_bitrate);
    LOG_INFO("flags          : brodcast:%d, seekable:%d", parser->filePropertiesObject->flag_brodcast, parser->filePropertiesObject->flag_seekable);

    LOG_FN_EXIT();
    return AV_SUCCESS;
}


static int parseStreamPropertiesObject(asf_parser_t *parser)
{
    uint32_t type_specific_length, error_correction_length;
    uint16_t flags;
    struct track_info_s *tracks, *tmp_track;
    ASF_Guid stream_type;

    LOG_FN_ENTRY();
    LOG_INFO("parsing ASF_Stream_Properties_Object");

    tracks = new_track_info();
    if(NULL == tracks)
    {
        LOG_ERROR("new_track_info() failed");
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    /*read the stream type GUID*/
    read_guid(parser, stream_type);
    /*Skip error_correction_type guid(16)+time_offset(8)*/
    ip_skip(&parser->ip, 16+8);

    type_specific_length = ip_read_le32(&parser->ip);
    error_correction_length= ip_read_le32(&parser->ip);

    flags = ip_read_le16(&parser->ip);
    tracks->track_id = flags & (uint16_t)0x007F;

    /* The timescale of asf file is 100nSec. But will be converted to ms before
     * giving the packet*/
    tracks->timescale = 1000;

    /*Skip reserved(4)*/
    ip_skip(&parser->ip, 4);

    if(0 == GuidCompare(&stream_type, &ASF_Audio_Stream))
    {
        LOG_INFO("ASF_Audio_Stream");
        tracks->track_type = TRACK_TYPE_AUDIO;
        tracks->codec_tag           = ip_read_le16(&parser->ip);
        tracks->u.aud.channel_count = ip_read_le16(&parser->ip);
        tracks->u.aud.sample_rate   = ip_read_le32(&parser->ip);
        tracks->bitrate             = ip_read_le32(&parser->ip)*8;
        tracks->u.aud.block_alignment = ip_read_le16(&parser->ip);
        tracks->u.aud.sample_size   = ip_read_le16(&parser->ip);
        tracks->extra_data_size     = ip_read_le16(&parser->ip);
        tracks->codec_id = find_audio_codec_id(tracks->codec_tag);

        switch(tracks->codec_id)
        {
            case    AUDIO_CODEC_ID_WMA_V1:
            case    AUDIO_CODEC_ID_WMA_V2:
            case    AUDIO_CODEC_ID_WMA_PRO:
            case    AUDIO_CODEC_ID_WMA_LOSSLESS:
            case    AUDIO_CODEC_ID_WMA2:
                {
                    long long curr_offset = ip_ftell(&parser->ip);
                    ip_seek(&parser->ip, (curr_offset - 18), SEEK_SET);
                    tracks->extra_data_size += 18;
                }
                break;

            default:
                 break;
        }

        tracks->extra_data = (uint8_t*)parser_malloc(tracks->extra_data_size);
        if(NULL == tracks->extra_data)
        {
            LOG_ERROR("malloc(%u) failed", tracks->extra_data_size);
            delete_track_info(&tracks);
            LOG_FN_EXIT();
            return ERROR_NOMEM;
        }
        if(ip_read_n_bytes(&parser->ip, tracks->extra_data, tracks->extra_data_size) != tracks->extra_data_size)
        {
            LOG_ERROR("unable to read %u bytes", tracks->extra_data_size);
            /* This will free the tracks info, extra data or any allocations
             * done to this track*/
            delete_track_info(&tracks);
            LOG_FN_EXIT();
            return ERROR_IO;
        }


    }
    else if(0 == GuidCompare(&stream_type, &ASF_Video_Stream))
    {
        uint32_t format_data_size;
        LOG_INFO("ASF_Video_Stream");

        tracks->track_type = TRACK_TYPE_VIDEO;

        /*Skip ImageWidth(4)+ImageHeight(4)+ReservedFlags(1)+formatDataSize(2)*/
        ip_skip(&parser->ip, 11);

        /*Format data size is 32 bits, in the spec its given as 16 bits (the spec is wrong here)*/
        format_data_size             = ip_read_le32(&parser->ip);
        tracks->u.vid.width          = ip_read_le32(&parser->ip);
        tracks->u.vid.height         = ip_read_le32(&parser->ip);
        ip_read_le16(&parser->ip); /*Reserved(2)*/
        tracks->u.vid.bits_per_pixel = ip_read_le16(&parser->ip);
        tracks->codec_tag            = ip_read_le32(&parser->ip);

        /* ImageSize(4)+ HorizPixelPerMeter(4) + VerticlePixelPerMeter(4) +ColorUsedCount(4) + ImportantColorCount(4)*/
        ip_skip(&parser->ip, 20);

        tracks->extra_data = NULL;
        tracks->extra_data_size = format_data_size - 40;

        LOG_INFO("format size   : %u", format_data_size);
        LOG_INFO("Video Width   : %u", tracks->u.vid.width);
        LOG_INFO("Video Height  : %u", tracks->u.vid.height);
        LOG_INFO("bits_per_pixel: %u", tracks->u.vid.bits_per_pixel);
        LOG_INFO("extra_data_length: %u", tracks->extra_data_size);
        LOG_INFO("Video fourcc  : %#x, (%s)", tracks->codec_tag, fourcc_to_str(tracks->codec_tag));

        tracks->extra_data = (uint8_t*)parser_malloc(tracks->extra_data_size + INJECT_STRUCT_B_SIZE);
        if(NULL == tracks->extra_data)
        {
            LOG_ERROR("malloc(%u) failed", tracks->extra_data_size);
            delete_track_info(&tracks);
            LOG_FN_EXIT();
            return ERROR_NOMEM;
        }
        if(ip_read_n_bytes(&parser->ip, tracks->extra_data, tracks->extra_data_size) != tracks->extra_data_size)
        {
            LOG_ERROR("unable to read %u bytes", tracks->extra_data_size);
            /* This will free the tracks info, extra data or any allocations
             * done to this track*/
            delete_track_info(&tracks);
            LOG_FN_EXIT();
            return ERROR_IO;
        }
        tracks->codec_id = find_video_codec_id(tracks->codec_tag);
#ifdef INJECT_STRUCT_B_FRAME_RATE
        if(parser->avg_time_per_frame[tracks->track_id] != 0U)
        {
            tracks->u.vid.frame_rate = 10000000.0f/parser->avg_time_per_frame[tracks->track_id]; 
        }
        else
        {
            tracks->u.vid.frame_rate = 0;
        }
        LOG_INFO("Frame Rate : %lf", tracks->u.vid.frame_rate);        

        /* Adds the struct_b and avg_time_per_frame to the extradata. 
                    * the order of adding it is as below
                    * 0x0000000C(4) - struct_b(12) - avg_time_per_frame (4)
                    * 
                    * Should the start code, struct_b and avg_time_per_frame be in BigEndian/LittleEndian?
                    * 
                    * Implemented both BigEndian And Little Support. Please see below.
                    *                                  
                    * */                   
           if(tracks->codec_id == VIDEO_CODEC_ID_WMV3) /*Simple And main profile*/
           {
               uint32_t code = 0x0000000C;
               uint32_t avg_time_per_frame = 0U;
               unsigned char *ptr_tmp;
               int  idx = 0;
               struct struct_B
               {
                   /*uint32_t level:3;
                                     uint32_t cbr:1;
                                     uint32_t resi:4;
                                     uint32_t hrd_buffer:24; */
                   uint32_t flags;
                   uint32_t hrd_rate;
                   uint32_t frameRate;
               }struct_b;

               memset(&struct_b, 0, sizeof(struct struct_B));

               struct_b.hrd_rate = 0xFFFFFFFF;
               struct_b.flags = 0xFFFFFFFF;
               struct_b.frameRate = (uint32_t) tracks->u.vid.frame_rate;

               if((tracks->u.vid.frame_rate - (struct_b.frameRate*1.0)) > 0.5)
                   struct_b.frameRate++;

               if(0 == struct_b.frameRate)
               {
                   struct_b.frameRate = 0xFFFFFFFF;
               }

               LOG_INFO("$$$$frameRate : %d", struct_b.frameRate);

               if(tracks->extra_data_size > 4)
                   tracks->extra_data_size = 4;

               ptr_tmp = (unsigned char *)&code;
               /*Write the start code in LittleEndian*/
               for(idx = 0; idx < 4; idx++)
               {
                   memcpy(&tracks->extra_data[tracks->extra_data_size], &ptr_tmp[idx], 1);
                   tracks->extra_data_size++;
               }

               /*Write the struct_b into the extraData*/
               memcpy(&tracks->extra_data[tracks->extra_data_size], &struct_b, sizeof(struct struct_B));
               tracks->extra_data_size += sizeof(struct struct_B);

               /*Copy the average time per frame (4 bytes) to codec extra data 
                * Convert it into 32 bits*/
               avg_time_per_frame = (uint32_t)parser->avg_time_per_frame[tracks->track_id];
               if(0 == avg_time_per_frame)
                   avg_time_per_frame = 0xFFFFFFFF;
               memcpy(&tracks->extra_data[tracks->extra_data_size], 
                      &avg_time_per_frame, 
                      4);
               
               tracks->extra_data_size += 4;

               /*add the stop byte 0x80*/
               tracks->extra_data[tracks->extra_data_size] = 0x80;
               tracks->extra_data_size++;

               /*Insert the start code emulaton prevention bytes*/
               {
                   /* 00 00 00 => 00 00 03 00 
                    * 00 00 01 => 00 00 03 01
                    * 00 00 02 => 00 00 03 02
                    * 00 00 03 => 00 00 03 03
                    *
                    * 00 00 00 00 00 => 00 00 03 00 00 03 00
                    * */

                   unsigned char   codec_data[256], *ptr = tracks->extra_data;
                   uint32_t     flag = 0, j = 0;

                   for(idx = 0; idx < tracks->extra_data_size; idx++)
                   {
                       if((flag == 2) && ((ptr[idx] <= 3)))
                       {
                           codec_data[j++] = 0x03;
                           codec_data[j++] = ptr[idx];
                           if(ptr[idx] == 0)
                               flag = 1;
                           else
                               flag = 0;

                       }
                       else if(ptr[idx] == 0)
                       {
                           flag++;
                           codec_data[j++] = ptr[idx];
                       }
                       else 
                       {
                           codec_data[j++] = ptr[idx];
                           flag = 0;
                       }
                   }

                   memcpy(tracks->extra_data, codec_data, j);
                   tracks->extra_data_size = j;
               }
           }
#endif /*INJECT_STRUCT_B_FRAME_RATE*/
    }

    print_track_info(tracks);
    if(parser->tracks != NULL)
    {
        /*Add the current track into track list*/
        tmp_track = parser->tracks;
        while(tmp_track->next != NULL)
        {
            tmp_track = tmp_track->next;
        }
        tmp_track->next = tracks;
    }
    else
    {
        /*This is the first track in the track list*/
        parser->tracks = tracks;
    }

    LOG_FN_EXIT();
    return AV_SUCCESS;
}
#ifdef INJECT_STRUCT_B_FRAME_RATE
static int parseHeaderExtObject(asf_parser_t *parser)
{
    long long end_offset;
    uint32_t ext_data_size;

    LOG_FN_ENTRY();
    /*Skip reserved1(16)+reserved2(2)*/
    ip_skip(&parser->ip, 16+2);
    ext_data_size = ip_read_le32(&parser->ip);

    if(ext_data_size == 0)
    {
        LOG_INFO("Extened header Object has no child Objects");
        return 0;
    }

    end_offset = ip_ftell(&parser->ip) + ext_data_size;
    while(end_offset > ip_ftell(&parser->ip))
    {
        Guid_Object obj;
        obj = get_guid_object(parser);
        if(0 == GuidCompare(&obj.obj_guid, &ASF_Ext_Stream_Object))
        {
            struct track_info_s *tmp_track;
            unsigned long long start_time, end_time;
            uint32_t data_bitrate, stream_number;
            start_time = ip_read_le64(&parser->ip);
            end_time = ip_read_le64(&parser->ip);
            data_bitrate = ip_read_le32(&parser->ip);
            /*Skip BufferSize(4)+InitialBufferFullness(4)+AlternateDataBitRate(4)
             *     AlterNateBufferSize(4)+AlternateInitialBufferFullness(4)+
             *     MaxObjSize(4)+flags(4)*/
            ip_skip(&parser->ip, 28);
            stream_number = ip_read_le16(&parser->ip);

            /*Skip Stream Language Id Index*/
            ip_skip(&parser->ip, 2);

            parser->avg_time_per_frame[stream_number] = ip_read_le64(&parser->ip);

            /*Skip the stream name, language and other stream properties Object*/
            if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
            {
                LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                return ERROR_IO;
            }

            /*Now find the track with track_id = stream_id*/
            tmp_track = parser->tracks;
            while(NULL != tmp_track)
            {
                if(tmp_track->track_id == stream_number)
                {
                    break;
                }
                tmp_track = tmp_track->next;
            }

            if(tmp_track == NULL)
            {
                LOG_ERROR("could not find track with track_id=%d, could be a logical error, please report back with the sample", stream_number);
            }
            else
            {

            }
        }

        if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
            return ERROR_IO;
        }
    }

    return 0;
}
#endif /* INJECT_STRUCT_B_FRAME_RATE */
static int parseSimpleIndexObject(asf_parser_t *parser)
{
    uint32_t i;
	uint32_t actual_entries = 0;
   	long long last_pos = 0;

    LOG_FN_ENTRY();
    if(parser->seekInfo == NULL)
    {
        parser->seekInfo = (asf_seek_info_t *)parser_malloc(sizeof(asf_seek_info_t));
        if(NULL == parser->seekInfo)
        {
            LOG_ERROR("malloc(%u) failed", sizeof(asf_seek_info_t));
            LOG_FN_EXIT();
            return ERROR_NOMEM;
        }
    }
    else
    {
        LOG_ERROR("do we have 2 seek tables in this sample");
        THIS_SHOULD_NOT_HAPPEN();
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    /*Skip FileId*/
    ip_skip(&parser->ip, 16); 
    parser->seekInfo->time_interval = ip_read_le64(&parser->ip);

    /*Skip Packet count*/
    ip_skip(&parser->ip, 4);

    parser->seekInfo->num_entries = ip_read_le32(&parser->ip);

    parser->seekInfo->index_entries = (asf_seek_index_t *)parser_malloc(sizeof(asf_seek_index_t) * parser->seekInfo->num_entries);
    if(NULL == parser->seekInfo->index_entries)
    {
        parser_free(parser->seekInfo);
        parser->seekInfo = NULL;
        LOG_ERROR("malloc(%u) failed", sizeof(uint32_t)*parser->seekInfo->num_entries);
        LOG_FN_EXIT();
        return ERROR_NOMEM; 
    }

    for(i = 0; i < parser->seekInfo->num_entries; i++)
    {
		int32_t packet_number = ip_read_le32(&parser->ip);
    	int64_t pos = parser->data_object.start_offset +50;
		pos += packet_number * parser->filePropertiesObject->max_data_pkt_size; 	
		int64_t index_pts= FFMAX((int64_t)(av_rescale(parser->seekInfo->time_interval, i, 10000) - (int64_t)parser->filePropertiesObject->preroll), 0LL);
        
		if (pos != last_pos) 
		{
			parser->seekInfo->index_entries[actual_entries].timestamp = index_pts;
			parser->seekInfo->index_entries[actual_entries].pos = pos;
	        LOG_ERROR("Entry %u> pts[%u], pos[%u]", i, (uint32_t)index_pts, (uint32_t)pos);
			actual_entries ++;	
		}
        ip_skip(&parser->ip, 2);

		last_pos=pos;
    }
	parser->seekInfo->num_entries = actual_entries;



    LOG_FN_EXIT();
    return AV_SUCCESS;    
}
int  asf_get_hdr(void *p_ctxt, struct parser_hdr_info *hdr)
{
    asf_parser_t *parser = (asf_parser_t *)p_ctxt;
    int ret;
    uint32_t num_objects;
    bool flag = false;
    Guid_Object header_obj, obj;

    LOG_FN_ENTRY();

    ip_seek(&parser->ip, (long long)0, SEEK_SET);

    header_obj = get_guid_object(parser);
    if(0 != GuidCompare(&header_obj.obj_guid, &ASF_Header_Object))
    {
        LOG_ERROR("First Object is not ASF_Header_Object, parsing will be stoped");
        LOG_FN_EXIT();
        return ERROR_IO;
    }

    num_objects = ip_read_le32(&parser->ip);
    LOG_INFO("num_objects : %u", num_objects);
    ip_skip(&parser->ip, 2); /*Skip the 2 reserved bytes*/

    hdr->container_seekable = false;

    while((false == flag) && (ip_ftell(&parser->ip) < header_obj.end_offset))
    {
        obj = get_guid_object(parser);
        if(0 == GuidCompare(&obj.obj_guid, &ASF_File_Properties_Object))
        {

            if(AV_SUCCESS != (ret = parseFilePropertiesObject(parser)))
            {
                LOG_ERROR("parseFilePropertiesObject() failed");
                LOG_FN_EXIT();
                return ret;
            }
        }
        else if(0 == GuidCompare(&obj.obj_guid, &ASF_Stream_Properties_Object))
        {
            if(AV_SUCCESS != (ret = parseStreamPropertiesObject(parser)))
            {
                LOG_ERROR("parseFilePropertiesObject() failed");
                LOG_FN_EXIT();
                return ret;
            }
        }
        else if(0 == GuidCompare(&obj.obj_guid, &ASF_Data_Object))
        {
            flag = true;
            parser->data_object = obj;

            /*Skip FileId*/
            ip_skip(&parser->ip, 16);
            if(parser->filePropertiesObject && (0U ==  parser->filePropertiesObject->data_pkt_count))
            {
                parser->filePropertiesObject->data_pkt_count = ip_read_le64(&parser->ip);
            }
            else
            {
                /*Skip data_pkt_count as we have already read it from filePropertiesObject*/
                ip_skip(&parser->ip, 8);
            }

            ip_skip(&parser->ip, 2); /*Reserved*/
            parser->data_offset = ip_ftell(&parser->ip);
        }
        else if(0 == GuidCompare(&obj.obj_guid, &ASF_Simple_Index_Object))
        {
            parseSimpleIndexObject(parser);
        }
#ifdef INJECT_STRUCT_B_FRAME_RATE
        else if(0 == GuidCompare(&obj.obj_guid, &ASF_Header_Ext_guid))
        {
            if(AV_SUCCESS != (ret = parseHeaderExtObject(parser)))
            {
                LOG_ERROR("parseFilePropertiesObject() failed");
                return ret;
            }
        }
#endif /* INJECT_STRUCT_B_FRAME_RATE */
        else
        {
            LOG_ERROR("Unhandled Obj");
            print_guid_object(obj);
        }

        if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
            LOG_FN_EXIT();
            return ERROR_IO;
        }
    }

    if(flag != true)
    {
        LOG_WARN("data object not found till now, contiue finding it");

        while((false == flag) && (!ip_is_eof(&parser->ip)))
        {
            obj = get_guid_object(parser);
            if(0 == GuidCompare(&obj.obj_guid, &ASF_Data_Object))
            {
                LOG_INFO("Data Object found");
                parser->data_object = obj;
                flag = true;

                /*Skip FileId*/
                ip_skip(&parser->ip, 16);
                if(parser->filePropertiesObject && (0U ==  parser->filePropertiesObject->data_pkt_count))
                {
                    parser->filePropertiesObject->data_pkt_count = ip_read_le64(&parser->ip);
                }
                else
                {
                    /*Skip data_pkt_count as we have already read it from filePropertiesObject*/
                    ip_skip(&parser->ip, 8);
                }

                ip_skip(&parser->ip, 2); /*Reserved*/

                parser->data_offset = ip_ftell(&parser->ip);


                break;
            }
        }
    }
    if(false == flag)
    {
        LOG_ERROR("data Object not found");
        LOG_FN_EXIT();
        return AV_FAILURE;
    }
    else
    {
        /* Some files have a data_object of size 50 (means 0 we if subtract the headers
         * Set the end offset as 0 and try to stop when EOF is reached*/
        if((long long)parser->data_object.obj_size <= 50)
        {
            parser->data_object.end_offset = 0;
        }

        if(ip_content_streamed(&parser->ip))
        {
            hdr->container_seekable = false; /* Since we know that the server doesnt support seek. We are not checking the container capability */
        }
        else
        {
            hdr->container_seekable  = is_asf_seekable(parser);
        }

    }

    if(ip_seek(&parser->ip, parser->data_offset, SEEK_SET) != parser->data_offset)
    {
        LOG_ERROR("unable to seek to data offset: %lli", parser->data_offset);
        LOG_FN_EXIT();
        return AV_FAILURE;
    }


    if(parser->filePropertiesObject->play_duration > parser->filePropertiesObject->preroll)
    {
        hdr->duration = parser->filePropertiesObject->play_duration - parser->filePropertiesObject->preroll;
    }
    else if(parser->filePropertiesObject->send_duration != 0U)
    {
        hdr->duration = parser->filePropertiesObject->send_duration;
    }
    else
    {
        hdr->duration = 0;
        LOG_ERROR(" hdr->duration is zero ");
    }

    hdr->bitrate = parser->filePropertiesObject->max_bitrate;
    hdr->timescale = 1000;
    hdr->tracks = parser->tracks;
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

static uint32_t read_len_on_type(const asf_parser_t *parser, uint8_t type)
{
    uint32_t value = 0;

    if(type)
    {
        switch(type)
        {
            case 1:
                value = ip_read_byte(&parser->ip);
                break;
            case 2:
                value = ip_read_le16(&parser->ip);
                break;
            case 3:
                value = ip_read_le32(&parser->ip);
                break;
            default:
                break;
        }
    }

    return value;
}

int parse_packet_header(const asf_parser_t *parser, uint8_t *flags)
{
    long long cur_offset;
    uint32_t packet_len_so_far = 0;

    LOG_FN_ENTRY();
    LOG_INFO("---parsing new packet------");

    cur_offset = ip_ftell(&parser->ip);
    if(((cur_offset - parser->data_offset) % parser->filePropertiesObject->max_data_pkt_size) != 0)
    {
        /*Go to the start of the next packet*/
        long long tmp;
        LOG_ERROR("Not Start of a packet (((%lli - %lli) %% %u) != 0)", cur_offset, parser->data_offset, parser->filePropertiesObject->max_data_pkt_size);
        tmp = parser->filePropertiesObject->max_data_pkt_size - (cur_offset - parser->data_offset) % parser->filePropertiesObject->max_data_pkt_size;
        ip_skip(&parser->ip, tmp);
    }

    /*Check we past the data_object*/
    if((parser->data_object.end_offset) && (cur_offset >= parser->data_object.end_offset))
    {
        LOG_ERROR("we are past the data object %lli, %lli", cur_offset, parser->data_object.end_offset);
        LOG_FN_EXIT();
        return ERROR_EOF;
    }

    packet_len_so_far++;
    *flags = (uint8_t)ip_read_byte(&parser->ip);
    LOG_INFO("flags: %x", *flags);
    if((*flags) & (uint8_t)0x80)
    {
        /*Error Correction data present, skip it and read the flags*/
        packet_len_so_far += 2;
        ip_skip(&parser->ip, 2);

        packet_len_so_far++;
        *flags = (uint8_t)ip_read_byte(&parser->ip);
    }

    if(ip_is_eof(&parser->ip))
    {
        LOG_ERROR("cur_offset: %lli, end_offset: %lli", cur_offset, parser->data_object.end_offset);
        LOG_FN_EXIT();
        return ERROR_EOF;
    }

    LOG_FN_EXIT();
    return packet_len_so_far;
}

int get_next_packet(asf_parser_t *parser)
{
    uint8_t flags, len_of_type[] = { 0, 1, 2, 4};
    int packet_len_so_far = 0;    

    /*Parse The payload*/
    bool multiple_payload_present;
    uint8_t sequence_type, padding_len_type, packet_len_type;
    uint8_t replicated_len_type, offset_into_media_object_type;
    uint8_t media_object_number_type, stream_number_type;

    uint32_t packet_length, sequence_length, padding_length;
    uint32_t send_time /*PTS*/,  duration /*frame duration*/;


    LOG_FN_ENTRY();

    packet_len_so_far = parse_packet_header(parser, &flags);
    if(packet_len_so_far < 0)
    {
        LOG_ERROR("parse_packet_header() failed with error code : %d", packet_len_so_far);
        LOG_FN_EXIT();
        return packet_len_so_far;
    }

    LOG_INFO("length type flags: %#x", flags);
    multiple_payload_present = (flags & (uint8_t)0x1) ? true : false;

    sequence_type = (flags & (uint8_t)0x6) >> 1;
    CHECK_FOR_NON_COMPLIANCE(sequence_type, 0x00);

    padding_len_type = (flags & (uint8_t)0x18) >> 3;

    packet_len_type = (flags & (uint8_t)0x60) >> 5;
    CHECK_FOR_NON_COMPLIANCE(packet_len_type, 0x00);

    flags = (uint8_t)ip_read_byte(&parser->ip);packet_len_so_far++;

    LOG_INFO("property flags: %#x", flags);

    replicated_len_type = flags & (uint8_t)0x3;
    CHECK_FOR_NON_COMPLIANCE(replicated_len_type, 0x01);

    offset_into_media_object_type = ((flags & (uint8_t)((uint8_t)0x3<<(uint8_t)2)) >> (uint8_t)2);
    CHECK_FOR_NON_COMPLIANCE(offset_into_media_object_type, 0x03);

    media_object_number_type = ((flags & (uint8_t)((uint8_t)0x3<<(uint8_t)4)) >> (uint8_t)4);
    CHECK_FOR_NON_COMPLIANCE(media_object_number_type, 0x01);
    LOG_INFO("media_object_number_type : %u", media_object_number_type);

    stream_number_type = ((flags & (uint8_t)((uint8_t)0x3<<(uint8_t)6)) >> (uint8_t)6);
    CHECK_FOR_NON_COMPLIANCE(stream_number_type, 0x01);

    packet_len_so_far += len_of_type[packet_len_type];
    packet_length = read_len_on_type(parser, packet_len_type);

    packet_len_so_far += len_of_type[sequence_type];
    sequence_length = read_len_on_type(parser, sequence_type);

    packet_len_so_far += len_of_type[padding_len_type];
    padding_length= read_len_on_type(parser, padding_len_type);

    packet_len_so_far+=4;
    send_time = ip_read_le32(&parser->ip);

    packet_len_so_far+=2;
    duration = ip_read_le16(&parser->ip);

    LOG_INFO("packet_length : %u", packet_length);
    LOG_INFO("sequence_length: %u", sequence_length);
    LOG_INFO("padding_length: %u", padding_length);
    LOG_INFO("send_time : %u", send_time);
    LOG_INFO("duration : %u", duration);

    if(false == multiple_payload_present)
    {
        asf_packet_t *packet;
        uint32_t offset_into_media_object, replicated_data_len;
        uint32_t stream_number, media_object_number;
        uint32_t tmp_flags;

        packet_len_so_far += len_of_type[stream_number_type];
        tmp_flags = read_len_on_type(parser, stream_number_type);

        stream_number = tmp_flags & (uint32_t)0x7F;

        packet_len_so_far += len_of_type[media_object_number_type];
        media_object_number = read_len_on_type(parser, media_object_number_type);

        packet = asf_get_packet(parser, stream_number, media_object_number);
        if(NULL == packet)
        {
            LOG_ERROR("asf_get_packet(%u, %u) failed", stream_number, media_object_number);
            LOG_FN_EXIT();
            return ERROR_NOMEM;
        }

        packet->keyFrame = (tmp_flags & (uint32_t)0x80)?true:false;

        packet_len_so_far += len_of_type[offset_into_media_object_type];
        offset_into_media_object = read_len_on_type(parser, offset_into_media_object_type);

        packet_len_so_far += len_of_type[replicated_len_type];
        replicated_data_len = read_len_on_type(parser, replicated_len_type);

        LOG_INFO("Stream_number : %u", packet->stream_number);
        LOG_INFO("media_object_number: %u", packet->media_object_number);
        LOG_INFO("offset_into_media_object: %u", offset_into_media_object);

        if(replicated_data_len >= 8 || (0 == replicated_data_len))
        {
            uint32_t payload_length, bytes_read = 0;

            packet_len_so_far+=4;

            if(replicated_data_len)
            {
                packet->packet_size= ip_read_le32(&parser->ip);
                if(NULL == packet->data)
                {
                    packet->data = (uint8_t*)parser_malloc(packet->packet_size+1);
                    if(NULL == packet->data)
                    {
                        LOG_ERROR("malloc(%u) failed", packet->packet_size);
                        LOG_FN_EXIT();
                        return ERROR_IO;
                    }
                }
                packet_len_so_far+=4;
                packet->presentation_time = ip_read_le32(&parser->ip);
                packet_len_so_far += (replicated_data_len - 8);

                /*Skip the remaining replicated data that we not interested in*/
                ip_skip(&parser->ip, replicated_data_len - 8);
            }

            LOG_INFO("payload_size : %u", packet->packet_size);
            LOG_INFO("presentation_time : %u", packet->presentation_time);

            payload_length = (parser->filePropertiesObject->max_data_pkt_size - packet_len_so_far) - padding_length;
            LOG_INFO("payload_length : %u", payload_length);

            if(0 == packet->current_offset)
            {
                packet->position = ip_ftell(&parser->ip);
            }

            if(packet->current_offset != offset_into_media_object)                
            {
                /*This is possible when we seek to a packet and the first payload
                 * in the packet is a partial payload and part of the prev packet*/
                packet->discarded = true;
            }
            packet->current_offset = payload_length + offset_into_media_object;

            if((offset_into_media_object + payload_length) > packet->packet_size)
            {
                LOG_ERROR("offset: %u, size: %u", (offset_into_media_object + payload_length) , packet->packet_size);
                LOG_ERROR("File is corrupted or Parsing error. Please report back with sample");
                LOG_FN_EXIT();
                return ERROR_INVAL;
            }

            if((bytes_read = ip_read_n_bytes(&parser->ip, &packet->data[offset_into_media_object], payload_length)) != payload_length)
            {
                LOG_ERROR("ip_read_n_bytes(%u) read only %u bytes", payload_length, bytes_read);
                LOG_FN_EXIT();
                return ERROR_IO;
            }
        }
        else if(replicated_data_len == 1)
        {
            uint32_t presentation_time, presentation_time_delta, bytes_read;
            int payload_length = (parser->filePropertiesObject->max_data_pkt_size - packet_len_so_far) - padding_length;
            presentation_time = offset_into_media_object;
            presentation_time_delta = ip_read_byte(&parser->ip);
            payload_length--;

            LOG_INFO("delta: %u, payload_length: %u", presentation_time_delta, payload_length);
            while(payload_length > 0)
            {
                uint32_t packet_size = ip_read_byte(&parser->ip);
                payload_length--;
                if(packet_size == 0)
                {
                    break;
                }
                if(NULL == packet)
                {
                    packet = asf_get_packet(parser, stream_number, -1);
                    if(NULL == packet)
                    {
                        LOG_ERROR("asf_get_packet(%u, %u) failed", stream_number, media_object_number);
                        LOG_FN_EXIT();
                        return ERROR_NOMEM;
                    }
                }
                packet->packet_size = packet_size;
                packet->current_offset = packet_size;
                packet->presentation_time = presentation_time;

                LOG_INFO("packet_length: %u", packet_size);

                presentation_time += presentation_time_delta;

                if(NULL == packet->data)
                {
                    packet->data = (uint8_t*)parser_malloc(packet->packet_size+1);
                    if(NULL == packet->data)
                    {
                        LOG_ERROR("malloc(%u) failed", packet->packet_size);
                        LOG_FN_EXIT();
                        return ERROR_NOMEM;
                    }
                }

                packet->position = ip_ftell(&parser->ip);
                if((bytes_read = ip_read_n_bytes(&parser->ip, packet->data, packet_size)) != packet_size)
                {
                    LOG_ERROR("ip_read_n_bytes(%u) read only %u bytes", packet_size, bytes_read);
                    LOG_FN_EXIT();
                    return ERROR_IO;
                }

                packet = NULL;
                payload_length -= (packet_size);
            }
            ip_skip(&parser->ip, payload_length);
        }
    }
    else
    {
        uint8_t i = 0;
        uint8_t payload_flags, num_payload, payload_len_type;

        packet_len_so_far++;
        payload_flags = ip_read_byte(&parser->ip);
        num_payload = payload_flags & (uint8_t)0x3f;
        payload_len_type = (payload_flags & (uint8_t)0xC0)>>6;
        CHECK_FOR_NON_COMPLIANCE(payload_len_type, 0x02);

        LOG_INFO("num_payload : %u", num_payload);
        LOG_INFO("payload_len_type : %u", payload_len_type);
        for(i = 0; i < num_payload; i++)
        {
            asf_packet_t *packet;
            uint32_t stream_number, media_object_number, offset_into_media_object;
            uint32_t replicated_data_len, bytes_read;
            uint32_t tmp_flags;

            tmp_flags = ip_read_byte(&parser->ip) ;
            LOG_INFO("---Payload Number %u, flags: %#x, stream_number : %u, %lli", i+1, tmp_flags, tmp_flags & 0x7F, ip_ftell(&parser->ip));

            stream_number = tmp_flags & (uint32_t)0x7F;
            media_object_number = read_len_on_type(parser, media_object_number_type);
            offset_into_media_object = read_len_on_type(parser, offset_into_media_object_type);
            replicated_data_len = read_len_on_type(parser, replicated_len_type);

            packet = asf_get_packet(parser, stream_number, media_object_number);
            if(NULL == packet)
            {
                LOG_ERROR("asf_get_packet(%u, %u) failed", stream_number, media_object_number);
                LOG_FN_EXIT();
                return ERROR_NOMEM;
            }

            packet->keyFrame = (tmp_flags & (uint32_t)0x80)?true:false;

            LOG_INFO("stream number : %u", stream_number);
            LOG_INFO("media_object_number : %u", media_object_number);
            LOG_INFO("offset_into_media_object: %u", offset_into_media_object);
            LOG_INFO("replicated_data_len : %u", replicated_data_len);
            if(replicated_data_len >= 8 || (0 == replicated_data_len))
            {
                uint32_t payload_length = 0;

                if(0 != replicated_data_len)
                {
                    packet->packet_size= ip_read_le32(&parser->ip);
                    if(NULL == packet->data)
                    {
                        packet->data = (uint8_t*)parser_malloc(packet->packet_size+1);
                        if(NULL == packet->data)
                        {
                            LOG_ERROR("malloc(%u) failed", packet->packet_size);
                            LOG_FN_EXIT();
                            return ERROR_NOMEM;
                        }
                    }

                    packet->presentation_time = ip_read_le32(&parser->ip);
                    /*Skip the remaining replicated data that we not interested in*/
                    ip_skip(&parser->ip, replicated_data_len - 8);
                }

                payload_length = read_len_on_type(parser, payload_len_type);
                LOG_INFO("presentation time : %u", packet->presentation_time);
                LOG_INFO("payload_len : %u", payload_length);
                LOG_INFO("packet_size : %u", packet->packet_size);

                if(0 == packet->current_offset)
                {
                    packet->position = ip_ftell(&parser->ip);
                }

                if(packet->current_offset != offset_into_media_object)
                {
                    /*This is possible when we seek to a packet and the first payload
                     * in the packet is a partial payload and part of the prev packet*/
                    packet->discarded = true;
                }
                packet->current_offset = payload_length + offset_into_media_object;

                if(offset_into_media_object + payload_length > packet->packet_size)
                {
                    LOG_ERROR("offset: %u, size: %u", (offset_into_media_object + payload_length) , packet->packet_size);
                    LOG_ERROR("File is corrupted or Parsing error. Please report back with sample");
                    LOG_FN_EXIT();
                    return ERROR_INVAL;
                }

                LOG_INFO("reading data %u @ offset: %lli", payload_length, ip_ftell(&parser->ip));
                if((bytes_read = ip_read_n_bytes(&parser->ip, &packet->data[offset_into_media_object], payload_length)) != payload_length)
                {
                    LOG_ERROR("ip_read_n_bytes(%u) read only %u bytes", payload_length, bytes_read);
                    LOG_FN_EXIT();
                    return ERROR_IO;
                }
            }
            else if(replicated_data_len == 1)
            {
                uint32_t presentation_time, presentation_time_delta, payload_length;
                presentation_time = offset_into_media_object;
                presentation_time_delta = ip_read_byte(&parser->ip);
                payload_length = read_len_on_type(parser, payload_len_type);
                LOG_INFO("delta: %u, payload_length: %u", presentation_time_delta, payload_length);
                while(payload_length > 0)
                {
                    uint32_t packet_size = ip_read_byte(&parser->ip);
                    if(packet_size == 0)
                    {
                        payload_length--;
                        break;
                    }
                    if(NULL == packet)
                    {
                        packet = asf_get_packet(parser, stream_number, -1);
                        if(NULL == packet)
                        {
                            LOG_ERROR("asf_get_packet(%u, %u) failed", stream_number, media_object_number);
                            LOG_FN_EXIT();
                            return ERROR_NOMEM;
                        }
                    }
                    packet->packet_size = packet_size;
                    packet->current_offset = packet_size;
                    packet->presentation_time = presentation_time;

                    presentation_time += presentation_time_delta;

                    if(NULL == packet->data)
                    {
                        packet->data = (uint8_t*)parser_malloc(packet->packet_size+1);
                        if(NULL == packet->data)
                        {
                            LOG_ERROR("malloc(%u) failed", packet->packet_size);
                            LOG_FN_EXIT();
                            return ERROR_NOMEM;
                        }
                    }

                    packet->position = ip_ftell(&parser->ip);
                    if((bytes_read = ip_read_n_bytes(&parser->ip, packet->data, packet_size)) != packet_size)
                    {
                        LOG_ERROR("ip_read_n_bytes(%u) read only %u bytes", packet_size, bytes_read);
                        LOG_FN_EXIT();
                        return ERROR_IO;
                    }

                    packet = NULL;
                    payload_length -= (packet_size+1);
                }
                ip_skip(&parser->ip, payload_length);
            }
            else
            {
                THIS_SHOULD_NOT_HAPPEN();
                LOG_ERROR("invalid replicated data len of size : %d. PLease return this sample for Testing", replicated_data_len);
                LOG_ERROR("skipingparser this packet");

                LOG_FN_EXIT();
                /* REVISIT: should we return a success or a failure here? For now we can return success so on the next 
                 * call we can determine the current offset is not packet aligned and we can force align it for now. If this OK?*/
                return AV_SUCCESS;
            }
        }
    }

    ip_skip(&parser->ip, padding_length);

    LOG_INFO(" ");
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

static int check_if_packet_complete(const asf_packet_t  *pkt)
{
    return (pkt->current_offset == pkt->packet_size)? AV_SUCCESS : AV_FAILURE;
}

int  asf_demux(void *p_ctxt, struct media_packet *pkt)
{
    int ret = AV_FAILURE;
    asf_parser_t *parser = (asf_parser_t *)p_ctxt;
    LOG_FN_ENTRY();
    memset(pkt, 0, sizeof(struct media_packet));
    while(true)
    {
        if((parser->packet_list) && (check_if_packet_complete(parser->packet_list) == AV_SUCCESS))
        {
            asf_packet_t *cur_packet = parser->packet_list;
            LOG_INFO("got a complete packet:), stream_number: %u, packet_length : %u", cur_packet->stream_number, parser->packet_list->packet_size);
            cur_packet = parser->packet_list;


            parser->packet_list = cur_packet->next;
            if(NULL == parser->packet_list)
            {
                parser->last_packet = NULL;
            }
            else
            {
                parser->packet_list->prev = NULL;
            }

            if(cur_packet->discarded == true)
            {
                asf_free_packet(cur_packet);
                continue;
            }

            pkt->track_id = cur_packet->stream_number;
            pkt->packet_data = cur_packet->data;
            pkt->packet_size = cur_packet->packet_size;
            pkt->dts = pkt->pts = (cur_packet->presentation_time - parser->filePropertiesObject->preroll);
            pkt->pos = cur_packet->position;
            pkt->flags = cur_packet->keyFrame ? PKT_FLAGS_KEY_FRAME : 0;

            cur_packet->data = NULL;
            asf_free_packet(cur_packet);

            ret = AV_SUCCESS;
            break;
        }
        else
        {
            ret = get_next_packet(parser);
            if(ret != AV_SUCCESS)
            {
                LOG_ERROR("get_next_packet() failed");
                break;
            }
        }
    }
    LOG_FN_EXIT();
    return ret;
}

static void free_packetlist(asf_parser_t *parser)
{
    asf_packet_t *tmp_pkt, *tmp1_pkt;
    tmp_pkt = parser->packet_list;
    while(NULL != tmp_pkt)
    {
        tmp1_pkt = tmp_pkt->next;        
        asf_free_packet(tmp_pkt);
        tmp_pkt = tmp1_pkt;
    }
    parser->packet_list = parser->last_packet = NULL;
    return;
}

int asf_shutdown(void **p_ctxt)
{
    asf_parser_t **parser = (asf_parser_t **)p_ctxt;
    struct track_info_s *tracks, *tmp_track = NULL;

    LOG_FN_ENTRY();
    tracks = (*parser)->tracks;
    while(tracks != NULL)
    {
        tmp_track = tracks->next;
        delete_track_info(&tracks);
        tracks = tmp_track;
    }

    free_packetlist(*parser);

    if((*parser)->seekInfo)
    {
        parser_free((*parser)->seekInfo->index_entries);
        parser_free((*parser)->seekInfo);
    }
    parser_free((*parser)->filePropertiesObject);
    parser_free((*parser));
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

static bool is_asf_seekable(const asf_parser_t *parser)
{

    bool flag = false;
    Guid_Object obj;

    LOG_FN_ENTRY();

    if(parser->seekInfo == NULL)
    {
        if(parser->data_object.end_offset != 0)
        {

            if(ip_seek(&parser->ip, parser->data_object.end_offset, SEEK_SET) != parser->data_object.end_offset)
            {
                LOG_ERROR("ip_seek(%lli) failed. Could be a truncated file!!", parser->data_object.end_offset);
                LOG_FN_EXIT();
                return ERROR_IO;
            }
            while((flag == false) && !ip_is_eof(&parser->ip))
            {
                obj = get_guid_object(parser);
                if(0 == GuidCompare(&obj.obj_guid, &ASF_Simple_Index_Object))
                {
                    flag = true;
                }

                ip_skip(&parser->ip, (long long)obj.obj_size);
            }
        }
    }
    else
    {
        flag = true;
    }

    LOG_FN_EXIT();
    return flag;

}

int  asf_seek(void *p_ctxt, long long milli_second_seek, uint32_t flags)
{
    int returnValue = AV_SUCCESS;
    asf_parser_t *parser = (asf_parser_t *)p_ctxt;
    long long current_offset = ip_ftell(&parser->ip);
	long long seek_offset = 0;
    LOG_FN_ENTRY();

    if(0 == milli_second_seek)
    {
        long long offset = parser->data_object.start_offset +50;
        free_packetlist(parser);

        if(ip_seek(&parser->ip, offset, SEEK_SET) != offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", offset);
            returnValue = AV_FAILURE;
        }
        LOG_FN_EXIT();
        return returnValue;
    }

    if(parser->seekInfo == NULL)
    {
        if(parser->data_object.end_offset != 0)
        {
            bool flag = false;            
            Guid_Object obj;
            if(ip_seek(&parser->ip, parser->data_object.end_offset, SEEK_SET) != parser->data_object.end_offset)
            {
                LOG_ERROR("ip_seek(%lli) failed. Could be a truncated file!!", parser->data_object.end_offset);
                LOG_FN_EXIT();
                return ERROR_IO;        
            }
            while((flag == false) && !ip_is_eof(&parser->ip))
            {
                obj = get_guid_object(parser);
                if(0 == GuidCompare(&obj.obj_guid, &ASF_Simple_Index_Object))
                {
                    flag = true;
                    parseSimpleIndexObject(parser);
                }
                else
                {
                    ip_skip(&parser->ip, (long long)obj.obj_size);
                }
            }
        }
    }

    free_packetlist(parser);
    if(parser->seekInfo != NULL)
    {
		int start, end;
		start = -1;
        end = parser->seekInfo->num_entries-1;
		while (end - start> 1) 
        {
			uint32_t half = (uint32_t)(start + ((uint32_t)(end - start)>>1));
			if (milli_second_seek >= parser->seekInfo->index_entries[half].timestamp)
            {
				start = half;
            }
			else
            {
				end = half;
            }
        }
		seek_offset = (flags & (uint32_t)AVSEEK_FLAG_BACKWARD) ? parser->seekInfo->index_entries[start].pos : parser->seekInfo->index_entries[end].pos;
		LOG_ERROR("seek offset : %lli", seek_offset);
                
        if(ip_seek(&parser->ip, seek_offset, SEEK_SET) != seek_offset)
        {
        	LOG_ERROR("ip_seek(%lli) failed", seek_offset);
            returnValue = AV_FAILURE;
        }
    }
    else
    {
        ip_seek(&parser->ip, current_offset, SEEK_SET);
        returnValue = AV_FAILURE;
    }

    LOG_FN_EXIT();
    return returnValue;
}

/*lint +e534*/
struct av_parser_registry_ctrl_t asf_demux_ctrl =
{
    .mime = {'a','s','f','\0'},
    .probe = asf_probe,
    .init  = asf_init,
    .get_hdr = asf_get_hdr,
    .demux = asf_demux,
    .shutdown = asf_shutdown,
    .seek = asf_seek
};
