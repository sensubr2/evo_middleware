/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*****************************************************************************/

#include "ffmpeg_4_2_2_stubs.h"

#define F_STREAM_INFO_FLAG_CALCULATE_FR         0X01 ///< Calculate frame rate.
#define F_STREAM_INFO_FLAG_WAIT_FOR_DTS         0X02 ///< Wait for DTS.
#define F_STREAM_INFO_FLAG_CACHE_READ_PACKETS   0X04 ///< Cache read packets.
#define F_STREAM_INFO_FLAG_ESTIMATE_TIMINGS     0X08 ///< Estimate stream timings.

/*used in AVCU_HTTP_Init */
int av_register_protocol(URLProtocol *protocol, int size)
{
    return 0;
}
/*Used from AVCU_ContainerCreateContext*/
int av_has_duration(AVFormatContext *s)
{
    return 0;
}
/*Used from AVCU_HTTP_CreateContext*/
int av_set_buf_size(AVIOContext *s, int buf_size)
{
    return 0;
}
/*used from AVCU_ContainerCreateContext*/
int64_t av_get_int(void *obj, const char *name, const AVOption **o_out)
{
    return -1;
}
/*used from ffmpeg_wrapper.c*/
int url_feof(AVIOContext *s)
{
   return 0;
}

