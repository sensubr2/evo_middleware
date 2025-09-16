/* 
   Copyright (c) NDS Limited 2010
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
 * @file   ms_cdi_proxy_2_FOSH.c
 * @author Noam Marom
 * @date   June 2009
 * 
 * @brief Implements the calls to CDI proxy using the FOSH interface.It is based on icdipp i/f.
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_types.h"
#include "ms_utils.hpp"
#include "ms_xdebug.h"
#include "ioctl_debug.h"
#include "cdi_proxy.h" /* for FOSH interface which this module calls*/
#include "ms_cdi_proxy.h" /* for MS_CDI_PROXY interface which this 
			     module implements */
#include "cdi_server.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "demuxoutput.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CDI_PROXY_TO_ICDIP_FILE_ID, "CDI_PROXY");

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
    return  ; 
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

// The MS uses MS_CDI_PROXY_IoctlWait and not  MS_CDI_PROXY_IoctlImmediate
// MS_CDI_PROXY_IoctlWait uses sem for sync between diffeant calls for the same fd.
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
    XDEBUG_WARN1_1("HACK for MOR/FOSH setting step monitor handle %u",*monitor_handle);
#if defined(MS_USE_ISSUE_5_AMENDMENT_6)
    return iCDIP_ioctl_wait(fd, VIDEO_DECODER_STEP_EX, data);
#else
    return  iCDIP_ioctl_wait(fd, VIDEO_DECODER_STEP, data);
#endif
    
}

/*===========================================================================*/

int MS_CDI_PROXY_AbortStep(XCONNECTION  connectionHndl ,
			   int  fd,
			   void *data)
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
int MS_CDI_PROXY_AddDeviceMonitor(XCONNECTION  connection_handle,
                                  MS_CDI_PROXY_DEVICE_TYPE device_type,
				  int  fd,
				  int  events,
				  const uint32_t  priority,
				  void *p_user_data,
				  MS_CDI_PROXY_EVENT_HANDLER  handler)
{
    return iCDIP_AddDeviceMonitor (fd, device_type, events, p_user_data,
				   priority, (void *)handler);
}

/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION connection_handle,
                                     MS_CDI_PROXY_DEVICE_TYPE device_type,
				     int fd)
{
    return iCDIP_RemoveDeviceMonitor(fd, device_type);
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


 
// provides format_features, format_decodingModes and format_reverseInjectionOverlap based on encoding_type
int MS_CDI_PROXY_VideoDecoderGetCaps(XCONNECTION connection_handle,
				     int fd,
				     uint32_t encoding_type,
				     uint32_t *generic_features,
				     uint32_t *format_features,
				     uint32_t *format_decodingModes,
				     uint32_t *format_reverseInjectionOverlap) 
{
    
#ifdef CDI_ISSUE_10_SUPPORT
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetSupportedFormats");

    int res = 0;
    MS_STATUS  ms_status = MS_STATUS_OK;

    *generic_features = 0;
    *format_features = 0;
    *format_decodingModes = 0;
    *format_reverseInjectionOverlap = 0;

    res = FOSH_Proxy_MS_Get_Caps_Per_Encoding(connection_handle, encoding_type,  generic_features, format_features, format_decodingModes, format_reverseInjectionOverlap);
    
    if (res != 0)
    {
        XDEBUG_ERR1_0("Got error from MS_CDI_PROXY_VideoDecoderGetCaps");
        
        ms_status = MS_STATUS_ERROR;
        /* in ms_cdi_proxy_2_icdip there is the following command. Can it be used in ms_cdi_proxy_2_icdip ?
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
        */
    }

    return ms_status;

#else /* CDI_ISSUE_10_SUPPORT */
    return MS_STATUS_ERROR; /* This function should never be called in this case */
#endif
    
    
    
    return res;
}



/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetDecodingModes(XCONNECTION  connection_handle,
					      int  fd,
					      void *decodingModesSupported,
					      XBOOL *p_is_pts_supported)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetDecodingModes");

    int res = 0;
    

    XDEBUG_ERR1_0("Not expecetd to read this function sicne MS_CDI_PROXY_VideoDecoderGetCaps should be used");
    res = -1;

    return res; 
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION  connection_handle ,
					     int          fd,
					     const void        *data)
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
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION  connection_handle ,
				      int          fd,
				      void        *data)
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
    /* It is the responsibility of the MS to call this function only if the videoDecoder supports getPTS */

    return iCDIP_ioctl_wait(fd,
			    VIDEO_DECODER_GET_PTS,
			    (PTS *)p_pts); 
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
				   int         fd,
				   ClockValue  *p_pts)
{
    return iCDIP_ioctl_wait(fd,
			    CLOCK_SYNC_GET_VALUE,
			    p_pts); 
}


/*===========================================================================*/   
/**
 * @brief 
 *
 * @param[in] connection_handle 
 * @param[in] fd 
 * @param[out] features 
 * @param[out] pcr_modes 
 * @param[out] jitter_tolerance_max
 * 
 * @return 
 */
int MS_CDI_PROXY_ClockSyncGetCaps(XCONNECTION connection_handle,
				  int fd,
				  uint32_t *features,
				  uint32_t *pcr_modes,
				  uint32_t *jitter_tolerance_max)

{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncGetCaps");

    int res = 0;
    MS_STATUS ms_status = MS_STATUS_OK;

    res = FOSH_CDI_PROXY_ClockSyncGetCaps(connection_handle, features,  pcr_modes, jitter_tolerance_max);
 
    if (res != 0)
    {
	XDEBUG_ERR1_0("Got error from MS_CDI_PROXY_VideoDecoderGetCaps");
	 
	ms_status = MS_STATUS_ERROR;
    }

    return ms_status;

}


/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetPcrMode(XCONNECTION connection_handle ,
				     int         fd,
				     void        *data)
{
    return iCDIP_ioctl_wait(fd,
			    CLOCK_SYNC_CONFIGURE_PCR_MODE,
			    data);
}


/*===========================================================================*/
/**  @brief Set Clock Sync alarm on a specific PTS value
 *
 *  @param[in] connection_handle the connection to register
 *  @param[in] clock_value the PTS value to register for alarm
 *  @param[in] p_alarm_callback a callback function to be called when alarm is raised
 *  @param[in] p_user_data user data
 *  @param[out] p_handle handle to alarm (for cancellation)
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetAlarm(
    XCONNECTION                 connection_handle, 
    ClockValue                  clock_value, 
    MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback, 
    const void                       *p_user_data, 
    uint32_t                   *p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncSetAlarm");
    MS_ASSERT_ZERO("subtitles not supported in FOSH");
    return -1;
}    

/*===========================================================================*/
/**  @brief Set Clock Sync alarm on a specific PTS value
 *
 *  @param[in] alarm_handle alarm handle to cancel
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncCancelAlarm(uint32_t alarm_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncCancelAlarm");
    MS_ASSERT_ZERO("subtitles not supported in FOSH");
    return -1;
}




/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION connection_handle ,
				   int         fd)
{
    return iCDIP_ioctl_wait(fd,
			    AUDIO_DECODER_START_EX,
			    0) ; 

}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION connection_handle ,
				  int         fd)
{
    return iCDIP_ioctl_wait(fd,
			    AUDIO_DECODER_STOP,
			    0) ; 

}
/*===========================================================================*/


int MS_CDI_PROXY_DecodersDiscardControl(XCONNECTION connection_handle ,
					int         audio_fd,
					int         subtitles_fd,
					void        *data)

{

/* subtilte is not supporred yet in FOSH. */
/* Todo : To add support in codec's subtitles in FOSH */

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

int MS_CDI_PROXY_VideoDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *buf, 
				   size_t nbyte)
{
    return iCDIP_write_videoDecoder(fd, (char*)buf, nbyte) ; 
}

/* code for debug. Writing large buffer in multiple chunks 
{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderWrite");
    

    int res = 0;
    int resWrite = 0;
    size_t maxChunkToWrite = 512000;

    char* currentChunkAddr;
    size_t leftChunkSize = nbyte;

    size_t currentChunkSize;
    size_t accumelatedSize = 0;

    currentChunkAddr = (char*)buf;

    // assume that nbyte > 0

    while (( res != -1) && (leftChunkSize > 0))
    {
        if (leftChunkSize >= maxChunkToWrite)
        {
            currentChunkSize = maxChunkToWrite;
        }
        else
        {
            currentChunkSize = leftChunkSize;
        }

	resWrite = iCDIP_write_videoDecoder(fd, currentChunkAddr, currentChunkSize) ; 

        if (resWrite == currentChunkSize)
        {
            currentChunkAddr += currentChunkSize;
            accumelatedSize  += currentChunkSize;
        }
        else
        {
            XDEBUG_ERR1_2("Not all was wriiten. writeReqeusted(dec) %d resWrite(dec) %d",currentChunkSize, resWrite );
            res = -1;     
        }

        
        if (res == 0)
        {
            leftChunkSize -= currentChunkSize;
        }

    } // end while


    if (res == 0)
    {
        if ( accumelatedSize == nbyte)
        {
            return nbyte;
        }
        else
        {
            // error - not all was written.
            XDEBUG_ERR1_2("accumelatedSize != nbyte accumelatedSize(dec) %d nbyte(dec) %d",accumelatedSize, nbyte );
            return -1;
        }
    }
    else
    {
        XDEBUG_ERR1_0("got res -1 whiel wrting");
        return -1;
    }

}
*/

 /*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void  *buf, 
				   size_t      nbyte)
{   
    return iCDIP_write_audioDecoder(fd, (char*)buf, nbyte); 
}


/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte)
	{
		XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderWrite");
		MS_ASSERT_ZERO("MS_CDI_PROXY_SubtitlesDecoderWrite not supported in FOSH");
		return -1;
	}


/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStart(XCONNECTION connection_handle ,
				       int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStart");
    MS_ASSERT_ZERO("subtitles not supported in FOSH");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStop(XCONNECTION connection_handle ,
				      int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStop");
    MS_ASSERT_ZERO("subtitles not supported in FOSH");
    return -1;
}



/*===========================================================================*/
int MS_CDI_PROXY_RegisterCapabilities(MS_DEVICE_TYPE device_type,
				     const void* capabilities)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RegisterCapabilities");
    MS_ASSERT_ZERO("this function is not supported in FOSH");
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
    MS_ASSERT_ZERO("this function is not supported in FOSH");
    
    return -1;
}
/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(XCONNECTION connection_handle ,
						 int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer");
    MS_ASSERT_ZERO("subtitles not supported in FOSH");
    return -1;
}


/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(XCONNECTION connection_handle ,
					       int         fd,
					       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer");
    MS_ASSERT_ZERO("subtitles not supported in FOSH");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
	XCONNECTION connection_handle,
	int fd,
        void        *data)
{
    return 0;
}


