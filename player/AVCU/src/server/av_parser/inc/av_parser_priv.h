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

#include "av_parser.h"


typedef unsigned int uint32_t;
typedef unsigned short int uint16_t;
typedef unsigned char uint8_t;

#define MAKE_ID_LE(a,b,c,d) (unsigned int)((unsigned int)(a) | ((unsigned int)(b) << (unsigned int)8) | ((unsigned int)(c) << (unsigned int)16) | ((unsigned int)(d) << (unsigned int)24))
#define MAKE_ID_BE(a,b,c,d) (unsigned int)((unsigned int)(d) | ((unsigned int)(c) << (unsigned int)8) | ((unsigned int)(b) << (unsigned int)16) | ((unsigned int)(a) << (unsigned int)24))

#define __UNUSED_VARIABLE(x) (void)(x)

#define GOTO    /*lint -e801 */ goto

struct av_parser_registry_ctrl_t
{
    char mime[4];
    int  (*probe)(const char *data, int len);
    int  (*init)(void **ctxt, const char *filename, const struct demux_input_protocol *ip);
    int  (*get_hdr)(void *p_ctxt, struct parser_hdr_info *hdr);
    int  (*demux)(void *p_ctxt, struct media_packet *pkt);
    int  (*shutdown)(void **parser);
    int  (*seek)(void *parser, long long milli_second_seek, uint32_t flags);
};


char* fourcc_to_str(uint32_t tag);

void* parser_realloc(void *address, uint32_t size);
void* parser_malloc(uint32_t size);
void parser_free(void *ptr);

void parser_priv_register_mem_functions(Malloc m_malloc, ReAlloc m_realloc, Free m_free);


bool    ip_is_eof(const struct demux_input_protocol *ip);
long long ip_ftell(const struct demux_input_protocol *ip);
long long ip_seek(const struct demux_input_protocol *ip, long long off, int mode);
long long ip_skip(const struct demux_input_protocol *ip, long long skip_bytes);

int ip_content_streamed(const struct demux_input_protocol *ip);
int ip_open_file(const struct demux_input_protocol *ip, const char *filename, struct demux_input_protocol *ip_new);
int ip_close_file(const struct demux_input_protocol *ip);

inline int ip_read_n_bytes(const struct demux_input_protocol *ip, uint8_t * const bytes, int size);
inline uint32_t ip_read_byte(const struct demux_input_protocol *ip);

unsigned long long ip_read_le64(const struct demux_input_protocol *ip);
uint32_t ip_read_le32(const struct demux_input_protocol *ip);
uint32_t ip_read_le24(const struct demux_input_protocol *ip);
uint32_t ip_read_le16(const struct demux_input_protocol *ip);

unsigned long long ip_read_be64(const struct demux_input_protocol *ip);
uint32_t ip_read_be32(const struct demux_input_protocol *ip);
uint32_t ip_read_be24(const struct demux_input_protocol *ip);
uint32_t ip_read_be16(const struct demux_input_protocol *ip);


unsigned int mem_get_be16(const uint8_t *s);
unsigned int mem_get_be24(const uint8_t *s);
unsigned int mem_get_be32(const uint8_t *s);
unsigned long long mem_get_be64(const uint8_t *s);
unsigned int mem_get_le32(const uint8_t *s);

struct track_info_s *new_track_info(void);
void delete_track_info(struct track_info_s **s);


#define THIS_SHOULD_NOT_HAPPEN() LOG_ERROR("Err: this is logical error, please report back with the sample")

#endif
