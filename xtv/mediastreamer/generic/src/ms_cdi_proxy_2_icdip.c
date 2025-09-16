/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**
 *
 * @file   ms_cdi_proxy_2_icdip.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 *
 * @brief Implements the calls to CDI proxy using the iCDIP interface.
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h> /*for memset */
#include "ms_types.h"
#include "ms_utils.hpp"
#include "ms_xdebug.h"
#include "ioctl_debug.h"
#include "cdi_proxy.h" /* for iCDIP interface which this module calls*/
#include "ms_cdi_proxy.h" /* for MS_CDI_PROXY interface which this
			     module implements */
#include "videodecoder.h"
#include "decoderstreamformat.h"
#include "audiodecoder.h"
#include "demuxoutput.h"

#include "clocksync.h"
#ifdef ENABLE_TRANSCODING
#include "muxer.h"
#include "audioencoder.h"
#include "videoencoder.h"
#endif


#include "cdi_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CDI_PROXY_TO_ICDIP_FILE_ID, "CDI_PROXY");


/*struct for icdip clock sync configuration  */
typedef struct _CLOCK_SYNC_CONFIGURE_PCR_MODE_ARGS
{
    uint32_t            pcr_mode;
    uint32_t            jitter_tolerance;
} CLOCK_SYNC_CONFIGURE_PCR_MODE_ARGS;

/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS MS_CDI_PROXY_Init()
{
    return MS_STATUS_OK ;
}

/*===========================================================================*/
void MS_CDI_PROXY_Term()
{
    return;
}

/*===========================================================================*/
int MS_CDI_PROXY_Open(const char *pathname,
                              int flags)
{
    return iCDIP_open(pathname, flags);
}

/*===========================================================================*/
int MS_CDI_PROXY_Close(int fd)
{
    return iCDIP_close(fd);
}


/*===========================================================================*/
int MS_CDI_PROXY_IoctlImmediate(int fd,
				int request,
				void *data)
{
    return iCDIP_ioctl_immediate (fd, request, data);
}


/*===========================================================================*/
int MS_CDI_PROXY_IoctlWait(XCONNECTION connectionHndl,
			   int fd,
			   int request,
			   void *data)
{
    return iCDIP_ioctl_wait(fd, request, data);
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStart(XCONNECTION connection_handle ,
				   int         fd)
{
    return iCDIP_ioctl_wait(fd, VIDEO_DECODER_START, 0);
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStop(XCONNECTION connection_handle ,
				   int         fd)
{
    return iCDIP_ioctl_wait(fd, VIDEO_DECODER_STOP, 0);
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    return iCDIP_ioctl_wait(fd,
			    VIDEO_DECODER_GET_EVENTS,
			    data);
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    return iCDIP_ioctl_wait(fd,
			    AUDIO_DECODER_GET_EVENTS,
			    data);
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(XCONNECTION connection_handle ,
						    int         fd)
{
    return iCDIP_ioctl_wait(fd,
			    VIDEO_DECODER_INJECTION_DISCONTINUITY,
			    0) ;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    return iCDIP_ioctl_wait(fd,
			    VIDEO_DECODER_FLUSH_RATE_BUFFER,
			    0);

}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderPacketListReady(XCONNECTION connection_handle ,
                              int         fd,
                              const void *p_buf)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderPacketListReady");

    int res;
    int realFd;

    res = MS_CDI_PROXY_GetRealFD(fd, &realFd);
    MS_ASSERT(res != -1);

    XDEBUG_TRACE2_2("MS_CDI_PROXY - writing to video decoder using ioctl, file descriptor is:%d , real file descriptor is:%d",fd,realFd);

    res = iCDIP_ioctl_wait(fd,
                       VIDEO_DECODER_PACKET_LIST_READY,
                       p_buf);

    return res;
}
int MS_CDI_PROXY_VideoDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *p_buf,
				   size_t      nbyte)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderWrite");

    int res;
    int realFd;
#ifdef ENABLE_LP64_SUPPORT
	intptr_t result;
#endif

    res = MS_CDI_PROXY_GetRealFD(fd, &realFd);
    MS_ASSERT(res != -1);

    XDEBUG_TRACE2_2("MS_CDI_PROXY - writing to video decoder, file descriptor is:%d , real file descriptor is:%d",fd,realFd);

#ifdef ENABLE_LP64_SUPPORT
    result = write(realFd, p_buf, nbyte);
    MS_ASSERT(result != -1);
#else
    res = write(realFd, p_buf, nbyte);
    MS_ASSERT(res != -1);
#endif

    return nbyte;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderPacketListReady(XCONNECTION connection_handle ,
                           int         fd,
                           const void *p_buf)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderPacketListReady");

    int res;
    int realFd;

    res = MS_CDI_PROXY_GetRealFD(fd, &realFd);
    MS_ASSERT(res != -1);

    XDEBUG_TRACE2_2("MS_CDI_PROXY - writing to audio decoder using ioctl, file descriptor is:%d , real file descriptor is:%d",fd,realFd);

    res = iCDIP_ioctl_wait(fd,
                       AUDIO_DECODER_PACKET_LIST_READY,
                       p_buf);

    return res;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *p_buf,
				   size_t      nbyte)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderWrite");

    int res;
    int realFd;
#ifdef ENABLE_LP64_SUPPORT
	intptr_t result;
#endif

    res = MS_CDI_PROXY_GetRealFD(fd, &realFd);
    MS_ASSERT(res != -1);

    XDEBUG_TRACE2_2("MS_CDI_PROXY - writing to audio decoder, file descriptor is:%d , real file descriptor is:%d",fd,realFd);

#ifdef ENABLE_LP64_SUPPORT
    result = write(realFd, p_buf, nbyte);
    MS_ASSERT(result != -1);
#else
    res = write(realFd, p_buf, nbyte);
    MS_ASSERT(res != -1);
#endif

    return nbyte;
}
int MS_CDI_PROXY_SubtitlesDecoderWrite(XCONNECTION connection_handle ,
				       int         fd,
				       const void *p_buf,
				       size_t      nbyte)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderWrite");
    int res;

    res = write(fd, p_buf, nbyte);
    XDEBUG_TRACE2_3("MS_CDI_PROXY - writing to subtitle decoder, file descriptor is:%d , bytes to write:%d , bytes written:%d",fd,nbyte,res);

    return nbyte;
}
/*===========================================================================*/


/*===========================================================================*/

int MS_CDI_PROXY_Step(XCONNECTION                connection_handle,
		      int                        fd,
		      void                       *data,
		      void                       *p_user_data,
		      uint32_t                   *monitor_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Step");
    /* due to CQ1055551 */
    /*set the monitor handle to zero as in MOR we dont use this mechanism  */
    *monitor_handle = HACK_STEP_MONITOR_HANDLE_FOR_MOR_AND_FOSH;
    XDEBUG_WARN1_1("HACK for MOR/FOSH setting step monitor handle to  %u",*monitor_handle);
#ifdef CDI_ISSUE_10_SUPPORT
    return iCDIP_ioctl_wait(fd, VIDEO_DECODER_STEP_EX, data);
#else /* !CDI_ISSUE_10_SUPPORT */
    return iCDIP_ioctl_wait(fd, VIDEO_DECODER_STEP, data);
#endif /* CDI_ISSUE_10_SUPPORT */

}

/*===========================================================================*/

int MS_CDI_PROXY_AbortStep(XCONNECTION 	 connectionHndl ,
			   int 		 fd,
			   void 	*data)
{
    return iCDIP_ioctl_wait(fd,VIDEO_DECODER_STOP,0) ;

}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushIFrame(XCONNECTION connection_handle,
					 int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderFlushIFrame");
    MS_ASSERT_ZERO("NOT IMPLEMENTED");

    return 0;

}

/*===========================================================================*/
int MS_CDI_PROXY_AddDeviceMonitor(XCONNECTION 			 connection_handle,
                                  MS_CDI_PROXY_DEVICE_TYPE device_type,
				  int 				 fd,
				  int 				 events,
				  const uint32_t 		 priority,
				  void 				*p_user_data,
				  MS_CDI_PROXY_EVENT_HANDLER 	 handler)
{
    return iCDIP_AddDeviceMonitor (fd, events, p_user_data,
				   priority, (void *)handler);
}

/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION 	connection_handle,
                                     MS_CDI_PROXY_DEVICE_TYPE device_type,
				     int 		fd)
{
    return iCDIP_RemoveDeviceMonitor(fd);
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetAlarm(
    XCONNECTION                 connection_handle,
    ClockValue                  clock_value,
    MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback,
    const void                       *p_user_data,
    uint32_t                   *p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncSetAlarm");

    XDEBUG_ERR1_0("IMPLEMENTED in MS_CLOCKSYNC_PROXY_TO_CORE interface");

    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncCancelAlarm(uint32_t alarm_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncCancelAlarm");

    XDEBUG_ERR1_0("IMPLEMENTED in MS_CLOCKSYNC_PROXY_TO_CORE interface");

    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_GetRealFD(int fd, int *p_read_fd)
{
    int res = iCDIP_GetFD (fd, p_read_fd);

    if (res != -1)
    {
	res = *p_read_fd;
    }
    return res;
}



/*===========================================================================*/
int MS_CDI_PROXY_CleanEvents(int fd, int *p_events)
{
    return iCDIP_CleanEvents(fd, p_events);
}

/*===========================================================================*/
int MS_CDI_PROXY_ActivateMonitor(int fd)
{
    return iCDIP_ActivateMonitor(fd);
}

/*===========================================================================*/
int MS_CDI_PROXY_DeActivateMonitor(int fd)
{
    return iCDIP_DeActivateMonitor(fd);
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetScanType(XCONNECTION connection_handle,
                                     int fd, uint32_t caps_version, uint32_t parameter_version, XBOOL *is_interlaced)

{
#ifdef CDI_ISSUE_10_SUPPORT
    VideoParametersContainer vid_param_container;
    VideoParametersV1    params_v1;
    VideoParametersV2    params_v2;
    VideoParametersEx2   params_ex2;
    VideoParametersEx    params_ex;
    uint32_t             scan_type = 0;
    MS_STATUS            ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetScanType");

    if(caps_version >= VIDEO_DECODER_CAP_V5)
    {
        if(parameter_version == VIDEO_DECODER_PARAMETERS_V1)
        {
            vid_param_container.version = VIDEO_DECODER_PARAMETERS_V1;
            vid_param_container.parameter = &params_v1;
            vid_param_container.parameterSize = sizeof(VideoParametersV1);

            if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_PARAMETERS_EX3,
                                        &vid_param_container) == 0)
            {
                scan_type = params_v1.scanType;;
            }
            else
            {
                MS_ASSERT_ZERO("Failed to get video decoder params v1 VIDEO_DECODER_GET_PARAMETERS_EX3");
                ms_status = MS_STATUS_ERROR;
            }
        }
        else if(parameter_version == VIDEO_DECODER_PARAMETERS_V2)
        {
            vid_param_container.version = VIDEO_DECODER_PARAMETERS_V2;
            vid_param_container.parameter = &params_v2;
            vid_param_container.parameterSize = sizeof(VideoParametersV2);

            if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_PARAMETERS_EX3,
                                        &vid_param_container) == 0)
            {
                scan_type = params_v2.scanType;;
            }
            else
            {
                MS_ASSERT_ZERO("Failed to get video decoder params v2 VIDEO_DECODER_GET_PARAMETERS_EX3");
                ms_status = MS_STATUS_ERROR;
            }
        }
        else
        {
            MS_ASSERT_ZERO("video decoder parameter version not supported");
            ms_status = MS_STATUS_ERROR;
        }
    }
    else if(caps_version ==VIDEO_DECODER_CAP_V4)
    {
            if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_PARAMETERS_EX2,
                                        &params_ex2) == 0)
            {
                scan_type = params_ex2.scanType;;
            }
            else
            {
                MS_ASSERT_ZERO("Failed to get video decoder params ex2 VIDEO_DECODER_GET_PARAMETERS_EX2");
                ms_status = MS_STATUS_ERROR;
            }

    }
    else
    {
            if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_PARAMETERS_EX,
                                        &params_ex) == 0)
            {
                scan_type = params_ex.scanType;;
            }
            else
            {
                MS_ASSERT_ZERO("Failed to get video decoder params ex VIDEO_DECODER_GET_PARAMETERS_EX");
                ms_status = MS_STATUS_ERROR;
            }
    }

    if(scan_type == DECODER_SCAN_TYPE_INTERLACED)
    {
        *is_interlaced = XTRUE;
    }
    else
    {
        *is_interlaced = XFALSE;
    }

    return ms_status;

#else /* CDI_ISSUE_10_SUPPORT */
    return MS_STATUS_ERROR; /* This function should never be called in this case */
#endif
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetCapVersion(XCONNECTION connection_handle,
                                     int fd,
                                     uint32_t *caps_version,
                                     uint32_t *parameter_version)
{
#ifdef CDI_ISSUE_10_SUPPORT
    VideoDecoderCapsEx                  video_decoder_caps;
    VideoDecoderCapsV5                  caps_v5;
    MS_STATUS                           ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetCapVersion");

    if( (caps_version != NULL) && (parameter_version != NULL) )
    {
        *caps_version = 0;
        *parameter_version = 0;
        /* get generic features (like PTS support)
           first, retrieve the cap versions available in the decoder */
        if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                fd,
                                VIDEO_DECODER_GET_CAPS_EX_VERSIONS,
                                caps_version) == 0)
        {
            if((*caps_version) & VIDEO_DECODER_CAP_V5)
            {
                video_decoder_caps.version = VIDEO_DECODER_CAP_V5;
                video_decoder_caps.capability = &caps_v5;
                video_decoder_caps.capabilitySize = sizeof(caps_v5);

                XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v5, fd = %d.",
                            fd);
                if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_CAPS_EX,
                                        &video_decoder_caps) == 0)
                {
                    *parameter_version = caps_v5.parametersVersion;
                }
                else
                {
                    MS_ASSERT_ZERO("Failed to get video decoder V5 caps");
                    ms_status = MS_STATUS_ERROR;
                }
            }
        }
        else
        {
            XDEBUG_WARN1_0("-MS_CDI_CONTROL- VIDEO_DECODER_GET_CAPS_EX_VERSIONS failed");
            ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
        }
    }
    else
    {
        MS_ASSERT_ZERO("Input to function is NULL. Can't get video decoder version");
        ms_status = MS_STATUS_ERROR;
    }

    return ms_status;

#else /* CDI_ISSUE_10_SUPPORT */
    return MS_STATUS_ERROR; /* This function should never be called in this case */
#endif
}

/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetCaps(XCONNECTION connection_handle,
				     int fd,
				     uint32_t encoding_type,
				     uint32_t *generic_features,
				     uint32_t *format_features,
				     uint32_t *format_decodingModes,
				     uint32_t *format_reverseInjectionOverlap)
{

#ifdef CDI_ISSUE_10_SUPPORT
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetCaps");

    uint32_t                		video_dec_caps_version;
    VideoDecoderCapsEx      		video_decoder_caps;
    VideoDecoderCapsV2      		caps_v2;
    VideoDecoderCapsV3      		caps_v3;
    VideoDecoderCapsV4			caps_v4;
    VideoDecoderCapsV5		        caps_v5;
    VideoDecoderEncodedFormatCaps 	video_decoder_encoded_format_caps;
    MS_STATUS                     	ms_status = MS_STATUS_OK;

    *generic_features = 0;
    *format_features = 0;
    *format_decodingModes = 0;
    *format_reverseInjectionOverlap = 0;

    /* get generic features (like PTS support)
       first, retrieve the cap versions available in the decoder */
    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                fd,
                                VIDEO_DECODER_GET_CAPS_EX_VERSIONS,
                                &video_dec_caps_version) == 0)
    {
	if (video_dec_caps_version & VIDEO_DECODER_CAP_V0)
	{
	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v0, fd = %d.",
			    fd);
	}
	else if (video_dec_caps_version & VIDEO_DECODER_CAP_V4)
	{
	    video_decoder_caps.version = VIDEO_DECODER_CAP_V4;
	    video_decoder_caps.capability = &caps_v4;
	    video_decoder_caps.capabilitySize = sizeof(caps_v4);

	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v4, fd = %d.",
			    fd);
	    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_CAPS_EX,
                                        &video_decoder_caps) == 0)
	    {
		*generic_features = caps_v4.features;
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get video decoder V4 caps");
		ms_status = MS_STATUS_ERROR;
	    }
	}
	else if (video_dec_caps_version & VIDEO_DECODER_CAP_V5)
	{
	    video_decoder_caps.version = VIDEO_DECODER_CAP_V5;
	    video_decoder_caps.capability = &caps_v5;
	    video_decoder_caps.capabilitySize = sizeof(caps_v5);

	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v5, fd = %d.",
			    fd);
	    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_CAPS_EX,
                                        &video_decoder_caps) == 0)
	    {
		*generic_features = caps_v5.features;
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get video decoder V5 caps");
		ms_status = MS_STATUS_ERROR;
	    }
	}
	else if (video_dec_caps_version & VIDEO_DECODER_CAP_V3)
	{
	    video_decoder_caps.version = VIDEO_DECODER_CAP_V3;
	    video_decoder_caps.capability = &caps_v3;
	    video_decoder_caps.capabilitySize = sizeof(caps_v3);

	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v3, fd = %d.",
			    fd);

	    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_CAPS_EX,
                                        &video_decoder_caps) == 0)
	    {
		*generic_features = caps_v3.features;
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get video decoder V3 caps");
		ms_status = MS_STATUS_ERROR;
	    }
	}
	else if (video_dec_caps_version & VIDEO_DECODER_CAP_V2)
	{
	    video_decoder_caps.version = VIDEO_DECODER_CAP_V2;
	    video_decoder_caps.capability = &caps_v2;
	    video_decoder_caps.capabilitySize = sizeof(caps_v2);

	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v2, fd = %d.",
			    fd);

	    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        VIDEO_DECODER_GET_CAPS_EX,
                                        &video_decoder_caps) == 0)
	    {
		*generic_features = caps_v2.features;
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get video decoder V2 caps");
		ms_status = MS_STATUS_ERROR;
	    }
	}
	else
	{
	    *generic_features = 0;
	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v1/v0, fd = %d.",
			    fd);
	}
    }
    else
    {
	XDEBUG_WARN1_0("-MS_CDI_CONTROL- VIDEO_DECODER_GET_CAPS_EX_VERSIONS failed");
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
    }


    /* get encoded format caps */
    video_decoder_encoded_format_caps.encodedFormat = encoding_type;

    /* query encoded format capabilities */
    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                fd,
                                VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS,
                                &video_decoder_encoded_format_caps) == 0)
    {
        *format_features = video_decoder_encoded_format_caps.features;
        *format_decodingModes = video_decoder_encoded_format_caps.decodingModes;

        if (video_decoder_encoded_format_caps.features & VIDEO_DECODER_CODEC_FEATURE_SMOOTH_REVERSE)
        {
            *format_reverseInjectionOverlap = video_decoder_encoded_format_caps.reverseInjectionOverlap;
        }
        else
        {
            *format_reverseInjectionOverlap = 0; /* not supported */
        }
    }
    else
    {
        XDEBUG_WARN1_0("-MS_CDI_CONTROL- VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS failed");
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
    }
    return ms_status;
#else /* CDI_ISSUE_10_SUPPORT */
    return MS_STATUS_ERROR; /* This function should never be called in this case */
#endif
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION 	 connection_handle ,
				     int         		 fd,
				     const void        		*data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderSetDecodingMode");
	CDISERVER_DECODING_MODE mode = *(CDISERVER_DECODING_MODE *)data;

    if (mode.is_video_decoder_support_enhanced_modes)
    {
        return iCDIP_ioctl_wait(fd,
                                VIDEO_DECODER_SET_STREAM_MODE,
                                (void*)&(mode.video_decoder_mode));
    }
    else
    {
        return iCDIP_ioctl_wait(fd,
                                VIDEO_DECODER_SET_DECODING_MODE,
                                (void*)(mode.video_decoder_mode.u.skipMode)) ;
    }
}
/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetRateBuffer(XCONNECTION connection_handle ,
					   int         fd,
					   void        *data)
{
    return iCDIP_ioctl_wait(fd,
			    VIDEO_DECODER_GET_RATE_BUFFER_STATE,
			    data) ;

}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION 	 connection_handle ,
				      int         	 fd,
				      void        	*data)
{
    return iCDIP_ioctl_wait(fd,
			    VIDEO_DECODER_SET_DISPLAY_SPEED,
			    data) ;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetPts(XCONNECTION connection_handle,
                                    int         fd,
                                    PTS        *p_pts)
{
    int res;
    res = iCDIP_ioctl_wait(fd,
			   VIDEO_DECODER_GET_PTS,
			   (PTS *)p_pts);
    return res;

}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
                                   int         fd,
                                   ClockValue  *p_pts)
{
    int res;
    res = iCDIP_ioctl_wait(fd,
			   CLOCK_SYNC_GET_VALUE,
			   p_pts);
    return res;
}

int MS_CDI_PROXY_ClockSyncGetCaps(XCONNECTION connection_handle,
				  int fd,
				  uint32_t *features,
				  uint32_t *pcr_modes,
				  uint32_t *jitter_tolerance_max)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncGetCaps");

    uint32_t                		clock_sync_caps_version;
    ClockSyncCapsEx      		clock_sync_caps;
    ClockSyncCapsV1      		caps_v1;
    MS_STATUS                     	ms_status = MS_STATUS_OK;

    *features = 0;
    *pcr_modes = 0;
    *jitter_tolerance_max = 0;

    /* get generic features
       first, retrieve the cap versions available for clock sync */
    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                fd,
                                CLOCK_SYNC_GET_CAPS_EX_VERSIONS,
                                &clock_sync_caps_version) == 0)
    {
	if (clock_sync_caps_version & CLOCK_SYNC_CAP_V0)
	{
	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- clock sync caps v0, fd = %d.",
			    fd);
	}
	else if (clock_sync_caps_version & CLOCK_SYNC_CAP_V1)
	{
	    clock_sync_caps.version = CLOCK_SYNC_CAP_V1;
	    clock_sync_caps.capability = &caps_v1;
	    clock_sync_caps.capabilitySize = sizeof(caps_v1);

	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- video decoder caps v1, fd = %d.",
			    fd);

	    if (MS_CDI_PROXY_ioctl_wait(connection_handle,
                                        fd,
                                        CLOCK_SYNC_GET_CAPS_EX,
                                        &clock_sync_caps) == 0)
	    {
		*features = caps_v1.features;
		*pcr_modes = caps_v1.PCRModes;
		*jitter_tolerance_max = caps_v1.jitterToleranceMax;
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get clock sync V1 caps");
		ms_status = MS_STATUS_ERROR;
	    }
	}
	else
	{
	    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- unknown clock sync caps, fd = %d.",
			    fd);
	}
    }
    else
    {
	XDEBUG_WARN1_0("-MS_CDI_CONTROL- CLOCK_SYNC_GET_CAPS_EX_VERSIONS failed");
	ms_status = MS_STATUS_ERROR;
    }

    return ms_status;
}

int MS_CDI_PROXY_ClockSyncSetPcrMode(XCONNECTION 	 connection_handle ,
				     int         	 fd,
				     void        	 *data)
{
    MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO* p_info = (MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO*)data;
    CLOCK_SYNC_CONFIGURE_PCR_MODE_ARGS args;
    memset(&args,0,sizeof(args));
    args.pcr_mode = p_info->pcr_mode;
    args.jitter_tolerance = p_info->jitter_tolerance;
    return iCDIP_ioctl_wait(fd,
			    CLOCK_SYNC_CONFIGURE_PCR_MODE,
			    (void*) &(args));
}
/*===========================================================================*/

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION 	connection_handle ,
				   int         	fd)
{
    return iCDIP_ioctl_wait(fd,
#if defined(MS_USE_AUDIO_DECODER_DISCARD_CONTROL)
                            AUDIO_DECODER_START_EX,
#else
                            AUDIO_DECODER_START,
#endif
                            0) ;

}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION 	connection_handle ,
				  int         	fd)
{
    return iCDIP_ioctl_wait(fd,
                            AUDIO_DECODER_STOP,
                            0) ;

}
/*===========================================================================*/

int MS_CDI_PROXY_DecodersDiscardControl(XCONNECTION      connection_handle ,
					int         	 audio_fd,
					int         	 subtitles_fd,
					void        	 *data)

{
    return iCDIP_ioctl_wait(audio_fd,
			    AUDIO_DECODER_DISCARD_CONTROL,
                            data) ;
}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    return iCDIP_ioctl_wait(fd,
			    AUDIO_DECODER_FLUSH_RATE_BUFFER,
			    0) ;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetRateBuffer(XCONNECTION connection_handle ,
					   int         fd,
					   void        *data)
{
    return iCDIP_ioctl_wait(fd,
			    AUDIO_DECODER_GET_RATE_BUFFER_STATE,
			    data) ;
}
/*===========================================================================*/

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStart(XCONNECTION connection_handle ,
				       int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStart");
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStop(XCONNECTION connection_handle ,
				      int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStop");
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(XCONNECTION connection_handle ,
						 int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer");
    int buffer_current_level=0,data=0;

    buffer_current_level = iCDIP_GetPipeCurrentLevel(fd);
    XDEBUG_TRACE2_0("MS_CDI_PROXY - Subtitle FlushRate Started");
    while(0<buffer_current_level)
    {
        char read_data[READ_SIZE_TO_FLUSH];
        int read_size=(buffer_current_level>READ_SIZE_TO_FLUSH)?READ_SIZE_TO_FLUSH:buffer_current_level;
        data=read(fd, read_data,read_size); /* Read the entire all remaining PES packets to clear the fifo.*/

        buffer_current_level = iCDIP_GetPipeCurrentLevel(fd);
    }
    XDEBUG_TRACE2_0("MS_CDI_PROXY - Subtitle FlushRate End");
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(XCONNECTION connection_handle ,
					       int         fd,
					       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer");

    VideoDecoderRateBufferState  *buffer_state = data;

    buffer_state->size = iCDIP_GetPipeSize(fd);
    buffer_state->currentLevel = iCDIP_GetPipeCurrentLevel(fd);
    XDEBUG_TRACE2_3("MS_CDI_PROXY - GetRateBuffer of subtitle, file descriptor is:%d , total:%d , used:%d",fd,buffer_state->size,buffer_state->currentLevel);

    return 0;
}

int MS_CDI_PROXY_RemuxStart(XCONNECTION connection_handle ,
			    int         fd)
{
    return iCDIP_ioctl_wait(fd, DEMUX_START, 0) ;
}
/*===========================================================================*/
int MS_CDI_PROXY_RemuxStop(XCONNECTION connection_handle ,
			   int         fd)
{
    return iCDIP_ioctl_wait(fd, DEMUX_STOP, 0) ;
}

/*===========================================================================*/
int MS_CDI_PROXY_RegisterCapabilities(MS_DEVICE_TYPE device_type,
        const void* capabilities)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RegisterCapabilities");
    MS_ASSERT_ZERO("this function is not supported in MOR");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_RegisterGPDMAChannelCapabilities(
    int gpdma_id, int device_id,
    GPDMAChannelCapsEx *p_caps,
    char sources[][NDS_MAX_DEV_LENGTH], int sources_len,
    char sinks[][NDS_MAX_DEV_LENGTH], int sinks_len)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RegisterGPDMAChannelCapabilities");
    MS_ASSERT_ZERO("this function is not supported in MOR");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_SetWmaExtraData(
    XCONNECTION    connection_handle,
    void           *p_wma_extra_data,
    uint32_t       p_wma_extra_data_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SetWmaExtraData");
    MS_ASSERT_ZERO("this function is not supported in MOR");
    return -1;
}

int MS_CDI_PROXY_QueryPcmCodecEndianess(XCONNECTION connection_handle, uint32_t *endianes_supported)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_QueryPcmCodecEndianess");
    XDEBUG_WARN1_0("this function is not supported in MOR!");
    *endianes_supported = MS_PCM_FLAGS_NONE;
    return 0;
}
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
	XCONNECTION connection_handle,
	int fd,
        void        *data)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderConfigureCodec");

    VideoDecoderCodecConfigure cdi_video_decoder_config;
    memset(&cdi_video_decoder_config, 0, sizeof(VideoDecoderCodecConfigure));
    if (0!=iCDIP_ioctl_wait(fd, VIDEO_DECODER_CODEC_CONFIGURE, &cdi_video_decoder_config))
    {
        MS_ASSERT_ZERO("Video decoder configure codec (all zeros) failed!");
        return -1;
    }
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_MuxerStart(XCONNECTION connection_handle ,
			    int         fd)
{
#ifdef ENABLE_TRANSCODING
	return iCDIP_ioctl_wait(fd, MUXER_START, 0);
#else
    return -1;
#endif



}

/*===========================================================================*/
int MS_CDI_PROXY_MuxerStop(XCONNECTION connection_handle ,
			   int         fd)
{
#ifdef ENABLE_TRANSCODING
	return iCDIP_ioctl_wait(fd, MUXER_STOP, 0);
#else
    return -1;
#endif

}


/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStart(XCONNECTION connection_handle ,
								  int         audio_encoder_fd,
								  int         video_encoder_fd)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_TranscodingStart");
	int res = 0;

#ifdef ENABLE_TRANSCODING
	res = iCDIP_ioctl_wait(audio_encoder_fd, AUDIO_ENCODER_START, 0);
	if (0!=res)
	{
		MS_ASSERT_ZERO("Audio encoder start failed!");
	}
	if (0!=iCDIP_ioctl_wait(video_encoder_fd, VIDEO_ENCODER_START, 0))
	{
		MS_ASSERT_ZERO("Video encoder start failed!");
		res = -1;
	}
#else
    res = -1;
#endif


	return res;
}


/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStop(XCONNECTION connection_handle ,
								 int         audio_encoder_fd,
								 int         video_encoder_fd)
{

	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_TranscodingStop");
	int res = 0;

#ifdef ENABLE_TRANSCODING

	res = iCDIP_ioctl_wait(audio_encoder_fd, AUDIO_ENCODER_STOP, 0);
	if (0!=res)
	{
		MS_ASSERT_ZERO("Audio encoder stop failed!");
	}
	if (0!=iCDIP_ioctl_wait(video_encoder_fd, VIDEO_ENCODER_STOP, 0))
	{
		MS_ASSERT_ZERO("Video encoder stop failed!");
		res = -1;
	}

#else
    MS_ASSERT_ZERO("Transcoding is not enabled!!");
    res = -1;
#endif

	return res;
}

int MS_CDI_PROXY_RegisterTranscodeCapabilities(const void* capabilities,
											   int device_id,
											   const char **source_names)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RegisterTranscodeCapabilities");
	XDEBUG_WARN1_0("Registering Transcoder capabilities not used in MOR");
	return 0;
}
