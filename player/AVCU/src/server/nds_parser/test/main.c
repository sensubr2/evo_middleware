// w
// avcodec_sample.cpp

// A small sample program that shows how to use libavformat and libavcodec to
// read video from a file.
//
// Use
//
// g++ -o avcodec_sample avcodec_sample.cpp -lavformat -lavcodec -lz
//
// to build (assuming libavformat and libavcodec are correctly installed on
// your system).
//
// Run using
//
// avcodec_sample myvideofile.mpg
//
// to write the first five frames from "myvideofile.mpg" to disk in PPM
// format.
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <stdio.h>
#include "shim_ctxt_wrappers.h"

#undef fprintf

#define LOG_INFO(format, args...)   fprintf(stdout, format "\n", ## args)
#define LOG_ERROR(format, args...)  fprintf(stderr, format "\n", ## args)

#ifdef PARSER
extern  AVInputFormat	nds_asf_demuxer, nds_matroska_demuxer, nds_mp4_demuxer, nds_flv_demuxer;

AVInputFormat   *asf_demux = &nds_asf_demuxer;
AVInputFormat   *mat_demux = &nds_matroska_demuxer;
AVInputFormat   *mp4_demux = &nds_mp4_demuxer;
static AVInputFormat   *flv_demux = &nds_flv_demuxer;

const char *filename = "output/video_parser";
const char *filename_audio = "output/audio_parser";
const char *filename_sub = "output/sub_parser";
#else
extern  AVInputFormat   asf_demuxer;
extern  AVInputFormat   matroska_demuxer;
AVInputFormat   *asf_demux = &asf_demuxer;
AVInputFormat  *mat_demux = &matroska_demuxer;
const char *filename = "output/video_ffmpeg";
const char *filename_audio = "output/audio_ffmpeg";
const char *filename_sub = "output/sub_ffmpeg";
#endif

typedef enum
{
	false = 0,
	true = 1
}bool;

int stub_avcu_create_context(char *url, int *ctxt_handle, int *new_user_data)
{
    int rc = 0;
    /*global registered function overrides any local functions.*/
    if (ctxt_handle == NULL || new_user_data == NULL)
    {
        LOG_ERROR("Invalid input to duplicate input\n");
    }
    rc = url_fopen((ByteIOContext **)new_user_data, url, URL_RDONLY);
    if (rc < 0)
    {
        LOG_ERROR("Failed opening a new ByteIOContext\n");
    }
    *ctxt_handle = *new_user_data; /*ctxt handle will be as returned by the AVCU*/

    LOG_INFO("Opened the Context from the stub function ByteIO = %lu \n", (unsigned long)*new_user_data);
    return rc;

}

int stub_avcu_destroy_context(int ctxt_handle)
{
    url_fclose((ByteIOContext  *)ctxt_handle);
    LOG_INFO("Closed the Context from the stub function ByteIO = %lu \n", (unsigned long)ctxt_handle);
    return 0;
}



void register_ffmpeg(void)
{
	extern  URLProtocol		file_protocol;
	extern  URLProtocol		http_protocol;
    extern URLProtocol      tcp_protocol;
    avcodec_register_all();
	av_register_protocol(&file_protocol);
	av_register_protocol(&http_protocol);
	av_register_protocol(&tcp_protocol);

    /*Register the asf parser..*/
#ifdef PARSER
	av_register_input_format(asf_demux);
	av_register_input_format(mat_demux);
	av_register_input_format(mp4_demux);
	av_register_input_format(flv_demux);

#else
    av_register_all();
#endif    
    return;
}

int main(int argc, char *argv[])
{
    uint32_t        i = 0;
    AVFormatContext *pFormatCtx = NULL;
	AVPacket 		 packet;
    FILE             *output;
    FILE             *output_audio, *output_sub;
    int             video_stream_id = 0;
	int 			check_seek = 0;
    if(1 == argc)
    {
        LOG_INFO("Usage %s streamName <checkSeek 0:1>", argv[0]);
        exit(1);
	}

	if(3 == argc)
	{
		LOG_INFO("Testing seek...");
		check_seek = 1;
	}
    register_ffmpeg();

	av_init_packet(&packet);

    LOG_INFO("Using Input stream - %s\n", argv[1]);
    if(av_open_input_file(&pFormatCtx, argv[1], NULL, 0, NULL)!=0)
	{
		LOG_ERROR("av_open_input_file(%s) failed", argv[1]);
        abort();
	}
#define ENABLE_FIND_STREAM_INFO
#ifdef ENABLE_FIND_STREAM_INFO
    if(av_find_stream_info(pFormatCtx) < 0)
    {
        LOG_ERROR("av_find_stream_info(%s) failed()", argv[1]);
        av_close_input_file(pFormatCtx);
        abort();
    }    
#endif

    dump_format(pFormatCtx, 0, argv[1], false);    

#define ENABLE_CODEC_DATA_OUT    
#ifdef ENABLE_CODEC_DATA_OUT  

    system("mkdir -p output");
	output = fopen(filename, "w");
    if(NULL == output)
    {
        av_close_input_file(pFormatCtx);
        LOG_ERROR("fopen(%s) failed()\n", filename);
        abort();
    }

	output_audio = fopen(filename_audio, "w");
    if(NULL == output_audio)
    {
        av_close_input_file(pFormatCtx);
        LOG_ERROR("fopen(%s) failed()\n", filename_audio);
        abort();
    }

	output_sub = fopen(filename_sub, "w");
    if(NULL == output_audio)
    {
        av_close_input_file(pFormatCtx);
        LOG_ERROR("fopen(%s) failed()\n", filename_audio);
        abort();
    }
#else
    output = output_audio = output_sub = NULL;
#endif


    for(i = 0; i < pFormatCtx->nb_streams; i++) 
	{
        LOG_INFO("%d> Codec tag : 0x%x, codec_id : 0x%x, extra_data_size : %d , type : %d", i+1, 
                    pFormatCtx->streams[i]->codec->codec_tag, 
                    pFormatCtx->streams[i]->codec->codec_id, 
					pFormatCtx->streams[i]->codec->extradata_size,
                    pFormatCtx->streams[i]->codec->codec_type);
        int j;

        LOG_INFO("bits_per_codec_sample : %u", pFormatCtx->streams[i]->codec->bits_per_coded_sample);
		if(CODEC_TYPE_VIDEO == pFormatCtx->streams[i]->codec->codec_type)
        {
#ifdef WRITE_EXTRA_DATA            
            FILE *fp = fopen("extra_data", "w");            
            fwrite(pFormatCtx->streams[i]->codec->extradata, 1, pFormatCtx->streams[i]->codec->extradata_size, fp);
            fclose(fp);
#endif
            video_stream_id = i;
        }
        for(j = 0; j < pFormatCtx->streams[i]->codec->extradata_size; j++)
        {
            LOG_INFO("%2.2x", pFormatCtx->streams[i]->codec->extradata[j]);
        }
    }

    i = 0;
	pFormatCtx->flags |= AVFMT_FLAG_GENPTS;
#ifdef PARSER 
    if(av_seek_frame(pFormatCtx, video_stream_id, 0, 0) < 0)
    {
        LOG_INFO("av_seek_frame(0) failed, max duration : %lli", pFormatCtx->duration);
        abort();
    }
#endif
    int64_t last_pts;
	while(av_read_frame(pFormatCtx, &packet) >= 0) 
	{
        char ch = pFormatCtx->streams[packet.stream_index]->codec->codec_type == CODEC_TYPE_AUDIO ? 'A' : 'V';
		switch(pFormatCtx->streams[packet.stream_index]->codec->codec_type)
		{
			case CODEC_TYPE_VIDEO:
					ch = 'V';
                    
                    if(NULL != output)
                    {
    	                fwrite(packet.data, 1, packet.size, output);
                    }

                    break;
			case CODEC_TYPE_AUDIO:
					ch = 'A'; 
                        
                    if(NULL != output_audio)
                    {
	                    fwrite(packet.data, 1, packet.size, output_audio);
                    }

                    break;

			case CODEC_TYPE_SUBTITLE:
					ch = 'S';
                    if(NULL != output_sub)
                    {
	                    fwrite(packet.data, 1, packet.size, output_sub);
                    }
                    break;
			default:
					ch = 'O';
                    goto END;
                    break;
		}

        last_pts = (int64_t)((packet.pts * 1000.0) * av_q2d(pFormatCtx->streams[packet.stream_index]->time_base));
    	LOG_ERROR("%5.5d> [Type : %2c:%d:%d] [Size : %6.6d], [dts : %lli] [pts : %lli]", ++i, ch, packet.stream_index,  packet.flags, packet.size,  packet.dts, last_pts);

        if((1 == check_seek) && ((i%100 == 99)))
        {            
            LOG_ERROR("about to seek");
            /*forward seek*/
            if(packet.pts == AV_NOPTS_VALUE)
                packet.pts = 0;
            packet.pts += 10000;
            LOG_INFO("seek to %lli", packet.pts);
            fprintf(stderr, "seek to %lli", packet.pts);
            if(av_seek_frame(pFormatCtx, 0, packet.pts, 0) < 0)
			{
				LOG_INFO("av_seek_frame(%lli) failed, max duration : %lli", packet.pts, pFormatCtx->duration);
				abort();
			}

        }
END:        
        av_free_packet(&packet);
	}   
    fprintf(stderr, "\nduration_in_msecs %lli\n",(int64_t)(last_pts));
    av_free_packet(&packet);
    if(output)
    {
        fclose(output);
    }        
    if(output_audio)
    {
        fclose(output_audio);
    }        

    if(output_sub)
    {
        fclose(output_sub);
    }        
    av_close_input_file(pFormatCtx);
    return 0;
}

