#include "ms_cdi_proxy.h"


/*===========================================================================*/
int MS_CDI_PROXY_Open(const char *pathname,
        int flags)
{
    return 0 ; 
}

/*===========================================================================*/
int MS_CDI_PROXY_Close(int fd)
{
    return 0 ;
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStart(XCONNECTION connection_handle ,
				   int         fd)
{
    return 0 ; 
}



/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStop(XCONNECTION connection_handle ,
        int         fd)
{
    return 0 ;
}



/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetEvents(XCONNECTION connection_handle ,
        int         fd,
        void        *data)
{
    return 0 ; 
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetEvents(XCONNECTION connection_handle ,
        int         fd,
        void        *data)
{
    return 0 ; 
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(XCONNECTION connection_handle ,
        int         fd)
{
    return 0 ; 
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushRateBuffer(XCONNECTION connection_handle,
        int         fd)
{
    return 0;
}


/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetPts(XCONNECTION connection_handle,
        int         fd,
        PTS        *p_pts)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
        int         fd,
        ClockValue  *p_pts)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetCaps(XCONNECTION connection_handle,
				  int fd,
				  uint32_t *features,
				  uint32_t *pcr_modes,
				  uint32_t *jitter_tolerance_max)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetPcrMode(XCONNECTION connection_handle ,
				     int         fd,
				     void        *data)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_GetRealFD(int fd, int *p_read_fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION connection_handle ,
        int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION connection_handle ,
        int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_DecodersDiscardControl(XCONNECTION connection_handle ,
        int         audio_fd,
        int         subtitles_fd,
        void        *data)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderFlushRateBuffer(XCONNECTION connection_handle ,
        int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetRateBuffer(XCONNECTION connection_handle ,
        int         fd,
        void        *data)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStart(XCONNECTION connection_handle ,
        int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStop(XCONNECTION connection_handle ,
        int         fd)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(XCONNECTION connection_handle ,
        int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(XCONNECTION connection_handle ,
					       int         fd,
					       void        *data)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_RemuxStart(XCONNECTION connection_handle ,
			    int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_RemuxStop(XCONNECTION connection_handle ,
			   int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_MuxerStart(XCONNECTION connection_handle ,
			    int         fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_MuxerStop(XCONNECTION connection_handle ,
			   int         fd)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStart(XCONNECTION connection_handle ,
				  int         audio_encoder_fd,
				  int         video_encoder_fd)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStop(XCONNECTION connection_handle ,
				 int         audio_encoder_fd,
				 int         video_encoder_fd)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_IoctlImmediate(int fd,
				int request,
				void *data)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_IoctlWait(XCONNECTION connection_handle ,
        int         fd,
        int         request,
        void        *data)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_Step(XCONNECTION                connection_handle,
        int                        fd,
        void                       *data,
        void                       *p_user_data,
        uint32_t                   *monitor_hanlde)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_AbortStep(XCONNECTION connection_handle ,
			   int fd,
			   void *data)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushIFrame(XCONNECTION connection_handle,
					 int fd)
{
    return 0;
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
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetDecodingModes(XCONNECTION connection_handle ,
        int   fd,
        void *data,
        XBOOL *p_is_pts_supported)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION connection_handle ,
        int         fd,
        const void  *data)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetRateBuffer(XCONNECTION connection_handle ,
        int         fd,
        void        *data)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION connection_handle ,
        int         fd,
        void        *data)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
    XCONNECTION connection_handle,
    int fd,
    void *data)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_AddDeviceMonitor(XCONNECTION connection_handle,
        MS_CDI_PROXY_DEVICE_TYPE device_type,
        int fd,
        int events,
        const uint32_t priority,
        void *p_user_data,
        MS_CDI_PROXY_EVENT_HANDLER handler)
{
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_CleanEvents(int fd, int *p_events)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_ActivateMonitor(int fd)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_DeActivateMonitor(int fd)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION connection_handle,
        MS_CDI_PROXY_DEVICE_TYPE device_type,
        int fd)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_RegisterCapabilities(MS_DEVICE_TYPE device_type,
        const void* capabilities)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_RegisterTranscodeCapabilities(const void* capabilities, 
					       int device_id,
					       const char **source_names)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_RegisterGPDMAChannelCapabilities(
        int gpdma_id, int device_id,
        GPDMAChannelCapsEx *p_caps,
        char sources[][NDS_MAX_DEV_LENGTH], int sources_len,
        char sinks[][NDS_MAX_DEV_LENGTH], int sinks_len)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetAlarm(
    XCONNECTION                 connection_handle, 
    ClockValue                  clock_value, 
    MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback, 
    const void                 *p_user_data, 
    uint32_t                   *p_handle)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncCancelAlarm(uint32_t alarm_handle)
{
    return 0;
}


/*===========================================================================*/
MS_STATUS MS_CDI_PROXY_Init(void)
{
    return MS_STATUS_OK;
}


/*===========================================================================*/
void MS_CDI_PROXY_Term(void)
{
    
}


/*===========================================================================*/
int MS_CDI_PROXY_SetWmaExtraData(
    XCONNECTION    connection_handle,
    void           *p_wma_extra_data,
    uint32_t       p_wma_extra_data_size)
{
    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_QueryPcmCodecEndianess(XCONNECTION connection_handle, uint32_t *endianes_supported)
{
    return 0;
}
