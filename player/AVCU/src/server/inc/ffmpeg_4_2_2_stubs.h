/*
   Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef FFMPEG_4_2_2_STUBS_H_
#define FFMPEG_4_2_2_STUBS_H_

#include "avformat.h"
#include "url.h"
#include "libavutil/opt.h"
#include "libavutil/log.h"

#if LIBAVFORMAT_VERSION_MAJOR >= 58

typedef struct RawAudioDemuxerContext {
    AVClass *class;
    int sample_rate;
    int channels;
} RawAudioDemuxerContext;

int av_register_protocol(URLProtocol *protocol, int size);
int av_has_duration(AVFormatContext *s);
int av_set_buf_size(AVIOContext *s, int buf_size);
int64_t av_get_int(void *obj, const char *name, const AVOption **o_out);
int url_feof(AVIOContext *s);
#define F_STREAM_INFO_FLAG_CALCULATE_FR         0X01 ///< Calculate frame rate.
#define F_STREAM_INFO_FLAG_WAIT_FOR_DTS         0X02 ///< Wait for DTS.
#define F_STREAM_INFO_FLAG_CACHE_READ_PACKETS   0X04 ///< Cache read packets.
#define F_STREAM_INFO_FLAG_ESTIMATE_TIMINGS     0X08 ///< Estimate stream timings.
#define AVFMT_SEEK_ENABLED  0x8000000

#endif
#endif
