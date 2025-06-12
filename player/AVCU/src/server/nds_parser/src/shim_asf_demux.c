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
 *  Author              :  Babu Shanmugam
 *  Originated          :  08, Dec, 2010
 *
 *  Description         :  ASF parser program
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

/*Enable this macro if you dont want input protocol to be used*/
/*#define DONT_USE_IP*/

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

#include "shim_asf_demux.h"

#include "shim_parser_priv.h"

#define SETUP_NEXT_PACKET_INITIAL_DATA(cur_pkt, parser, tmp_data){ \
    unsigned char *_d;int o,l,s; \
    _d = cur_pkt->media_data;o = cur_pkt->media_data_offset;l = cur_pkt->media_len;s=cur_pkt->media_data_str_num; \
    memset(cur_pkt, 0, sizeof(asf_data_packet_t)); \
    if(_d){cur_pkt->media_data = _d;cur_pkt->media_data_offset = o;cur_pkt->media_len = l;cur_pkt->media_data_str_num = s;} \
    if(shim_get_byte(tmp_data) & 0x80){ \
        /*means this is error correction data*/ \
        cur_pkt->error_data_len   = shim_get_byte(tmp_data) & 0x3;  \
        parser->cur_obj.size     = cur_pkt->error_data_len + 2/*For payload hdr*/;   \
        parser->object_status    = OBJECT_STATUS_DATA_ERR_DATA; \
    }else{  \
        /*means this is payload header data, we will reseek to the last byte*/  \
        parser->media_data_read  -= 1;  \
        parser->object_status    = OBJECT_STATUS_DATA_PAYLOAD_HDR;  \
        parser->cur_obj.size     = 2; /*Please see the spec*/   \
    }   \
}


static int parse_asf_header_obj(void *ctxt, unsigned char *data, int data_len);
static int asf_handle_stream_data(asf_parser_t *parser, unsigned char *data, int data_len);
static int asf_get_type_data(const unsigned char *tmp_data, int type);
static int parse_asf_single_data_pl(void *ctxt, unsigned char *data, int data_len);
static int parse_asf_multiple_data_pl(void *ctxt, unsigned char *data, int data_len);
static int parse_asf_data_obj(void *ctxt, unsigned char *data, int data_len);
static long long asf_parser_search_seek_table(const asf_parser_t *parser, unsigned int milli_seconds);
static int asf_parser_seek(void *ctxt, int milli_sec, int track_id);


static int asf_parser_recover_error(void *ctxt, int64_t new_offset);

#define NUM_DATA_PACKETS_VALID(parser)	(parser->num_data_pkts > 0)
/*
 * This Function parses all the Objects in headers Object./
 * */
int parse_asf_header_obj(void *ctxt, unsigned char *data, int data_len)
{
    asf_parser_t *parser = (asf_parser_t *)ctxt;    
    unsigned int num_headers;
    unsigned char *tmp_data = data;
    int retval = 0;
    int num_streams = 0;
    struct stream_list_s{
        asf_stream_t str;
        struct stream_list_s *nxt;
    };
    struct stream_list_s *head, *tail;

    LOG_FN_ENTRY();
    do{
        head = tail = PARSER_MALLOC(sizeof(struct stream_list_s));
        if(!head){
            LOG_ERROR( "Error allocating memory\n");
            retval = -ENOMEM;
            break;
        }
        tail->nxt = NULL;
        num_headers = shim_get_le32(tmp_data)+1; /*Number of header object's*/
        tmp_data += 4; /*Jump the Number of header Objects*/
        /*Compare the reserved bytes*/
        if(shim_get_byte(tmp_data+1) != 0x02){
            LOG_ERROR("the \'reserved\' values are not according to the spec\n");
            retval = -EINVAL;
            break;
        }
        tmp_data += 2;

        while(num_headers-- > 0){
            asf_object_t obj;
            memcpy(&obj.guid, tmp_data, sizeof(obj.guid));
            obj.guid.w1 = shim_get_le32((unsigned char*)&obj.guid.w1);
            obj.size = shim_get_le64(tmp_data+16);

            /*Advance the HEAD as the HeaderId and Size is already read : 24 bytes*/
            tmp_data += sizeof(asf_object_t);

            LOG_INFO( "%d header, obj guid = %#x\n", num_headers, obj.guid.w1);
            /*The w1 of the following objects are unique, hence we can use switch case*/
            switch(obj.guid.w1){
                case ASF_File_Properties_Object:
                    {
                        int64_t tmp_duration = 0;
                        parser->fileSize = shim_get_le64(tmp_data+16);
                        tmp_data += 32; /*file_id(16) + file_size (8) + creation_date(8)*/
                        parser->num_data_pkts  = shim_get_le64(tmp_data);
                        parser->num_data_pkts_pending = parser->num_data_pkts;
                        parser->duration_scaled = shim_get_le64(tmp_data + 8);     /*playduration */
                        /* The actual duration is the play duration. (See Spec)
                         * hence overwrite it only it is zero, and this value is not zero. */
                        tmp_duration = shim_get_le64(tmp_data + 16);    /*send Duration */

                        parser->preroll = shim_get_le64(tmp_data + 24);

                        if(parser->duration_scaled > parser->preroll)
                        {
                        	/* rescale preroll to 100-nonseconds when subtracting */
                            parser->duration_scaled -= (parser->preroll * 10000);
                        }
                        else if(0 != tmp_duration)
                        {
                            parser->duration_scaled = tmp_duration;
                        }
                        tmp_data += 36; /* num_datapackets(8) + duration(8) + send_duration(8) +
                                         * preroll(8) + flags(4)
                                         */
                        parser->min_packet_size = shim_get_le32(tmp_data);
                        parser->max_packet_size = shim_get_le32(tmp_data + 4);
                        if(parser->min_packet_size != parser->max_packet_size)
                        {
                            LOG_ERROR( "min_packet_size is not equal to max_packet_size, Seek might not work as expected");
                        }
                        tmp_data += 8;/* data_packet(4 + 4)*/
                        parser->bitrate = shim_get_le32(tmp_data);
                        tmp_data += 4; /*Advance as the bitRate is Read*/
                        /*
                           LOG_INFO( "Got \'File properties\' header,\n"
                           "           num_datapackets = %lld, bitrate = %d, duration = %lld ns\n"
                           "           min_data_packet_size = %d, max_data_packet_size = %d\n",
                           parser->num_data_pkts, parser->bitrate, parser->duration_scaled/100L,
                           parser->min_packet_size, parser->max_packet_size);*/
                    }
                    break;
#ifdef ENABLE_ALL_OBJECTS
                case ASF_Extended_Content_Description_Object:
                    {
                        int count = shim_get_le16(tmp_data), i;
                        tmp_data += 2;

                        for(i = 0; i < count; i++)
                        {
                            char name[512], value_c[512];
                            int data_type, name_length, value_length;
                            long long value_i;
                            name_length = shim_get_le16(tmp_data);
                            memcpy(name, tmp_data+2, name_length);
                            name[name_length] = 0;
                            tmp_data += 2 + name_length;
                            data_type = shim_get_le16(tmp_data);
                            value_length = shim_get_le16(tmp_data+2);
                            tmp_data += 4;
                            switch(data_type)
                            {
                                case 0x0000: /*STRING*/
                                    memcpy(value_c, tmp_data, value_length);
                                    value_c[value_length]=0;
                                    break;
                                case 0x0001: /*Byte array, used for byte array*/
                                    memcpy(value_c, tmp_data, value_length);
                                    value_c[value_length]=0;
                                    break;
                                case 0x0002:/*BOOL*/
                                case 0x0003:/*DWORD*/
                                    value_i = (long long)shim_get_le32(tmp_data);
                                    break;
                                case 0x0004:/*QWord*/
                                    value_i = shim_get_le64(tmp_data);
                                    break;
                                case 0x0005: /*WORD*/
                                    value_i = shim_get_le16(tmp_data);
                                    break;
                                default:
                                    LOG_ERROR( "Undefined value %#x for data_type", data_type);
                            }
                            tmp_data += value_length;
                        }
                    }
                    break;
                case ASF_Content_Description_Object:
                    {
                        char temp_string[256];
                        int title_len, author_len, copyright_len, desc_len, rating_len;
                        title_len = shim_get_le16(tmp_data);
                        author_len = shim_get_le16(tmp_data+2);
                        copyright_len = shim_get_le16(tmp_data+4);
                        desc_len = shim_get_le16(tmp_data+6);
                        rating_len = shim_get_le16(tmp_data+8);
                        tmp_data += 10;
                        memcpy(temp_string, tmp_data, title_len);
                        tmp_data += title_len;
                        memcpy(temp_string, tmp_data, author_len);
                        tmp_data += author_len;
                        memcpy(temp_string, tmp_data, copyright_len);
                        tmp_data += copyright_len;
                        memcpy(temp_string, tmp_data, desc_len);
                        tmp_data += desc_len;
                        memcpy(temp_string, tmp_data, rating_len);
                        tmp_data += rating_len;
                    }
                    break;
                case ASF_Stream_Bitrate_Properties_Object:
                    {
                        int num_records = shim_get_le16(tmp_data), i;
                        tmp_data += 2;
                        for(i = 0; i < num_records; i++)
                        {
                            int stream_id = shim_get_le16(tmp_data) & 0x007F;
                            int avg_birate = shim_get_le32(tmp_data+2);
                            asf->stream_bitrates[stream_id] = avg_bitrate;
                            tmp_data += 6;
                        }
                    }
                    break;


#endif
                case ASF_Header_Extension_Object:
                    {
                        asf_u64_t size;
                        tmp_data += 22; /*RESERVE(16) + RESERVE(2)+HEADER_EXT_DATA_SIZE(4)*/
                        size = 46; /*GUID(16) + SIZE(8) + RESERVE(16) + RESERVE(2)+HEADER_EXT_DATA_SIZE(4)*/
                        while(size < obj.size)
                        {
                            asf_object_t obj1;
                            memcpy(&obj1.guid, tmp_data, sizeof(obj1.guid));
                            obj1.guid.w1 = shim_get_le32((unsigned char*)&obj1.guid.w1);
                            obj1.size = shim_get_le64(tmp_data+16);
                            tmp_data += sizeof(asf_object_t);
                            size += sizeof(asf_object_t);
                            switch(obj1.guid.w1)
                            {
                                case ASF_Extended_Stream_Properties_Object:
                                    {
                                        uint16_t stream_number;
                                        /*lint -e534 */

                                        /*The return value is not cought as these values
                                         * are not necessary. it is added here only for
                                         * debugging purpose if we want to know what there values stands for*/

                                        shim_get_le64(tmp_data);         /*start time*/
                                        shim_get_le64(tmp_data+ 8);     /*end time*/
                                        shim_get_le32(tmp_data+16);     /*data bitrate*/
                                        shim_get_le32(tmp_data+20);     /*Buffer size*/
                                        shim_get_le32(tmp_data+24);     /*Initial Buffer Fullness*/
                                        shim_get_le32(tmp_data+28);     /*Alternate data bitrate*/
                                        shim_get_le32(tmp_data+32);     /*Alternate buffersize*/
                                        shim_get_le32(tmp_data+36);     /*Alternate Initial Buffer Fullness*/
                                        shim_get_le32(tmp_data+40);     /*Maximum Object Size*/
                                        shim_get_le32(tmp_data+44);     /*Flags*/

                                        /*stream Number*/
                                        stream_number = shim_get_le16(tmp_data+48);     

                                        shim_get_le16(tmp_data+50);     /*Stream Language Id Index*/

                                        /*Average Time per frame*/
                                        parser->avg_time_per_frame[stream_number] =  shim_get_le64(tmp_data+52);

                                        LOG_ERROR("avg_time_per_frame[%d] : %lf", stream_number, 10000000.0f/parser->avg_time_per_frame[stream_number]);
                                        shim_get_le16(tmp_data+60);     /*Stream Name count*/
                                        shim_get_le16(tmp_data+62);     /*Payload Extension System count*/
                                        /*line +e534 */

                                        /*Frame/seconds = 1000/(Average Time per frame)*/
                                        /*
                                         * Stream Names, Payload Extension Systems,
                                         * Optional Stream properties Object
                                         * */
                                    }
                                    break;
                                default:
                                    break;
                            }
                            tmp_data += obj1.size - 24;
                            size += obj1.size;
                        }
                    }
                    break;
                case ASF_Stream_Properties_Object:
                    {
                                                      asf_guid_t stream_type; /*stream GUID*/
                                                      int type_len, error_len;

                                                      memcpy(&stream_type, tmp_data, sizeof(asf_guid_t));
                                                      stream_type.w1 = shim_get_le32((unsigned char*)&stream_type.w1);
                                                      LOG_INFO( "Got \'Stream Properties\' header\n");
                                                      tmp_data += 40; /* stream_type(16) + error_correct_type(16) +
                                                                       * time_offset(8)
                                                                       */
                                                      type_len  = shim_get_le32(tmp_data);
                                                      error_len = shim_get_le32(tmp_data + 4);
                                                      tmp_data  += 8; /*data length*/
                                                      if(num_streams){
                                                          tail->nxt = PARSER_MALLOC(sizeof(struct stream_list_s));
                                                          if(!tail->nxt){
                                                              LOG_ERROR( "Error allocating memory\n");
                                                              retval = -ENOMEM;
                                                              break;
                                                          }
                                                          tail = tail->nxt;
                                                          tail->nxt = NULL;
                                                      }
                                                      tail->str.stream_id = shim_get_le16(tmp_data) & (0x007F);
                                                      tmp_data += 6; /*flags(2) + reserved(4)*/
                                                      if(stream_type.w1 == ASF_Audio_Media){
                                                          unsigned char *aud_data = tmp_data;
                                                          int extra_size = 0;
                                                          tail->str.codec_extra_data = NULL;
                                                          tail->str.codec_tag = shim_get_le16(aud_data);
                                                          tail->str.stream_type = STREAM_TYPE_AUDIO;
                                                          tail->str.audio.num_channels = shim_get_le16(aud_data + 2);
                                                          aud_data += 4;
                                                          tail->str.audio.sample_rate  = shim_get_le32(aud_data);
                                                          tail->str.audio.bitrate = shim_get_le32(aud_data+4)*8;/*Convert it into Bits/seconds*/
                                                          tail->str.audio.block_alignment = shim_get_le16(aud_data+8);
                                                          aud_data += 10; /* sample_rate(4) + avg_num_bytes per sec(4) +
                                                                           * block_alignment(2)
                                                                           */
                                                          tail->str.audio.bps = shim_get_le16(aud_data);
                                                          aud_data += 2;
                                                          tail->str.codec_extra_data_size = extra_size = shim_get_le16(aud_data);
                                                          aud_data += 2;
                                                          /*If this macro is enabled it passes all the entire 
                                                           * waveForamt Structure as extra data insted of the extra data section
                                                           * in the waveFormat Structure for WMA codec's*/
                                                          #ifndef ASF_WAVE_FORMATEX_NOT_USED
                                                          switch(decoder_find_codec(tail->str.codec_tag))
                                                          {
                                                              case    AUDIO_CODEC_ID_WMA_V1:
                                                              case    AUDIO_CODEC_ID_WMA_V2:       
                                                              case    AUDIO_CODEC_ID_WMA_PRO:
                                                              case    AUDIO_CODEC_ID_WMA_LOSSLESS:
                                                              case    AUDIO_CODEC_ID_WMA2:
                                                                  extra_size += 18;
                                                                  tail->str.codec_extra_data_size = extra_size; 
                                                                  aud_data = tmp_data;
                                                                  break;

                                                              default:
                                                                   break;
                                                          }
                                                          #endif                                                         
                                                          if(0 < tail->str.codec_extra_data_size)
                                                          {
                                                              tail->str.codec_extra_data = PARSER_MALLOC(extra_size);
                                                              if(!tail->str.codec_extra_data){
                                                                  LOG_ERROR("Error allocating memory\n");
                                                                  retval = -ENOMEM;
                                                                  break;
                                                              }
                                                              memcpy(tail->str.codec_extra_data, aud_data, extra_size);
                                                          }
                                                          LOG_INFO( "  Audio: stream_id = %d, codec_tag = %#x\n"
                                                                  "         num_channels = %d, sample_rate = %d, bps = %d\n",
                                                                  tail->str.stream_id, tail->str.codec_tag, tail->str.audio.num_channels,
                                                                  tail->str.audio.sample_rate, tail->str.audio.bps);
                                                          parser->num_audio_streams++;
                                                          tail->str.op_writer = parser->os.write_audio;
                                                      }else if(stream_type.w1 == ASF_Video_Media){
                                                          int format_data_size = 0;
                                                          unsigned char *vid_data = tmp_data;
                                                          int extra_size = 0;
                                                          vid_data += 11; /*image_width(4) + image_ht(4) + flags(1) + size(2)*/
                                                          format_data_size = shim_get_le32(vid_data);
                                                          tail->str.video.w = shim_get_le32(vid_data + 4);
                                                          tail->str.video.h = shim_get_le32(vid_data + 8);
                                                          /*2 bytes are reserved */
                                                          tail->str.video.bpp = shim_get_le16(vid_data + 14);
                                                          tail->str.codec_tag = shim_get_le32(vid_data + 16);
                                                          tail->str.stream_type = STREAM_TYPE_VIDEO;
                                                          /*skip the video format data as it is not required*/
                                                          vid_data += 40; /*Please see the spec at section 9.2*/

                                                          tail->str.codec_extra_data = NULL;
                                                          tail->str.codec_extra_data_size = extra_size = format_data_size - 40;
                                                          if(0 < extra_size)
                                                          {
                                tail->str.codec_extra_data = PARSER_MALLOC(extra_size+40); /*+40 as we might add struct_a and struct_b*/
                                                              if(!tail->str.codec_extra_data){
                                                                  LOG_ERROR("Error allocating memory\n");
                                                                  retval = -ENOMEM;
                                                                  break;
                                                              }
                                                              memcpy(tail->str.codec_extra_data, vid_data, extra_size);
                                                          }
                                                          LOG_INFO( "  Video: stream_id = %d, codec_tag = %#x\n"
                                                                  "         width = %d, height = %d, bpp = %d\n",
                                                                  tail->str.stream_id, tail->str.codec_tag, tail->str.video.w,
                                                                  tail->str.video.h, tail->str.video.bpp);
                                                          tail->str.op_writer = parser->os.write_video;
                                                          parser->num_video_streams++;
                                                      }

                                                      tmp_data += (error_len + type_len);
                                                      num_streams++;
                                                      if(retval)break;
                                                  }
                                                  break;
                case ASF_Error_Correction_Object:{
                                                     asf_guid_t err_type;
                                                     int err_data_len = 0;
                                                     memcpy(&err_type, tmp_data, sizeof(asf_guid_t));
                                                     err_type.w1 = shim_get_le32((unsigned char*)&err_type.w1);
                                                     tmp_data += sizeof(asf_guid_t);
                                                     err_data_len = shim_get_le32(tmp_data);
                                                     tmp_data += (4 + err_data_len);
                                                     LOG_INFO( "Got \'Error Correction\' Object\n err_type guid = %#x, err_data_len = %d\n",err_type.w1, err_data_len);
                                                 }
                                                 break;
                default:
                                                 tmp_data += (obj.size - sizeof(asf_object_t));
                                                 break;
            }
            if(retval)break;
        }
        if(retval)break;
        else{
            int i = 0;
            struct stream_list_s *tmp_list;
            int v = 0, a = 0;
            parser->hdr_info = PARSER_MALLOC(sizeof(struct media_hdr_info_s));
            if(!parser->hdr_info){
                LOG_ERROR( "Error allocating memory\n");
                retval = -ENOMEM;
                break;
            }
            memset(parser->hdr_info, 0, sizeof(struct media_hdr_info_s));
            if(0 != parser->num_audio_streams)
            {
                parser->hdr_info->aud_info = PARSER_MALLOC(sizeof(struct media_audio_hdr_info_s)
                        *parser->num_audio_streams);
                if(!parser->hdr_info->aud_info){
                    LOG_ERROR( "Error allocating memory\n");
                    retval = -ENOMEM;
                    break;
                }
                memset(parser->hdr_info->aud_info, 0, sizeof(struct media_audio_hdr_info_s) *parser->num_audio_streams);
            }

            if(0 != parser->num_video_streams)
            {
                parser->hdr_info->vid_info = PARSER_MALLOC(sizeof(struct media_video_hdr_info_s)
                        *parser->num_video_streams);
                if(!parser->hdr_info->vid_info){
                    LOG_ERROR( "Error allocating memory\n");
                    retval = -ENOMEM;
                    break;
                }
                memset( parser->hdr_info->vid_info , 0, (sizeof(struct media_video_hdr_info_s)
                            *parser->num_video_streams));

            }

            parser->streams = PARSER_MALLOC(sizeof(asf_stream_t)*num_streams);
            if(!parser->streams){
                LOG_ERROR( "Error allocating memory\n");
                retval = -ENOMEM;
                break;
            }
            while(head && (num_streams-- > 0)){
                tmp_list = head;
                memcpy((parser->streams + i), &head->str, sizeof(asf_stream_t));
                if(head->str.stream_type == STREAM_TYPE_VIDEO){
                    struct media_video_hdr_info_s *cur_v = &parser->hdr_info->vid_info[v];
                    cur_v->codec_tag = head->str.codec_tag;
                    cur_v->codec_id = decoder_find_codec(head->str.codec_tag);
                    if(parser->avg_time_per_frame[head->str.stream_id] != 0)
                        cur_v->frame_rate = head->str.video.frame_rate = 10000000.0f/parser->avg_time_per_frame[head->str.stream_id]; 
                    else
                        cur_v->frame_rate = 0;
                    LOG_ERROR("Frame Rate : %lf", cur_v->frame_rate);
                    cur_v->height = head->str.video.h;
                    cur_v->bpp = head->str.video.bpp;
                    cur_v->track_id = head->str.stream_id;
                    cur_v->track_name = "";
                    cur_v->width = head->str.video.w;

                    /* Adds the struct_b and avg_time_per_frame to the extradata. 
                     * the order of adding it is as below
                     * 0x0000000C(4) - struct_b(12) - avg_time_per_frame (4)
                     * 
                     * Should the start code, struct_b and avg_time_per_frame be in BigEndian/LittleEndian?
                     * 
                     * Implemented both BigEndian And Little Support. Please see below.
                     *                                  
                     * */
#define WORKAROUND_FOR_CQ1069126
#ifdef WORKAROUND_FOR_CQ1069126                    
                    if(cur_v->codec_id == VIDEO_CODEC_ID_WMV3) /*Simple And main profile*/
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
                        struct_b.frameRate = (uint32_t) cur_v->frame_rate;

                        if((cur_v->frame_rate - (struct_b.frameRate*1.0)) > 0.5)
                            struct_b.frameRate++;

                        if(0 == struct_b.frameRate)
                        {
                            struct_b.frameRate = 0xFFFFFFFF;
                        }

                        LOG_ERROR("$$$$frameRate : %d", struct_b.frameRate);

                        if(head->str.codec_extra_data_size > 4)
                            head->str.codec_extra_data_size = 4;

                        ptr_tmp = (unsigned char *)&code;
                        /*Write the start code in LittleEndian*/
                        for(idx = 0; idx < 4; idx++)
                        {
                            memcpy(&head->str.codec_extra_data[head->str.codec_extra_data_size], &ptr_tmp[idx], 1);
                            head->str.codec_extra_data_size++;
                        }

                        /*Write the struct_b into the extraData*/
                        memcpy(&head->str.codec_extra_data[head->str.codec_extra_data_size], &struct_b, sizeof(struct struct_B));
                        head->str.codec_extra_data_size += sizeof(struct struct_B);

                        /*Copy the average time per frame (4 bytes) to codec extra data 
                         * Convert it into 32 bits*/
                        avg_time_per_frame = (uint32_t)parser->avg_time_per_frame[head->str.stream_id];
                        if(0 == avg_time_per_frame)
                            avg_time_per_frame = 0xFFFFFFFF;
                        memcpy(&head->str.codec_extra_data[head->str.codec_extra_data_size], 
                               &avg_time_per_frame, 
                               4);
                        
                        head->str.codec_extra_data_size += 4;

                        /*add the stop byte 0x80*/
                        head->str.codec_extra_data[head->str.codec_extra_data_size] = 0x80;
                        head->str.codec_extra_data_size++;

                        /*Insert the start code emulaton prevention bytes*/
                        {
                            /* 00 00 00 => 00 00 03 00 
                             * 00 00 01 => 00 00 03 01
                             * 00 00 02 => 00 00 03 02
                             * 00 00 03 => 00 00 03 03
                             *
                             * 00 00 00 00 00 => 00 00 03 00 00 03 00
                             * */

                            unsigned char   codec_data[256], *ptr = head->str.codec_extra_data;
                            uint32_t     flag = 0, j = 0;

                            for(idx = 0; idx < head->str.codec_extra_data_size; idx++)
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

                            memcpy(head->str.codec_extra_data, codec_data, j);
                            head->str.codec_extra_data_size = j;
                        }
                    }
#endif /*WORKAROUND_FOR_CQ1069126*/
                    cur_v->codec_data = (char *)head->str.codec_extra_data;
                    cur_v->codec_data_size = head->str.codec_extra_data_size;
                    cur_v->scale = 0;
                    v++;
                }else if(head->str.stream_type == STREAM_TYPE_AUDIO){
                    struct media_audio_hdr_info_s *cur_a = &parser->hdr_info->aud_info[a];
                    cur_a->channel_count = head->str.audio.num_channels;
                    cur_a->codec_tag = head->str.codec_tag;
                    cur_a->codec_id = decoder_find_codec(head->str.codec_tag);
                    cur_a->sample_size = head->str.audio.bps;
                    cur_a->sample_rate = head->str.audio.sample_rate;
                    cur_a->bitrate = head->str.audio.bitrate;
                    cur_a->channel_count = head->str.audio.num_channels;
                    cur_a->bps = head->str.audio.bps;
                    cur_a->block_alignment = head->str.audio.block_alignment;
                    cur_a->track_id = head->str.stream_id;
                    cur_a->codec_data = (char *)head->str.codec_extra_data;
                    cur_a->codec_data_size = head->str.codec_extra_data_size;
                    cur_a->track_name = "";
                    cur_a->scale = 0;
                    a++;
                }
                i++;
                head = head->nxt;
                PARSER_FREE(tmp_list);
            }
            if(i != (parser->num_audio_streams + parser->num_video_streams)){
                LOG_ERROR( "Something\'s wrong\n");
                retval = -EIO;
                break;
            }
            parser->hdr_info->bit_rate = parser->bitrate;
            /*  duration_scaled is in nsec so convert it into milli second*/
            parser->hdr_info->duration = (parser->duration_scaled/10000);
            parser->hdr_info->media_fourcc = 0x0;
            parser->hdr_info->media_hdr_size = data_len;
            parser->hdr_info->media_hdr_start = 0;
            parser->hdr_info->num_audio_tracks = parser->num_audio_streams;
            parser->hdr_info->num_video_tracks = parser->num_video_streams;
            parser->header_obtained = true;
            LOG_FN_EXIT();
            return 0;
        }
    }while(0);
    LOG_FN_EXIT();
    return retval;
}

static int asf_handle_stream_data(asf_parser_t *parser, unsigned char *data, int data_len){
    int num_streams = parser->num_audio_streams + parser->num_video_streams;
    int loop = 0;
    asf_stream_t *streams = parser->streams;
    asf_data_packet_t *cur_pkt = &parser->cur_data_pkt;
    char *out_buf = (char *)data;    
    int len = data_len;

    LOG_FN_ENTRY();

    while(loop < num_streams){
        if(streams[loop].stream_id == parser->cur_data_pkt.cur_stream_num){
            if(cur_pkt->media_data && (cur_pkt->media_data_str_num == cur_pkt->cur_stream_num)){
                /*LOG_INFO("clubbed payloads, offset = %d, cur_len = %d, meida_len = %d, "
                  "num_data_pkt = %lld\n",
                  cur_pkt->media_data_offset, cur_pkt->media_len, data_len,
                  parser->num_data_pkts - parser->num_data_pkts_pending);
                  */

                if(parser->skip_payload == false)
                {
                    if(cur_pkt->media_data_offset + data_len > cur_pkt->media_len)
                    {
                        /*This should not happen. If control comes here come thing is really wrong.
                         * We have allocated less memory and tring to copy more data into it.
                         * REVISIT: What should be Done?*/
                        LOG_INFO( "\n%d: %d\n", cur_pkt->media_data_offset + data_len, cur_pkt->media_len);
                        data_len = cur_pkt->media_len - cur_pkt->media_data_offset;
                        if(data_len < 0)
                            data_len = 0;
                    }
#ifdef DONT_USE_IP
                    memcpy(cur_pkt->media_data + cur_pkt->media_data_offset, data, data_len);
#else
                    if((*parser->is.read)(parser->is.user_data, (char*)(cur_pkt->media_data + cur_pkt->media_data_offset), data_len) != data_len)
                    {
                       LOG_FN_EXIT();
                       return -EIO;
                    }
#endif
                }

#ifndef DONT_USE_IP
                else                
                {
                    /*line -e704*/
                    /*The return value is not needed here as we cannot confirm
                     * the end offset since we are using seek_cur*/
                    (*parser->is.seek)(parser->is.user_data, (long long)data_len, SEEK_CUR);
                    /*lint +e704*/
                }
#endif
                cur_pkt->media_data_offset += data_len;

                if(cur_pkt->media_data_offset != cur_pkt->media_len)
                {
                    /*LOG_INFO("clubbed payloads, offset = %d, len = %d\n",
                      cur_pkt->media_data_offset, cur_pkt->media_len);*/
                    LOG_FN_EXIT();
                    return 0;
                }else{
                    out_buf = (char *)cur_pkt->media_data;
                    /* Set media data to NULL to make sure this address is not
                     * manipulated on we give to the client */
                    cur_pkt->media_data = NULL;
                    len = cur_pkt->media_len;
                }
            }
            else if(false == parser->skip_payload)
            {
                out_buf = PARSER_MALLOC(len);
                if(out_buf != NULL)
                {
#ifdef DONT_USE_IP
                    memcpy(out_buf, data, len);
#else
                    if((*parser->is.read)(parser->is.user_data, out_buf, len) != len)
                    {
                        LOG_ERROR("read(%u) failed", len);
                        PARSER_FREE(out_buf);
                        LOG_FN_EXIT();
                        return -EIO;
                    }
#endif
                }
                else
                {
                    LOG_INFO( "PARSER_MALLOC failed");
                    LOG_FN_EXIT();
                    return -ENOMEM;
                }
            }

#ifndef DONT_USE_IP
            else if(true == parser->skip_payload)
            {
                (*parser->is.seek)(parser->is.user_data, ((int64_t)data_len), SEEK_CUR);
            }
#endif
            if(streams[loop].op_writer && (parser->skip_payload == false) && (NULL != out_buf)){
                if(streams[loop].stream_type == STREAM_TYPE_AUDIO)
                {
                    /* If its a audio packet then set it as keyFrame.
                     * REVISIT: Is the above assumption correct?*/
                    cur_pkt->keyFrame = true;
                }



                LOG_INFO("dts = %d, preroll = %lli, send_time = %d, duration = %d\n",
                        cur_pkt->dts, parser->preroll,
                        cur_pkt->send_time,
                        cur_pkt->duration);

               streams[loop].op_writer(parser->os.user_data, streams[loop].stream_id, out_buf, len, 
                            (long long)(-1), /*cur_pkt->dts, return dts as PTS - accuracy flag will be handled by AVCU */
                            ((int64_t)(cur_pkt->dts - parser->preroll)),
                            (cur_pkt->keyFrame ? FLAGS_KEY_FRAME : 0));
                cur_pkt->dts += cur_pkt->dts_delta;
                /*Since this data now belongs to client, its the client responsibily to free it.*/
                out_buf = NULL;
            }
            if((NULL != out_buf) && (false == parser->skip_payload))
            {
                /*This should not happen!!!. So lets free it ourself.*/
                PARSER_FREE(out_buf);
            }
            break;
        }
        loop++;
    }
    if(cur_pkt->media_data){
        if((0 == cur_pkt->media_data_offset) || (cur_pkt->media_data_offset == cur_pkt->media_len)){
            PARSER_FREE(cur_pkt->media_data);
            cur_pkt->media_data = NULL;
            cur_pkt->media_data_offset = 0;
            cur_pkt->media_len = 0;
        }
    }else{
        cur_pkt->media_len = 0;
        cur_pkt->media_data_offset = 0;
        cur_pkt->media_len = 0;
    }
    if(loop == num_streams){
        loop = 0;
        LOG_INFO( ">>Error unidentified stream num = %d, data_len = %d, off = %lld , num_data_pkts_pending = %lld\n"
                "                    data = , %d\n",
                parser->cur_data_pkt.cur_stream_num, num_streams/*len*/, parser->media_data_read, parser->num_data_pkts_pending,
                num_streams);
        while(loop < num_streams)
        {
            LOG_INFO( "stream[%d].id = %d, passed id = %d\n", loop,
                    streams[loop].stream_id, parser->cur_data_pkt.cur_stream_num);
            loop++;
        }
#ifndef DONT_USE_IP
        (*parser->is.seek)(parser->is.user_data, ((int64_t)data_len), SEEK_CUR);
#endif
    }
    LOG_FN_EXIT();
    return 0;
}

int asf_get_type_data(const unsigned char *tmp_data, int type){
    switch(type){
        case 1:
            return (int)shim_get_byte(tmp_data);
        case 2:
            return (int)shim_get_le16(tmp_data);
        case 3:
        case 4:
            return (int)shim_get_le32(tmp_data);
        default:
            break;
    }
    return 0;
}

int parse_asf_single_data_pl(void *ctxt, unsigned char *data_s, int data_len){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    unsigned char *tmp_data = data_s;
    int retval = 0;
    int sub_len;
    asf_data_packet_t *cur_pkt = &parser->cur_data_pkt;
    unsigned int msb_byte_len = (NUM_DATA_PACKETS_VALID(parser) && (parser->num_data_pkts_pending < 1)) ? 0 : 1;
#ifndef DONT_USE_IP
    unsigned char data[16];
#endif
    LOG_FN_ENTRY();
    switch(parser->object_status)
    {
        case OBJECT_STATUS_DATA_PAYLOAD_DATA:{
                                                 parser->cur_obj.size  = 1 /*Stream number */ +
                                                     cur_pkt->media_obj_num_len_type +
                                                     cur_pkt->off_media_obj_len_type +
                                                     cur_pkt->repl_data_len_type;
                                                 parser->object_status = OBJECT_STATUS_DATA_PACKET_HDR;

                                             }
                                             break;
        case OBJECT_STATUS_DATA_PACKET_HDR:{
                                               int offset;
                                               cur_pkt->cur_stream_num = shim_get_byte(tmp_data) & 0x7F;
                                               cur_pkt->keyFrame       = (shim_get_byte(tmp_data) & 0x80) ? true : false;

                                               tmp_data                      += (1 + cur_pkt->media_obj_num_len_type);
                                               offset                        =  asf_get_type_data(tmp_data, cur_pkt->off_media_obj_len_type);
                                               tmp_data                      += cur_pkt->off_media_obj_len_type;

                                               cur_pkt->repl_data_len = asf_get_type_data(tmp_data, cur_pkt->repl_data_len_type);

                                               parser->skip_payload = false;
                                               /* Check whether if the our offset has changed with the packet
                                                * offset. If it has then see what to do*/
                                               if(offset != cur_pkt->media_data_offset)
                                               {
                                                   if(cur_pkt->repl_data_len == 1)
                                                   {
                                                       /* repl_data_len is 1 then media_data_offset is the dts value.
                                                        * So there is no need to skip this payload*/
                                                       cur_pkt->media_data_offset = offset;
                                                   }
                                                   else if(offset != 0)
                                                   {
                                                       /* If the offset is not 0, means we have skipped a few objects.
                                                        * Then can happen when we seek. So skip this payload*/
                                                       cur_pkt->media_data_offset = 0;
                                                       parser->skip_payload = true;
                                                       if(cur_pkt->media_data != NULL)
                                                       {
                                                           cur_pkt->media_data = NULL;
                                                           PARSER_FREE(cur_pkt->media_data);
                                                           cur_pkt->media_data = NULL;
                                                       }
                                                       cur_pkt->media_data = NULL;

                                                   }
                                               }

                                               parser->cur_obj.size = (cur_pkt->packet_len?cur_pkt->packet_len:
                                                       parser->max_packet_size) +
                                                   msb_byte_len /*For the first byte of the next packet*/;
                                               parser->cur_obj.size -= (cur_pkt->repl_data_len_type +
                                                       cur_pkt->off_media_obj_len_type +
                                                       cur_pkt->media_obj_num_len_type +
                                                       1 /*Stream number*/ +
                                                       cur_pkt->padding_len_type +
                                                       cur_pkt->sequence_len_type +
                                                       cur_pkt->packet_len_type +
                                                       8 /*duration (2) + send time (4) + flags(2)*/
                                                       + (cur_pkt->error_data_len?
                                                           (cur_pkt->error_data_len + 1):0)
                                                       );

                                               parser->dont_read = true;
                                               parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA;

                                               break;
                                           }
        case OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED:{
                                                           int cur_sub_len = cur_pkt->media_len;
                                                           if((retval = asf_handle_stream_data(parser, tmp_data, cur_pkt->media_len)) < 0)
                                                           {
                                                               break;
                                                           }
                                                           cur_pkt->media_len = cur_sub_len;
#ifdef DONT_USE_IP
                                                           tmp_data += cur_pkt->media_len; /*The current sub data*/
#endif
                                                           LOG_INFO( "-- compressed - (sing) - payl_len = %d, media_len = %d\n",
                                                                   cur_pkt->payload_len, cur_pkt->media_len);
                                                           if(cur_pkt->payload_len == (cur_pkt->media_len + 1)){
                                                               if(NUM_DATA_PACKETS_VALID(parser))
                                                               {
                                                                   /*Means this is the last sub packet, include the msb_byte_len*/
                                                                   parser->num_data_pkts_pending--;
                                                                   if(parser->num_data_pkts_pending == 0){
                                                                       break;
                                                                   }
                                                               }
#ifndef DONT_USE_IP
                                                               if ((*parser->is.read)(parser->is.user_data, (char*)data, 1) != 1)
                                                               {
                                                                   LOG_FN_EXIT();
                                                                   return -EIO;
                                                               }
                                                               tmp_data = data;
#endif
                                                               SETUP_NEXT_PACKET_INITIAL_DATA(cur_pkt, parser, tmp_data);
                                                               break;
                                                           }else{
#ifndef DONT_USE_IP
                                                               tmp_data = data;
                                                               if ((*parser->is.read)(parser->is.user_data, (char*)tmp_data, 1) != 1)
                                                               {
                                                                   LOG_FN_EXIT();
                                                                   return -EIO;
                                                               }
#endif
                                                               cur_pkt->payload_len -= (cur_pkt->media_len + 1);
                                                               cur_pkt->media_len = shim_get_byte(tmp_data);
                                                               if(cur_pkt->payload_len == (cur_pkt->media_len + 1)){
                                                                   /*Means this is the last sub packet, include the msb_byte_len*/

                                                                   parser->cur_obj.size = cur_pkt->media_len ;
                                                                   parser->dont_read = true;
                                                                   break;
                                                               }

                                                               parser->cur_obj.size = cur_pkt->media_len + 1; /*1 - for the length of the next sub packet*/
                                                               parser->dont_read = true;
                                                               parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED;
                                                           }
                                                       }
                                                       break;
        case OBJECT_STATUS_DATA_PACKET_DATA:
                                                       {
                                                           int tmp_len = (parser->cur_obj.size - (msb_byte_len + cur_pkt->repl_data_len + cur_pkt->padding_len));
                                                           int media_len = 0;
                                                           if(cur_pkt->repl_data_len){
                                                               if(cur_pkt->repl_data_len >= 8){/*len (4) + dts (4)*/

#ifndef DONT_USE_IP
                                                                   if ((*parser->is.read)(parser->is.user_data, (char*)data, 8) != 8)
                                                                   {
                                                                       LOG_FN_EXIT();
                                                                       return -EIO;
                                                                   }
                                                                   tmp_data = data;
#endif
                                                                   media_len = shim_get_le32(tmp_data);
                                                                   cur_pkt->dts = shim_get_le32(tmp_data+4);

                                                                   if(!cur_pkt->media_len || cur_pkt->media_data_str_num == cur_pkt->cur_stream_num)
                                                                       cur_pkt->media_len = media_len;
                                                                   LOG_INFO( "(sing) - media_len = %d, payl_len = %d, cur_str_num = %d, "
                                                                           "med_str_num = %d\n",
                                                                           cur_pkt->media_len, cur_pkt->payload_len, cur_pkt->cur_stream_num,
                                                                           cur_pkt->media_data_str_num);
                                                                   if((media_len != tmp_len) && (!cur_pkt->media_data)){

                                                                       cur_pkt->media_data = PARSER_MALLOC(cur_pkt->media_len);
                                                                       if(cur_pkt->media_data == NULL)
                                                                       {
                                                                           retval = -ENOMEM;
                                                                           break;
                                                                       }
                                                                       cur_pkt->media_data_offset = 0;
                                                                       cur_pkt->media_data_str_num = cur_pkt->cur_stream_num;
                                                                       LOG_INFO( "(sing) - start of clubbed payloads, media_len = %d, payl_len = %d\n",
                                                                               cur_pkt->media_len, cur_pkt->payload_len);
                                                                   }
#ifdef DONT_USE_IP
                                                                   tmp_data += cur_pkt->repl_data_len;
#else
                                                                   (*parser->is.seek)(parser->is.user_data, (int64_t)(cur_pkt->repl_data_len - 8), SEEK_CUR);
#endif

                                                               }else if(cur_pkt->repl_data_len == 1){
                                                                   sub_len = 0;
#ifdef DONT_USE_IP
                                                                   cur_pkt->dts_delta = shim_get_byte(tmp_data);
                                                                   tmp_data += 1; /*presentation_time_delta*/
#else

                                                                   if ((*parser->is.read)(parser->is.user_data, (char*)&cur_pkt->dts_delta, 1) != 1)
                                                                   {
                                                                       LOG_FN_EXIT();
                                                                       return -EIO;
                                                                   }
#endif
                                                                   /*in case of compressed payload there is no media data offset*/
                                                                   cur_pkt->dts = cur_pkt->media_data_offset;
                                                                   cur_pkt->media_data_offset = 0;

                                                                   cur_pkt->payload_len = tmp_len;
#ifndef DONT_USE_IP
                                                                   tmp_data = (unsigned char *)&sub_len;
                                                                   if ((*parser->is.read)(parser->is.user_data, (char*)tmp_data, 1) != 1)
                                                                   {
                                                                       LOG_FN_EXIT();
                                                                       return -EIO;
                                                                   }
#endif
                                                                   sub_len = shim_get_byte(tmp_data);
                                                                   tmp_data++;

                                                                   if((retval = asf_handle_stream_data(parser, tmp_data, sub_len)) < 0)
                                                                   {
                                                                       break;
                                                                   }
#ifdef DONT_USE_IP
                                                                   tmp_data += sub_len; /*First sub data*/
#endif
                                                                   cur_pkt->payload_len -= (sub_len + 1);
                                                                   if(!cur_pkt->payload_len){
                                                                       GOTO NEXT_PACKET;
                                                                   }
#ifndef DONT_USE_IP
                                                                   tmp_data = (unsigned char *)&sub_len;
                                                                   if ((*parser->is.read)(parser->is.user_data, (char*)tmp_data, 1) != 1)
                                                                   {
                                                                       LOG_FN_EXIT();
                                                                       return -EIO;
                                                                   }
#endif
                                                                   sub_len = shim_get_byte(tmp_data); /*next sub data*/
                                                                   cur_pkt->media_len = sub_len;
                                                                   parser->media_data_read -= (cur_pkt->payload_len);
                                                                   if(cur_pkt->payload_len == (cur_pkt->media_len + 1)){
                                                                       /*Means this is the last sub packet, include the msb_byte_len*/
                                                                       parser->cur_obj.size = cur_pkt->media_len + msb_byte_len;
                                                                       parser->dont_read = true;
                                                                       parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED;
                                                                       break;
                                                                   }else{
                                                                       parser->cur_obj.size = cur_pkt->media_len + 1; /*1 - for the length of the next sub packet*/
                                                                       parser->dont_read = true;
                                                                       parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED;
                                                                       break;
                                                                   }
                                                               }
#ifdef DONT_USE_IP
                                                               else
                                                               {
                                                                   tmp_data += cur_pkt->repl_data_len;
                                                               }
#endif
                                                           }
                                                           if((retval = asf_handle_stream_data(parser, tmp_data, tmp_len)) < 0)
                                                           {
                                                               break;
                                                           }


#ifdef DONT_USE_IP
                                                           tmp_data += tmp_len;
#endif
NEXT_PACKET:
#ifdef DONT_USE_IP
                                                           tmp_data += cur_pkt->padding_len;
#else
                                                           if(cur_pkt->padding_len > 0)
                                                               (*parser->is.seek)(parser->is.user_data, (int64_t)cur_pkt->padding_len, SEEK_CUR);
#endif
                                                           if(NUM_DATA_PACKETS_VALID(parser))
                                                           {
                                                               parser->num_data_pkts_pending--;
                                                               LOG_INFO( "Number of data packets (single) = %d\n", parser->num_data_pkts_pending);
                                                               if(parser->num_data_pkts_pending == 0){
                                                                   break;
                                                               }
                                                           }
                                                           {

#ifndef DONT_USE_IP
                                                               if ((*parser->is.read)(parser->is.user_data, (char*)data, 1) != 1)
                                                               {
                                                                   LOG_FN_EXIT();
                                                                   return -EIO;
                                                               }
                                                               tmp_data = data;
#endif

                                                               SETUP_NEXT_PACKET_INITIAL_DATA(cur_pkt, parser, tmp_data);
                                                           }
                                                       }
                                                       break;
        default:
                                                       LOG_ERROR( "There is a problem here, unexpected case\n");
                                                       retval = -EINVAL;
                                                       break;
    }
    LOG_FN_EXIT();
    return retval;
}

int parse_asf_multiple_data_pl(void *ctxt, unsigned char *data_m, int data_len){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    unsigned char *tmp_data = data_m;
    int retval = 0;
    asf_data_packet_t *cur_pkt = &parser->cur_data_pkt;
    unsigned char data_type_len[] = {0, 1, 2, 4};
    unsigned int msb_byte_len = (NUM_DATA_PACKETS_VALID(parser) && (parser->num_data_pkts_pending < 1)) ? 0 : 1;
#ifndef DONT_USE_IP
    unsigned char data;
    unsigned char d;
#endif

    LOG_FN_ENTRY();
    switch(parser->object_status){
        case OBJECT_STATUS_DATA_PAYLOAD_DATA:{
                                                 cur_pkt->num_payloads_pending = shim_get_byte(tmp_data) & 0x3F;
                                                 cur_pkt->payload_len_type     = data_type_len[(shim_get_byte(tmp_data) & 0xC0) >> 6];
                                                 parser->cur_obj.size          = 1 + cur_pkt->media_obj_num_len_type +
                                                     cur_pkt->off_media_obj_len_type +
                                                     (cur_pkt->repl_data_len_type?
                                                      cur_pkt->repl_data_len_type:
                                                      cur_pkt->payload_len_type);
                                                 parser->object_status         = OBJECT_STATUS_DATA_PACKET_HDR;
                                                 LOG_INFO( "num payloads = %d, payload_len_type = %d\n",
                                                         cur_pkt->num_payloads_pending, cur_pkt->payload_len_type);

                                                 break;
                                             }
        case OBJECT_STATUS_DATA_PACKET_HDR:{
                                                 int offset = 0;
                                                 cur_pkt->cur_stream_num       = (shim_get_byte(tmp_data) & 0x7F);
                                                 cur_pkt->keyFrame             = ((shim_get_byte(tmp_data) & 0x80) == 0x80) ? true : false;
                                                 tmp_data                      += (1 + cur_pkt->media_obj_num_len_type);
                                                 offset                        =  asf_get_type_data(tmp_data, cur_pkt->off_media_obj_len_type);
                                                 tmp_data                      += cur_pkt->off_media_obj_len_type;
                                                 LOG_INFO( "current stream number = %d\n", cur_pkt->cur_stream_num);

                                                 if(cur_pkt->repl_data_len_type){
                                                     cur_pkt->repl_data_len = asf_get_type_data(tmp_data,
                                                             cur_pkt->repl_data_len_type);
                                                     parser->cur_obj.size   = cur_pkt->repl_data_len +
                                                         cur_pkt->payload_len_type;
                                                     parser->object_status  = OBJECT_STATUS_DATA_PACKET_EXHDR;


                                                     parser->skip_payload = false;
                                                     if(offset != cur_pkt->media_data_offset)
                                                     {
                                                         if(cur_pkt->repl_data_len == 1)
                                                         {
                                                             /* repl_data_len is 1 then media_data_offset is the dts value.
                                                              * So there is no need to skip this payload*/
                                                             cur_pkt->media_data_offset = offset;
                                                         }
                                                         else if(offset != 0)
                                                         {
                                                             /* If the offset is not 0, means we in between a object.
                                                              * So skip this payload*/
                                                             cur_pkt->media_data_offset = 0;
                                                             parser->skip_payload = true;
                                                             if(cur_pkt->media_data != NULL)
                                                             {
                                                                 PARSER_FREE(cur_pkt->media_data);
                                                                 cur_pkt->media_data = NULL;
                                                                 cur_pkt->media_data = false;
                                                             }
                                                         }
                                                     }
                                                     else if(offset == 0)
                                                     {
                                                         cur_pkt->media_data_str_num = cur_pkt->cur_stream_num;
                                                     }
                                                     break;
                                                 }                                                 
                                             }
                                             /* FALLTHRU */
        case OBJECT_STATUS_DATA_PACKET_EXHDR:{
                                                 int media_len = 0;

                                                 if(cur_pkt->repl_data_len){
                                                     if(cur_pkt->repl_data_len >= 8){/*len (4) + dts (4)*/
                                                         media_len = shim_get_le32(tmp_data);
                                                         cur_pkt->dts = shim_get_le32(tmp_data+4);
                                                         if(!cur_pkt->media_len || cur_pkt->media_data_str_num == cur_pkt->cur_stream_num)
                                                             cur_pkt->media_len = media_len;
                                                     }
                                                     else if(cur_pkt->repl_data_len == 1)
                                                     {
                                                         cur_pkt->dts = cur_pkt->media_data_offset;
                                                         cur_pkt->media_data_offset = 0;
                                                         cur_pkt->dts_delta = shim_get_byte(tmp_data);
                                                     }

                                                     tmp_data += cur_pkt->repl_data_len;
                                                 }

                                                 parser->object_status  = OBJECT_STATUS_DATA_PACKET_DATA;
                                                 cur_pkt->payload_len   = asf_get_type_data(tmp_data,
                                                         cur_pkt->payload_len_type);
                                                 if(cur_pkt->repl_data_len >= 8){
                                                     LOG_INFO( "(mult) - media_len = %d, payl_len = %d, cur_str_num = %d, med_str_num = %d\n",
                                                             cur_pkt->media_len, cur_pkt->payload_len, cur_pkt->cur_stream_num,
                                                             cur_pkt->media_data_str_num);
                                                     if((media_len != cur_pkt->payload_len) && (!cur_pkt->media_data)){
                                                         if(parser->skip_payload == false)
                                                         {
                                                             cur_pkt->media_data = PARSER_MALLOC(cur_pkt->media_len);
                                                             if(cur_pkt->media_data == NULL)
                                                             {
                                                                 retval = -ENOMEM;
                                                                 break;
                                                             }
                                                         }
                                                         cur_pkt->media_data_offset = 0;
                                                         cur_pkt->media_data_str_num = cur_pkt->cur_stream_num;
                                                         /*printf("(mult) - start of clubbed payloads, media_len = %d, payl_len = %d\n",
                                                           cur_pkt->media_len, cur_pkt->payload_len);*/
                                                     }
                                                 }
                                                 /*LOG_INFO("remaining num of payload = %d\n",
                                                   cur_pkt->num_payloads_pending);*/
                                                 if(cur_pkt->num_payloads_pending == 1){
                                                     cur_pkt->payload_len += cur_pkt->padding_len +
                                                         msb_byte_len /*We will check the MSB in this byte*/;
                                                 }

                                                 parser->cur_obj.size   = cur_pkt->payload_len;
                                                 parser->dont_read = true;
                                             }
                                             break;
        case OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED:{
                                                           int cur_sub_len = cur_pkt->media_len;
                                                           int payld_len = cur_pkt->payload_len;

                                                           if(cur_pkt->num_payloads_pending == 1){
                                                               /*This could have the padding byte and the msb_len_byte*/
                                                               payld_len -= (msb_byte_len + cur_pkt->padding_len);
                                                           }
                                                           if((retval = asf_handle_stream_data(parser, tmp_data, cur_pkt->media_len)) < 0)
                                                           {
                                                               break;
                                                           }

                                                           cur_pkt->media_len = cur_sub_len;

#ifdef DONT_USE_IP
                                                           tmp_data += cur_pkt->media_len; /*The current sub data*/
#endif
                                                           /*printf("-- compressed - (mult) - payl_len = %d, media_len = %d, data_len = %d\n",
                                                             payld_len, cur_pkt->media_len, data_len);*/
                                                           if(payld_len == (cur_pkt->media_len + 1)){
                                                               /*Means this is the last sub packet, include the msb_byte_len*/
                                                               cur_pkt->num_payloads_pending--;
                                                               if(cur_pkt->num_payloads_pending == 0){
                                                                   if(NUM_DATA_PACKETS_VALID(parser))
                                                                   {
                                                                       parser->num_data_pkts_pending--;
                                                                       if(parser->num_data_pkts_pending == 0){
                                                                           break;
                                                                       }
                                                                   }
#ifdef DONT_USE_IP
                                                                   tmp_data += cur_pkt->padding_len;
#else

                                                                   (*parser->is.seek)(parser->is.user_data, (int64_t)cur_pkt->padding_len, SEEK_CUR);
                                                                   if ((*parser->is.read)(parser->is.user_data, (char*)&data, 1) != 1)
                                                                   {
                                                                       LOG_FN_EXIT();
                                                                       return -EIO;
                                                                   }
                                                                   tmp_data = (unsigned char*)&data;
#endif
                                                                   SETUP_NEXT_PACKET_INITIAL_DATA(cur_pkt, parser, tmp_data);
                                                               }else if(cur_pkt->num_payloads_pending > 0){
                                                                   parser->cur_obj.size          = 1 + cur_pkt->media_obj_num_len_type +
                                                                       cur_pkt->off_media_obj_len_type +
                                                                       (cur_pkt->repl_data_len_type?
                                                                        cur_pkt->repl_data_len_type:
                                                                        cur_pkt->payload_len_type);
                                                                   parser->object_status         = OBJECT_STATUS_DATA_PACKET_HDR;

                                                                   cur_pkt->media_len = 0;
                                                               }

                                                               break;
                                                           }else{
                                                               payld_len -= (cur_pkt->media_len + 1);
                                                               cur_pkt->payload_len -= (cur_pkt->media_len + 1);

#ifndef DONT_USE_IP
                                                               tmp_data = &d;
                                                               if ((*parser->is.read)(parser->is.user_data, (char*)tmp_data, 1) != 1)
                                                               {
                                                                   LOG_FN_EXIT();
                                                                   return -EIO;
                                                               }
#endif
                                                               cur_pkt->media_len = shim_get_byte(tmp_data);

                                                               /*printf("-- compressed - (mult) - next sub payl_len = %d, media_len = %d, padd len = %d\n",
                                                                 payld_len, cur_pkt->media_len, cur_pkt->padding_len);
                                                                 */
                                                               if(payld_len == (cur_pkt->media_len + 1)){
                                                                   parser->cur_obj.size = cur_pkt->media_len;
                                                                   /*Means this is the last sub packet, include the msb_byte_len*/

                                                                   parser->dont_read = true;
                                                                   break;
                                                               }else{
                                                                   parser->cur_obj.size = cur_pkt->media_len + 1; /*1 - for the length of the next sub packet*/
                                                                   parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED;
                                                                   parser->dont_read = true;
                                                               }
                                                           }
                                                       }
                                                       break;

        case OBJECT_STATUS_DATA_PACKET_DATA:{
                                                /*Now we have the data here, do whatever you want*/
                                                if(cur_pkt->repl_data_len == 1){
                                                    /*Means this packet has multiple payloads, compressed*/
                                                    int payld_len = cur_pkt->payload_len, media_len;
#ifndef DONT_USE_IP
                                                    tmp_data = &d;
                                                    if ((*parser->is.read)(parser->is.user_data, (char*)tmp_data, 1) != 1)
                                                    {
                                                        LOG_FN_EXIT();
                                                        return -EIO;
                                                    }
#endif
                                                    media_len = shim_get_byte(tmp_data);
                                                    tmp_data++;

                                                    if(cur_pkt->num_payloads_pending == 1){
                                                        /*This could have the padding byte and the msb_len_byte*/
                                                        payld_len -= (cur_pkt->padding_len +
                                                                msb_byte_len);
                                                        data_len = 0;
                                                    }

                                                    /*printf("(mult) - first packet - sub len = %d, payload_len = %d, media_data_read = %lld\n",
                                                      media_len, payld_len, parser->media_data_read);
                                                      */
                                                    if((retval = asf_handle_stream_data(parser, tmp_data, media_len)) < 0)
                                                    {
                                                        break;
                                                    }

                                                    cur_pkt->media_len = media_len;

#ifdef DONT_USE_IP
                                                    tmp_data += cur_pkt->media_len; /*First sub data*/
#endif
                                                    payld_len -= (cur_pkt->media_len + 1);
                                                    cur_pkt->payload_len -= (cur_pkt->media_len + 1);
                                                    if(!payld_len){
                                                        cur_pkt->media_len = 0;

                                                        GOTO NEXT_PACKET;
                                                    }
#ifndef DONT_USE_IP
                                                    tmp_data = &d;
                                                    if ((*parser->is.read)(parser->is.user_data, (char*)tmp_data, 1) != 1)
                                                    {
                                                        LOG_FN_EXIT();
                                                        return -EIO;
                                                    }
#endif
                                                    cur_pkt->media_len = shim_get_byte(tmp_data); /*next sub data*/
                                                    /*printf("(mult) - next sub - size = %d, off = %lld, payld_le = %d, data_len = %d\n",
                                                      cur_pkt->media_len, parser->media_data_read, payld_len, data_len);*/
                                                    parser->media_data_read -= (payld_len - 1);
                                                    if(payld_len == (cur_pkt->media_len + 1)){
                                                        parser->cur_obj.size = cur_pkt->media_len;
                                                        /*Means this is the last sub packet, include the msb_byte_len*/
                                                        if(cur_pkt->num_payloads_pending == 1){
                                                            parser->media_data_read -= (cur_pkt->padding_len + msb_byte_len);
                                                            parser->cur_obj.size = cur_pkt->media_len + msb_byte_len + cur_pkt->padding_len;
                                                            parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED;
                                                            parser->dont_read = true;
                                                            break;
                                                        }
                                                    }else
                                                    {
                                                        parser->cur_obj.size = cur_pkt->media_len + 1; /*1 - for the length of the next sub packet*/
                                                    }
                                                    parser->dont_read = true;
                                                    parser->object_status = OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED;
                                                    /*printf("(mult) - next obj status = %#x, next sub data size = %d\n",
                                                      parser->object_status, cur_pkt->media_len);*/
                                                    break;
                                                }
NEXT_PACKET:
                                                cur_pkt->num_payloads_pending--;
                                                if(cur_pkt->num_payloads_pending > 0){
                                                    if(cur_pkt->payload_len)
                                                    {
                                                        if((retval = asf_handle_stream_data(parser, tmp_data, data_len)) < 0)
                                                        {
                                                            break;
                                                        }
                                                    }

#ifdef DONT_USE_IP
                                                    tmp_data += (cur_pkt->payload_len);
#endif
                                                    parser->cur_obj.size          = 1 + cur_pkt->media_obj_num_len_type +
                                                        cur_pkt->off_media_obj_len_type +
                                                        (cur_pkt->repl_data_len_type?
                                                         cur_pkt->repl_data_len_type:
                                                         cur_pkt->payload_len_type);
                                                    parser->object_status         = OBJECT_STATUS_DATA_PACKET_HDR;


                                                }else if(cur_pkt->num_payloads_pending == 0){
                                                    if(data_len){
                                                        data_len -= (cur_pkt->padding_len + msb_byte_len);
                                                        if((retval = asf_handle_stream_data(parser, tmp_data, data_len)) < 0)
                                                        {
                                                            break;
                                                        }
                                                    }

#ifndef DONT_USE_IP
                                                    (*parser->is.seek)(parser->is.user_data, (int64_t)cur_pkt->padding_len, SEEK_CUR);
#endif

#ifdef DONT_USE_IP
                                                    tmp_data += (cur_pkt->payload_len - 1);
#endif
                                                    if(NUM_DATA_PACKETS_VALID(parser))
                                                    {
                                                        parser->num_data_pkts_pending--;
                                                        /*printf("Number of data packets (mult) = %d\n", parser->num_data_pkts_pending);*/
                                                        if(parser->num_data_pkts_pending == 0){
                                                            break;
                                                        }
                                                    }

                                                    {
#ifndef DONT_USE_IP
                                                        if ((*parser->is.read)(parser->is.user_data, (char*)&data, 1) != 1)
                                                        {
                                                            LOG_FN_EXIT();
                                                            return -EIO;
                                                        }
                                                        tmp_data = &data;
#endif
                                                        /*We should be having the additional byte in here*/
                                                        SETUP_NEXT_PACKET_INITIAL_DATA(cur_pkt, parser, tmp_data);
                                                    }
                                                }
                                                else
                                                {
                                                    retval = -EIO;
                                                    break;
                                                }
                                            }
                                            break;
        default:
                                            LOG_ERROR( "There is a problem here, unexpected case\n");
                                            retval = -EINVAL;
    }
    LOG_FN_EXIT();
    return retval;
}

int parse_asf_data_obj(void *ctxt, unsigned char *data, int data_len){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    unsigned char *tmp_data = data;
    unsigned int   tmp_data_len = data_len;
    int retval = 0;
    asf_data_packet_t *cur_pkt = &parser->cur_data_pkt;

    LOG_FN_ENTRY();
    do{
        if(!(parser->object_status & OBJECT_STATUS_DATA)){
            parser->object_status = OBJECT_STATUS_DATA;
            parser->cur_obj.size  = 1 /*We will check the MSB in this byte*/ +
                26; /* File ID (16) + Tot Data pkts (8) +
                     * reserved (2)
                     */
            parser->media_data_read += data_len;
            break;
        }
        switch(parser->object_status)
        {
            case OBJECT_STATUS_DATA:
                /*skip the first 26 bytes - Plese see above for calculation*/
                tmp_data += 26;
                /*Dont break, we will have 1 byte extra which is for the below operation*/

                /* FALLTHRU */
            case OBJECT_STATUS_DATA_ERR_HDR:
                {
                    SETUP_NEXT_PACKET_INITIAL_DATA(cur_pkt, parser, tmp_data);
                    break;
                }
            case OBJECT_STATUS_DATA_ERR_DATA:
                tmp_data += cur_pkt->error_data_len;        
                /* FALLTHRU */
                /*Dont break it, as we have the payload header bytes with this*/
            case OBJECT_STATUS_DATA_PAYLOAD_HDR:
                {
                    unsigned char b1 = shim_get_byte(tmp_data);
                    unsigned char b2 = shim_get_byte(tmp_data + 1);
                    unsigned char data_type_len[] = {0, 1, 2, 4};
                    cur_pkt->multiple_payloads_present = (b1 & 0x1);
                    cur_pkt->sequence_len_type = data_type_len[(b1 & 0x6) >> 1];
                    cur_pkt->padding_len_type  = data_type_len[(b1 & 0x18) >> 3];
                    cur_pkt->packet_len_type   = data_type_len[(b1 & 0x60) >> 5];
                    cur_pkt->repl_data_len_type= data_type_len[(b2 & 0x3)];
                    cur_pkt->off_media_obj_len_type= data_type_len[(b2 & 0xC) >> 2];
                    cur_pkt->media_obj_num_len_type= data_type_len[(b2 & 0x30) >> 4];
                    cur_pkt->stream_num_len_type   = data_type_len[(b2 & 0xC0) >> 6];
                    parser->object_status = OBJECT_STATUS_DATA_PAYLOAD_DATA;
                    parser->cur_obj.size  = cur_pkt->packet_len_type +
                        cur_pkt->sequence_len_type +
                        cur_pkt->padding_len_type +
                        6; /*Send time(4) + Duration (2)*/
                    if(cur_pkt->multiple_payloads_present){
                        cur_pkt->payload_parser = parse_asf_multiple_data_pl;
                        parser->cur_obj.size++; /*For the first payload_flags */
                    }else{
                        cur_pkt->payload_parser = parse_asf_single_data_pl;
                    }
                    /*printf("  multiple_payloads = %d, seq_len = %d, padding_len = %d, packet_len = %d\n"
                      "      repl_data_len = %d, off_media_obj = %d, media_obj_num = %d, stream_num = %d\n",
                      cur_pkt->multiple_payloads_present,
                      cur_pkt->sequence_len_type,
                      cur_pkt->padding_len_type,
                      cur_pkt->packet_len_type,
                      cur_pkt->repl_data_len_type,
                      cur_pkt->off_media_obj_len_type,
                      cur_pkt->media_obj_num_len_type,
                      cur_pkt->stream_num_len_type
                      );*/
                }
                break;
            case OBJECT_STATUS_DATA_PAYLOAD_DATA:
                                                if(cur_pkt->packet_len_type){
                                                    cur_pkt->packet_len = asf_get_type_data(tmp_data, cur_pkt->packet_len_type);
                                                    tmp_data += cur_pkt->packet_len_type;
                                                }
                                                tmp_data += cur_pkt->sequence_len_type;
                                                if(cur_pkt->padding_len_type){
                                                    cur_pkt->padding_len = asf_get_type_data(tmp_data, cur_pkt->padding_len_type);
                                                    tmp_data += cur_pkt->padding_len_type;
                                                    tmp_data_len -= cur_pkt->padding_len_type;
                                                }

                                                cur_pkt->send_time = shim_get_le32(tmp_data);

                                                tmp_data += 4; /*Send time*/
                                                cur_pkt->duration = shim_get_le32(tmp_data);
                                                tmp_data += 2;
                                                tmp_data_len -= 6;
                                                /*LOG_INFO( "duration = %d, padding len = %d, packet_len = %d\n",
                                                  cur_pkt->duration, cur_pkt->padding_len, cur_pkt->packet_len);*/
                                                /*Not necessary to break here*/
 
                                                /* FALLTHRU */
            case OBJECT_STATUS_DATA_PACKET_HDR :
            case OBJECT_STATUS_DATA_PACKET_DATA:
            case OBJECT_STATUS_DATA_PACKET_EXHDR:
            case OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED:
                                                retval = cur_pkt->payload_parser(ctxt, tmp_data,
                                                        tmp_data_len);
                                                /*if(parser->num_data_pkts_pending == 0){
                                                  parser->object_status = OBJECT_STATUS_OBJ_HEADER;
                                                  }*/
                                                break;
            case OBJECT_STATUS_DATA_PADDING:
                                                break;
            default:
                                                LOG_ERROR( "This object status is not correct\n");
                                                retval = -EINVAL;
        }
        parser->media_data_read += data_len;
    }while(0);
    LOG_FN_EXIT();
    return retval;
}

static int asf_register_input_proto(void *ctxt, const struct demux_input_proto *is){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    parser->is = *is;
    return 0;
}

static int asf_register_output_proto(void *ctxt, const struct demux_output_proto *os){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    parser->os = *os;
    return 0;
}

static int asf_probe(const char *data, int len){
    unsigned char hdr[] = {
        0x30, 0x26, 0xB2, 0x75, 0x8E, 0x66,
        0xCF, 0x11, 0xA6, 0xD9, 0x00, 0xAA,
        0x00, 0x62, 0xCE, 0x6C
    };
    if(len < sizeof(hdr)){
        return -1;
    }
    if(memcmp(data, hdr, sizeof(hdr)))return -1;
    else return 0;
}

static int asf_parser_init(void **ctxt, const char *filename)
{
    asf_parser_t **parser = (asf_parser_t **)ctxt;
    LOG_FN_ENTRY();
    *parser = PARSER_MALLOC(sizeof(asf_parser_t));
    if(!*parser){
        LOG_ERROR("Error allocating memory to parser\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset(*parser, 0, sizeof(asf_parser_t));
    LOG_FN_EXIT();
    return 0;
}

static int asf_get_chunk_info(int p_ctxt, enum which_chunk wc,
        struct parser_chunk_info *chunk_info)
{
    asf_parser_t *parser = (asf_parser_t *)p_ctxt;
    LOG_FN_ENTRY();
    memset(chunk_info, 0, sizeof(struct parser_chunk_info));
    LOG_INFO( "cur_obj_status = %d, obj_size = %lld\n",
            parser->object_status, parser->cur_obj.size);
    chunk_info->chunk_expected_offset = parser->prev_offset;
    if(wc == CHUNK_INFO_NEXT_CHUNK){
        if(parser->object_status == OBJECT_STATUS_OBJ_DATA){
            chunk_info->chunk_offset = parser->media_data_read;
            chunk_info->chunk_size   = parser->cur_obj.size;
            parser->prev_offset = parser->media_data_read + chunk_info->chunk_size;
            chunk_info->chunk_type   = parser->cur_obj_type;
            /*change the cur_obj status*/
        }else if(parser->object_status == OBJECT_STATUS_OBJ_HEADER){
            chunk_info->chunk_offset = parser->media_data_read;
            chunk_info->chunk_size   = sizeof(asf_object_t);
            chunk_info->chunk_type   = CHUNK_TYPE_HEADER;
            parser->prev_offset = parser->media_data_read + chunk_info->chunk_size;
            /*change the cur_obj status*/
        }
        else if((parser->object_status & OBJECT_STATUS_DATA)){
            chunk_info->chunk_offset = parser->media_data_read;
            chunk_info->chunk_size   = parser->cur_obj.size;
            chunk_info->chunk_type   = CHUNK_TYPE_HEADER;
            parser->prev_offset = parser->media_data_read + chunk_info->chunk_size;
        }
        else{
            LOG_ERROR( "Invalid object status %d\n",
                    parser->object_status);
        }
    }

#ifndef DONT_USE_IP
    chunk_info->dont_read_flag = parser->dont_read;
    parser->dont_read = false;
#endif
    LOG_INFO( "Returning chunk_type = %d, size = %lld, offset = %lld\n",
            chunk_info->chunk_type, chunk_info->chunk_size, chunk_info->chunk_offset);
    LOG_FN_EXIT();
    return 0;
}

static int asf_parser_shutdown(void **ctxt){
    asf_parser_t **parser = (asf_parser_t **)ctxt;
    if((*parser)->seek_table.ent != NULL)
        PARSER_FREE((*parser)->seek_table.ent);
    PARSER_FREE((*parser)->cur_data_pkt.media_data);
    PARSER_FREE((*parser)->hdr_info->aud_info);
    PARSER_FREE((*parser)->hdr_info->vid_info);
    PARSER_FREE((*parser)->hdr_info);
    PARSER_FREE((*parser)->streams);
    PARSER_FREE(*parser);
    return 0;
}

static bool asf_get_media_hdr(const void *ctxt, struct media_hdr_info_s *out_hdr){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    bool retval = false;

    LOG_FN_ENTRY();
    if(parser->header_obtained){
        memcpy(out_hdr, parser->hdr_info, sizeof(struct media_hdr_info_s));
        retval = true;
    }
    LOG_FN_EXIT();
    return retval;
}
static int asf_parse_index_data(asf_parser_t *parser, unsigned char *data, int data_len)
{
    unsigned int packetNumber;
    unsigned short packetCount;
    unsigned int indexEntriesCount, i, seek_point_sec;
    unsigned long long time_interval;
    unsigned char *tmp = data;

    LOG_FN_ENTRY();
    parser->simple_index_table = -1;

    tmp += 40; /*GUID(16) + size (8) + fileId(16)*/
    time_interval = shim_get_le64(tmp);
    if(0 == time_interval)
    {
        LOG_FN_EXIT();
        return -1;
    }
    /*Convert the time_interval to seconds*/
    seek_point_sec = (10000000)/time_interval;
    /*SKIP  (packetCount = *(unsigned int*)(tmp+8)) field.;*/
    indexEntriesCount = shim_get_le32(tmp+12);
    tmp += 16; /*time_interval(8) + packetCount(4) + indexEntriesCount(4)*/

    parser->seek_table.ent = (shim_seek_table_ent_t*)PARSER_MALLOC(sizeof(shim_seek_table_ent_t)*indexEntriesCount);
    if(parser->seek_table.ent == NULL)
    {
        LOG_FN_EXIT();
        return (-ENOMEM);
    }
    parser->seek_table.numOfIndexEntries = indexEntriesCount;
    for(i = 0; i < indexEntriesCount; i++)
    {
        packetNumber = shim_get_le32(tmp);
        packetCount = shim_get_le16(tmp+4);
        tmp += 6;
        parser->seek_table.ent[i].milli_sec = (unsigned int)(seek_point_sec*i*1000); /*Convert to milli seconds*/
        parser->seek_table.ent[i].offset = parser->data_offset + packetNumber*parser->max_packet_size+50;
        LOG_INFO( "%3.3d> %2u %lli\n", i, parser->seek_table.ent[i].milli_sec, parser->seek_table.ent[i].offset);
    }

    parser->simple_index_table = 1;
    LOG_FN_EXIT();
    return 0;
}
static int asf_demux(const void *ctxt, const unsigned char *data, int data_len){
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    int retval = 0;

    LOG_FN_ENTRY();
    if((parser->object_status == OBJECT_STATUS_OBJ_HEADER)
            || (OBJECT_STATUS_INDEX_DATA_HDR == parser->object_status)){
        asf_object_t obj;
        if(data_len < 24)
        {
            retval = -1;
            GOTO ERROR_EXIT;
        }
        memcpy(&obj.guid, data, 16);
        /*Convert the guid to little endian*/
        obj.guid.w1 = shim_get_le32((unsigned char*)&obj.guid.w1);
        obj.size = shim_get_le64(data+16);
        /* We are going with switch case beacuse we know the
         * guid.w1 is different for all of them */
        parser->cur_obj.guid = obj.guid;
        parser->cur_obj.size = (obj.size - sizeof(asf_object_t));
        LOG_INFO( "Got a new object header - w1 = %#x, size = %lld\n", obj.guid.w1, obj.size);
        switch(obj.guid.w1){
            case ASF_Header_Object:
                parser->cur_obj_parser_fn = parse_asf_header_obj;
                parser->object_status    = OBJECT_STATUS_OBJ_DATA;
                parser->media_data_read += data_len;
                break;
            case ASF_Data_Object:
                parser->data_offset = parser->media_data_read;
                parser->data_object_size = obj.size;
                parser->cur_obj_parser_fn = parse_asf_data_obj;
                retval = parser->cur_obj_parser_fn((void*)ctxt, (unsigned char*)data, data_len);
                break;
            default:
                LOG_ERROR( "This guid 0x%X is not supported yet %d\n", obj.guid.w1, obj.size);
                if(((int)obj.size) == 0)
                {
                    retval = -1;
                    GOTO ERROR_EXIT;
                }
                else
                    parser->media_data_read   += (obj.size);
                break;
        }
    }else{
        retval = parser->cur_obj_parser_fn((void*)ctxt, (unsigned char*)data, data_len);

        if(!(parser->object_status & OBJECT_STATUS_DATA)){
            parser->object_status    = OBJECT_STATUS_OBJ_HEADER;
            parser->media_data_read += data_len;
        }
        else if(NUM_DATA_PACKETS_VALID(parser))
        {
            if(parser->num_data_pkts_pending == 0){
                parser->object_status = OBJECT_STATUS_OBJ_HEADER;
            }
        }
    }

ERROR_EXIT:
    parser->prev_offset = parser->is.seek(parser->is.user_data, (long long)0, SEEK_CUR);
    LOG_FN_EXIT();
    return retval;
}

/* This function try's to return the most suitable point to seek for the
 * given milli_second. examble, if we try to seek to 3284 ms if we have
 * 2 seek point at 3000 and 4000 then we try to seek to 3000.
 * */
long long asf_parser_search_seek_table(const asf_parser_t *parser, unsigned int milli_seconds)
{
    unsigned int mid =0 ;
    unsigned int max = parser->seek_table.numOfIndexEntries, min = 0;
    while(min < max)
    {
        mid = (min + max) >> 1;
        if(parser->seek_table.ent[mid].milli_sec == milli_seconds)
        {
            return parser->seek_table.ent[mid].offset;
        }
        else if(parser->seek_table.ent[mid].milli_sec < milli_seconds)
            min = mid+1;
        else
            max = mid;
    }

    return parser->seek_table.ent[mid+1].offset;
}

int asf_parser_seek(void *ctxt, int milli_sec, int track_id){
    int ret = -1;
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    LOG_FN_ENTRY();


TRY_SEEK_AGAIN:
    if((0 == milli_sec) && (0 != parser->data_offset))
    {
        parser->media_data_read  = parser->data_offset + 50;
        parser->cur_obj.size     = 1;
        parser->object_status    = OBJECT_STATUS_DATA_ERR_HDR;

        if(parser->cur_data_pkt.media_data != NULL)
        {
            PARSER_FREE(parser->cur_data_pkt.media_data);
            parser->cur_data_pkt.media_data = NULL;
        }
        /*Clear the current data pkt*/
        memset(&parser->cur_data_pkt, 0, sizeof(parser->cur_data_pkt));
        parser->cur_data_pkt.media_len = 0;

        if(NUM_DATA_PACKETS_VALID(parser))
        {
            /*Find the number of remaining packets in the stream from the new seek point*/
            parser->num_data_pkts_pending = parser->num_data_pkts - (parser->media_data_read - parser->data_offset)/(long long)parser->max_packet_size;
            LOG_INFO( "seek to %d, %lli, pending = %llu\n", milli_sec,  parser->media_data_read, parser->num_data_pkts_pending);
        }
        LOG_FN_EXIT();
        return 0;
    }

    if(parser->simple_index_table == 1)
    {
        /* If the point to seek is greater than the maximum seek point or less than the minumum
         * seek point then we should return a error*/
        if(milli_sec > parser->seek_table.ent[parser->seek_table.numOfIndexEntries-1].milli_sec)
        {
            LOG_ERROR(  "failed to seek sec : %d [Maximux seekable point %d]\n", milli_sec,
                    parser->seek_table.ent[parser->seek_table.numOfIndexEntries-1].milli_sec);
            LOG_FN_EXIT();
            return ret;
        }
        else if(milli_sec < parser->seek_table.ent[0].milli_sec)
        {
            LOG_ERROR(  "failed to seek sec : %d [Minimum seekable point %d]\n", milli_sec,
                    parser->seek_table.ent[0].milli_sec);
            LOG_FN_EXIT();
            return ret;
        }
        parser->media_data_read  = asf_parser_search_seek_table(parser, milli_sec);
        parser->cur_obj.size     = 1;
        parser->object_status    = OBJECT_STATUS_DATA_ERR_HDR;
        if(parser->cur_data_pkt.media_data != NULL)
        {
            PARSER_FREE(parser->cur_data_pkt.media_data);
            parser->cur_data_pkt.media_data = NULL;
        }
        /*Clear the current data pkt*/
        memset(&parser->cur_data_pkt, 0, sizeof(parser->cur_data_pkt));
        parser->cur_data_pkt.media_len = 0;

        if(NUM_DATA_PACKETS_VALID(parser))
        {
            /*Find the number of remaining packets in the stream from the new seek point*/
            parser->num_data_pkts_pending = parser->num_data_pkts - (parser->media_data_read - parser->data_offset)/(long long)parser->max_packet_size;
            LOG_INFO( "seek to %d, %lli, pending = %llu\n", milli_sec,  parser->media_data_read, parser->num_data_pkts_pending);
        }
        ret = 0;
    }
    else if(parser->simple_index_table == 0) 
    {
        /*If the index table is not loaded then try to load it now.*/
        unsigned char data[32];
        asf_object_t obj;
        long long current_offset = parser->is.seek(parser->is.user_data, (long long)0, SEEK_CUR);
        LOG_INFO( "\nSeek Table Not built, try to build it now\n");

        parser->simple_index_table = -1;
        if(parser->data_offset != 0)
        {
            if(parser->is.seek(parser->is.user_data, parser->data_offset, SEEK_SET) != parser->data_offset)
            {
                LOG_ERROR(  "Unable to seek to %lli", parser->data_offset);
                LOG_FN_EXIT();
                return -1;
            }
        }

        while(1)
        {
            int64_t cur_offset = 0;
            if(parser->is.read(parser->is.user_data, (char*)data, 24) != 24)
            {
                LOG_FN_EXIT();
                return -EIO;                
            }
            cur_offset = parser->is.seek(parser->is.user_data, (long long)0, SEEK_CUR);
            memcpy(&obj.guid, data, 16);
            /*Convert the guid to little endian*/
            obj.guid.w1 = shim_get_le32((unsigned char*)&obj.guid.w1);
            obj.size = shim_get_le64(data+16) - 24;
            LOG_INFO(  "guid 0x%X size: %lli\n", obj.guid.w1, obj.size);
            if(ASF_Simple_Index_Object == obj.guid.w1)
            {
                int size = (int)obj.size;
                char *ptr = NULL;
                ptr = (char*)PARSER_MALLOC((int)(size+24));
                if(NULL == ptr)
                {
                    LOG_ERROR( "PARSER_MALLOC() faied", obj.size);
                    parser->is.seek(parser->is.user_data, (int64_t)current_offset, SEEK_SET);
                    LOG_FN_EXIT();
                    return -EIO;
                }
                LOG_INFO( "Seek Object Read %lli", obj.size);
                if(parser->is.read(parser->is.user_data, ptr+24, size) != size)
                {
                    LOG_ERROR( "read Failed");
                    PARSER_FREE(ptr);
                    parser->is.seek(parser->is.user_data, (int64_t)current_offset, SEEK_SET);
                    LOG_FN_EXIT();
                    return -EIO;
                }
                memcpy(ptr, data, 24);
                if(0 == asf_parse_index_data(parser, (unsigned char*)ptr, size+24))
                parser->simple_index_table = 1;
                PARSER_FREE(ptr);
                break;
            }
            else if(ASF_Data_Object == obj.guid.w1)
            {
                parser->data_offset = parser->is.seek(parser->is.user_data, (long long)0, SEEK_CUR) - 24;
                parser->cur_obj_parser_fn = parse_asf_data_obj;

                if(0 == milli_sec)
                {
                    /* Set this variable to 0 as we haven't parsed IndexObject. 
			                * At this point we have no Ides whether indexObject exist or not.
			                * So set this variable to 0 so that we can try again when there is
			                * seek request.*/
                    parser->simple_index_table = 0;
                    GOTO TRY_SEEK_AGAIN;
                }

                if(parser->is.seek(parser->is.user_data, (int64_t)obj.size, SEEK_CUR) != (cur_offset + obj.size))
                {
                    LOG_ERROR("seek failed");
                    LOG_FN_EXIT();
                    return -EIO;
                }
                LOG_INFO( "Data Object Read %lli", obj.size);
            }
            else
            {
                LOG_INFO( "This guid 0x%X is not supported yet %d\n", obj.guid.w1, obj.size);
                if(parser->is.seek(parser->is.user_data, (int64_t)obj.size, SEEK_CUR) != (cur_offset + obj.size))
                {
                    LOG_ERROR("seek failed");
                    LOG_FN_EXIT();
                    return -EIO;
                }
            }
        }
        if(1 == parser->simple_index_table)
        {
            if(parser->is.seek(parser->is.user_data, (int64_t)current_offset, SEEK_SET) != current_offset)
            {
                LOG_ERROR("seek failed");
                LOG_FN_EXIT();
                return -EIO;               
            }
            parser->prev_offset = parser->is.seek(parser->is.user_data,(long long) 0, SEEK_CUR);
            LOG_INFO( "Data Object Read %lli", parser->data_offset);
            GOTO TRY_SEEK_AGAIN;
        }
    }
    else if(parser->simple_index_table == -1)
    {
        LOG_ERROR( "\nSimple Index Object Doesn't exist\n");
    }
    LOG_FN_EXIT();
    return ret;
}


int asf_parser_recover_error(void *ctxt, int64_t new_offset)
{
    asf_parser_t *parser = (asf_parser_t *)ctxt;
    LOG_FN_ENTRY();
    LOG_ERROR( "\n recovering from error current offset : %lli\n", new_offset);
    /* If the new offset is before the start of the data offset
     * then point to the first object*/
    if(new_offset < (parser->data_offset + 50))
    {
        new_offset = parser->data_offset + 50;
        LOG_ERROR( "\nJump to first packet ", new_offset);
    }
    /* TODO: if the new offset is after the data object then
     * what should we do*/
    else if(new_offset > (parser->data_offset + parser->data_object_size - parser->max_packet_size))
    {
        /*Point to last but one packet*/
        LOG_ERROR( "\noffset : Point to the last but one packet\n", new_offset, parser->data_offset + parser->data_object_size);
        new_offset = parser->data_offset + 50 + parser->data_object_size - parser->max_packet_size;
    }
    /* if its between a packet then point to the NEXT packet */
    else
    {
        new_offset -= (parser->data_offset + 50);
        if(new_offset % parser->max_packet_size != 0)
        {
            new_offset = new_offset + (parser->max_packet_size - new_offset % parser->max_packet_size);
        }
        new_offset += (parser->data_offset + 50);
        LOG_ERROR( "\nJump to new offset %lli ", new_offset);
    }
    if(parser->cur_data_pkt.media_data != NULL)
    {
        PARSER_FREE(parser->cur_data_pkt.media_data);
        parser->cur_data_pkt.media_data = NULL;
    }
    /*Clear the current data pkt*/
    memset(&parser->cur_data_pkt, 0, sizeof(parser->cur_data_pkt));
    parser->cur_data_pkt.media_len = 0;

    parser->media_data_read  = new_offset;
    if(NUM_DATA_PACKETS_VALID(parser))
    {
        parser->num_data_pkts_pending = parser->num_data_pkts - (parser->media_data_read - parser->data_offset)/(long long)parser->max_packet_size;
    }
    parser->cur_obj.size     = 1;
    parser->object_status    = OBJECT_STATUS_DATA_ERR_HDR;

    LOG_FN_EXIT();
    return 0;
}
struct parser_registry_ctrl_t asf_demux_ctrl = {
    .mime = "asf",
    .probe = asf_probe,
    .init = asf_parser_init,
    .get_hdr_info = asf_get_media_hdr,
    .register_input_proto = asf_register_input_proto,
    .register_output_proto = asf_register_output_proto,
    .select_track = NULL,
    .get_chunk_info = asf_get_chunk_info,
    .demux = asf_demux,
    .shutdown = asf_parser_shutdown,
    .seek = asf_parser_seek,
    .error_recovery = asf_parser_recover_error
};

