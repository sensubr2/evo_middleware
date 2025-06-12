#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <stdlib.h>
#include <signal.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavformat/url.h>

void sig_handle(int signum);
void av_register_plugins(void);
void av_parser_framework_init(void);
uint32_t compute_check_sum(uint8_t *buffer, uint32_t size);
char *which_parser;

void av_register_plugins(void)
{
#ifndef FFMPEG_PARSER 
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
    which_parser = (char*)"shim" ;

#else
    which_parser= (char*)"ff" ;
    av_register_all();
#endif

    struct stat s;
    if(stat("./output", &s) < 0)
    {
        fprintf(stdout, "output folder doesn't exist, create it");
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
    FILE *fp[64];
    AVPacket pkt;
    AVFormatContext *pFormatCtx = NULL;
    int track_id = -1, i, ret;
    int64_t  last_pts = 0, num_pkts = 0;

	av_register_plugins();

	if(1 == argc)
	{
		fprintf(stdout, "usage %s <filename> ", argv[1]);
		abort();
	}

    if(avformat_open_input(&pFormatCtx, argv[1], NULL,  NULL)!=0)
	{
		fprintf(stdout, "av_open_input_file(%s) failed", argv[1]);
        abort();
    }

#if 0 
    if(avformat_find_stream_info(pFormatCtx, NULL) < 0)
    {
        fprintf(stdout, "av_find_stream_info(%s) failed()", argv[1]);
        avformat_close_input(&pFormatCtx);
        abort();
    }
#endif

    av_dump_format(pFormatCtx,0,NULL,0);


    fprintf(stdout, "\n\n\n");

    for(i = 0; i < pFormatCtx->nb_streams;i++)
    {
        int temp_count = 0;
		char filename[128];
        uint32_t checksum = 0;
        snprintf(filename, 128, "output/%d_track_%s", pFormatCtx->streams[i]->id, which_parser);
        checksum = compute_check_sum(pFormatCtx->streams[i]->codec->extradata, pFormatCtx->streams[i]->codec->extradata_size);
        fprintf(stderr, "track_id: %d, bpcs: %u, codec_id:%#x checksum: %#x,  size:%u\n",
                        pFormatCtx->streams[i]->id,                        
                        pFormatCtx->streams[i]->codec->bits_per_coded_sample,
                        pFormatCtx->streams[i]->codec->codec_id,
                        checksum, pFormatCtx->streams[i]->codec->extradata_size);
        if((pFormatCtx->streams[i]->codec->codec_type == AVMEDIA_TYPE_AUDIO) || (pFormatCtx->streams[i]->codec->codec_type == AVMEDIA_TYPE_VIDEO))
        {
            if((track_id == -1) || (pFormatCtx->streams[i]->codec->codec_type == AVMEDIA_TYPE_VIDEO))
            {
                track_id = pFormatCtx->streams[i]->id;
            }
        }
        fp[i] = fopen(filename, "wb");

		fprintf(stderr, "\n");
		for(temp_count = 0; temp_count < pFormatCtx->streams[i]->codec->extradata_size ; temp_count++)
	    {
           fprintf(stderr, " %d ",pFormatCtx->streams[i]->codec->extradata[temp_count]);
		}
		fprintf(stderr, "\n");
    }

    fprintf(stdout, "\n\n\n");

	pFormatCtx->flags |= AVFMT_FLAG_GENPTS;

#ifndef FFMPEG_PARSER 
    if(av_seek_frame(pFormatCtx, 0, 0, 0) < 0)
    {
        fprintf(stderr, "av_seek_frame(0) failed, max duration : %lli", pFormatCtx->duration);
        abort();
    }
#endif

    last_pts = 0;
    num_pkts = 1;
    while((ret = av_read_frame(pFormatCtx,&pkt)) >= 0)
    {
        uint32_t checksum = 0;
        int64_t dts_in_msec, pts_in_msec;

//        checksum = compute_check_sum(pkt.data, pkt.size);
        pkt.pts = (pkt.pts > 0) ? pkt.pts : 0;
        pkt.dts = (pkt.dts > 0) ? pkt.dts : 0;

        pts_in_msec = (int64_t)((pkt.pts * 1000.0) * av_q2d(pFormatCtx->streams[pkt.stream_index]->time_base));
        dts_in_msec = (int64_t)((pkt.dts * 1000.0) * av_q2d(pFormatCtx->streams[pkt.stream_index]->time_base));

        fprintf(stderr, "track_id:%2d,size:%5u,flags:%1u,pts:%lli, dts:%lli, checksum=%u\n", pFormatCtx->streams[pkt.stream_index]->id,
                                                                                pkt.size, pkt.flags,  pts_in_msec, dts_in_msec, checksum);
        fwrite(pkt.data, pkt.size, 1, fp[pkt.stream_index]);
        av_free_packet(&pkt);
#if 0	
        if((num_pkts % 20000 == 19999) && (pkt.pts != AV_NOPTS_VALUE))
        {
            fprintf(stderr, "Seeking in time to %lli from %lli\n", pts_in_msec - 100000, pts_in_msec);
            if(av_seek_frame(pFormatCtx, pkt.stream_index, pkt.pts-100/av_q2d(pFormatCtx->streams[pkt.stream_index]->time_base), 0) < 0)
            {
                fprintf(stdout, "av_seek_frame(0) failed, max duration : %lli", pFormatCtx->duration);
                break;
            }
        }
#endif		
        if(pFormatCtx->streams[pkt.stream_index]->id == track_id)
        {
            last_pts = pts_in_msec;
        }
        num_pkts++;
    }
#if 1 
    if(ret != AVERROR_EOF)
    {
        printf("error : %d\n", ret);
        abort();
    }
#endif	

    for(i = 0; i < pFormatCtx->nb_streams;i++)
    {
        fclose(fp[i]);
    }

    avformat_close_input(&pFormatCtx);

    fprintf(stderr, "\nduration_in_msecs %lli\n",(int64_t)(last_pts));

	return 0;
}
