#include <stdio.h>
#include <string.h>
#include "av_parser.h"
#include "av_parser_priv.h"

#include "parser_debug.h"


Malloc 		fn_malloc;
ReAlloc	 	fn_realloc;
Free    	fn_free;

void* parser_malloc(uint32_t size)
{
    void *ptr = NULL;
    LOG_FN_ENTRY();
    if(NULL != fn_malloc)
    {
        ptr = fn_malloc(size);
        if(NULL == ptr)
        {
            LOG_ERROR("parser_malloc(%u) failed", size);
        }
    }
    else
    {
        LOG_ERROR("malloc() function not registered");
    }
    LOG_FN_EXIT();
    return ptr;
}

void* parser_realloc(void *address, uint32_t size)
{
    void *ptr = NULL;
    LOG_FN_ENTRY();
    if(NULL != fn_realloc)
    {
        ptr = fn_realloc(address, size);
        if(NULL == ptr)
        {
            LOG_ERROR("parser_realloc(%u) failed", size);
        }
    }
    else
    {
        LOG_ERROR("realloc() function not registered");
    }
    LOG_FN_EXIT();
    return ptr;
}

void parser_free(void *ptr)
{
    LOG_FN_ENTRY();
    if(NULL != fn_free)
    {
        if(NULL != ptr)
        {
            fn_free(ptr);
        }
    }
    else
    {
        LOG_ERROR("free() function not registered");
    }
    LOG_FN_EXIT();
    return;
}

void parser_priv_register_mem_functions(Malloc m_malloc, ReAlloc m_realloc, Free m_free)
{
    fn_malloc = m_malloc;
    fn_realloc =  m_realloc;
    fn_free = m_free;
}

#ifdef SHIM_PARSER_LOG_DEBUG
char g_buffer_fourcc[32];
char* fourcc_to_str(uint32_t tag)
{
    char *ptr = (char*)&tag;
    sprintf(g_buffer_fourcc, "'%c', '%c', '%c', '%c'", ptr[0] == 0 ? ' ' : ptr[0],
                                                            ptr[1] == 0 ? ' ' : ptr[1],
                                                            ptr[2] == 0 ? ' ' : ptr[2], 
                                                            ptr[3] == 0 ? ' ' : ptr[3]);
    return g_buffer_fourcc;
}
#endif /* SHIM_PARSER_LOG_DEBUG */

int ip_content_streamed(const struct demux_input_protocol *ip)
{
    /*default value is no*/
    int ret = 0;
    if(NULL != ip->is_url_streamed)
    {
        ret = ip->is_url_streamed(ip->user_data);
    }
    return ret;
}

int ip_open_file(const struct demux_input_protocol *ip, const char *filename, struct demux_input_protocol *ip_new)
{
    int ret = ERROR_NOENTRY;
    if(NULL != ip->dup_input)
    {
        ret = ip->dup_input(filename, ip_new);
        if(0 != ret)
        {
            memset(ip_new, 0, sizeof(struct demux_input_protocol));
        }
    }
    return ret;
}

int ip_close_file(const struct demux_input_protocol *ip)
{
    int ret = ERROR_NOENTRY;
    if(NULL != ip->close_input)
    {
        ret = ip->close_input(ip->user_data);
    }

    return ret;
}

int ip_read_n_bytes(const struct demux_input_protocol *ip, uint8_t * const bytes, int size)
{
    int ret = ERROR_NOENTRY;
    LOG_FN_ENTRY();
    if(NULL != ip->read)
    {
        ret = ip->read(ip->user_data, bytes, (int)size);
        if(size != ret)
        {
            LOG_ERROR("read(%u) : but read only %d bytes", size, ret);
        }
    }
    LOG_FN_EXIT();
    return ret;
}

uint32_t ip_read_byte(const struct demux_input_protocol *ip)
{
    uint8_t byt;
    if(ip_read_n_bytes(ip, &byt, 1) != 1)
    {
        byt = 0;
    }

    return byt;
}

uint32_t ip_read_be16(const struct demux_input_protocol *ip)
{
    uint8_t data[2];
    if(ip_read_n_bytes(ip, data, 2) != 2)
    {
        data[0] = data[1] = 0;
    }
    return (uint32_t)(((uint32_t)data[0] << 8) | (uint32_t)(data[1]));
}

uint32_t ip_read_be24(const struct demux_input_protocol *ip)
{
    uint8_t data[3];
    if(ip_read_n_bytes(ip, data, 3) != 3)
    {
        memset(data, 0, 3);
    }
    return (uint32_t)(((uint32_t)data[0] << 16) | ((uint32_t)data[1] << 8) | (uint32_t)(data[2]));
}

uint32_t ip_read_be32(const struct demux_input_protocol *ip)
{
    uint8_t data[4];
    if(ip_read_n_bytes(ip, data, 4) != 4)
    {
        memset(data, 0, 4);
    }
    return (uint32_t)(((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) | ((uint32_t)data[2] << 8) | (uint32_t)(data[3]));
}

unsigned long long ip_read_be64(const struct demux_input_protocol *ip)
{
    unsigned long long value = ip_read_be32(ip);

    value =  value <<32;

    value |= ip_read_be32(ip);

    return value;
}

uint32_t ip_read_le16(const struct demux_input_protocol *ip)
{
    uint8_t data[2];
    if(ip_read_n_bytes(ip, data, 2) != 2)
    {
        data[0] = data[1] = 0;
    }
    return (uint32_t)((uint32_t)(data[0]) | ((uint32_t)data[1] << 8));
}

uint32_t ip_read_le24(const struct demux_input_protocol *ip)
{
    uint8_t data[3];
    if(ip_read_n_bytes(ip, data, 3) != 3)
    {
        memset(data, 0, 3);
    }
    return (uint32_t)((uint32_t)(data[0]) | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16));
}

uint32_t ip_read_le32(const struct demux_input_protocol *ip)
{
    uint8_t data[4];
    if(ip_read_n_bytes(ip, data, 4) != 4)
    {
        memset(data, 0, 4);
    }
    return (uint32_t)((uint32_t)(data[0]) | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24));
}

unsigned long long ip_read_le64(const struct demux_input_protocol *ip)
{

    unsigned long long val1;
    unsigned long long val2;

    val1 = ip_read_le32(ip);
    val2 = ip_read_le32(ip);
   
    val2 = val2<< 32U;

    return val1 | val2;
}

long long ip_seek(const struct demux_input_protocol *ip, long long off, int mode)
{
    long long ret = ERROR_NOENTRY;
    LOG_FN_ENTRY();
    if(NULL != ip->seek)
    {
        ret = ip->seek(ip->user_data, off, mode);
        if(ret < 0)
        {
            LOG_ERROR("seek(off:%lli, mode:%d) : error: %lli", off, mode, ret);
        }
    }
    LOG_FN_EXIT();
    return ret;
}

bool ip_is_eof(const struct demux_input_protocol *ip)
{
    return ip->is_eof(ip->user_data) ? true : false;
}

long long ip_ftell(const struct demux_input_protocol *ip)
{
    return ip_seek(ip, (long long)0, SEEK_CUR);
}

long long ip_skip(const struct demux_input_protocol *ip, long long skip_bytes)
{
    return ip_seek(ip, skip_bytes, SEEK_CUR);
}

struct track_info_s *new_track_info(void)
{
    struct track_info_s *tk = NULL;
    LOG_FN_ENTRY();
    tk = (struct track_info_s *)parser_malloc(sizeof(struct track_info_s));
    if(NULL != tk)
    {
        memset(tk, 0, sizeof(struct track_info_s));
        strcpy(tk->lang, "und");
        tk->next = NULL;
    }
    else
    {
        LOG_ERROR("malloc(%u) failed", sizeof(struct track_info_s));
    }
    LOG_FN_EXIT();
    return tk;
}

void delete_track_info(struct track_info_s **s)
{
    if(*s != NULL)
    {
        parser_free((*s)->track_name);
        parser_free((*s)->extra_data);
        parser_free((*s));
        *s = NULL;
    }
}

unsigned int mem_get_be16(const uint8_t *s)
{
    unsigned int val;
    val = (unsigned int)(((unsigned int)s[0] << 8) | (unsigned int)(s[1]));
    return val;
}

unsigned int mem_get_be24(const uint8_t *s)
{
    unsigned int val;
    val = (unsigned int)(((unsigned int)s[0]<<16) | ((unsigned int)s[1]<<8) | (unsigned int)(s[2]));
    return val;
}
unsigned int mem_get_be32(const uint8_t *s)
{
    unsigned int val;
    val = (unsigned int)(((unsigned int)s[0]<<24) + ((unsigned int)s[1]<<16) + ((unsigned int)s[2]<<8) + (unsigned int)s[3]);
    return val;
}
unsigned int mem_get_le32(const uint8_t *s)
{
    unsigned int val;
    val = (unsigned int)(((unsigned int)s[3]<<24) + ((unsigned int)s[2]<<16) + ((unsigned int)s[1]<<8) + (unsigned int)s[0]);
    return val;
}

unsigned long long mem_get_be64(const uint8_t *s)
{
    unsigned long long val;
    val = (unsigned long long)(((unsigned long long)s[0]<<24) + ((unsigned long long)s[1]<<16) + ((unsigned long long)s[2]<<8) + ((unsigned long long)s[3]))<<32 | ((unsigned long long)((unsigned long long)s[4]<<24) + ((unsigned long long)s[5]<<16) + ((unsigned long long)s[6]<<8) + (unsigned long long)(s[7]));
    return val;
}

void print_track_info(const struct track_info_s *track)
{
#ifdef SHIM_PARSER_LOG_DEBUG
    LOG_FN_ENTRY();
    if(NULL != track)
    {
        LOG_INFO("track_id         : %#x", track->track_id);
        LOG_INFO("codec_id         : %#x", track->codec_id);
        LOG_INFO("codec_tag        : %#x, '%s'", track->codec_tag, fourcc_to_str(track->codec_tag));
        LOG_INFO("extra_data_size  : %u",  track->extra_data_size);
        LOG_INFO("timescale        : %u",  track->timescale);
        LOG_INFO("duration         : %lli",track->duration);
        LOG_INFO("bitrate          : %u",  track->bitrate);
        if(track->track_type == TRACK_TYPE_VIDEO)
        {
            LOG_INFO("Track Type    : Video");
            LOG_INFO("Video Width   : %u", track->u.vid.width);
            LOG_INFO("Video Height  : %u", track->u.vid.height);
            LOG_INFO("bits_per_pixel: %u", track->u.vid.bits_per_pixel);            
            LOG_INFO("frame_rate    : %lf",track->u.vid.frame_rate);
            LOG_INFO("bits_per_coded_sample: %u", track->u.vid.bits_per_coded_sample);
        }
        else if(track->track_type == TRACK_TYPE_AUDIO)
        {
            LOG_INFO("Track Type     : Audio");
            LOG_INFO("sample_rate    : %u", track->u.aud.sample_rate);
            LOG_INFO("block_alignment: %u", track->u.aud.block_alignment); 
            LOG_INFO("channel_count  : %u", track->u.aud.channel_count); 
            LOG_INFO("sample_size    : %u", track->u.aud.sample_size); 
        }
        else if(track->track_type == TRACK_TYPE_SUBTITLE)
        {
            LOG_INFO("Track Type     : Subtitle");
        }
        else
        {
            LOG_INFO("track_type     : unknown");
        }
    }
    LOG_FN_EXIT();
#endif /* SHIM_PARSER_LOG_DEBUG */
return;
}
