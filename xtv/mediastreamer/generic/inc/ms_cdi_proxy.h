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
 * @file   ms_cdi_proxy.h
 * @author Gal Moshitch
 * @date   Mon Aug  7 14:38:59 2006
 *
 * @brief  Defines the CDI proxy interface. The implementation of this
 *         interface is project dependant. (i.e on Core projects, this
 *         interface will call iCDIP interface. On Fusion2 projects, this
 *         interface will call MDMDEVICE interface).
 *
 */

#ifndef MS_CDI_PROXY_H
#define MS_CDI_PROXY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "videodecoder.h"   /* for PTS struct */
#include "clocksync.h"      /* for ClockValue struct */
#include "gpdmachannel.h"   /* for GPDMAChannelCapsEx struct */
/* project include files */
#include "ms_types.h"
#include "ms_port.h"
#include "device_resolver.h"    /* The device resolver declares on all the device typed known to MS. */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_GPDMA_CHANNEL_SOURCES 15
#define MAX_GPDMA_CHANNEL_SINKS 15
#define HACK_STEP_MONITOR_HANDLE_FOR_MOR_AND_FOSH 10u

#define READ_SIZE_TO_FLUSH   4096

typedef enum _MS_CDI_PROXY_DEVICE_TYPE
{
    MS_CDI_PROXY_DEVICE_TYPE_INVALID,
    MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER,
    MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER,
    MS_CDI_PROXY_DEVICE_TYPE_SUBTITLES_DECODER,
	MS_CDI_PROXY_DEVICE_TYPE_MUXER,
    MS_CDI_PROXY_DEVICE_TYPE_LAST
} MS_CDI_PROXY_DEVICE_TYPE;

#define MS_CDI_PROXY_MAX_DEVICE_TYPES 2

/* invalid clock sync alarm handle */
#define MS_CDI_PROXY_ALARM_HANDLE_INVALID (0xFFFFFFFFU)
/*struct that holds clock sync jitter setting info  */
typedef struct _MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO
{
    uint32_t            pcr_mode;
    uint32_t            jitter_tolerance;
    STREAMING_MODE 	streaming_mode;
}MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO;

/* struct that holds video decoder configuration.
   currently, this struct contains just the frame rate, but it can be expanded later */
typedef struct _MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE
{
    uint32_t            frame_rate;
}MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE;


/**
 * @defgroup MS_CDI_PROXY_ListenerMethods MS_CDI_PROXY Listener Method Prototypes
 * @{
 */

/*===========================================================================*/
/**  @brief Function prototype for a device monitor callback
 *
 *  @param[in] h_device The device's file descriptor
 *  @param[in] p_user_data Pointer to a user data which was given to the
 *                         proxy when the monitor was added
 *  @param[in] events The event that has triggered the callback
 *
 *  @pre  None
 *  @post None
 *  @sa   MS_CDI_PROXY_AddDeviceMonitor()
 */
/*===========================================================================*/
typedef void(*MS_CDI_PROXY_EVENT_HANDLER)(int fd,
        void *p_user_data,
        int events,
        int monitor_handle);

/*===========================================================================*/
/**  @brief Function prototype for a clock sync alarm callback
  *
  *  @param[in] alarm_handle handle that was reacehd
  *  @param[in] pts PTS value that triggered the alarm
  *  @param[in] p_user_data Pointer to a user data which was given to the
  *                         proxy when the monitor was added
  *
  *  @pre  None
  *  @post None
  *  @sa   MS_CDI_PROXY_ClockSyncSetAlarm()
  */
/*===========================================================================*/
typedef void(*MS_CDI_PROXY_PTS_ALARM_CLBK)(uint32_t   alarm_handle,
					   ClockValue pts,
					   void*      p_user_data);
/**@}*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Open a CDI device through the proxy Device.
 *  Opens the device and returns an integer greater
 *  than zero on success. On failure to open the device, zero will be
 *  returned. Upon success the client can assume the device is opened.
 *
 *  The following devices can be opened from this interface
 *
 *  - Audio decoder
 *  - Video decoder
 *  - Clock Sync
 *  - Remux
 *  - Demux output
 *  - ES Processor Device
 *  Other, non-shared devices should be opened using the standard CDI
 *  interface.
 *
 *  @param[in]  pathname    - Path to the CDI Device
 *  @param[in]  flags       - Flags passed onto the open call
 *
 *  @return the file decriptor on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_Open(const char *pathname,
        int flags);

/*===========================================================================*/
/**  @brief Closes a previously opened device
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_Close(int fd);


/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStart(XCONNECTION connection_handle ,
        int         fd);

/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStop(XCONNECTION connection_handle ,
        int         fd);


/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetEvents(XCONNECTION connection_handle ,
        int         fd,
        void        *data);

/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetEvents(XCONNECTION connection_handle ,
        int         fd,
        void        *data);

/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(XCONNECTION connection_handle ,
        int         fd);


/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushRateBuffer(XCONNECTION connection_handle,
        int         fd);


/*===========================================================================*/
/**
 * @brief will call ioctl VIDEO_DECODER_GET_PTS, if supported.
 *
 * @param connection_handle
 * @param fd :video_decoder_fd
 * @param p_pts returned PTS value
 *
 * @return the value returned from the driver ioctl command exexcution
 */
/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetPts(XCONNECTION connection_handle,
        int         fd,
        PTS        *p_pts);
/*===========================================================================*/   
/**
 * @brief will call ioctl VIDEO_DECODER_GET_PTS, if supported.
 *
 * @param connection_handle
 * @param fd :clock_sync_fd
 * @param p_pts returned PTS value
 *
 * @return the value returned from the driver ioctl command exexcution
 */

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
        int         fd,
        ClockValue  *p_pts);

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
				  uint32_t *jitter_tolerance_max);


/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetPcrMode(XCONNECTION connection_handle ,
				     int         fd,
				     void        *data);
/*===========================================================================*/


/*===========================================================================*/
/**  @brief Returns the real file descriptor of the device.
 *   NOTE: This function should only not be used unless for workarounds.
 *
 *  @param[in]  fd - virtual fd of the device, return from MS_CDI_PROXY_Open
 *  @param[out] p_read_fd - will store the real fd of the device
 *
 *  @return the file decriptor on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_GetRealFD(int fd, int *p_read_fd);



/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION connection_handle ,
        int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION connection_handle ,
        int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_DecodersDiscardControl(XCONNECTION connection_handle ,
        int         audio_fd,
        int         subtitles_fd,
        void  *data);
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderFlushRateBuffer(XCONNECTION connection_handle ,
        int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetRateBuffer(XCONNECTION connection_handle ,
        int         fd,
        void        *data);
/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStart(XCONNECTION connection_handle ,
        int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStop(XCONNECTION connection_handle ,
        int         fd);
/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(XCONNECTION connection_handle ,
        int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(XCONNECTION connection_handle ,
					       int         fd,
					       void        *data);

/*===========================================================================*/
int MS_CDI_PROXY_RemuxStart(XCONNECTION connection_handle ,
			    int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_RemuxStop(XCONNECTION connection_handle ,
			   int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_MuxerStart(XCONNECTION connection_handle ,
			    int         fd);

/*===========================================================================*/
int MS_CDI_PROXY_MuxerStop(XCONNECTION connection_handle ,
			   int         fd);


/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStart(XCONNECTION connection_handle ,
								  int         audio_encoder_fd,
								  int         video_encoder_fd);


/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStop(XCONNECTION connection_handle ,

								 int         audio_encoder_fd,
								 int         video_encoder_fd);

/*===========================================================================*/
/**  @brief Executes the CDI ioctl command on the device specified. This call
 *  will instruct the proxy to immediately attempt to execute the ioctl call.
 *  This call may fail if there is another thread/process accessing the same
 *  device.
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *  @param[in] request - Selects the control function to be performed
 *  @param[in] data - Additional information - on pro rata basis
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_IoctlImmediate(int fd,
        int request,
        void *data);


/*===========================================================================*/
/**  @brief Executes the CDI ioctl command on the device specified in h_device.
 *  This call will instruct the proxy to queue the ioctl call with requests from
 *  other proxy clients.
 *
 *  @param[in] connectionHndl - connection handle.
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *  @param[in] request - Selects the control function to be performed
 *  @param[in] data - Additional information - on pro rata basis
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_IoctlWait(XCONNECTION connection_handle ,
        int         fd,
        int         request,
        void        *data);

/*===========================================================================*/

/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 * @param p_user_data
 * @param handler
 *
 * @return 0 on success, -1 on failure
 */
/*===========================================================================*/
int MS_CDI_PROXY_Step(XCONNECTION                connection_handle,
        int                        fd,
        void                 *data,
        void                       *p_user_data,
        uint32_t                   *monitor_hanlde);

/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_AbortStep(XCONNECTION connection_handle ,
        int fd,
        void *data);





/**  @brief Flush an I-frame through the video decoder on the Media Connection. 
  *
  *  An end of sequence marker will be written to the video decoder, followed 
  *  by null padding bytes to ensure the full frame and end of sequence marker are decoded.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video decoder rate buffer should be flushed.
  */

/** 
 * @brief Flush an I-frame through the video decoder on the Media Connection. 
 *   *  An end of sequence marker will be written to the video decoder, followed 
 *    by null padding bytes to ensure the full frame and end of sequence marker are decoded. 
 * @param connection_handle 
 * @param fd 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
int MS_CDI_PROXY_VideoDecoderFlushIFrame(XCONNECTION connection_handle,
					 int fd);		        

/*===========================================================================*/
/**
 * @brief Get the scan type from video decoder
 *
 * @param[in] connection_handle - connection handle
 * @param[in] fd - video decoder fd
 * @param[in] caps_version - decoder capability version
 * @param[in] parameter_version - decoder parameter version
 * @param[out] is_interlaced - whether the scan type is interlaced or not
 *
 * @return
 */
int MS_CDI_PROXY_VideoDecoderGetScanType(XCONNECTION connection_handle,
        int fd,
        uint32_t caps_version,
        uint32_t parameter_version,
        XBOOL *is_interlaced);

/*===========================================================================*/
/**
 * @brief Get the decoder capability and parameter version
 *
 * @param[in] connection_handle - connection handle
 * @param[in] fd - video decoder fd
 * @param[out] caps_version - decoder capability version
 * @param[out] parameter_version -  decoder parameter version
 *
 * @return
 */
int MS_CDI_PROXY_VideoDecoderGetCapVersion(XCONNECTION connection_handle,
                                     int fd,
                                     uint32_t *caps_version,
                                     uint32_t *parameter_version);

/*===========================================================================*/
/** 
 * @brief 
 * @pre 
 * 
 * @param[in] connection_handle 
 * @param[in] fd 
 * @param[in] encoding_type 
 * @param[out] generic_features 
 * @param[out] format_features 
 * @param[out] format_decodingModes 
 * @param[out] format_reverseInjectionOverlap 
 * 
 * @return 
 */
int MS_CDI_PROXY_VideoDecoderGetCaps(XCONNECTION connection_handle,
        int fd,
        uint32_t encoding_type,
        uint32_t *generic_features,
        uint32_t *format_features,
        uint32_t *format_decodingModes,
        uint32_t *format_reverseInjectionOverlap);

/*===========================================================================*/
/**
 * @brief
 *
 * @param connection_handle
 * @param fd
 * @param data
 *
 * @return
 */
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetDecodingModes(XCONNECTION connection_handle ,
        int   fd,
        void *data,
        XBOOL *p_is_pts_supported);


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION connection_handle ,
        int         fd,
        const void  *data);


/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetRateBuffer(XCONNECTION connection_handle ,
        int         fd,
        void        *data);

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION connection_handle ,
        int         fd,
        void        *data);

/*===========================================================================*/
/**
 * @brief Audio decoders are fed with list of packets from secure memory 
 *
 * @param[in] connection_handle - connection handle
 * @param[in] fd - audio decoder fd
 * @param[in] p_buf - pointer to AudioDecoderPacketList
 *
 * @return 0 on success, -1 on failure.
 */
int MS_CDI_PROXY_AudioDecoderPacketListReady(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf);

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte);

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
	XCONNECTION connection_handle,
	int fd,
        void        *data);

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte);

/*===========================================================================*/
/**
 * @brief Video decoders are fed with list of packets from secure memory 
 *
 * @param[in] connection_handle - connection handle
 * @param[in] fd - video decoder fd
 * @param[in] p_buf - pointer to VideoDecoderPacketList
 *
 * @return 0 on success, -1 on failure.
 */

int MS_CDI_PROXY_VideoDecoderPacketListReady(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf);

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderWrite(XCONNECTION connection_handle ,
        int         fd,
        const void *p_buf,
        size_t      nbyte);


/*===========================================================================*/
/**  @brief Add a device to be monitored. This allows clients to use the
 *  the proxy to poll for Posix devices in conjunction with other clients.
 *  The client will not be notified of events until it activates the monitor
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *  @param[in] events - Event mask of device to be monitored
 *  @param[in] priority - Not used - reserved for future use - set to zero
 *  @param[in] p_user_data - Pointer to a user data which will be passed
 *                           to the callback function.
 *  @param[in] handler - Handler called when specified Posix poll() detects
 *                       event signalled in 'pollfd'
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_AddDeviceMonitor(XCONNECTION connection_handle,
        MS_CDI_PROXY_DEVICE_TYPE device_type,
        int fd,
        int events,
        const uint32_t priority,
        void *p_user_data,
        MS_CDI_PROXY_EVENT_HANDLER handler);

/*===========================================================================*/
/**  @brief Asks the cdi proxy to ignore the given events.
 *   This function should only be called when the monitor is not
 *   activated. After the function returns, the cdi proxy will only call the
 *   callback after a new event matching the mask arrived and after the client
 *   activated the monitor.
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *  @param[out] p_events - Will hold the current events for this device
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_CleanEvents(int fd, int *p_events);

/*===========================================================================*/
/**  @brief Asks the cdi proxy to send events.  if there is an event
 *   the client will be notified by calling the registered function.
 *   otheerwise as soon as an event occurs, the callback will be called.
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_ActivateMonitor(int fd);

/*===========================================================================*/
/**  @brief Asks the cdi proxy to stop sending events. Once the function
 *  returns, it is ensured that the callback will not be called.
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_DeActivateMonitor(int fd);

/*===========================================================================*/
/**  @brief Removes a CDI device currently being monitored. This allows clients
 *  to use the proxy to stop polling for Posix devices. If the monitor is
 *  activated, it must first be deactivated before removing the monitor.
 *
 *  @param[in] fd - File descriptor of device returned by #MS_CDI_PROXY_Open
 *
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION connection_handle,
        MS_CDI_PROXY_DEVICE_TYPE device_type,
        int fd);

/*===========================================================================*/
/**  @brief
 *   @param[in] device_type -
 *   @param[in] capabilities -
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_RegisterCapabilities(MS_DEVICE_TYPE device_type,
        const void* capabilities);

/*===========================================================================*/
/**  @brief
 *   @param[in] device_type -
 *   @param[in] capabilities -
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_RegisterTranscodeCapabilities(const void* capabilities, 
											   int device_id,
											   const char **source_names);


/*===========================================================================*/
/**  @brief
 *   @param[in] device_type -
 *   @param[in] capabilities -
 *  @return 0 on success, -1 on failure.
 */
/*===========================================================================*/
int MS_CDI_PROXY_RegisterGPDMAChannelCapabilities(
        int gpdma_id, int device_id,
        GPDMAChannelCapsEx *p_caps,
        char sources[][NDS_MAX_DEV_LENGTH], int sources_len,
        char sinks[][NDS_MAX_DEV_LENGTH], int sinks_len);

/*===========================================================================*/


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
    uint32_t                   *p_handle);

/*===========================================================================*/
/**  @brief Set Clock Sync alarm on a specific PTS value
  *
  *  @param[in] alarm_handle alarm handle to cancel
  *
  *  @return 0 on success, -1 on failure.
  */
/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncCancelAlarm(uint32_t alarm_handle);

/*===========================================================================*/
MS_STATUS MS_CDI_PROXY_Init(void);

/*===========================================================================*/
void MS_CDI_PROXY_Term(void);

/*===========================================================================*/
int MS_CDI_PROXY_SetWmaExtraData(
    XCONNECTION    connection_handle,
    void           *p_wma_extra_data,
    uint32_t       p_wma_extra_data_size);


/*===========================================================================*/
int MS_CDI_PROXY_QueryPcmCodecEndianess(XCONNECTION connection_handle, uint32_t *endianes_supported);

#endif /* MS_CDI_PROXY_H */
