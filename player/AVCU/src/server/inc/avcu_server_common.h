/*
  Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_SERVER_COMMON_H_
#define AVCU_SERVER_COMMON_H_

/*CRT*/
#include <semaphore.h>

/* FFMPEG */
#ifdef NDS_BUILD_SYSTEM_FUSION
//LE - reinstated for EE fullstack build
#include "config.h"
#endif

#include "avformat.h"


#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#include "system_common.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "systemutil_sync.h"
#endif
#endif

#include "avcu_api.h"
#include "avcu_config.h"
#include "abr_wrapper_api.h"

#ifdef NDS_BUILD_SYSTEM_FUSION
//LE - reinstated for EE fullstack build

#if LIBAVFORMAT_VERSION_MAJOR >= 54
#include "url.h"
#include "rawdec.h"
#endif

#endif

#if LIBAVFORMAT_VERSION_MAJOR >= 58
#include "ffmpeg_4_2_2_stubs.h"
#endif

/* AVCU segment ID for DIAG */
extern uint32_t gAvcuSegmentId;


#define MAX_NUM_AVCU_CONTEXTS							(3U)
#define MAX_NUM_AVCU_SESSIONS							(2U)
#define MAX_AVCU_HTTP_SECONDARY_CONTEXTS_PER_CONTEXT	(3U)	/* 3 - for A/V/S */
#define MAX_NUM_AVCU_HTTP_CONTEXTS						(MAX_NUM_AVCU_CONTEXTS *						\
														(1U+	/* main context + secondaries contexts */		\
										 				MAX_AVCU_HTTP_SECONDARY_CONTEXTS_PER_CONTEXT))
#define MAX_ABR_SESSION_LENGTH                          (1024U)           /* ABR session size */
#define MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH           (255u)           /* Max abr session data storage path length */
#define AVCU_COMMON_URL_MAX_LEN                             1024U            /* Max URL length */

#define	INVALID_CONTEXT_HANDLE	(0xFFFFFFFFU)
#define INCREMENT_CONTEXT_HANDLE(handle)				\
{														\
	++handle;											\
	if(handle == INVALID_CONTEXT_HANDLE)				\
	{													\
		/* zero handle is illegal !*/					\
		handle = 1U;									\
	}													\
}/* avoiding misra warning null statement --->*/(void)0

#define INCREMENT_SESSION_HANDLE(handle)				\
{														\
	++handle;											\
	if(handle == AVCU_API_SESSION_HANDLE_ILLEGAL)				\
	{													\
		handle = 1U;									\
	}													\
}/* avoiding misra warning null statement --->*/(void)0




/*****************************************************************************\
\Support multiple ffmpeg versions
\*****************************************************************************/

#if LIBAVFORMAT_VERSION_MAJOR >= 54
#define FFMPEG_OPEN_INPUT_FILE(ffmpeg_input_ctxt, source_path)		    		avformat_open_input(ffmpeg_input_ctxt, source_path, NULL, NULL)
#define FFMPEG_AV_SET_INT(ffmpeg_ctxt,name,val)                         		 					\
{	                                                                            					\
	int ret_opt = av_opt_set_int(ffmpeg_ctxt,name,val,0);											\
	COND_CHECK_ABORT_REPORT_WRN((ret_opt == 0),("FFMPEG failed to set_option"));						\
}(void)0

#define FFMPEG_AV_FIND_STREAM_INFO(ffmpeg_ctxt)                         		avformat_find_stream_info(ffmpeg_ctxt,NULL)
#define FFMPEG_AVIO_SIZE(avio_ctxt)                                     		avio_size(avio_ctxt)
#define FFMPEG_IO_CONTEXT 										 				AVIOContext
#define FFMPEG_REGISTER_PROTOCOL(protocol,size)		 		    				av_register_protocol(protocol,size)
#define FFMPEG_AVERROR_IO   		                	            			AVERROR(EIO)
#define FFMPEG_ALLOC_AVIO_CONTEXT(buf,buf_size,w_flag,opaque,r_packet,w_packet,seek)    avio_alloc_context(buf,buf_size,w_flag,opaque,r_packet,w_packet,seek)
#define FFMPEG_FLAG_READ									 					AVIO_FLAG_READ
#define FFMPEG_SET_STERAMING_MODE_FLAG(io_context,state)                        \
{                                                                               \
    /* If streaming state is true (1) so seekable should be set to false (0)
    	    and also the other way around when streaming is false(0) seekable is true (1)
       */                                                                          \
    io_context->seekable = state ? 	0 : 1;										\
}(void)0
#define FFMPEG_OPEN_INPUT_STREAM(ffmpeg_ctxt,io_context,url,input_frmt,frmt_pcm)    avformat_open_input(ffmpeg_ctxt,url,input_frmt,NULL)
#define FFMPEG_COLSE_INPUT_FILE(ffmpeg_ctxt)                                    avformat_close_input(&ffmpeg_ctxt)
#define FFMPEG_PROBE_INPUT_BUFFER(io_context,input_frmt,url)                    av_probe_input_buffer(*io_context, input_frmt, url, NULL, 0U, 0U)
#define FFMPEG_PCM_ENCODING_TYPE_PARAMS                                         RawAudioDemuxerContext
#if LIBAVCODEC_VERSION_MAJOR >= 58
//TODO streaming_offset is not member of AVFormatContext in ffmpeg4.2.2
#define FFMPEG_SET_AVFORMAT(avformat_cntxt,io_cntxt,frmt_pcm,is_allocated)      \
    {                                                                           \
        avformat_cntxt = avformat_alloc_context();                              \
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((avformat_cntxt != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate AVFormatContext, stat=%#x",stat)); \
        is_allocated = 1;                                                       \
        avformat_cntxt->pb = io_cntxt;                                          \
        if (frmt_pcm != NULL)                                                   \
        {                                                                       \
            RawAudioDemuxerContext *p_raw_audio_demux_cntxt = NULL;                 \
            avformat_cntxt->priv_data = (void*)av_malloc(sizeof(RawAudioDemuxerContext));  \
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((avformat_cntxt->priv_data) != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate RawAudioDemuxerContext, stat=%#x", stat)); \
            p_raw_audio_demux_cntxt = (RawAudioDemuxerContext*)(avformat_cntxt->priv_data);     \
            p_raw_audio_demux_cntxt->sample_rate = frmt_pcm->sample_rate;                       \
            p_raw_audio_demux_cntxt->channels = frmt_pcm->channels ;                            \
        }                                                                                       \
        }(void)0
#else
#define FFMPEG_SET_AVFORMAT(avformat_cntxt,io_cntxt,frmt_pcm,is_allocated)      \
    {                                                                           \
        avformat_cntxt = avformat_alloc_context();                              \
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((avformat_cntxt != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate AVFormatContext, stat=%#x",stat)); \
        is_allocated = 1;                                                       \
        avformat_cntxt->pb = io_cntxt;                                          \
        if (frmt_pcm != NULL)                                                   \
        {                                                                       \
            RawAudioDemuxerContext *p_raw_audio_demux_cntxt = NULL;                 \
            avformat_cntxt->priv_data = (void*)av_malloc(sizeof(RawAudioDemuxerContext));  \
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((avformat_cntxt->priv_data) != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate RawAudioDemuxerContext, stat=%#x", stat)); \
            p_raw_audio_demux_cntxt = (RawAudioDemuxerContext*)(avformat_cntxt->priv_data);     \
            p_raw_audio_demux_cntxt->sample_rate = frmt_pcm->sample_rate;                       \
            p_raw_audio_demux_cntxt->channels = frmt_pcm->channels ;                            \
        }                                                                                       \
            avformat_cntxt->streaming_offset = -1;                                              \
        }(void)0

#endif
#define FFMPEG_DESTROY_AVFORMAT_CONTEXT(avformat_cntxt,is_allocated)            \
    {                                                                           \
        if(0 != is_allocated)                                                   \
        {                                                                       \
            av_free(avformat_cntxt);                                            \
        }                                                                       \
    }(void)0
#define FFMPEG_SET_LANG_CODE(av_stream, avcu_es)                                        \
{                                                                                       \
    AVDictionaryEntry *lang = av_dict_get(av_stream->metadata, "language", NULL, 0);    \
    if(lang != NULL){                                                                   \
        strncpy(avcu_es.language, lang->value, AVCU_API_LANG_CODE_SIZE - 1U);           \
    }                                                                                   \
    else {                                                                              \
        avcu_es.language[0] = 0;                                                        \
    }                                                                                   \
}(void)0
#define FFMPEG_ASF_DEMUXER                                                      ff_asf_demuxer
#define FFMPEG_GET_FSIZE(avformat_cntxt)										avio_size(avformat_cntxt);
#define FFMPEG_SET_AVFORMAT_PCM_CLASS(avformat_cntxt)							*(const AVClass**)avformat_cntxt->priv_data = p_context->p_avformat_context->iformat->priv_class

#ifdef ENABLE_THUMBNAIL_SCRUBBING
#define FFMPEG_AVFORMAT_ALLOC_CONTEXT(avformat_cntxt,io_cntxt,is_allocated)          \
        {                                                                                   \
                avformat_cntxt = avformat_alloc_context();                                          \
                COND_CHECK_ABORT_SET_ERR_REPORT_ERR((avformat_cntxt != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate AVFormatContext, stat=%#x",stat)); \
                is_allocated = 1;                                                                   \
                avformat_cntxt->pb = io_cntxt;                                                      \
	}(void)0

#define FFMPEG_AV_FIND_BEST_STREAM(ffmpeg_ctxt, stream_type, wanted_stream_nb, related_stream, decoder_ret, flags) av_find_best_stream(ffmpeg_ctxt, stream_type, wanted_stream_nb, related_stream, decoder_ret, flags)

#define FFMPEG_AVCODEC_FIND_DECODER(id) avcodec_find_decoder(id)

#define FFMPEG_AVCODEC_OPEN(avctx, codec, options) avcodec_open2(avctx, codec, options)


#if LIBAVCODEC_VERSION_MAJOR >= 58
#define FFMPEG_AVCODEC_ALLOC_FRAME() av_frame_alloc()
#else
#define FFMPEG_AVCODEC_ALLOC_FRAME() avcodec_alloc_frame()
#endif
#define FFMPEG_AV_INIT_PACKET(pkt) av_init_packet(pkt)
#define FFMPEG_AV_READ_FRAME(ffmpeg_ctxt, pkt) av_read_frame(ffmpeg_ctxt, pkt)
#define FFMPEG_AVCODEC_DECODE_VIDEO2(avctx,picture,got_picture_ptr,avpkt) avcodec_decode_video2(avctx,picture,got_picture_ptr,avpkt)
#define FFMPEG_SWS_GETCONTEXT(srcW, srcH, srcFormat, dstW, dstH, dstFormat, flags, srcFilter, dstFilter, param) sws_getContext(srcW, srcH, srcFormat, dstW, dstH, dstFormat, flags, srcFilter, dstFilter, param)
#define FFMPEG_SWS_SCALE(context, srcSlice, srcStride, srcSliceY, srcSliceH, dst, dstStride) sws_scale(context, srcSlice, srcStride, srcSliceY, srcSliceH, dst, dstStride)
#define FFMPEG_AV_STRERROR(errnum, errbuf, errbuf_size) av_strerror(errnum, errbuf, errbuf_size)
#endif /* End of ENABLE_THUMBNAIL_SCRUBBING */

#else
#define FFMPEG_OPEN_INPUT_FILE(ffmpeg_input_ctxt, source_path)		    		av_open_input_file(ffmpeg_input_ctxt, source_path, NULL, 0, NULL)
#define FFMPEG_AV_SET_INT(ffmpeg_ctxt,name,val)                         				\
	{																					\
		const AVOption*			ret_opt = NULL;	                                        \
		ret_opt = av_set_int(ffmpeg_ctxt,name,val); 									\
		COND_CHECK_ABORT_REPORT_WRN((ret_opt != NULL),("FFMPEG failed to set_option")); \
}(void)0
#define FFMPEG_AV_FIND_STREAM_INFO(ffmpeg_ctxt)                         		av_find_stream_info(ffmpeg_ctxt)
#define FFMPEG_AVIO_SIZE(avio_ctxt)                                     		url_fsize(avio_ctxt)
#define FFMPEG_IO_CONTEXT 														ByteIOContext
#define FFMPEG_REGISTER_PROTOCOL(protocol,size)		 							av_register_protocol2(protocol,size)
#define FFMPEG_ALLOC_AVIO_CONTEXT(buf,buf_size,w_flag,opaque,r_packet,w_packet,seek)    av_alloc_put_byte(buf,buf_size,w_flag,opaque,r_packet,w_packet,seek)
#define FFMPEG_AVERROR_IO   		                            				AVERROR_IO
#define FFMPEG_FLAG_READ									    				URL_RDONLY
#define FFMPEG_SET_STERAMING_MODE_FLAG(io_context,state)                        \
{                                                                               \
    io_context->is_streamed = state;										    \
}
#define FFMPEG_OPEN_INPUT_STREAM(ffmpeg_ctxt,io_context,url,input_frmt,frmt_pcm)	av_open_input_stream(ffmpeg_ctxt,io_context,url,input_frmt,frmt_pcm)
#define FFMPEG_COLSE_INPUT_FILE(ffmpeg_ctxt)									av_close_input_stream(ffmpeg_ctxt)
#define FFMPEG_PROBE_INPUT_BUFFER(io_context,input_frmt,url)        			ff_probe_input_buffer(io_context, input_frmt, url, NULL, 0U, 0U)
#define FFMPEG_PCM_ENCODING_TYPE_PARAMS                             			AVFormatParameters
/* For the ffmpeg old version there is no need to allocate the avformat context. it is allocated within the av_open_input_stream function */
#define FFMPEG_SET_AVFORMAT(avformat_cntxt,io_cntxt,frmt_pcm,is_allocated)		(is_allocated = 0)
#define FFMPEG_DESTROY_AVFORMAT_CONTEXT(avformat_cntxt,is_allocated)   			(is_allocated = 0)
#define FFMPEG_SET_LANG_CODE(av_stream, avcu_es)                					 	\
{																	                 	\
	strncpy(avcu_es.language,av_stream->language, AVCU_API_LANG_CODE_SIZE - 1U);        \
}
#define FFMPEG_ASF_DEMUXER														asf_demuxer
#define FFMPEG_GET_FSIZE(avformat_cntxt)										url_fsize(avformat_cntxt);
#define FFMPEG_SET_AVFORMAT_PCM_CLASS(avformat_cntxt)

#ifdef ENABLE_THUMBNAIL_SCRUBBING
/* For the ffmpeg old version there is no need to allocate the avformat context. it is allocated within the av_open_input_stream function */
#define FFMPEG_AVFORMAT_ALLOC_CONTEXT(avformat_cntxt,io_cntxt,is_allocated)		(is_allocated = 0)//0.6.0

#define FFMPEG_AV_FIND_BEST_STREAM(ffmpeg_ctxt, stream_type, wanted_stream_nb, related_stream, decoder_ret, flags) 

#define FFMPEG_AVCODEC_FIND_DECODER(id) avcodec_find_decoder(id)

#define FFMPEG_AVCODEC_OPEN(avctx, codec, options) avcodec_open(avctx, codec)
#if LIBAVCODEC_VERSION_MAJOR >= 58
#define FFMPEG_AVCODEC_ALLOC_FRAME() av_frame_alloc()
#else
#define FFMPEG_AVCODEC_ALLOC_FRAME() avcodec_alloc_frame()
#endif
#define FFMPEG_AV_INIT_PACKET(pkt) av_init_packet(pkt)
#define FFMPEG_AV_READ_FRAME(ffmpeg_ctxt, pkt) av_read_frame(ffmpeg_ctxt, pkt)
#define FFMPEG_AVCODEC_DECODE_VIDEO2(avctx,picture,got_picture_ptr,avpkt) avcodec_decode_video2(avctx,picture,got_picture_ptr,avpkt)
#define FFMPEG_SWS_GETCONTEXT(srcW, srcH, srcFormat, dstW, dstH, dstFormat, flags, srcFilter, dstFilter, param) sws_getContext(srcW, srcH, srcFormat, dstW, dstH, dstFormat, flags, srcFilter, dstFilter, param)
#define FFMPEG_SWS_SCALE(context, srcSlice, srcStride, srcSliceY, srcSliceH, dst, dstStride) sws_scale(context, srcSlice, srcStride, srcSliceY, srcSliceH, dst, dstStride)
#define FFMPEG_AV_STRERROR(errnum, errbuf, errbuf_size) av_strerror(errnum, errbuf, errbuf_size)
#endif /* End of ENABLE_THUMBNAIL_SCRUBBING */

#endif





/* AVCU_API_PARAM_DLNA_ADDITIONAL_INFO_C has been created, in order to pass dlna_additional_info parameter as const pointer and reduce MISRA warning #818 */
typedef const char * const AVCU_API_PARAM_DLNA_ADDITIONAL_INFO_C;

#define AVCU_COMMON_HTTP_SERVER_CAPS_NONE					0x00U
#define AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED		0x01U
#define AVCU_COMMON_HTTP_SERVER_CAPS_STALLING_SUPPORTED		0x02U
typedef unsigned char AVCU_COMMON_HTTP_SERVER_CAPS;


typedef char *AVCU_COMMON_URL;


#define DOES_SERVER_SUPPORT_RANGE_REQUEST(server_caps)	(server_caps & AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED)

#define DOES_OCNTAINER_HAS_NO_HEADER(p_context)	/*lint -e(960) */ (p_context->main_container.p_ffmpeg_ctx->ctx_flags & AVFMTCTX_NOHEADER) /* No problem with & operator on signed parameters, , it's ffmpeg parameters and coding standard */



SYSTEM_STATUS AVCU_SERVER_COMMON_Init(void);

SYSTEM_STATUS AVCU_SERVER_COMMON_ExtractFormatFromMimeType(const AVCU_API_PARAM_DLNA_PCM_MIME_TYPE dlna_pcm_mime_type, AVInputFormat **pp_url_avformat, int *p_sample_size, int *p_sample_rate, int *p_num_channels);

SYSTEM_STATUS AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo(AVCU_API_PARAM_DLNA_ADDITIONAL_INFO_C dlna_additional_info, AVCU_COMMON_HTTP_SERVER_CAPS *p_server_caps);

/**  @brief Store ABR session for later use.
 *  @param[in] handle  Handle of the abr wrapper session.
 *  @retval #AVCU_API_STATUS_OK if ABR session stored successfully in the file.
 *  @retval #AVCU_API_STATUS_NO_AVAIL_MEM if the buffer space is not enough to store the session.
 *  @retval #AVCU_API_STATUS_FAILURE if the ABR session not stored successfully.
 */
SYSTEM_STATUS AVCU_SERVER_COMMON_StoreAbrSession(AVCU_ABR_WRAPPER_Handle handle);

/**  @brief Retrieve and apply the ABR session.
 *  @param[in] handle  Handle of the abr wrapper session.
 *  @retval #AVCU_API_STATUS_OK if the stored ABR session retrieved and applied successfully.
 *  @retval #AVCU_API_STATUS_FAILURE otherwise.
 */
SYSTEM_STATUS AVCU_SERVER_COMMON_RestoreStoredAbrSession(AVCU_ABR_WRAPPER_Handle handle);




#endif /* AVCU_SERVER_COMMON_H_ */

