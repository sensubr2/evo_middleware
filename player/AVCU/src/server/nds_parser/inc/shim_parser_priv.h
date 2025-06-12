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
*  File Name           :  shim_parser_priv.h
*  Author              :  Babu Shanmugam
*  Originated          :  28, July, 2009
*
*  Description         :  Codec parser program
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef __PARSER_PRIV_H__
#define __PARSER_PRIV_H__

#include "parser_debug.h"

#include "config.h"
#include "libavutil/mem.h"

#define SHIM_PARSER_FILENAME_MAX (1024)

/*lint -e923*/

#define GOTO  /*lint -e(801) */goto

#define MAKE_ID(a, b, c, d) (unsigned int)( (d<<24) | (c<<16) | (b<<8) | a  )


enum{
    PARSER_STATE_DEINIT = 0,
    PARSER_STATE_INIT = 0x1,
    PARSER_STATE_IP_REGISTERED = 0x2,
    PARSER_STATE_OP_REGISTERED = 0x4,
    PARSER_STATE_READY = 0x8,
    PARSER_STATE_HDR_OBTAINED = 0x10,
};
#if 1 
typedef unsigned int uint32_t;
typedef unsigned short int uint16_t;
typedef unsigned char uint8_t;
typedef unsigned long long uint64_t ;
typedef long long int64_t ;
#endif

struct parser_registry_ctrl_t{
    char mime[16]; /*Upto 4 extensions seperated with space*/
    int (*probe)(const char *data, int len);
    int (*init)(void **parser, const char *filename);
    bool (*get_hdr_info)(const void *parser, struct media_hdr_info_s *out_hdr);
    int (*register_input_proto)(void *parser, const struct demux_input_proto *is);
    int (*register_output_proto)(void *parser, const struct demux_output_proto *is);
    int (*select_track)(void *parser, int track_type, int track_id, int enable_disable);
    int (*get_chunk_info)(int p_ctxt, enum which_chunk wc, struct parser_chunk_info *chunk_info);
    int (*demux)(const void *parser, const unsigned char *data, int data_len);
    int (*shutdown)(void **parser);
    int (*seek)(void *parser, int milli_second_seek, int track_id);
    int (*error_recovery)(void *parser, int64_t new_offset);
};

struct parser_context_t{
    struct parser_registry_ctrl_t *dmx;
    void *parser_ctxt;
    int parser_state;
};

struct codec_profile_id_s{
    int codec_id;
    int profile_id;
};

int decoder_find_codec(int profile_id);


unsigned int shim_get_byte(const unsigned char *s);
unsigned int shim_get_le16(const unsigned char *s);
unsigned int shim_get_be16(const unsigned char *s);
unsigned int shim_get_le24(const unsigned char *s);
unsigned int shim_get_be24(const unsigned char *s);
unsigned int shim_get_le32(const unsigned char *s);
unsigned int shim_get_be32(const unsigned char *s);
unsigned long long shim_get_le64(const unsigned char *s);
unsigned long long shim_get_be64(const unsigned char *s);

#endif
