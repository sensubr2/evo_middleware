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
*  File Name           :  mp4_demux.h
*  Author              :  Babu Shanmugam
*  Originated          :  28, July, 2009
*
*  Description         :  MP4 demux program
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef __MP4_PARSER_H__
#define __MP4_PARSER_H__

#include "shim_parser.h"
#include "shim_parser_priv.h"

#define MAX_NUM_TRACKS  3 /*1 audio, 1 video, 1 hint*/

#define MP4_FOUR_CC  (('m' << 24) | ('p' << 16) | ('4' << 8)) /*The least 8 bits can be '1' or '2'*/

#define TRAK_TYP_VIDE (('v' << 24) | ('i' << 16) | ('d' << 8) | 'e')
#define TRAK_TYP_SOUN (('s' << 24) | ('o' << 16) | ('u' << 8) | 'n')
#define TRAK_TYP_TEXT (('t' << 24) | ('e' << 16) | ('x' << 8) | 't')
#define TRAK_TYP_SUBP (('s' << 24) | ('u' << 16) | ('b' << 8) | 'p')
#define TRAK_TYP_UNKNOWN (('u' << 24) | ('n' << 16) | ('k' << 8) | 'n')

#define CODING_AVC1    (('1' << 24) | ('c' << 16) | ('v' << 8) | 'a')
#define CODING_MP4A    (('a' << 24) | ('4' << 16) | ('p' << 8) | 'm')
#define CODING_AC_3    (('3' << 24) | ('-' << 16) | ('c' << 8) | 'a')
#define CODING_PCM16LE (('t' << 24) | ('w' << 16) | ('o' << 8) | 's')
#define CODING_PCM16BE (('s' << 24) | ('o' << 16) | ('w' << 8) | 't')
#define CODING_MP1     (('1' << 24) | ('p' << 16) | ('m' << 8) | '.')
#define CODING_MP2     (('2' << 24) | ('p' << 16) | ('m' << 8) | '.')
#define CODING_MP3     (('3' << 24) | ('p' << 16) | ('m' << 8) | '.')

#define BOX_TYPE_MDAT (('m' << 24) | ('d' << 16) | ('a' << 8) | 't')
#define BOX_TYPE_FTYP (('f' << 24) | ('t' << 16) | ('y' << 8) | 'p')
#define BOX_TYPE_MOOV (('m' << 24) | ('o' << 16) | ('o' << 8) | 'v')
#define BOX_TYPE_TRAK (('t' << 24) | ('r' << 16) | ('a' << 8) | 'k')
#define BOX_TYPE_CTTS (('c' << 24) | ('t' << 16) | ('t' << 8) | 's')
#define BOX_TYPE_MVHD (('m' << 24) | ('v' << 16) | ('h' << 8) | 'd')
#define BOX_TYPE_TKHD (('t' << 24) | ('k' << 16) | ('h' << 8) | 'd')
#define BOX_TYPE_MDIA (('m' << 24) | ('d' << 16) | ('i' << 8) | 'a')
#define BOX_TYPE_HDLR (('h' << 24) | ('d' << 16) | ('l' << 8) | 'r')
#define BOX_TYPE_MINF (('m' << 24) | ('i' << 16) | ('n' << 8) | 'f')
#define BOX_TYPE_MDHD (('m' << 24) | ('d' << 16) | ('h' << 8) | 'd')
#define BOX_TYPE_STBL (('s' << 24) | ('t' << 16) | ('b' << 8) | 'l')
#define BOX_TYPE_STSD (('s' << 24) | ('t' << 16) | ('s' << 8) | 'd')
#define BOX_TYPE_STSC (('s' << 24) | ('t' << 16) | ('s' << 8) | 'c')
#define BOX_TYPE_STSZ (('s' << 24) | ('t' << 16) | ('s' << 8) | 'z')
#define BOX_TYPE_STZ2 (('s' << 24) | ('t' << 16) | ('z' << 8) | '2')
#define BOX_TYPE_STCO (('s' << 24) | ('t' << 16) | ('c' << 8) | 'o')
#define BOX_TYPE_CO64 (('c' << 24) | ('o' << 16) | ('6' << 8) | '4')
#define BOX_TYPE_STTS (('s' << 24) | ('t' << 16) | ('t' << 8) | 's')
#define BOX_TYPE_STSS (('s' << 24) | ('t' << 16) | ('s' << 8) | 's')
#define BOX_TYPE_STRF (('s' << 24) | ('t' << 16) | ('r' << 8) | 'f')
#define BOX_TYPE_AVCC (('a' << 24) | ('v' << 16) | ('c' << 8) | 'C')
#define BOX_TYPE_ESDS (('e' << 24) | ('s' << 16) | ('d' << 8) | 's')
#define BOX_TYPE_DAC3 (('d' << 24) | ('a' << 16) | ('c' << 8) | '3')
#define BOX_TYPE_COLR (('c' << 24) | ('o' << 16) | ('l' << 8) | 'r')
#define BOX_TYPE_WAVE (('w' << 24) | ('a' << 16) | ('v' << 8) | 'e')


#define BOX_TYPE_EMPTY (('e' << 24) | ('m' << 16) | ('p' << 8) | 't')

#define CLOCK_BITS              (33)
#define SYSTEM_CLOCK_FREQUENCY  (90000) /*90 KHz*/
#define BOX_HDR_LARGESIZE       0x1     /*If the box size parameter is == 1, then it is largesize, 
                                         mp4 spec, 4.2*/

#define MP4_HDR_STATUS_BOX_HDR           0x0
#define MP4_HDR_STATUS_BOX_HDR_LARGESIZE 0x1
#define MP4_HDR_STATUS_BOX               0x2
#define MP4_HDR_STATUS_MOOV              0x4
#define MP4_HDR_SEEKED                   0x8

#define MP4_BOX_HDR_SIZE        0x8 /*This is the actual box header*/
#define MP4_BOX_HDR_LARGESIZE   0x8 

struct mp4_video_track_s{
    int                     width, height;
    unsigned char           *codec_data;
    int                     codec_data_size;
    int                     sps_len, pps_len;    
    unsigned char           nal_len;
    unsigned char           reserved[3];
};

struct mp4_audio_track_s{
    int                     volume, channel_count, aud_sample_size;
    int                     sample_rate;
    unsigned char           *codec_data;
    int                     codec_data_size;
};

struct mp4_subtitle_track_s{
    unsigned char           *codec_data;
    int                     codec_data_size;
};
struct mp4_chunk_info_s{
    unsigned int offset;
};

struct mp4_chunk_info_64_s{
    long long offset;
};

struct mp4_sample_info_s{
    int sample_size;
};

struct mp4_sample2chunk_info_s{
    int first_chunk;
    int samples_per_chunk;
    int samples_so_far;
};

struct mp4_stts_info_s{
    int sample_cnt;
    int sample_dur;
    int start_dur;
    int samples_so_far;
};

struct ctts_window_s
{
    /* There is one entry into main window(mw) for 32KB of ctts data.
     *
     *  num_of_index_entries : contains the sample number (with reference to the whole
     *                    file for that stream)
     *
     *  Example consider the following values: 
     *
     *            index_sample_num[4] = 5067
     *            index_sample_num[5] = 11094
     *            index_sample_num[6] = 18000
     *
     *            If we need the pts of the packet number 16600 
     *            load the the ctts from offset 5*32K 
     */
    unsigned int entries; /*ctts all entries*/
    unsigned int num_of_index_entries;
    unsigned int *index_sample_num;

    unsigned int ctts_offset;
    /* This variable tell us currently which window
     * if loaded*/
    unsigned int current_window_loaded;

    /*
     * current_offset : The last packet given was in this index.
     * current_packet : The packet number of the last packet given. 
     * samples_given  : If the ctts has a sample count > 1 than this variable tell us
     *                  how many sample are given in the element.*/
    unsigned int current_offset, current_sample, sample_count; 

    struct ctts_data_s
    {
        unsigned int  count;
        int           duration;
    }*ctts_data;
    int num_ctts_entries;

    int dts_shift;
};

struct mp4_track_t{
    int                     track_id;
    int                     track_type; /*vide, sond, hint*/
    int                     codingname;
    int                     ctxt_handle_moov;
    int                     ctxt_user_data_moov;
    int                     ctxt_handle_mdat;

    int                     ctxt_user_data_mdat;
    bool                    del_moov_ctxt;

    /*Variable used in stco windowing*/
    uint32_t                    num_chunk_info;
    uint32_t                    first_chunk_loaded, total_chunks_loaded;
    int64_t                     co_offset;
    struct mp4_chunk_info_s     *ci;
    struct mp4_chunk_info_64_s  *ci_64;
    uint64_t                stsz_offset;
    uint64_t                stsz_end_offset;
    //struct mp4_sample_info_s *sample_info, *current_si; /*dynamically allocated array*/
    unsigned long           sample_info, current_si; /*dynamically allocated array*/
    int                       sample_size_const; /*Size of the sample when all the samples have the same size*/
    struct mp4_stts_info_s  *stts;
    uint64_t                stts_offset;
    struct mp4_sample2chunk_info_s *s2c;
    int                     num_samples_this_chunk;
    int                     current_chunk, num_samples_pending; 
#if 0	
	int 					num_samples_before_decision; 
#endif	
    int                     opt_num_samples;
    int                     num_s2c;
    int                     num_sample_info;
    int                     num_stts_entries;
    char                    *track_name;
    int                     codec_id, codec_tag;
    float                   time_rate;
    int                     *stss;
    int                     num_stss_entries;
    int                     tr_duration;
    int                     tr_timescale;
    struct mp4_parser_t     *parser;
    bool                    enabled;
    union{
        struct mp4_video_track_s    vide;
        struct mp4_audio_track_s    soun;
        struct mp4_subtitle_track_s sub;
    }u;
    struct ctts_window_s       ctts;
    char                       lang[4];
    unsigned int               chunk_duration;
    unsigned int               has_avcc_box ;
    /*These variable's are used in stsz windowing*/
    uint32_t                 *sample_size_array;
    uint32_t                 sample_size_offset, sample_size_length;   
};

struct mp4_parser_t{
    struct mp4_track_t      *tracks; /*array of traks*/
    int                     num_tracks;
    struct mp4_track_t      *cur_track,
                            *sel_aud_track,
                            *sel_vid_track;
    int                     moov_len;
    struct demux_input_proto  is;
    struct demux_output_proto os;
    unsigned char           hdr_status;
    unsigned int            box_type;
    bool                    moov_finished;
    unsigned long long      data_size;
    unsigned long long      media_data_read;
    unsigned long long      mdat_off, mdat_size;
    struct media_hdr_info_s *hdr_info;
    int                     time_scale;
    int                     dur_timescaled;
    int                     duration_secs;

    int                     chunk_size;
    int64_t                 chunk_offset;
    bool                    windowing_disabled;
    char                    filename[SHIM_PARSER_FILENAME_MAX];
    
    /* The secondary ByteIO context which is used to read
     * audio, data and CTTS data, when multiple
     * byte IO connection is used. If multiple ByteIO
     * connection is not used then this value will be initialized
     * to main handle*/
    int                     secondary_ctxt_handle;
    int                     secondary_ctxt_user_data;

    /*Set if the file is not interleaved that is the file
     * has alternative audio and video chunks*/
    bool                    non_interleaved; 

    int                     ctxt_handle_moov;
    int                     ctxt_user_data_moov;
};

#define GET_BE64(x) \
       ((GET_BE32(x) << 32) |  GET_BE32(x+4))

#define GET_BE32(x) \
    (((x[0] & 0xFF) << 24) |  \
      ((x[1] & 0xFF) << 16) | \
      ((x[2] & 0xFF) << 8) |  \
      (x[3] & 0xFF))
#define GET_BE24(x) \
      (((x[0] & 0xFF) << 16) | \
      ((x[1] & 0xFF) << 8) |  \
      (x[2] & 0xFF))
#define GET_BE16(x) \
      (((x[0] & 0xFF) << 8) |  \
      (x[1] & 0xFF))


#define GET_LE32(x) \
    (((x[3] & 0xFF) << 24) |  \
      ((x[2] & 0xFF) << 16) | \
      ((x[1] & 0xFF) << 8) |  \
      (x[0] & 0xFF))

#define GET_LE24(x) \
      (((x[2] & 0xFF) << 16) | \
      ((x[1] & 0xFF) << 8) |  \
      (x[0] & 0xFF))

#define GET_LE16(x) \
      (((x[1] & 0xFF) << 8) |  \
      (x[0] & 0xFF))


#define CHECK_MATRIX(x)         \
    (((GET_BE32(x) == 0x00010000) && (GET_BE32((x + 4)) == 0x0) && (GET_BE32((x + 8)) == 0x0)) && \
     ((GET_BE32((x + 12)) == 0x0) && (GET_BE32((x + 16)) == 0x010000) && (GET_BE32((x + 20)) == 0x0)) && \
     ((GET_BE32((x + 24)) == 0x0) && (GET_BE32((x + 28)) == 0x0) && (GET_BE32((x + 32)) == 0x40000000)))

                                       
#define ip_dup_input(is, filename, ctxt_hndl_ptr, userdata_ptr)         (*is.dup_input)((char *)filename, (ctxt_hndl_ptr), (userdata_ptr))
#define ip_close_input(is, ctxt_hndl, user_data)                        (*is.close_input)((ctxt_hndl), (user_data))
#define ip_read(is, file_hndl, buf, size)                               (*is.read)((file_hndl), (char*)buf,(int) size)
#define ip_seek(is, file_hndl, offset, whence)                          (*is.seek)((file_hndl), (int64_t)offset, whence)
#define ip_ftell(is, file_hndl)                                         (*is.seek)((file_hndl), (int64_t)0, SEEK_CUR)
#define ip_skip(is, file_hndl, offset)                                  (*is.seek)((file_hndl), (int64_t)offset, SEEK_CUR)

#define IP_GET_BUFFER(is, file_hndl, char_ptr, len)                     \
{                                                                       \
    int __get_retval = 0;                                               \
    do {                                                                \
        unsigned char *buf = (char_ptr);                                \
        int buf_len = (len);                                            \
        if ( len != ip_read((is), (file_hndl),  buf, buf_len))          \
        {                                                               \
            __get_retval = -1;                                          \
        }                                                               \
    } while (0);                                                        \
    __get_retval;                                                       \
}


#define IP_GET_64(is, file_hndl,  char_ptr)                             \
{                                                                       \
    int __get_retval = 0;                                               \
    do {                                                                \
        unsigned char *buf = (char_ptr);                                \
        if ( 8 != ip_read((is), (file_hndl),  buf, 8))                  \
        {                                                               \
            __get_retval = -1;                                          \
        }                                                               \
    } while (0);                                                        \
    __get_retval;                                                       \
}


#define IP_GET_32(is, file_hndl,  char_ptr)                             \
{                                                                       \
    int __get_retval = 0;                                               \
    do {                                                                \
        unsigned char *buf = (char_ptr);                                \
        if ( 4 != ip_read((is), (file_hndl),  buf, 4))                  \
        {                                                               \
            __get_retval = -1;                                          \
        }                                                               \
    } while (0);                                                        \
    __get_retval;                                                       \
}



#define IP_GET_24(is, file_hndl, char_ptr)                                     \
{                                                                       \
    int __get_retval = 0;                                               \
    do {                                                                \
        unsigned char *buf = (char_ptr);                                \
        if ( 3 != ip_read((is), (file_hndl),  buf, 3))                  \
        {                                                               \
            __get_retval = -1;                                          \
        }                                                               \
    } while (0);                                                        \
    __get_retval;                                                       \
}


#define IP_GET_16(is, file_hndl, char_ptr)                              \
{                                                                       \
    int __get_retval = 0;                                               \
    do {                                                                \
        unsigned char *buf = (char_ptr);                                \
        if ( 2 != ip_read((is), (file_hndl),  buf, 2))                  \
        {                                                               \
            __get_retval = -1;                                          \
        }                                                               \
    } while (0);                                                        \
    __get_retval;                                                       \
}

#define IP_GET_8(is, file_hndl, char_ptr)                               \
{                                                                       \
    int __get_retval = 0;                                               \
    do {                                                                \
        unsigned char *buf = (char_ptr);                                \
        if ( 1 != ip_read((is), (file_hndl),  buf, 1))                  \
        {                                                               \
            __get_retval = -1;                                          \
        }                                                               \
    } while (0);                                                        \
    __get_retval;                                                       \
}

#define PARSER_GET_BYTE(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val = 0;                                        \
   if ((IP_GET_8((is), (file_hndl), &__read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read a byte\n");                            \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset++;                                              \
   __read_val;                                                          \
}


#define PARSER_GET_LE16(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[2]    ;                                     \
   if ((IP_GET_16((is), (file_hndl), __read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 16 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 2;                                           \
   GET_LE16(__read_val);                                                \
}


#define PARSER_GET_BE16(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[2]    ;                                     \
   if ((IP_GET_16((is), (file_hndl), __read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 16 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 2;                                           \
   GET_BE16(__read_val);                                                \
}



#define PARSER_GET_LE24(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[3]    ;                                     \
   if ((IP_GET_24((is), (file_hndl), __read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 24 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 3;                                           \
   GET_LE24(__read_val);                                                \
}


#define PARSER_GET_BE24(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[3]    ;                                     \
   if ((IP_GET_24((is), (file_hndl), __read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 24 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 3;                                           \
   GET_BE24(__read_val);                                                \
}

#define PARSER_GET_LE32(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[4] ;                                        \
   if ((IP_GET_32((is), (file_hndl), __read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 32 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 4;                                           \
   GET_LE32(__read_val);                                                \
}

#define TPARSER_GET_BE32(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[4];                                         \
   unsigned int  __ret_val = 0;                                         \
   if ((IP_GET_32(is, file_hndl, __read_val)))                          \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 32 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   __ret_val = GET_BE32(__read_val);                                    \
   __ret_val;                                                           \
}


#define PARSER_GET_BE32(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[4];                                         \
   unsigned int  __ret_val = 0;                                         \
   if ((IP_GET_32(is, file_hndl, __read_val)))                          \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 32 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 4;                                           \
   __ret_val = GET_BE32(__read_val);                                    \
   __ret_val;                                                           \
}

#define PARSER_GET_LE64(is, file_hndl)                                  \
{                                                                       \
   unsigned char __read_val[8]    ;                                     \
   if ((IP_GET_64((is), (file_hndl), __read_val)))                      \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to read 64 bits\n");                           \
       return -EIO;                                                     \
   }                                                                    \
   parser->chunk_offset += 8;                                           \
   GET_LE64(__read_val);                                                \
}


#define PARSER_GET_BE64(is, file_hndl)                                  \
{                                                                       \
   long long __read_val_64    ;                                         \
   __read_val_64 = (PARSER_GET_BE32(is, file_hndl));                    \
   __read_val_64 <<= 32;                                                \
   __read_val_64 |= (PARSER_GET_BE32(is, file_hndl));                   \
  __read_val_64;                                                        \
}


#define PARSER_SKIP_BYTES(is, file_hndl, bytes)                         \
{                                                                       \
   int64_t      num_bytes = (bytes);                                    \
   int64_t  offset  = (ip_skip((is), (file_hndl),num_bytes));           \
   if (offset != (parser->chunk_offset + num_bytes))                    \
   {                                                                    \
       /*Error*/                                                        \
       LOG_ERROR("Unable to skip the file\n");                          \
       /*return -EIO;*/ /*must have reached the end of file*/           \
   }                                                                    \
   parser->chunk_offset += num_bytes;                                   \
}



#endif

