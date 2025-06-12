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
*  File Name           :  shim_asf_demux.h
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
#ifndef __ASF_PARSER_H__
#define __ASF_PARSER_H__

#include "shim_parser.h"
#include "shim_parser_priv.h"

#define is_little_endian() 1

typedef unsigned long long asf_u64_t;
typedef unsigned int UID_W1_T;

#pragma pack(1)
typedef struct asf_guid_s{
    unsigned int    w1;
    unsigned short  s1;
    unsigned short  s2;
    unsigned short  s3;
    unsigned short  l3;
    unsigned short  l2;
    unsigned short  l1;
}asf_guid_t;
#pragma pack()

/*Top level GUIDs*/
#define ASF_Header_Object               (UID_W1_T)0x75B22630
#define ASF_Data_Object                 (UID_W1_T)0x75B22636
#define ASF_Simple_Index_Object         (UID_W1_T)0x33000890
#define ASF_Index_Object                (UID_W1_T)0xD6E229D3
#define ASF_Media_Object_Index_Object   (UID_W1_T)0xFEB103F8
#define ASF_Timecode_Index_Object       (UID_W1_T)0x3CB73FD0

/*Header object GUIDs*/
#define ASF_File_Properties_Object               (UID_W1_T)0x8CABDCA1
#define ASF_Stream_Properties_Object             (UID_W1_T)0xB7DC0791
#define ASF_Extended_Stream_Properties_Object    (UID_W1_T)0x14E6A5CB
#define ASF_Header_Extension_Object              (UID_W1_T)0x5FBF03B5
#define ASF_Codec_List_Object                    (UID_W1_T)0x86D15240
#define ASF_Script_Command_Object                (UID_W1_T)0x1EFB1A30
#define ASF_Marker_Object                        (UID_W1_T)0xF487CD01
#define ASF_Bitrate_Mutual_Exclusion_Object      (UID_W1_T)0xD6E229DC
#define ASF_Error_Correction_Object              (UID_W1_T)0x75B22635
#define ASF_Content_Description_Object           (UID_W1_T)0x75B22633
#define ASF_Extended_Content_Description_Object  (UID_W1_T)0xD2D0A440
#define ASF_Content_Branding_Object              (UID_W1_T)0x2211B3FA
#define ASF_Stream_Bitrate_Properties_Object     (UID_W1_T)0x7BF875CE
#define ASF_Content_Encryption_Object            (UID_W1_T)0x2211B3FB
#define ASF_Extended_Content_Encryption_Object   (UID_W1_T)0x298AE614
#define ASF_Digital_Signature_Object             (UID_W1_T)0x2211B3FC
#define ASF_Padding_Object                       (UID_W1_T)0x1806D474

/*Stream properties object */
#define ASF_Audio_Media             (UID_W1_T)0xF8699E40
#define ASF_Video_Media             (UID_W1_T)0xBC19EFC0
#define ASF_Command_Media           (UID_W1_T)0x59DACFC0
#define ASF_JFIF_Media              (UID_W1_T)0xB61BE100
#define ASF_Degradable_JPEG_Media   (UID_W1_T)0x35907DE0
#define ASF_File_Transfer_Media     (UID_W1_T)0x91BD222C
#define ASF_Binary_Media            (UID_W1_T)0x3AFB65E2

#define OBJECT_STATUS_OBJ_HEADER        0x0
#define OBJECT_STATUS_OBJ_DATA          0x1
#define OBJECT_STATUS_INDEX_DATA_HDR    0x2
#define OBJECT_STATUS_DATA              0x40
#define OBJECT_STATUS_DATA_ERR_HDR      (OBJECT_STATUS_DATA | 0x01)
#define OBJECT_STATUS_DATA_ERR_DATA     (OBJECT_STATUS_DATA | 0x02)
#define OBJECT_STATUS_DATA_ERR_DATA_EX  (OBJECT_STATUS_DATA | 0x03)
#define OBJECT_STATUS_DATA_PAYLOAD_HDR  (OBJECT_STATUS_DATA | 0x04)
#define OBJECT_STATUS_DATA_PAYLOAD_DATA (OBJECT_STATUS_DATA | 0x05)
#define OBJECT_STATUS_DATA_PACKET_HDR   (OBJECT_STATUS_DATA | 0x06)
#define OBJECT_STATUS_DATA_PACKET_EXHDR (OBJECT_STATUS_DATA | 0x07)
#define OBJECT_STATUS_DATA_PACKET_DATA  (OBJECT_STATUS_DATA | 0x08)
#define OBJECT_STATUS_DATA_PACKET_DATA_COMPRESSED (OBJECT_STATUS_DATA | 0x09)
#define OBJECT_STATUS_DATA_PADDING      (OBJECT_STATUS_DATA | 0x0A)


#define STREAM_TYPE_AUDIO   0x1
#define STREAM_TYPE_VIDEO   0x2

typedef int (*asf_object_parser)(void *ctxt, unsigned char *data, int data_len);
typedef int (*asf_stream_output_writer)(int user_data, int tr_id, char *data, int len, long long pts, long long dts, int flags);

typedef struct asf_object_s{
    asf_guid_t guid;
    asf_u64_t  size;
}asf_object_t;

struct asf_video_info_s{
    unsigned int w, h;
    unsigned int bpp; /*Bits per pixel*/
    double       frame_rate;
};

struct asf_audio_info_s{
    unsigned int sample_rate, bps, num_channels, bitrate, block_alignment;
};

typedef struct asf_stream_s{
    int                     stream_id;
    int                     stream_type; /*Audio or video*/
    int                     codec_id, codec_tag;
    union{
        struct asf_video_info_s video;
        struct asf_audio_info_s audio;
    };
    unsigned int            codec_extra_data_size;
    unsigned char           *codec_extra_data;
    asf_stream_output_writer op_writer;
}asf_stream_t;

typedef struct asf_data_packet_s{
    bool          multiple_payloads_present;
    unsigned char packet_len_type,
                  sequence_len_type,
                  padding_len_type,
                  repl_data_len_type,
                  off_media_obj_len_type,
                  media_obj_num_len_type,
                  payload_len_type,
                  stream_num_len_type,
                  cur_stream_num, media_data_str_num;
    unsigned int error_data_len;
    unsigned int packet_len;
    unsigned int sequence;
    unsigned int padding_len;
    unsigned int repl_data_len,
                  payload_len,
                  media_obj_num_len,
                  stream_num_len,
                  media_len, dts, /*Obtained from the first 4 bytes of repl data */
                  media_data_offset,
                  send_time;

    unsigned char dts_delta;
    unsigned short duration;
    asf_object_parser payload_parser;
    int           num_payloads_pending;
    unsigned char *media_data;

    bool          keyFrame;
}asf_data_packet_t;


typedef struct asf_parser_s{
    struct demux_input_proto    is;
    struct demux_output_proto   os;
    asf_stream_t                *streams;
    struct media_hdr_info_s     *hdr_info;
    asf_data_packet_t           cur_data_pkt;
    unsigned short              num_audio_streams, num_video_streams;
    bool                        header_obtained;
    unsigned char               object_status;
    asf_object_parser           cur_obj_parser_fn;
    asf_object_t                cur_obj;
    unsigned int                cur_obj_type;
    asf_u64_t                   duration_scaled; /*Duration is 100 nano sec units*/
    asf_u64_t                   num_data_pkts, num_data_pkts_pending;
    unsigned int                bitrate;
    unsigned long long          media_data_read, prev_offset;
    unsigned int                max_packet_size, min_packet_size;
    bool                        dont_read;
    unsigned long long          preroll; /*The time from which the playback will start in milli sec*/
    /* The offset of the data Object in the file and its size.
     * This value is used to build index table for seek*/
    unsigned long long          data_offset, data_object_size, index_data_size, index_offset, fileSize;
    int                         simple_index_table;
    shim_seek_table_t           seek_table;
    bool                        skip_payload;
    unsigned int                stream_bitrates[128];

    unsigned long long          avg_time_per_frame[128]; //128 streams are supported
}asf_parser_t;



#endif /*__ASF_PARSER_H__*/
