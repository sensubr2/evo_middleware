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
*  File Name           :  parser.h
*  Author              :  Babu Shanmugam
*  Originated          :  28, July, 2009
*
*  Description         :  General demux program
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef __PARSER_H__
#define __PARSER_H__

#include <semaphore.h>
#include <linux/errno.h>
#include <stdbool.h>


#define __UNUSED_VARIABLE(x) (void)(x)

/*Track type definitions*/
#define TRACK_TYPE_VIDEO      (0x1)
#define TRACK_TYPE_AUDIO      (0x2)
#define TRACK_TYPE_SUBTITLE   (0x4)

/*Enable_Disable definitions*/
#define TRACK_DISABLE         (0x0)
#define TRACK_ENABLE          (0x1)

/*Codec definitions*/
/*Video codec ids*/
#define VIDEO_CODEC                      (0x80000000)
#define VIDEO_CODEC_ID_AVC               (VIDEO_CODEC | 0x1)
#define VIDEO_CODEC_ID_MPEG2             (VIDEO_CODEC | 0x2)
#define VIDEO_CODEC_ID_WMV1              (VIDEO_CODEC | 0x3)
#define VIDEO_CODEC_ID_WMV2              (VIDEO_CODEC | 0x4)
#define VIDEO_CODEC_ID_WMV3              (VIDEO_CODEC | 0x5)
#define VIDEO_CODEC_ID_VC1               (VIDEO_CODEC | 0x6)
#define VIDEO_CODEC_ID_MPEG2_DVR_MS      (VIDEO_CODEC | 0x7)
#define VIDEO_CODEC_ID_MSMPEG4_V1        (VIDEO_CODEC | 0x8)
#define VIDEO_CODEC_ID_MSMPEG4_V2        (VIDEO_CODEC | 0x9)
#define VIDEO_CODEC_ID_MSMPEG4_V3        (VIDEO_CODEC | 0x10)
#define VIDEO_CODEC_ID_MP4S              (VIDEO_CODEC | 0x11)
#define VIDEO_CODEC_ID_MPG1              (VIDEO_CODEC | 0x12)
#define VIDEO_CODEC_ID_MPG2              (VIDEO_CODEC | 0x13)
#define VIDEO_CODEC_ID_RV40				 (VIDEO_CODEC | 0x14)
#define VIDEO_CODEC_ID_MPEG4             (VIDEO_CODEC | 0x15)
#define VIDEO_CODEC_ID_RV20				 (VIDEO_CODEC | 0x16)
#define VIDEO_CODEC_ID_THEORA            (VIDEO_CODEC | 0x17)   
#define VIDEO_CODEC_ID_H264              (VIDEO_CODEC | 0x18)
#define VIDEO_CODEC_ID_MPEG1VIDEO        (VIDEO_CODEC | 0x19)
#define VIDEO_CODEC_ID_MPEG2VIDEO        (VIDEO_CODEC | 0x20)
#define VIDEO_CODEC_ID_DVVIDEO           (VIDEO_CODEC | 0x21)   
#define VIDEO_CODEC_ID_FLV1              (VIDEO_CODEC | 0x22)
#define VIDEO_CODEC_ID_VP6F              (VIDEO_CODEC | 0x23)
#define VIDEO_CODEC_ID_VP6A              (VIDEO_CODEC | 0x24)
#define VIDEO_CODEC_ID_CINEPAK           (VIDEO_CODEC | 0x25)

/*Audio codec ids*/
#define AUDIO_CODEC                     (0x40000000)
#define AUDIO_CODEC_ID_AAC              (AUDIO_CODEC | 0x1)
#define AUDIO_CODEC_ID_MP2              (AUDIO_CODEC | 0x2)
#define AUDIO_CODEC_ID_AC3              (AUDIO_CODEC | 0x4)
#define AUDIO_CODEC_ID_EAC3             (AUDIO_CODEC | 0x5)
#define AUDIO_CODEC_ID_MP3              (AUDIO_CODEC | 0x8)
#define AUDIO_CODEC_ID_WMA_V1           (AUDIO_CODEC | 0x9)
#define AUDIO_CODEC_ID_WMA_V2           (AUDIO_CODEC | 0xA)
#define AUDIO_CODEC_ID_WMA_PRO          (AUDIO_CODEC | 0xB)
#define AUDIO_CODEC_ID_WMA_LOSSLESS     (AUDIO_CODEC | 0xC)
#define AUDIO_CODEC_ID_VORBIS		    (AUDIO_CODEC | 0xD)
#define AUDIO_CODEC_ID_WMA2             (AUDIO_CODEC | 0xE)
#define AUDIO_CODEC_ID_AMR_NB 			(AUDIO_CODEC | 0xF)
#define AUDIO_CODEC_ID_COOK             (AUDIO_CODEC | 0x10)
#define AUDIO_CODEC_ID_FLAC             (AUDIO_CODEC | 0x11)
#define AUDIO_CODEC_ID_QDM2             (AUDIO_CODEC | 0x12)
#define AUDIO_CODEC_ID_TTA              (AUDIO_CODEC | 0x13)
#define AUDIO_CODEC_ID_MP1              (AUDIO_CODEC | 0x14)
#define AUDIO_CODEC_ID_ADPCM_SWF        (AUDIO_CODEC | 0x16)
#define AUDIO_CODEC_ID_SPEEX            (AUDIO_CODEC | 0x17)
#define AUDIO_CODEC_ID_NELLYMOSER       (AUDIO_CODEC | 0x18)
#define AUDIO_CODEC_ID_DTS              (AUDIO_CODEC | 0x19)



/*PCM definitions*/
#define AUDIO_CODEC_ID_PCM              (AUDIO_CODEC | 0x800)
#define AUDIO_CODEC_ID_PCM_S16LE        (AUDIO_CODEC_ID_PCM | 0x1)
#define AUDIO_CODEC_ID_PCM_S16BE        (AUDIO_CODEC_ID_PCM | 0x2)

#define AUDIO_CODEC_ID_PCM_S32BE        (AUDIO_CODEC_ID_PCM | 0x3)
#define AUDIO_CODEC_ID_PCM_S32LE        (AUDIO_CODEC_ID_PCM | 0x4)
#define AUDIO_CODEC_ID_PCM_S24BE        (AUDIO_CODEC_ID_PCM | 0x5)
#define AUDIO_CODEC_ID_PCM_S24LE        (AUDIO_CODEC_ID_PCM | 0x6)

#define AUDIO_CODEC_ID_PCM_S8           (AUDIO_CODEC_ID_PCM | 0x7)

#define SUBTITLE_CODEC                  (0x20000000)
#define SUBTITLE_CODEC_ID_TEXT          (SUBTITLE_CODEC | 0x1)
#define SUBTITLE_CODEC_ID_SSA           (SUBTITLE_CODEC | 0x2)
#define SUBTITLE_CODEC_ID_MOV_TEXT      (SUBTITLE_CODEC | 0x3)
#define SUBTITLE_CODEC_ID_MP4S          (SUBTITLE_CODEC | 0x4)
#define SUBTITLE_CODEC_ID_DVD_SUBTITLE  (SUBTITLE_CODEC | 0x5)

#define INVALID_CODEC         (int)0

#define CHUNK_TYPE_VIDEO      0x1
#define CHUNK_TYPE_AUDIO      0x2
#define CHUNK_TYPE_SUBTITLE   0x4
#define CHUNK_TYPE_HEADER     0x8

enum which_chunk{
    CHUNK_INFO_CURRENT_CHUNK = 1,
    CHUNK_INFO_NEXT_CHUNK
};

void* PARSER_MALLOC(size_t size);
void* PARSER_REALLOC(void *ptr, size_t size);
void PARSER_FREE(void *ptr);

struct parser_chunk_info{
    int chunk_size; /*Size of the chunk in bytes*/
    long long chunk_offset; /*File Offset of the chunk. */
    long long chunk_expected_offset; /*File Offset of the chunk. */
    unsigned int       chunk_type; /*Type of the chunk. One of the following*/
	bool			   dont_read_flag;
};

struct demux_input_proto{
    int user_data, is_streamed;
    int (*dup_input)(char *filename, int *ctxt_handle, int *new_user_data);
    int (*close_input)(int ctxt_handle, int user_data);
    long long (*seek)(int user_data, long long off, int mode);
    int (*read)(int user_data, char *d, int len);
    long long (*skip)(int user_data, long long off);

    #ifdef SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS
    /*byte input functions*/
    unsigned char (*read_byte)(int user_data); 
    /*le*/
    unsigned int (*read_le16)(int user_data); 
    unsigned int (*read_le24)(int user_data); 
    unsigned int (*read_le32)(int user_data); 
    unsigned long long  (*read_le64)(int user_data); 
    /*be*/
    unsigned int (*read_be16)(int user_data); 
    unsigned int (*read_be24)(int user_data); 
    unsigned int (*read_be32)(int user_data); 
    unsigned long long  (*read_be64)(int user_data); 
    #endif /* SHIM_PARSER_EXTENDED_BYTE_READ_FUNCS */
};

#define FLAGS_KEY_FRAME         0x0001
#define FLAGS_ERROR_RECOVERED   0x8000

struct demux_output_proto{
    int user_data;
    int (*write_video)(int user_data, int track_id, char *d, int l, long long pts, long long dts, int flags);
    int (*write_audio)(int user_data, int track_id, char *d, int l, long long pts, long long dts, int flags);
    int (*write_data)(int user_data, int track_id, char *d, int l, long long pts, long long dts,  int flags);
};

struct media_video_hdr_info_s{
    int height;
    int width;
    int codec_id, codec_tag;
    unsigned short int bpp; /*bits per pixal*/
    int track_id;
    double frame_rate;
    char *track_name;
    int codec_data_size;
    char *codec_data;
    long long scale;
    char lang[4];
};

struct media_audio_hdr_info_s{
    int sample_size;
    int channel_count;
    int codec_id, codec_tag;
    int track_id;
    char *track_name;
    int codec_data_size, block_alignment;
    char *codec_data;
    unsigned short int bps; /*bits per coded sample*/
    unsigned int bitrate, sample_rate;
    long long scale;
    char    lang[4];
};

struct media_subtitle_hdr_info_s
{
    int codec_id, codec_tag;
    int track_id;
    char *track_name;
    int codec_data_size;
    char *codec_data;
    char lang[4];
};
struct media_hdr_info_s{
    int media_fourcc;
    int media_hdr_start;
    int media_hdr_size;
    unsigned char num_audio_tracks;
    unsigned char num_video_tracks;
    unsigned char num_subtitle_tracks;
    unsigned short reserved;
    /* total stream bitrate in bit/s
     * This will be 0, if not available from stream.
     * If 0, this can be calculated from the media size and the duration*/
    int bit_rate;
    unsigned long long duration; /*Total stream duration in milli seconds*/
    struct media_video_hdr_info_s *vid_info; /*array of num_video_tracks*/
    struct media_audio_hdr_info_s *aud_info; /*array of num_audio_tracks*/
    struct media_subtitle_hdr_info_s *sub_info; /*array of num_audio_tracks*/
};

typedef struct shim_seek_table_entries {
    /* This table contains the offset that we have to seek
     * to get the specified seconds*/
    unsigned long long  offset;
    unsigned int        milli_sec;
}shim_seek_table_ent_t;

typedef struct shim_seek_table {
    shim_seek_table_ent_t *ent;
    unsigned int numOfIndexEntries;
}shim_seek_table_t;

/*Functions to allocate memory*/
typedef void* (*Malloc)(size_t size);
typedef void* (*ReAlloc)(void *ptr, size_t size);
typedef void (*Free)(void *ptr);
void shim_parser_register_mem_functions(Malloc m_malloc, ReAlloc m_realloc, Free m_free);

/*Parser API prototypes*/
char *shim_parser_probe(const char *filename, const char *data, int len, const char *mime);
int  shim_parser_init_ctxt(int *p_ctxt, const char *filename, const char *mime);
void shim_parser_shutdown(int *p_ctxt);
int  shim_parser_register_ip_proto(int p_ctxt, const struct demux_input_proto *is);
int  shim_parser_register_op_proto(int p_ctxt, const struct demux_output_proto *os);
int  shim_parser_select_track(int p_ctxt, int track_type, int track_id, int enable_disable);
int  shim_parser_get_hdr_info(int p_ctxt, bool *out_status, struct media_hdr_info_s *out_hdr);
int  shim_parser_get_chunk_info(int context, enum which_chunk wc,struct parser_chunk_info *chunk_info);
int  shim_parser_demux(int p_ctxt, const char *data, int len);
int  shim_parser_seek(int p_ctxt, int seek_milli_secs, int track_id);
int  shim_parser_handle_error(int p_ctxt, long long new_offset);

#endif
