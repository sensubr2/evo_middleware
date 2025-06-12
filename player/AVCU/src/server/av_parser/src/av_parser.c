#ifdef SHIM_PARSER_LOG_DEBUG
#include <stdio.h>
#endif /* SHIM_PARSER_LOG_DEBUG */
#include <malloc.h>
#include <string.h>
#include "av_parser.h"
#include "av_parser_priv.h"
#include "parser_debug.h"

struct format_context_t
{
    struct av_parser_registry_ctrl_t *dmx;
    void *priv_data;
};

extern struct av_parser_registry_ctrl_t mp4_demux_ctrl;  
extern struct av_parser_registry_ctrl_t asf_demux_ctrl;
extern struct av_parser_registry_ctrl_t matroska_demux_ctrl;

struct  av_parser_registry_ctrl_t *parser_registry[] =
{
    &mp4_demux_ctrl,
    &asf_demux_ctrl,
    &matroska_demux_ctrl,
    NULL,
};

/*lint -e923*/
/* lint error "cast from pointer to unsigned int" is unavoidable here
 * as this file is used as a translation layer between ffmpeg and av_parsers*/
char* av_parser_probe(const char *data, int len)
{
    int i = 0;
    struct av_parser_registry_ctrl_t **parser_list = parser_registry;

    LOG_FN_ENTRY();
    while(NULL != parser_list[i])
    {
        if(NULL != parser_list[i]->probe)
        {
            if(parser_list[i]->probe(data, len) == AV_SUCCESS)
            {
                LOG_INFO("demuxer(%s) found", parser_list[i]->mime);
                LOG_FN_EXIT();
                return parser_list[i]->mime;
            }
        }
        i++;
    }

    LOG_FN_EXIT();
    return NULL;
}

int av_register_mem_functions(Malloc m_malloc, ReAlloc m_realloc, Free m_free)
{
    int retValue = -EINVAL;
    LOG_FN_ENTRY();
    if((NULL == m_malloc) || (NULL == m_realloc) || (NULL == m_free))
    {
        LOG_ERROR("some of the parameters are null");
    }
    else
    {
        LOG_INFO("registering mem functions");
        parser_priv_register_mem_functions(m_malloc, m_realloc, m_free);
        retValue = 0;
    }
    LOG_FN_EXIT();
    return retValue;
}

int  av_parser_init_ctxt(format_ctx *p_ctxt, const char *filename, const char *mime, const struct demux_input_protocol *ip)
{
    int i = 0;
    struct format_context_t *ctxt;
    struct av_parser_registry_ctrl_t **parser_list = parser_registry;

    LOG_FN_ENTRY();
    LOG_INFO("filename : %s, mime : %s", filename, mime);

    *p_ctxt = NULL;
    ctxt = (struct format_context_t*)parser_malloc(sizeof(struct format_context_t));
    if(NULL == ctxt)
    {
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    memset(ctxt, 0, sizeof(struct format_context_t));
    *p_ctxt = ctxt;

    while(NULL != parser_list[i])
    {
        if(0 == strcmp(parser_list[i]->mime, mime))
        {
            break;
        }
        i++;
    }

    if(NULL == parser_list[i])
    {
        parser_free(ctxt);
        *p_ctxt = NULL;
        LOG_ERROR("unable to find the parser for mime type '%s'", mime);
        LOG_FN_EXIT();
        return -ENOENT;
    }

    LOG_INFO("demuxer(%s) found", parser_list[i]->mime);

    ctxt->dmx = parser_list[i];

    if(NULL != ctxt->dmx->init)
    {
        int ret;
        ret = ctxt->dmx->init(&ctxt->priv_data, filename, ip);
        if(0 != ret)
        {
            parser_free(ctxt);
            *p_ctxt = NULL;
            LOG_ERROR("init() failed with errorCode : %d", ret);
            LOG_FN_EXIT();
            return ret;
        }
    }
    LOG_FN_EXIT();
    return 0;
}

int av_parser_get_header(format_ctx   p_ctxt, struct parser_hdr_info *hdr)
{
    int ret = -ENOENT;
    struct format_context_t *ctxt = p_ctxt;
    LOG_FN_ENTRY();

    memset(hdr, 0, sizeof(struct parser_hdr_info));    
    if(NULL != ctxt->dmx->get_hdr)
    {
        
        ret = ctxt->dmx->get_hdr(ctxt->priv_data, hdr);
        if(0 != ret)
        {
            LOG_ERROR("get_hdr() failed with errorCode : %d", ret);
            LOG_FN_EXIT();
            return ret;
        }
    }
    LOG_FN_EXIT();
    return ret;
}

int  av_parser_demux(format_ctx   p_ctxt, struct media_packet *pkt)
{
    int ret = -ENOENT;
    struct format_context_t *ctxt = p_ctxt;
    LOG_FN_ENTRY();
    if(NULL != ctxt->dmx->demux)
    {
        pkt->packet_data = NULL;   /*  This is just added to remove the MISRA warning. Else gives warning to make pkt a pointer to const  */
        ret = ctxt->dmx->demux(ctxt->priv_data, pkt);
        if(0 != ret)
        {
            LOG_ERROR("demux() failed with errorCode : %d", ret);
            LOG_FN_EXIT();
            return ret;
        }
    }
    LOG_FN_EXIT();
    return ret;
}

int av_parser_seek(format_ctx p_ctxt, long long seek_milli_secs, unsigned int flags)
{
    int ret = -ENOENT;
    struct format_context_t *ctxt = p_ctxt;
    LOG_FN_ENTRY();
    if(NULL != ctxt->dmx->seek)
    {
        ret = ctxt->dmx->seek(ctxt->priv_data, seek_milli_secs, flags);
        if(0 != ret)
        {
            LOG_ERROR("demux() failed with errorCode : %d", ret);
            LOG_FN_EXIT();
            return ret;
        }
    }
    LOG_FN_EXIT();
    return ret;
}

int  av_parser_shutdown(format_ctx   p_ctxt)
{
    int ret = -ENOENT;
    struct format_context_t *ctxt = p_ctxt;
    LOG_FN_ENTRY();
    if(ctxt != NULL)
    {
        if(NULL != ctxt->dmx->shutdown)
        {
                ret = ctxt->dmx->shutdown(&ctxt->priv_data);
                if(0 != ret)
                {
                    LOG_ERROR("demux() failed with errorCode : %d", ret);
                    LOG_FN_EXIT();
                    return ret;
                }
                parser_free(ctxt);    
        }
    }
    else
    {
        ret = 0;
    }
    LOG_FN_EXIT();
    return ret;
}

/*lint +e923*/
