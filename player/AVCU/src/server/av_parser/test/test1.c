#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdlib.h>
#include <signal.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavformat/url.h>

void av_parser_framework_init(void);

char *which_parser;

void sig_handle(int signum)
{
    switch(signum)
    {
        case SIGINT:
                fprintf(stderr, "ctrl-c is pressed\n"); 
                break;
        case SIGILL:
                fprintf(stderr, "illegal instruction\n");
                break;
        case SIGABRT:
                fprintf(stderr, "Abort() was called\n");
                break;               
        case SIGFPE:
                fprintf(stderr, "floating point instruction error\n");
                break;
        default:
                fprintf(stderr, "unknown signl number : %d\n", signum);
                break;
    }
    fprintf(stderr, "\n crashed \n");
}


void av_register_plugins(void)
{
#ifndef FF
	extern AVInputFormat    nds_mp4_demuxer, nds_asf_demuxer, nds_matroska_demuxer;
	extern  URLProtocol		ff_file_protocol;
	extern  URLProtocol		ff_http_protocol;
	extern  URLProtocol		ff_tcp_protocol;

	av_register_input_format(&nds_mp4_demuxer);
	av_register_input_format(&nds_asf_demuxer);
	av_register_input_format(&nds_matroska_demuxer);

    ffurl_register_protocol(&ff_file_protocol, sizeof(URLProtocol));
    ffurl_register_protocol(&ff_http_protocol, sizeof(URLProtocol));
    ffurl_register_protocol(&ff_tcp_protocol, sizeof(URLProtocol));

    avcodec_register_all();
    avformat_network_init();

	av_parser_framework_init();
    which_parser = "shim" ;

#else
    which_parser= "ff" ;
    av_register_all();
#endif

#ifdef ENABLE_SIGNALS
    signal(SIGINT, sig_handle);
    signal(SIGILL, sig_handle);
    signal(SIGABRT, sig_handle);
    signal(SIGFPE, sig_handle);
#endif    
}

uint32_t compute_check_sum(uint8_t *buffer, uint32_t size)
{
    uint32_t checksum = (uint32_t)-1, i =0;

    if(size == 0)
    {
        return 0;
    }
    for(i = 0; i < size; i++)
    {
        checksum += (checksum ^ buffer[i]);
    }

    return checksum;
}

int parse_file(char *filename)
{
    AVPacket pkt;
    AVFormatContext *pFormatCtx = NULL;

    if(avformat_open_input(&pFormatCtx, filename, NULL,  NULL) != 0)
	{
		fprintf(stderr, "av_open_input_file(%s) failed", filename);
        abort();
    }
#if 0
    if(avformat_find_stream_info(pFormatCtx, NULL) < 0)
    {
        fprintf(stderr, "av_find_stream_info(%s) failed()", filename);
        avformat_close_input(&pFormatCtx);
        abort();
    }
#endif
    av_dump_format(pFormatCtx,0,NULL,0);

	pFormatCtx->flags |= AVFMT_FLAG_GENPTS;
    if(av_seek_frame(pFormatCtx, 0, 0, 0) < 0)
    {
        fprintf(stderr, "av_seek_frame(0) failed, max duration : %lli", pFormatCtx->duration);
        abort();
    }

    while(av_read_frame(pFormatCtx,&pkt) >= 0)
    {
     //   fprintf(stderr, "track_id:%2d,size:%5u,flags:%1u,pts:%lli, dts:%lli\n", pFormatCtx->streams[pkt.stream_index]->id, pkt.size, pkt.flags,  pkt.pts, pkt.dts);
        av_free_packet(&pkt);
    }


    avformat_close_input(&pFormatCtx);

    return 0;
}


int main(int argc, char *argv[])
{
    int i;

	if(1 == argc)
	{
		fprintf(stderr, "usage %s <filename> ", argv[1]);
		abort();
	}

	av_register_plugins();

    for(i = 1; i < argc; i++)
    {
        fprintf(stdout, "parsing file : %s\n", argv[i]);
        parse_file(argv[i]);
    }

#ifndef FF
    avformat_network_deinit();
#endif

	return 0;
}
