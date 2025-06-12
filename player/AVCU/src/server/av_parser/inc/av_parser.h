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

#include <errno.h>
#include <stdbool.h>

#ifndef CONFIG_EXPOSE_INDEX_EXISTANCE
#define CONFIG_EXPOSE_INDEX_EXISTANCE 0
#endif


#define AV_SUCCESS      0 
#define AV_FAILURE     -1
#define ERROR_EOF      -2
#define ERROR_IO       -3
#define ERROR_NOMEM    -4
#define ERROR_INVAL    -5 
#define ERROR_NOENTRY  -6 

#define PKT_FLAGS_KEY_FRAME         0x0001
#define PKT_FLAGS_ERROR_RECOVERED   0x8000

struct media_packet
{
    int track_id, packet_size; 
    unsigned int  flags;
    unsigned char *packet_data;
    long long	  pts, dts, pos;
};

enum track_type_s
{
    TRACK_TYPE_UNKNOWN = 0,
    TRACK_TYPE_VIDEO,
    TRACK_TYPE_AUDIO,
    TRACK_TYPE_SUBTITLE,
    TRACK_TYPE_DATA
};

struct track_info_s
{
    enum track_type_s 	    track_type;
    unsigned int			track_id;

    /*Codec information*/
    unsigned int 	    codec_id, codec_tag;
    int                 extra_data_size;
    unsigned char		*extra_data;

    /*generic media information*/
    unsigned int 	timescale, bitrate;
    long long 	    duration;
    char     	    lang[4], *track_name;

    union
    {
        struct
        {
            /*Audio Specific information*/
            unsigned int 	sample_rate;
            unsigned int	block_alignment, channel_count, sample_size;
            unsigned int    bytes_per_frame; /*used ni case of PCM*/
        }aud;

        struct
        {
            /*video specific information*/
            unsigned int 	height, width;
            unsigned int    bits_per_pixel, bits_per_coded_sample;
            double 		    frame_rate;
        }vid;
    }u;

    struct track_info_s *next;
    void *priv_data;
    unsigned int flags;
};

/*This function print all the track informations*/
void print_track_info(const struct track_info_s *track);

struct parser_hdr_info
{
    long long             duration;
    unsigned int            timescale, bitrate;
    bool                      container_seekable ;
    struct track_info_s *tracks;
};

struct demux_input_protocol
{
    void           *user_data;
    long long    (*seek)(void *user_data, long long off, int mode);
    int            (*read)(void *user_data, unsigned char *buf, int len);
    bool          (*is_eof)(void *user_data);
    int            (*is_url_streamed)(void *user_data);        

    /* These two functions are used in opening and closing
     * new file contexts*/
    int (*dup_input)(const char *filename, struct demux_input_protocol *ip);
    int (*close_input)(void *user_data);
};

/*Functions to allocate memory*/
typedef void* (*Malloc)(unsigned int size);
typedef void* (*ReAlloc)(void *ptr, unsigned int size);
typedef void (*Free)(void *ptr);
typedef struct format_context_t *format_ctx;

void av_parser_framework_init(void);

/* All functions which returns int returns 0 for success and a negative value for failure.
 * on failure the value returned is system error value;
 * -EIO, -ENOVAL etc */
int av_register_mem_functions(Malloc m_malloc, ReAlloc m_realloc, Free m_free);


/*Parser API prototypes*/
char* av_parser_probe(const char *data, int len);
int  av_parserurl_fclose_init_ctxt(int *p_ctxt, const char *filename, const char *mime, const struct demux_input_protocol *ip);
int av_parser_shutdown(format_ctx p_ctxt);

int  av_parser_select_track(int p_ctxt, unsigned int track_id, int enable_disable);
int  av_parser_get_header(format_ctx p_ctxt, struct parser_hdr_info *hdr);
int  av_parser_demux(format_ctx p_ctxt, struct media_packet *pkt);
int  av_parser_seek(format_ctx p_ctxt, long long seek_milli_secs, unsigned int flags);
int  av_parser_init_ctxt(format_ctx *p_ctxt, const char *filename, const char *mime, const struct demux_input_protocol *ip);
#endif
