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
 * @file   ms_cdi_proxy_2_mhap.c
 * @author Daniella Lebel
 * @date  
 *
 * @brief Implements the calls to CDI proxy
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/



#include <string.h>
#include <poll.h>
#include <unistd.h>
#include <errno.h>


#include "ms_types.h"
#include "ms_utils.hpp"
#include "ms_xdebug.h"    /* for XDEBUG      */
#include "cdi_server.h"
#include "ms_cdi_proxy.h"

#include <MhapDemux.h>
#include <MhwVideoDecoder.h>
#include <MhwAudioDecoder.h>
#include <MhwClockSync.h>
#include <MhwRtTools.h>
#include <MhapPlayerEvent.h>


/* system include files */
#include <MHAP_CDI.h>

/* CDI headers */
//#include "demuxcommon.h"
//#include "demuxoutput.h"
#include "videodecoder.h"
#include "audiodecoder.h"
//#include "demuxchunkinput.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DUMMY_FILE_DESCRIPTOR_START 2
#define DUMMY_FILE_DESCRIPTOR_END   65535

/* entry for poll request info */
typedef struct FD_POLL_INFO_TAG {
	int fd;							/* fd requested the poll */
	int client_fd;					/* fd as known by client */
	int events;						/* requested poll events */
	MS_CDI_PROXY_EVENT_HANDLER cb;	/* callback to be called, when poll returns */
	void *data;						/* data to pass, when cb is called */
	XBOOL is_monitoring_active;	/* is monitoring request active. when not active,  events are not sent to cb */
	MS_CDI_PROXY_DEVICE_TYPE device_type; /* fd device type */
	int decoder_id;					/* video_decoder_id / audio_decoder_id */
	XCONNECTION xconn;				/* xconnection */
} FD_POLL_INFO;


/* index of event queue fd, in pollFdInfo array */
#define EVENT_QUEUE_FD_IDX 0U
	
/* inavlid value for fd in pollFdInfo array */
#define INVALID_FD	-1

/* maximum concurrent fd to poll on */
#define NUM_POLL_FD						(5U)



#define INTERNAL_MSG_ID_Undef			(0U)
#define INTERNAL_MSG_ID_Terminate		(1U)
#define INTERNAL_MSG_ID_Last			(2U)


typedef struct _MS_CDI_PROXY_DEVICE_EVENT_HANLDER{

    MS_CDI_PROXY_EVENT_HANDLER     	cb;
//    int                            	fd;
	int								client_fd;					/* fd as known by client */
    int                            	registered_events;
	MS_CDI_PROXY_DEVICE_TYPE 		device_type; /* fd device type */
//	int 							decoder_id;					/* video_decoder_id / audio_decoder_id */
//	void 							*data;						/* data to pass, when cb is called */
//	XCONNECTION 					xconn;				/* xconnection */
	MhapPlayerEventListener_t 		listener_id;
}MS_CDI_PROXY_DEVICE_EVENT_HANLDER;



/******************************************************************************\
  \Functions prototypes
\******************************************************************************/


static void *MS_CDI_PROXY_Thread(void *fdRead);
static void PrepareToPoll(struct pollfd *fds,  int *p_num_fds,  int *p_minimum_timeout);
static XBOOL HandlePollResult(const struct pollfd *fds, int numFd);
static void HandleThreadEvent (XBOOL *p_keep_on);
static void HandleDeviceEvent (int pollFdIndex);

void MS_CDI_PROXY_VideoDecoderDeviceEventHandler (
									MhapPlayerDeviceType_t deviceType, 
									uint8_t deviceId,    
									MhapPlayerEvent_t events, 
									void * ctx);


void MS_CDI_PROXY_AudioDecoderDeviceEventHandler (
									MhapPlayerDeviceType_t deviceType, 
									uint8_t deviceId,    
									MhapPlayerEvent_t events, 
									void * ctx);



/******************************************************************************\
  \Variables
\******************************************************************************/

void  *MS_CDI_PROXY_SyncSemaphore = NULL ;

/* array saving extar info per fd, which we poll on */
static FD_POLL_INFO  pollFdInfo[NUM_POLL_FD];

/* fd to send messages to cdi proxy thread */
static int write_fd;


/* A global array of device handles.
   Allocate one handle per device type  */
MS_CDI_PROXY_DEVICE_EVENT_HANLDER device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_LAST];


/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/


/* TODO : L.Jusseaume : implement */
int MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(XCONNECTION connection_handle ,
						 int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer");
    return -1;
}
int MS_CDI_PROXY_SubtitlesDecoderStop(XCONNECTION connection_handle ,
				      int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStop");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetCaps(XCONNECTION connection_handle,
				  int fd,
				  uint32_t *features,
				  uint32_t *pcr_modes,
				  uint32_t *jitter_tolerance_max)
{
    *features = 0; /* no events */
    *pcr_modes = 4; /* mod prime only */
    *jitter_tolerance_max = 0;
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStart(XCONNECTION connection_handle ,
				       int         fd)
{

    return -1;
}
/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(XCONNECTION connection_handle ,
					       int         fd,
					       void        *data)
{

    return -1;
}
/*===========================================================================*/
int MS_CDI_PROXY_DecodersDiscardControl(XCONNECTION      connection_handle ,
				    int          audio_fd,
				    int          subtitles_fd,
				    void         *data)   
{
    return -1;
}
/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetPcrMode(XCONNECTION  connection_handle ,
				     int          fd,
				     void         *data)
{
    return -1;
}
/*===========================================================================*/
MS_STATUS MS_CDI_PROXY_Init(void)
{
    int status = -1; //, fd[2];
//	XULONG Thread_Id;
    int i;


	MS_PORT_CreateSemaphore(&MS_CDI_PROXY_SyncSemaphore , 1 ); /*  not locked */

    /* Init PollFdInfo array*/
    //for(i=0; i<NUM_POLL_FD; i++)
    //{
	//	pollFdInfo[i].fd = INVALID_FD;
	//	pollFdInfo[i].client_fd = INVALID_FD;
    //}


	//status = pipe(fd);
	//XERR_GO (status == 0);

    //XDEBUG_TRACE1_2("Event queue read fd: %d, write fd: %d", fd[0], fd[1]);
    
    /* init thread msg queue fd info */
    //pollFdInfo[EVENT_QUEUE_FD_IDX].fd = fd[0];
    //pollFdInfo[EVENT_QUEUE_FD_IDX].cb = (MS_CDI_PROXY_EVENT_HANDLER)NULL;
    //pollFdInfo[EVENT_QUEUE_FD_IDX].events = POLLIN | POLLPRI;
    //pollFdInfo[EVENT_QUEUE_FD_IDX].data = NULL;

	/* save write fd */
	//write_fd =fd[1];
	
	/* create cdi proxy thread */
	//Thread_Id = mhap_thread_create("MSM_CDI_PROXY", MHAP_HDVR_COMPONENT, MS_CDI_PROXY_Thread, (void *)NULL);
	//if (Thread_Id != 0) {
	//	status = 1;
	//	XERR_GO (Thread_Id != 0);
	//}

	for(i=0; i<MS_CDI_PROXY_DEVICE_TYPE_LAST; i++) {
	    device_event_handler[i].cb = NULL;
	    //device_event_handler[i].fd = INVALID_FD;  
		device_event_handler[i].client_fd = INVALID_FD;
		device_event_handler[i].registered_events = 0;
	    device_event_handler[i].device_type = MS_CDI_PROXY_DEVICE_TYPE_INVALID;
	    //device_event_handler[i].decoder_id =  0;
		//device_event_handler[i].data = NULL;
	}
	status = 0;

//XDEBUG_EXIT_POINT:

    return status;

}


/*===========================================================================*/
void MS_CDI_PROXY_Term(void)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Term");
	XULONG msg = (XULONG)INTERNAL_MSG_ID_Terminate;
    size_t amount_written;

    MS_PORT_DestroySemaphore(MS_CDI_PROXY_SyncSemaphore);


	/* send message to thread to terminate */
	amount_written = write (write_fd, (void *)&msg, sizeof(msg));

	if (amount_written < 0)
	{
		 XDEBUG_ERR1_1("failed to write to pipe: %s", MS_PORT_ErrnumToString(errno));
	}
	 
	if (amount_written != sizeof(msg))
	{
		MS_ASSERT_ZERO("failed to write all data to pipe");
	}

    return;
}


/*===========================================================================*/
void MS_CDI_PROXY_VideoDecoderDeviceEventHandler (MhapPlayerDeviceType_t deviceType, 
									uint8_t deviceId,    
									MhapPlayerEvent_t events, 
									void * ctx)
{
    
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderDeviceEventHandler");
    XDEBUG_TRACE1_1("MS_CDI_PROXY_VideoDecoderDeviceEventHandler called. events=0x%x", events);
    
    MS_XERR_AB(deviceType == MHAP_PLAYER_DEVICE_VIDEO);
    
    if (events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT) {
	XDEBUG_TRACE1_0("Event = VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT");
	
    }
    if (events & VIDEO_DECODER_EVENT_FRAME_DECODED) {
	XDEBUG_ERR1_0("Event = VIDEO_DECODER_EVENT_FRAME_DECODED");		
    }
    
    if (device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER].cb != NULL)
    {
	device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER].cb(
	    device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER].client_fd,
	    ctx,
	    events,
	    (int)device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER].listener_id);
	
    }
    else {
	XDEBUG_WARN1_0("pointer to callback function is null...");
    }	
    
XDEBUG_EXIT_POINT:
    
    MHAP_LOGS_PRINTF ("MS_CDI_PROXY_VideoDecoderDeviceEventHandler Done");
    return;
    
}




/*===========================================================================*/
void MS_CDI_PROXY_AudioDecoderDeviceEventHandler (MhapPlayerDeviceType_t 			deviceType, 
									uint8_t 		deviceId,    
									MhapPlayerEvent_t 	events, 
									void * 			ctx)
{
    
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderDeviceEventHandler");
    
    XDEBUG_TRACE1_1("MS_CDI_PROXY_AudioDecoderDeviceEventHandler called. events=0x%x", events);
    
    MS_XERR_AB(deviceType == MHAP_PLAYER_DEVICE_AUDIO);
    
    if (events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY) {
	XDEBUG_TRACE1_0("Event = AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY");
	
    }
    else {
	XDEBUG_ERR1_0("Event != AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY");		
    }
    
    if (device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER].cb != NULL)
    {
	
	device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER].cb(
	    device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER].client_fd,
	    ctx,
				events,
	    (int)device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER].listener_id);
	
    }
    else {
	XDEBUG_WARN1_0("pointer to callback function is null...");
    }
    
XDEBUG_EXIT_POINT:
    
    MHAP_LOGS_PRINTF ("MS_CDI_PROXY_AudioDecoderDeviceEventHandler Done");
    return;
		
}


/*===========================================================================*/
int MS_CDI_PROXY_Open(const char *pathname,
		      int flags)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Open");
    
    static int file_desc = DUMMY_FILE_DESCRIPTOR_START;   
    
    
    XDEBUG_TRACE1_0("not performing real open !!!");
    
    if (file_desc >= DUMMY_FILE_DESCRIPTOR_END)	 
    { file_desc = DUMMY_FILE_DESCRIPTOR_START;	}	 
    else	 {	file_desc++;	}	 
    return file_desc;
    
}

/*===========================================================================*/
int MS_CDI_PROXY_Close(int fd)
{

	return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_IoctlImmediate(int fd,
				int request,
				void *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_IoctlImmediate");
    MS_ASSERT_ZERO("Not implemented");
    return 1;
}

/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetCaps(XCONNECTION connection_handle,
				     int fd,
				     uint32_t  encoding_type,
				     uint32_t *generic_features,
				     uint32_t *format_features,
				     uint32_t *format_decodingModes,
				     uint32_t *format_reverseInjectionOverlap)
{
    
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetCaps");
    
    int 				status = 1;
    int 				video_decoder_id;
    MhapArmId_t 			arm_id = (MhapArmId_t)connection_handle;
    t_MhwVideoDecoderCapsEx 		videoCapsEx;   
    t_MhwVideoDecoderEncodedFormatCaps 	encodedFormatCaps;
    
    unsigned int version;
        
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
   
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    
    status = VIDEO_DECODER_get_caps_ex_version (video_decoder_id, &version);
    XERR_GO (status == 0);
    
    status = VIDEO_DECODER_get_caps_ex (video_decoder_id, &videoCapsEx);
    XERR_GO (status == 0);
    
    
    XDEBUG_TRACE2_3("arm_id=0x%x, video_dedecoder_id=%d. requested encoding_type=%d", arm_id, video_decoder_id, encoding_type);
        
    XDEBUG_TRACE2_3("arm_id=0x%x, video_dedecoder_id=%d. supported encoded format=0x%x", arm_id, video_decoder_id, videoCapsEx.supportedEncodedFormats);
        
    encodedFormatCaps.expectedEncodedFormat = encoding_type;
    
    status = VIDEO_DECODER_get_encoded_format_caps (video_decoder_id, &encodedFormatCaps);
    XERR_GO (status == 0);
        

    *generic_features 		    = videoCapsEx.supportedFeatures;
    *format_features                = encodedFormatCaps.supportedCodecFeatures;
    *format_decodingModes 	    = encodedFormatCaps.supportedDecodingModes;
    *format_reverseInjectionOverlap = encodedFormatCaps.supportedReverseInjectionOverlap;    
    
XDEBUG_EXIT_POINT:
    
    return status;
}
/*===========================================================================*/
int MS_CDI_PROXY_Step(XCONNECTION                connection_handle,
		      int                        fd,
		      void                       *data,
		      void                       *p_user_data,
		      uint32_t                   *step_monitor_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Step");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    int nextFrameType = (int)data;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    status = VIDEO_DECODER_step_ex (video_decoder_id, nextFrameType);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStart(XCONNECTION connection_handle ,
				   int         fd)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderStart");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    status = VIDEO_DECODER_start (video_decoder_id);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;

}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStop(XCONNECTION connection_handle ,
				  int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderStop");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE1_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    status = VIDEO_DECODER_stop (video_decoder_id);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION connection_handle ,
				      int         fd,
				      void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderSetSpeed");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    int speed = (int)data;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    status = VIDEO_DECODER_set_display_speed (video_decoder_id, speed);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetEvents");
    int status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    MS_ASSERT_ZERO("should it be implmeneted ???");
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    status = VIDEO_DECODER_get_events (video_decoder_id, data);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderGetEvents");
    int status = 1;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    MS_ASSERT_ZERO("should it be implmeneted ???");
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
    XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
    
    status = AUDIO_DECODER_get_events (audio_decoder_id, data);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
    
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(XCONNECTION connection_handle ,
						    int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity");
    
    MS_ASSERT_ZERO("Not implemented");
    
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderFlushRateBuffer");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    
    status = VIDEO_DECODER_flush_rate_buffer (video_decoder_id);
    XERR_GO (status == 0);
    
    
XDEBUG_EXIT_POINT:
    
    return status;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION connection_handle ,
				     int         fd,
				     const void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderSetDecodingMode");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    CDISERVER_DECODING_MODE mode = *(CDISERVER_DECODING_MODE *)data;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_3("arm_id=0x%x, video_dedecoder_id=%d. mode=%d", arm_id, video_decoder_id, mode.video_decoder_mode.u.skipMode);
    

    status = VIDEO_DECODER_set_decoding_mode (video_decoder_id, (int)mode.video_decoder_mode.u.skipMode);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    
    XDEBUG_TRACE1_0("dlebel exit ");		
    return status;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetRateBuffer(XCONNECTION connection_handle ,
				     int         fd,
				     void        *data)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetRateBuffer");
    int status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    t_MhwVideoDecoderRateBufferState state;
    VideoDecoderRateBufferState *returned_state = (VideoDecoderRateBufferState *)data;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    
    
    status = VIDEO_DECODER_get_rate_buffer_state (video_decoder_id, &state);
    XERR_GO (status == 0);
    
    /* the structures VideoDecoderRateBufferState and t_MhwVideoDecoderRateBufferState are identical */
    returned_state->currentLevel	= state.currentLevel;
    returned_state->size			= state.size;
    
XDEBUG_EXIT_POINT:
    
    return status;
	
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetPts(XCONNECTION connection_handle,
                                    int         fd,
                                    PTS  *p_pts)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetPts");
    int	status = 1;
    int video_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    t_MhwVideoDecoderPTS pts;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
    XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
    

    status = VIDEO_DECODER_get_pts (video_decoder_id, &pts);
    XERR_GO (status == 0);
    
    p_pts->high = pts.high;
    p_pts->low	= pts.low;
    
XDEBUG_EXIT_POINT:
    
    return status;
    
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
                                   int         fd,
                                   ClockValue  *p_pts)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncGetValue");
    int status = 1;
    int clock_sync_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    t_MhwClockValue pts;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    clock_sync_id = MHAP_ARM_GetClockSyncId(arm_id);
    XERR_GO (clock_sync_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, clock_sync_id=%d", arm_id, clock_sync_id);
    
    status = CLOCK_SYNC_get_value (clock_sync_id, &pts);	
    XERR_GO (status == 0);
    
    p_pts->high = pts.high;
    p_pts->low	= pts.low;
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderDiscardControl(XCONNECTION connection_handle,
                                            int         fd,
                                            void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderDiscardControl");
    int status = 1;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    int control = (int)data;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
    XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
		
    XDEBUG_TRACE2_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
    
    status = AUDIO_DECODER_discard_control (audio_decoder_id, control);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
    
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION connection_handle ,
				   int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderStart");
    int status = 1;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
    XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
    
    status = AUDIO_DECODER_start_ex (audio_decoder_id);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;

}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION connection_handle ,
				  int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderStart");
    int status = 1;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
    XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
    
    status = AUDIO_DECODER_stop (audio_decoder_id);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderFlushRateBuffer");
    int status = 1;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
    XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
    
    
    status = AUDIO_DECODER_flush_rate_buffer (audio_decoder_id);
    XERR_GO (status == 0);
    
    
XDEBUG_EXIT_POINT:
    
    return status;
    
}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetRateBuffer(XCONNECTION connection_handle ,
					   int         fd,
					   void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderGetRateBuffer");
    int status = 1;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    t_MhwAudioDecoderRateBufferState state;
    AudioDecoderRateBufferState *returned_state = (AudioDecoderRateBufferState *)data;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
    XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
    
    XDEBUG_TRACE2_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
    
    
    status = AUDIO_DECODER_get_rate_buffer_state (audio_decoder_id, &state);
    XERR_GO (status == 0);
    
    /* the structures AudioDecoderRateBufferState and t_MhwAudioDecoderRateBufferState are identical */
    returned_state->currentLevel 	= state.currentLevel;
    returned_state->size 			= state.size;
    
XDEBUG_EXIT_POINT:
    
    return status;
}
/*===========================================================================*/
int MS_CDI_PROXY_RemuxStart(XCONNECTION connection_handle ,
			    int         fd)
{
	return  demux_remux_start((MhapArmId_t) connection_handle);
}

/*===========================================================================*/
int MS_CDI_PROXY_RemuxStop(XCONNECTION connection_handle ,
			   int         fd)
{
	return  demux_remux_stop((MhapArmId_t) connection_handle);
    	
}

/*===========================================================================*/
int MS_CDI_PROXY_IoctlWait(XCONNECTION connection_handle,
			   int fd,
			   int request,
			   void *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_IoctlWait");
    int status = 1;
    int video_decoder_id;
    int audio_decoder_id;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    int EventMask = (int)data;
    
    MS_ASSERT_ZERO("should it be implmeneted ???");
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    /* I assume here that  (VIDEO_DECODER_SUBSCRIBE_EVENTS != AUDIO_DECODER_SUBSCRIBE_EVENTS) 
       if this assumption is broken, the call to MS_CDI_PROXY_IoctlWait should be changed in cdi_server.c with something like
       MS_CDI_PROXY_VideoDecoderSubscribeEvents ,
       MS_CDI_PROXY_AudioDecoderSubscribeEvents
    */
    
    if (request == VIDEO_DECODER_SUBSCRIBE_EVENTS)
    {
	video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
	XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
		
	XDEBUG_TRACE1_2("arm_id=0x%x, video_dedecoder_id=%d", arm_id, video_decoder_id);
	
	status = VIDEO_DECODER_subscribe_events (video_decoder_id, EventMask);
	XERR_GO (status == 0);
    }
    else if (request == AUDIO_DECODER_SUBSCRIBE_EVENTS)
    {
	audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
	XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
	
	XDEBUG_TRACE1_2("arm_id=0x%x, audio_decoder_id=%d", arm_id, audio_decoder_id);
	
	status = AUDIO_DECODER_subscribe_events (audio_decoder_id, EventMask);
	XERR_GO (status == 0);
    }
    else 
    {
	MS_ASSERT_ZERO("Not implemented");
    }
    
XDEBUG_EXIT_POINT:
    
    return status;
    
}

/*===========================================================================*/
int MS_CDI_PROXY_AbortStep(XCONNECTION connection_handle ,
			   int fd,
			   void *data)
{
	 return MS_CDI_PROXY_VideoDecoderStop (connection_handle, fd);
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
int MS_CDI_PROXY_AddDeviceMonitor( XCONNECTION connection_handle,
				  MS_CDI_PROXY_DEVICE_TYPE device_type,
				   int fd,
				   int events,
				   const uint32_t priority,
				   void *p_user_data,
				   MS_CDI_PROXY_EVENT_HANDLER handler)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AddDeviceMonitor");
    int status = 1;
    //int video_decoder_id = 0;
    //int audio_decoder_id = 0;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    //struct pollfd poll_fd;
    MhapPlayerEventListener_t listener_id;
    
    XDEBUG_TRACE2_1("start. client fd=%d", fd);
    
    XERR_GO((device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER)  || 
	    (device_type == MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER));

    XERR_GO (handler != NULL);
    
    if ((device_event_handler[device_type].cb == handler) &&
	(device_event_handler[device_type].registered_events == events))
    {
	XDEBUG_ERR1_0("Add monitor again on the same events - do nothing");
	status = 0;
	XERR_GO(0);
    }
    
    if ((device_event_handler[device_type].cb != handler) && 
	(device_event_handler[device_type].registered_events == events))
    {
	/* monitor already exist, and  handlers
	   are different. Means that we need to register for the same event
	   with different handlers, and the ms_cdi_proxy doesn't support
	   multiple monitors yet!
	   @todo support multiple monitors! */
	XDEBUG_WARN1_4("Try to add 2 different handlers on the "
		       "same device_type(%d), exist listener_id=%d, "
		       "exist_handler=0x%x, new_handler=0x%x.",
		       device_type,
		       device_event_handler[device_type].listener_id,
		       device_event_handler[device_type].cb,
		       handler);
	XERR_GO(0);
    }
    

    /* add listener if was not already added */
    if (device_event_handler[device_type].device_type == MS_CDI_PROXY_DEVICE_TYPE_INVALID)
    {
    if (device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER)
    {
	status = MHAP_PLAYER_EVENT_AddListener (MS_CDI_PROXY_VideoDecoderDeviceEventHandler, 
						p_user_data,
						&listener_id); 
    }
    else
    {
	    status = MHAP_PLAYER_EVENT_AddListener (MS_CDI_PROXY_AudioDecoderDeviceEventHandler, 
						p_user_data,
						&listener_id); 
    }
	MS_XERR_AB(status == 0);
	XDEBUG_TRACE1_1("new listener_id=%d", listener_id);
	
	device_event_handler[device_type].device_type = device_type;
	device_event_handler[device_type].listener_id = listener_id;
    }
    else {
	listener_id = device_event_handler[device_type].listener_id;
	XDEBUG_TRACE1_1("existing listener_id=%d", listener_id);			
    }
	
    status = 0;
    /* handle video events */
    if (device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER)
    {
	//video_decoder_id = MHAP_ARM_GetVideoDecoderId(arm_id);
	//XERR_GO (video_decoder_id != (int)MHAP_ARM_ERROR);
	
	XDEBUG_TRACE1_1("video_dedecoder requested events=%d", events);
	
	if ((unsigned)events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT)
	{
	    XDEBUG_TRACE1_0("video_decoder subscribe event VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT");
			
	    if ((device_event_handler[device_type].registered_events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT) == 0)
	    {
		status = MHAP_PLAYER_EVENT_SubscribeEvent(listener_id, 
							  arm_id, 
							  MHAP_PLAYER_DEVICE_VIDEO, 
							  (MhapPlayerEvent_t) VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT,
							  0 /* no timeout */);
		MS_XERR_AB(status == 0);
		
	    }
	    else {
				XDEBUG_TRACE1_0("already subscribed to VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT");				
	    }
	}
	else {
	    /* check if shoould unsubsribe this event */
	    if (device_event_handler[device_type].registered_events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT)
	    {
		XDEBUG_TRACE1_0("unsubscribe VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT");				
		status = MHAP_PLAYER_EVENT_UnsubscribeEvent ( listener_id, 
							      arm_id, 
							      MHAP_PLAYER_DEVICE_VIDEO, 
							      (MhapPlayerEvent_t) VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT);
		MS_XERR_AB(status == 0);
	    }
	}
	
	if ((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED)
	{
	    XDEBUG_TRACE1_0("video_decoder subscribe event VIDEO_DECODER_EVENT_FRAME_DECODED");
	    
	    if ((device_event_handler[device_type].registered_events & VIDEO_DECODER_EVENT_FRAME_DECODED) == 0)
	    {
		status = MHAP_PLAYER_EVENT_SubscribeEvent ( listener_id, 
							    arm_id, 
							    MHAP_PLAYER_DEVICE_VIDEO, 
							    (MhapPlayerEvent_t) VIDEO_DECODER_EVENT_FRAME_DECODED,
							    0 /* no timeout */);
		MS_XERR_AB(status == 0);
	    }
	    else {
		XDEBUG_TRACE1_0("already subscribed to VIDEO_DECODER_EVENT_FRAME_DECODED");				
	    }
	}
	else {
	    /* check if shoould unsubsribe this event */
	    if (device_event_handler[device_type].registered_events & VIDEO_DECODER_EVENT_FRAME_DECODED)
	    {
		XDEBUG_TRACE1_0("unsubscribe VIDEO_DECODER_EVENT_FRAME_DECODED"); 			
		status = MHAP_PLAYER_EVENT_UnsubscribeEvent ( listener_id, 
							      arm_id, 
							      MHAP_PLAYER_DEVICE_VIDEO, 
							      (MhapPlayerEvent_t) VIDEO_DECODER_EVENT_FRAME_DECODED);
		MS_XERR_AB(status == 0);
	    }
	}
	
	/* unhandled video events
	   MHAP_PLAYER_EVENT_VIDEO_UNRECOVERABLE_ERROR = VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR,
	   MHAP_PLAYER_EVENT_VIDEO_LOW_THRESHOLD_CROSSED = VIDEO_DECODER_EVENT_LOW_THRESHOLD_CROSSED,
	   MHAP_PLAYER_EVENT_VIDEO_FRAME_PRESENTED = VIDEO_DECODER_EVENT_FRAME_PRESENTED,
	   MHAP_PLAYER_EVENT_VIDEO_PARAMETER_CHANGE = VIDEO_DECODER_EVENT_PARAMETER_CHANGE,
	   MHAP_PLAYER_EVENT_VIDEO_MAX_SPEED_REACHED = VIDEO_DECODER_EVENT_MAX_SPEED_REACHED,
	   MHAP_PLAYER_EVENT_VIDEO_USER_DATA_AVAILABLE = VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE,
	*/

	/* get real video decoder fd */
	//status = VIDEO_DECODER_add_pollfd (video_decoder_id, &poll_fd);
	//XERR_GO (status == 0);
	
	//status = VIDEO_DECODER_subscribe_events (video_decoder_id, events);
	//XERR_GO (status == 0);
    }
    
    /* handle audio events */
    if (device_type == MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER)
    {
	//audio_decoder_id = MHAP_ARM_GetAudioDecoderId(arm_id);
	//XERR_GO (audio_decoder_id != (int)MHAP_ARM_ERROR);
	
	XDEBUG_TRACE1_1("audio_decoder requested events=%d", events);
	
	
	if ((unsigned)events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY)
	{
	    
	    XDEBUG_TRACE1_0("audio_decoder requested events AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY");
	    
	    if ((device_event_handler[device_type].registered_events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY) == 0)
	    {
		status = MHAP_PLAYER_EVENT_SubscribeEvent (listener_id, 
							   arm_id, 
							   MHAP_PLAYER_DEVICE_AUDIO, 
							   (MhapPlayerEvent_t) AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY,
							   0 /* no timeout */);
		MS_XERR_AB(status == 0);
	    }
	    else {
		XDEBUG_TRACE1_0("already subscribed to AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY");				
	    }
	}
	else {
	    /* check if shoould unsubsribe this event */
	    if (device_event_handler[device_type].registered_events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY)
	    {
		XDEBUG_TRACE1_0("unsubscribe AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY"); 			
		status = MHAP_PLAYER_EVENT_UnsubscribeEvent ( listener_id, 
							      arm_id, 
							      MHAP_PLAYER_DEVICE_AUDIO, 
							      (MhapPlayerEvent_t) AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);
				MS_XERR_AB(status == 0);
	    }
	}
	
	/* unhandled audio events
	   MHAP_PLAYER_EVENT_AUDIO_UNRECOVERABLE_ERROR = AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR,
	   MHAP_PLAYER_EVENT_AUDIO_LOW_THRESHOLD_CROSSED = AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED,
	*/
	
	/* get real audio decoder fd */		
	//status = AUDIO_DECODER_add_pollfd (audio_decoder_id, &poll_fd);
	//XERR_GO (status == 0);
	
	//status = AUDIO_DECODER_subscribe_events (audio_decoder_id, events);
	//XERR_GO (status == 0);
    }
    

    
    
    /* set the handler details */
    device_event_handler[device_type].cb = handler;
    //device_event_handler[device_type].fd = fd;  // ???
    device_event_handler[device_type].client_fd = fd;
    device_event_handler[device_type].registered_events = events;	
    //device_event_handler[device_type].decoder_id =  (device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) ? video_decoder_id : audio_decoder_id;;
    //device_event_handler[device_type].data = p_user_data;
    //device_event_handler[device_type].xconn = connection_handle;
    /*
      MS_PORT_AcquireSemaphore (MS_CDI_PROXY_SyncSemaphore);
      
      for(i=0; i<NUM_POLL_FD; i++)
      {
      if(pollFdInfo[i].fd == INVALID_FD) 
      {
      break;
      }
      }
      XERR_GO(i != NUM_POLL_FD);
      
      XDEBUG_TRACE1_5("idx=%u real fd=%d events=0x%x cb@%p data@%p", i, poll_fd.fd, events, handler, p_user_data);
      
      pollFdInfo[i].cb = handler;
      pollFdInfo[i].data = p_user_data;
      pollFdInfo[i].events = events;
      pollFdInfo[i].fd = poll_fd.fd;
      pollFdInfo[i].client_fd = fd;
      pollFdInfo[i].is_monitoring_active= XFALSE;
      pollFdInfo[i].device_type = device_type;
      pollFdInfo[i].decoder_id = (device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) ? video_decoder_id : audio_decoder_id;
      pollFdInfo[i].xconn = connection_handle;
      
      
      MS_PORT_ReleaseSemaphore (MS_CDI_PROXY_SyncSemaphore);
    */
    
    status = 0;

XDEBUG_EXIT_POINT:
    
    return status;
}


/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION connection_handle ,
				     MS_CDI_PROXY_DEVICE_TYPE device_type,
				     int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RemoveDeviceMonitor");
    int status = 1;
    
    XDEBUG_TRACE2_2("client fd=%d. device_type=%d", fd, device_type);

    XERR_GO((device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER)  || 
	    (device_type == MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER));
    
    status = 0;
    
    XDEBUG_TRACE1_1("call MHAP_PLAYER_EVENT_RemoveListener for listener_id %d",
		    device_event_handler[device_type].listener_id);
    
    status = MHAP_PLAYER_EVENT_RemoveListener(
	device_event_handler[device_type].listener_id, 
	(device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) ? 
	MS_CDI_PROXY_VideoDecoderDeviceEventHandler: MS_CDI_PROXY_AudioDecoderDeviceEventHandler);
    
    if (status != 0)
    {
	MS_ASSERT_ZERO("Failed to MHAP_PLAYER_EVENT_RemoveListener");
	/* do not jump to exit point, since we still need to  clear the device handle entry */
    }
    
    //MS_PORT_AcquireSemaphore (MS_CDI_PROXY_SyncSemaphore);
    
    
    device_event_handler[device_type].cb = NULL;
    //device_event_handler[device_type].fd = INVALID_FD;  // ???
    device_event_handler[device_type].client_fd = INVALID_FD;
    device_event_handler[device_type].registered_events = 0;
    device_event_handler[device_type].device_type = MS_CDI_PROXY_DEVICE_TYPE_INVALID;
    
    //MS_PORT_ReleaseSemaphore (MS_CDI_PROXY_SyncSemaphore);
    
    
XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_GetRealFD(int fd, int *p_read_fd)
{
    *p_read_fd = fd;
    
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_CleanEvents(int fd, int *p_events)
{
    /* This api is not impelemented since when ever the monitoring is not activated I just "throw" the events.
       There is no buffering of events when monitoring is not activated */    
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_ActivateMonitor(int fd)
{
/*	int status = 1;
	int i;
	
	XDEBUG_TRACE1_1("client fd=%d", fd);

	MS_PORT_AcquireSemaphore (MS_CDI_PROXY_SyncSemaphore);

	
	for( i = 0U ; i < NUM_POLL_FD ; i++)
	{
		if(pollFdInfo[i].client_fd != fd)
		{
			continue;
		}

		pollFdInfo[i].is_monitoring_active = XTRUE;
		XDEBUG_TRACE1_1("activated index %u", i);
		break;
	}

	MS_PORT_ReleaseSemaphore (MS_CDI_PROXY_SyncSemaphore);

	XERR_GO(i < NUM_POLL_FD);
	status = 0;
	
	
XDEBUG_EXIT_POINT:
	return status;
*/
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_DeActivateMonitor(int fd)
{
/*	int status = 1;
	int i;
	
	XDEBUG_TRACE1_1("client fd=%d", fd);

	MS_ASSERT_ZERO("shouldn't be called");
	return 1;


	MS_PORT_AcquireSemaphore (MS_CDI_PROXY_SyncSemaphore);
	
	for( i = 0U ; i < NUM_POLL_FD ; i++)
	{
		if(pollFdInfo[i].client_fd != fd)
		{
			continue;
		}

		pollFdInfo[i].is_monitoring_active = XFALSE;
		XDEBUG_TRACE1_1("deactivated index %u", i);
		break;
	}

	MS_PORT_ReleaseSemaphore (MS_CDI_PROXY_SyncSemaphore);
	
	XERR_GO(i < NUM_POLL_FD);
	status = 0;

	
XDEBUG_EXIT_POINT:
	return status;
*/
	return 0;
}


/*===========================================================================*/
static void *MS_CDI_PROXY_Thread(void *arg)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Thread");
	    
	    int pollRv;
	XBOOL keep_on = XTRUE;
	struct pollfd pollFd[NUM_POLL_FD];  /* array to give poll() function */
	int numFd; 						 /* number of fd's */
	int timeout;	
	
	while (keep_on)
	{
	    /* initialize requested fd to poll on */
	    PrepareToPoll (pollFd,  &numFd,  &timeout);
	    
	    while ((pollRv = poll(pollFd, numFd, timeout)) < 0) {
		if (errno != EINTR)
		{
		    perror("MS_CDI_PROXY_Thread(): poll error");
		    XDEBUG_TRACE1_1 ("error in pending for event: %d", errno );
		}
	    }
	    
	    if (pollRv == 0)
	    {
		/* timeout */
		XDEBUG_TRACE1_0("time out");
	    }
	    else 
	    {
		/* true event */
		keep_on = HandlePollResult(pollFd, numFd);
	    } 
	} /* while (keep_on)*/
	
	return NULL;
}

/*===========================================================================*/
static void PrepareToPoll(struct pollfd *fds,  int *p_num_fds,  int *p_minimum_timeout)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareToPoll");

    int i =0;
    
    
    
    MS_PORT_AcquireSemaphore (MS_CDI_PROXY_SyncSemaphore);
    
    *p_num_fds = 0;
    
    /* initialize requested fd to poll on */
    fds[*p_num_fds].fd		= pollFdInfo[EVENT_QUEUE_FD_IDX].fd;
    fds[*p_num_fds].events	= pollFdInfo[EVENT_QUEUE_FD_IDX].events;
    fds[*p_num_fds].revents = 0;
    *p_num_fds = 1;
    
    /* inititalizing devices requests */
    for (i = 1; i < NUM_POLL_FD ; i++)
    {
	if (pollFdInfo[i].fd == INVALID_FD)
	{
	    continue;
	}
	
	if (pollFdInfo[i].events) {
	    fds[*p_num_fds].fd 		= pollFdInfo[i].fd;
	    fds[*p_num_fds].events 	= POLLPRI;
	    fds[*p_num_fds].revents = 0;
	    XDEBUG_TRACE1_2("%d] adding fd: %d to poll input", *p_num_fds, fds[*p_num_fds].fd);
	    (*p_num_fds)++;
	}
    }
    
    MS_PORT_ReleaseSemaphore (MS_CDI_PROXY_SyncSemaphore);
    
    
    XDEBUG_TRACE1_1("numFd = %d in poll request", *p_num_fds);
    
    *p_minimum_timeout = -1;
    return;
}


/*===========================================================================*/
static XBOOL HandlePollResult(const struct pollfd *fds, int numFd)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePollResult");
    XBOOL keepOn = XTRUE; /* rv */
    int fdI /* index in polled fd list */, handlerI /* index in handler list */;
    XBOOL reventsRead;
    
    
    MS_PORT_AcquireSemaphore (MS_CDI_PROXY_SyncSemaphore);
    
    for (fdI = 0 ; fdI < numFd ; fdI++)
    {
	if(fds[fdI].revents == 0)
	{
	    continue;
	}
	
	XDEBUG_TRACE2_3("%u] fd = %d, revents=0x%x ", fdI, fds[fdI].fd, fds[fdI].revents);
	
	reventsRead = XFALSE;
	
	for (handlerI = 0U ; handlerI < NUM_POLL_FD ; handlerI++)
	{
	    if(pollFdInfo[handlerI].fd != fds[fdI].fd)
	    {
		continue;
	    }
	    
	    if((pollFdInfo[handlerI].events) & (fds[fdI].revents))
	    {
		reventsRead = XTRUE;
		
		XDEBUG_TRACE1_0("pollFdInfo[handlerI].events and fds[fdI].revents matching");
		
		if(handlerI == EVENT_QUEUE_FD_IDX)
		{
		    XDEBUG_TRACE1_0("thread event");
		    HandleThreadEvent(&keepOn);
		}
		else
		{
		    XDEBUG_TRACE1_0("device event");
		    HandleDeviceEvent(handlerI);
		}
	    }
	    else {
		XDEBUG_TRACE1_0("pollFdInfo[handlerI].events and fds[fdI].revents NOT matching");				
	    }
	}
	
	if (!reventsRead)
	{
	    XDEBUG_WARN1_2("fd = %d, revents=0x%x not handled by any handler", fds[fdI].fd, fds[fdI].revents);
	}
    }
    
    MS_PORT_ReleaseSemaphore (MS_CDI_PROXY_SyncSemaphore);
    
    
    return keepOn;
}


/*===========================================================================*/
static void HandleThreadEvent (XBOOL *p_keep_on)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleThreadEvent");
    XULONG event;
    XLONG amount_read;

    /* read event */
    amount_read = read (pollFdInfo[EVENT_QUEUE_FD_IDX].fd, (void*)&event, sizeof(event));
    
    if (amount_read < 0)
    {
	   XDEBUG_ERR1_1("failed to read from pipe: %s", MS_PORT_ErrnumToString(errno));
    }
    else if (amount_read != (XLONG) sizeof(event))
    {
	MS_ASSERT_ZERO("failed to read all data from pipe");
    }
    else
    {
	switch(event)
	{
	    case INTERNAL_MSG_ID_Terminate:
		
		XDEBUG_TRACE1_0("INTERNAL_MSG_ID_Terminate");
		
		*p_keep_on = XFALSE;
		
		/*
		  TODO: destroy pipe ?
		*/
		break;
		
	    default:
		XDEBUG_ERR1_1("unknown event=%u", event);
		break;
	} /* switch event*/
    } /* Reading event was successful */ 
}


/*===========================================================================*/
static void HandleDeviceEvent (int pollFdIndex)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleDeviceEvent");
    int events;
    int status;
    int i = pollFdIndex;
    
    
    if (pollFdInfo[i].device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) {
	
	XDEBUG_TRACE2_0("getting video decoder events");
	status = VIDEO_DECODER_get_events (pollFdInfo[i].decoder_id, &events);
    }
    else {
	XDEBUG_TRACE2_0("getting audio decoder events");		
	status = AUDIO_DECODER_get_events (pollFdInfo[i].decoder_id, &events);
    }
    
    XERR_GO(status == 0);
    
    
    XDEBUG_TRACE2_3("device events = 0x%x, requested events=0x%x, is_monitoring_active = %d.", 
		    events,  
		    pollFdInfo[i].events,
		    pollFdInfo[i].is_monitoring_active);
    
    /* Handle MSAL events */
    //if (pollFdInfo[i].device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) {
    //	
    //	(void)MSAL_HandleDeviceEvent (pollFdInfo[i].xconn, events);
    //}
    
    /* Check is there any events that has occured on the device and should be notified to client */
    if (events != 0)
    {
	
	/* monitoring is active */
	if (pollFdInfo[i].is_monitoring_active) {
		    
	    
	    /* client registered for received events */
	    if (pollFdInfo[i].events & events) {
		
		
		pollFdInfo[i].cb (	pollFdInfo[i].fd, 
					pollFdInfo[i].data,
					(pollFdInfo[i].events & events),
					0); /* TODO monitor_handle ???*/
	    }
	    else  {
		
		XDEBUG_TRACE1_2("client didn't register for received events = 0x%x, client requested events 0x%x", events, pollFdInfo[i].events);
	    }
	}
    }
    
XDEBUG_EXIT_POINT:
    return;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
	XCONNECTION connection_handle,
	int fd,
        void        *data)
{
    return 0;
}
