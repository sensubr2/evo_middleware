#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdlib.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavformat/url.h>

void av_parser_framework_init(void);

char *which_parser;


void av_register_plugins(void)
{
#ifndef FF    
	extern AVInputFormat    nds_mp4_demuxer, nds_asf_demuxer, nds_matroska_demuxer;
	extern  URLProtocol		ff_file_protocol;
	extern  URLProtocol		ff_http_protocol;
	extern  URLProtocol		ff_tcp_protocol;
    avcodec_register_all();

	av_register_input_format(&nds_mp4_demuxer);
	av_register_input_format(&nds_asf_demuxer);
	av_register_input_format(&nds_matroska_demuxer);


    ffurl_register_protocol(&ff_file_protocol, sizeof(URLProtocol));
    ffurl_register_protocol(&ff_http_protocol, sizeof(URLProtocol));
    ffurl_register_protocol(&ff_tcp_protocol, sizeof(URLProtocol));

	av_parser_framework_init();
    which_parser = "shim" ;
#else
    av_register_all();
#endif
    struct stat s;
    if(stat("./output", &s) < 0)
    {
        fprintf(stderr, "output folder doesn't exist, create it");
        mkdir("./output", S_IRWXU);
    }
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
int main(int argc, char *argv[])
{
    int i;
    FILE *fp[64], *fp1[64];
    AVPacket pkt, pkt1;
    AVFormatContext *pFormatCtx = NULL, *p1FormatCtx = NULL;
    int64_t last_pts = 0;


	av_register_plugins();

	if(1 == argc)
	{
		fprintf(stderr, "usage %s <filename> ", argv[1]);
		abort();
	}

    if(avformat_open_input(&pFormatCtx, argv[1], NULL,  NULL)!=0)
	{
		fprintf(stderr, "av_open_input_file(%s) failed", argv[1]);
        abort();
    }
    if(avformat_open_input(&p1FormatCtx, argv[1], NULL,  NULL)!=0)
	{
		fprintf(stderr, "av_open_input_file(%s) failed", argv[1]);
        abort();
    }

    if(avformat_find_stream_info(pFormatCtx, NULL) < 0)
    {
        fprintf(stderr, "av_find_stream_info(%s) failed()", argv[1]);
        avformat_close_input(&pFormatCtx);
        abort();
    }
    if(avformat_find_stream_info(p1FormatCtx, NULL) < 0)
    {
        fprintf(stderr, "av_find_stream_info(%s) failed()", argv[1]);
        avformat_close_input(&p1FormatCtx);
        abort();
    }
    av_dump_format(pFormatCtx,0,NULL,0);
    av_dump_format(p1FormatCtx,0,NULL,0);


    fprintf(stderr, "\n\n\n");
    for(i = 0; i < pFormatCtx->nb_streams;i++)
    {
        char filename[128];
        uint32_t checksum = 0;
        snprintf(filename, 128, "output/1_%d_track_%s", pFormatCtx->streams[i]->id, which_parser);
        checksum = compute_check_sum(pFormatCtx->streams[i]->codec->extradata, pFormatCtx->streams[i]->codec->extradata_size);
        fprintf(stderr, "track_id: %d, bpcs: %u, codec_id:%#x checksum: %#x,  size:%u\n",
                        pFormatCtx->streams[i]->id,                        
                        pFormatCtx->streams[i]->codec->bits_per_coded_sample,
                        pFormatCtx->streams[i]->codec->codec_id,
                        checksum, pFormatCtx->streams[i]->codec->extradata_size);
        fp[i] = fopen(filename, "wb");
    }
    fprintf(stderr, "\n\n\n");

    fprintf(stderr, "\n\n\n");
    for(i = 0; i < p1FormatCtx->nb_streams;i++)
    {
        char filename[128];
        uint32_t checksum = 0;
        snprintf(filename, 128, "output/2_%d_track_%s", p1FormatCtx->streams[i]->id, which_parser);
        checksum = compute_check_sum(p1FormatCtx->streams[i]->codec->extradata, p1FormatCtx->streams[i]->codec->extradata_size);
        fprintf(stderr, "track_id: %d, bpcs: %u, codec_id:%#x checksum: %#x,  size:%u\n",
                        p1FormatCtx->streams[i]->id,                        
                        p1FormatCtx->streams[i]->codec->bits_per_coded_sample,
                        p1FormatCtx->streams[i]->codec->codec_id,
                        checksum, p1FormatCtx->streams[i]->codec->extradata_size);
        fp1[i] = fopen(filename, "wb");
    }
    fprintf(stderr, "\n\n\n");

	pFormatCtx->flags |= AVFMT_FLAG_GENPTS;
	p1FormatCtx->flags |= AVFMT_FLAG_GENPTS;

    if(av_seek_frame(pFormatCtx, 0, 0, 0) < 0)
    {
        fprintf(stderr, "av_seek_frame(0) failed, max duration : %lli", pFormatCtx->duration);
        abort();
    }
    if(av_seek_frame(p1FormatCtx, 0, 0, 0) < 0)
    {
        fprintf(stderr, "av_seek_frame(0) failed, max duration : %lli", p1FormatCtx->duration);
        abort();
    }


    int ret = 0, ret1 = 0;
    while((ret == 0) || (ret1 == 0))
    {        
        int64_t dts_in_msec;

        ret = av_read_frame(pFormatCtx,&pkt) < 0;
        ret1 = av_read_frame(pFormatCtx,&pkt1) < 0;


        if(!ret)
        {
            pkt.pts = (pkt.pts > 0) ? pkt.pts : 0;
            pkt.dts = (pkt.dts > 0) ? pkt.dts : 0;
        }

        if(!ret1)
        {
            pkt1.pts = (pkt1.pts > 0) ? pkt1.pts : 0;
            pkt1.dts = (pkt1.dts > 0) ? pkt1.dts : 0;
        }

        {
            if(!ret)
            {
                last_pts = (int64_t)((pkt.pts * 1000.0) * av_q2d(pFormatCtx->streams[pkt.stream_index]->time_base));
                dts_in_msec = (int64_t)((pkt.dts * 1000.0) * av_q2d(pFormatCtx->streams[pkt.stream_index]->time_base));
                fprintf(stderr, " track_id:%2d,size:%5u,flags:%1u,pts:%lli,dts:%lli\n",  pFormatCtx->streams[pkt.stream_index]->id, pkt.size, pkt.flags,  last_pts, dts_in_msec);
            }

            if(!ret1)
            {
                last_pts = (int64_t)((pkt.pts * 1000.0) * av_q2d(p1FormatCtx->streams[pkt1.stream_index]->time_base));
                dts_in_msec = (int64_t)((pkt.dts * 1000.0) * av_q2d(p1FormatCtx->streams[pkt1.stream_index]->time_base));
                fprintf(stderr, "#track_id:%2d,size:%5u,flags:%1u,pts:%lli,dts:%lli\n",  p1FormatCtx->streams[pkt1.stream_index]->id, pkt1.size, pkt1.flags,  last_pts, dts_in_msec);
            }
        }
        
        if(!ret)
        {
            fwrite(pkt.data, pkt.size, 1, fp[pkt.stream_index]);
            av_free_packet(&pkt);
        }

        if(!ret1)
        {
            fwrite(pkt1.data, pkt1.size, 1, fp1[pkt1.stream_index]);        
            av_free_packet(&pkt1);
        }

    }

    for(i = 0; i < pFormatCtx->nb_streams;i++)
    {
        fclose(fp[i]);
    }
    avformat_close_input(&pFormatCtx);

    for(i = 0; i < p1FormatCtx->nb_streams;i++)
    {
        fclose(fp1[i]);
    }    
    avformat_close_input(&p1FormatCtx);


	return 0;
}
