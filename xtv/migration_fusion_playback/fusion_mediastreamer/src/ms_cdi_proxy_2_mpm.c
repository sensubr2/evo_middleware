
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
 * @file   ms_cdi_proxy_2_mpm.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 *
 * @brief Implements the calls to CDI proxy using the Fusion 2 MDMDEVICE
 *        interface.
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/


#include "mpm_device.h"
#include "mpm_stc.h"

#include "demuxcommon.h"

#include "ms_xdebug.h"    /* for XDEBUG      */
#include "ms_types.h"     /* for XCONNECTION */
#include "ms_port.h"
#include "cdi_server.h"  /* for CDISERVER_DECODING_MODE WP1874 */
#include "ms_cdi_proxy.h"

#include "mdm_device.h"

#include "system_stream_types.h"
#include "muxer.h" /* for MUXER_EVENT_DATA_PROCESSING_COMPLETED as no oneabove seems to bring it   */
#include <string.h> /* for memset() */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/

/*===========================================================================*/

#define DUMMY_FILE_DESCRIPTOR_START 2
#define DUMMY_FILE_DESCRIPTOR_END   65535
#define MS_CDI_PROXY_MAX_DEVICE_INSTANCE 2 /*these many instance of device can be register for event notification*/

#define CDI_WIDTH_UNKNOWN           (0U)
#define CDI_HEIGHT_UNKNOWN          (0U)
#define CDI_NO_FLAGS_SET            (0U)

typedef struct _MS_CDI_PROXY_DEVICE_EVENT_HANLDER{

    MS_CDI_PROXY_EVENT_HANDLER     p_handler      ;
    int                            fd;
    MPM_DEVICE_MONITOR_MPM_HANDLE  monitor_handle ;
    MPM_DEVICE_MONITOR_MPM_HANDLE  step_monitor_handle;
    int                            registered_events;
    MPM_DEVICE_TYPE                device_type;
}MS_CDI_PROXY_DEVICE_EVENT_HANLDER;


void  *MS_CDI_PROXY_SyncSemaphore = NULL ;

/* A global array of device handles.
   Allocate one handle per device type.
   @todo allocate MS_CDI_PROXY_MAX_CONNECTIONS handles per device type */
MS_CDI_PROXY_DEVICE_EVENT_HANLDER device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_LAST][MS_CDI_PROXY_MAX_DEVICE_INSTANCE];


PRVFUNC void MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper_2(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper_2(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper_2(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_VideoDecoderDeviceEventHandler(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_AudioDecoderDeviceEventHandler(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);

PRVFUNC void MS_CDI_PROXY_MuxerDeviceEventHandler(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events);


PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type);


PRVFUNC MPM_DEVICE_TYPE ConvertMsProxyDeviceTypeToMpmType(
    MS_CDI_PROXY_DEVICE_TYPE ms_device_type);

PRVFUNC int GetDeviceInstanceByFd(MS_CDI_PROXY_DEVICE_TYPE ms_device_type,int fd);

PRVFUNC int GetDeviceInstanceByMonitorHandle(MS_CDI_PROXY_DEVICE_TYPE ms_device_type,MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor);

PRVFUNC int GetFreeEventHandlerSlotForDeviceRegistration(MS_CDI_PROXY_DEVICE_TYPE ms_device_type);

/*===========================================================================*/
MS_STATUS MS_CDI_PROXY_Init(void)
{
    int i = 0;
    MS_PORT_CreateSemaphore(&MS_CDI_PROXY_SyncSemaphore , 0 ); /* locked */
	MPM_STC_Init();
	
	for ( i = 0; i<MS_CDI_PROXY_MAX_DEVICE_INSTANCE; i++)
	{
		device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][i].monitor_handle = MPM_DEVICE_MONITOR_HANDLE_INVALID;
		device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER][i].monitor_handle = MPM_DEVICE_MONITOR_HANDLE_INVALID;
		device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_SUBTITLES_DECODER][i].monitor_handle = MPM_DEVICE_MONITOR_HANDLE_INVALID;
		device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_MUXER][i].monitor_handle = MPM_DEVICE_MONITOR_HANDLE_INVALID;
	}
    return MS_STATUS_OK ;
}


/*===========================================================================*/
void MS_CDI_PROXY_Term(void)
{
	MPM_STC_Term();
    MS_PORT_DestroySemaphore(MS_CDI_PROXY_SyncSemaphore);
    return;
}


/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper is wrapper function
 *         of MS_CDI_PROXY_VideoDecoderDeviceEventHandler.
 *         The function sole purpose is to wrap a handler function given to MPM due
 *         to an issue within MPM. Please refer to CQ 1280002 for more details.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper");
    XDEBUG_TRACE1_0("in. this workaround for MPM. Please refer to CQ 1280002 for more details.");
    MS_CDI_PROXY_VideoDecoderDeviceEventHandler(h_monitor, h_user, events);
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper_2 is wrapper function
 *         of MS_CDI_PROXY_VideoDecoderDeviceEventHandler.
 *         The function sole purpose is to wrap a handler function given to MPM due
 *         to an issue within MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper_2(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper_2");
    XDEBUG_TRACE1_0("in. this workaround for MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.");
    MS_CDI_PROXY_VideoDecoderDeviceEventHandler(h_monitor, h_user, events);
}



/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper is wrapper function
 *         of MS_CDI_PROXY_AudioDecoderDeviceEventHandler.
 *         The function sole purpose is to wrap a handler function given to MPM due
 *         to an issue within MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper");
    XDEBUG_TRACE1_0("in. this workaround for MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.");
    MS_CDI_PROXY_AudioDecoderDeviceEventHandler(h_monitor, h_user, events);
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper_2 is wrapper function
 *         of MS_CDI_PROXY_AudioDecoderDeviceEventHandler.
 *         The function sole purpose is to wrap a handler function given to MPM due
 *         to an issue within MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper_2(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper_2");
    XDEBUG_TRACE1_0("in. this workaround for MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.");
    MS_CDI_PROXY_AudioDecoderDeviceEventHandler(h_monitor, h_user, events);
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper is wrapper function
 *         of MS_CDI_PROXY_MuxerDeviceEventHandler.
 *         The function sole purpose is to wrap a handler function given to MPM due
 *         to an issue within MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper");
    XDEBUG_TRACE1_0("in. this workaround for MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.");
    MS_CDI_PROXY_MuxerDeviceEventHandler(h_monitor, h_user, events);
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper_2 is wrapper function
 *         of MS_CDI_PROXY_MuxerDeviceEventHandler.
 *         The function sole purpose is to wrap a handler function given to MPM due
 *         to an issue within MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper_2(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper_2");
    XDEBUG_TRACE1_0("in. this workaround for MPM. Please refer to CQ 1280002 or CQ 1096286 for more details.");
    MS_CDI_PROXY_MuxerDeviceEventHandler(h_monitor, h_user, events);
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_VideoDecoderDeviceEventHandler is function
 *         prototype for a device monitor callback.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_VideoDecoderDeviceEventHandler(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
				     MPM_DEVICE_MONITOR_USER_HANDLE h_user,
				     int events)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderDeviceEventHandler");

    MS_STATUS ms_status = MS_STATUS_OK ;
    int dev_instance    = -1;

    XDEBUG_TRACE1_2("MS_CDI_PROXY_VideoDecoderDeviceEventHandler callback, "
		    "monitor hadle is %d, events=0x%x",
		    (int)h_monitor,
		    events);

	 dev_instance = GetDeviceInstanceByMonitorHandle(MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER , h_monitor);	 
	 XDEBUG_TRACE2_1("dev_instance=%d",dev_instance);
	 XERR_GO((0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));	
	 
    if(((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED) ||
       ((unsigned)events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT) ||
       ((unsigned)events & VIDEO_DECODER_EVENT_FRAME_PRESENTED))
    {
	if(NULL !=
	   device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].p_handler)
	{

	    XDEBUG_TRACE1_2("MPM_DEVICE DECODER_EVENT callback called on monitor=%d, events=%u",
			    (int)h_monitor,
			    (unsigned)events);
	    (device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].p_handler)(
		device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].fd,
					    h_user.p_user_data,
					    events,
					    (int)h_monitor);
	}
	else /*we don't have handle ??? */
	{
	    XDEBUG_TRACE1_0("pointer to callback function is null...");
	    XERR_RAISE(ms_status , MS_STATUS_ERROR) ;
	}
    }

    /* handle abort step event */
    if((unsigned)events & MPM_DEVICE_EVENT_VIDEO_STEP_ABORT)
    {
	XDEBUG_TRACE1_1("MPM_DEVICE_EVENT_VIDEO_STEP_ABORT callback called on monitor- %d " ,
			(int)h_monitor);

	/* release the semaphore .....	 */
	MS_PORT_ReleaseSemaphore(MS_CDI_PROXY_SyncSemaphore);

        MS_ASSERT(((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED) == 0);
    }
XDEBUG_EXIT_POINT:

    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_TRACE1_0("function callback failed.");
    }
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_AudioDecoderDeviceEventHandler is function
 *         prototype for a device monitor callback.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_AudioDecoderDeviceEventHandler(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderDeviceEventHandler");

    MS_STATUS ms_status = MS_STATUS_OK ;
    int dev_instance 	= -1;
    XDEBUG_TRACE1_2("MPM_DEVICE_AudioDecoderDeviceEventHandler callback, "
		    "monitor hadle is %d, events=0x%x",
		    (int)h_monitor,
		    events);

	dev_instance = GetDeviceInstanceByMonitorHandle(MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER , h_monitor);
	XDEBUG_TRACE2_1("dev_instance=%d",dev_instance);
	XERR_GO((0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));
	
    if (((unsigned)events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY))
    {
	if(NULL !=
	   device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER][dev_instance].p_handler)
	{

	    XDEBUG_TRACE1_2("MPM_DEVICE DECODER_EVENT callback called on monitor=%d, events=%u",
			    (int)h_monitor,
			    (unsigned)events);
	    (device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER][dev_instance].p_handler)(
		device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER][dev_instance].fd,
		h_user.p_user_data,
		events,
		(int)h_monitor);
	}
	else /*we don't have handle ??? */
	{
	    XDEBUG_TRACE1_0("pointer to audio_decoder callback function is null...");
	    XERR_RAISE(ms_status , MS_STATUS_ERROR) ;
	}
    }

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_TRACE1_0("function callback failed.");
    }

    return;
}

/*===========================================================================*/
/**
 *  @brief MS_CDI_PROXY_MuxerDeviceEventHandler is function
 *         prototype for a device monitor callback.
 *
 *  @param  h_monitor The device's file handle.
 *  @param  h_user User-supplied handle to tag events with
 *  @param  events The event that has triggered the callback.
 *
 */
/*===========================================================================*/
PRVFUNC void MS_CDI_PROXY_MuxerDeviceEventHandler(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor,
    MPM_DEVICE_MONITOR_USER_HANDLE h_user,
    int events)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_MuxerDeviceEventHandler");

    MS_STATUS ms_status = MS_STATUS_OK ;
    int dev_instance 	= -1;
    XDEBUG_TRACE1_2("MPM_DEVICE_MuxerDeviceEventHandler callback, "
					"monitor hadle is %d, events=0x%x",
					(int)h_monitor,
					events);

	dev_instance = GetDeviceInstanceByMonitorHandle(MS_CDI_PROXY_DEVICE_TYPE_MUXER , h_monitor);
	XDEBUG_TRACE2_1("dev_instance=%d",dev_instance);
	XERR_GO((0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));
	
    if (((unsigned)events & MUXER_EVENT_DATA_PROCESSING_COMPLETED))
    {
		if(NULL !=
		   device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_MUXER][dev_instance].p_handler)
		{

			XDEBUG_TRACE1_2("MPM_DEVICE DECODER_EVENT callback called on monitor=%d, events=%u",
							(int)h_monitor,
							(unsigned)events);
			(device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_MUXER][dev_instance].p_handler)(
				device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_MUXER][dev_instance].fd,
				h_user.p_user_data,
				events,
				(int)h_monitor);
		}
		else /*we don't have handle ??? */
		{
			XDEBUG_TRACE1_0("pointer to muxer callback function is null...");
			XERR_RAISE(ms_status , MS_STATUS_ERROR) ;
		}
    }

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
		XDEBUG_TRACE1_0("function callback failed.");
    }

    return;
}

/*===========================================================================*/
int MS_CDI_PROXY_Open(const char *pathname,
		      int flags)
{
/* must be run from the CDI server context, otherwise -
   sync semaphore will be needed! */
    static int file_desc = DUMMY_FILE_DESCRIPTOR_START;

    if (file_desc >= DUMMY_FILE_DESCRIPTOR_END)
    {
	file_desc = DUMMY_FILE_DESCRIPTOR_START;
    }
    else
    {
	file_desc++;
    }

    return file_desc;
}

/*===========================================================================*/
int MS_CDI_PROXY_Close(int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Close");
    XDEBUG_TRACE1_1("call to MS_CDI_PROXY_Close fd=%d, not implemented..", fd);
    return 0 ;
}


/*===========================================================================*/
int MS_CDI_PROXY_IoctlImmediate(int fd,
				int request,
				void *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_IoctlImmediate");
    XDEBUG_TRACE1_0("call to MPM_DEVICE_IoctlImmediate, shouldn't be here..");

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

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetCaps");
    
    MPM_VIDEO_DECODER_CAPS caps; 
    SYSTEM_STATUS sys_status;
    
    memset(&caps, 0, sizeof(caps));
    
    sys_status = MPM_DEVICE_GetVideoDecoderFormatFeatures(
            connection_handle,
            &caps);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        XDEBUG_WARN1_0("MPM_DEVICE_GetVideoDecoderFormatFeatures");
        return -1;
    }
    
    *generic_features = caps.features;
    *format_features = caps.format_caps.features;
    *format_decodingModes = caps.format_caps.decodingModes;
    *format_reverseInjectionOverlap = caps.format_caps.reverseInjectionOverlap;

    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_Step(XCONNECTION                connection_handle,
		      int                        fd,
		      void                 *data,
		      void                       *p_user_data,
		      uint32_t                   *step_monitor_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_Step");
    SYSTEM_STATUS sys_status  ;
    MPM_DEVICE_MONITOR_INFO monitor_info ;
	int dev_instance = -1;
    XDEBUG_TRACE1_0("MPM_DEVICE_VideoDecoderStep called");

	dev_instance = GetDeviceInstanceByFd(MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER , fd);
	XDEBUG_TRACE2_1("dev_instance=%d",dev_instance);
	XERR_GO((0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));

    /* initiate the step monitor handle */
    device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].step_monitor_handle =
	MPM_DEVICE_MONITOR_HANDLE_INVALID;

    monitor_info.events = (int)data;
    monitor_info.handler = MS_CDI_PROXY_VideoDecoderDeviceEventHandler;
    monitor_info.h_user.p_user_data = p_user_data;

    /* updating the step_monitor_id in display_chunk should be made
       in Step request as we might have races) ; */

    sys_status = MPM_DEVICE_VideoDecoderStep(
	connection_handle,
	monitor_info,
	step_monitor_handle );


    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_VideoDecoderStep failed");
	return -1;
    }

    /* Step API is only for video decoder device tyep */
    device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].step_monitor_handle
	= *step_monitor_handle;

    XDEBUG_TRACE1_1(
	"Called MPM_DEVICE_VideoDecoderStep , returned monitor %d" ,
	device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].step_monitor_handle);

	XDEBUG_EXIT_POINT:
    return 0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStart(XCONNECTION connection_handle ,
				   int         fd)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderStart");
    SYSTEM_STATUS sys_status ;
    sys_status = MPM_DEVICE_StartDevice(connection_handle ,
				       MPM_DEVICE_DECODE_VIDEO_DECODER);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_StartDevice failed");
	return -1;
    }
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStop(XCONNECTION connection_handle ,
				  int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderStop");
    SYSTEM_STATUS sys_status;
    sys_status = MPM_DEVICE_StopDevice(connection_handle ,
				      MPM_DEVICE_DECODE_VIDEO_DECODER);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_StopDevice decoder  failed");
	return -1;
    }
    return 0;

}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION connection_handle ,
				      int         fd,
				      void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderSetSpeed");
    SYSTEM_STATUS sys_status;
    sys_status = MPM_DEVICE_SetVideoDecoderDisplaySpeed(
                                      connection_handle,
				      (int32_t)data);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_SetVideoDecoderDisplaySpeed failed");
	return -1;
    }
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderSetSpeed");
    XDEBUG_TRACE1_0("not implmeneted in fusion :? ");
    return 0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderSetSpeed");
    XDEBUG_TRACE1_0("MPM_DEVICE_AudioDecoderSetSpeed not implmeneted in fusion :? ");
    return 0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(XCONNECTION connection_handle ,
						    int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity");
    SYSTEM_STATUS sys_status;

    sys_status = MPM_DEVICE_VideoDecoderInjectionDiscontinuity(connection_handle);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_VideoDecoderInjectionDiscontinuity failed");
	return -1;
    }
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderFlushRateBuffer");
    SYSTEM_STATUS sys_status;
    int           ret = -1;

    MPM_DEVICE_TYPE device_type = MPM_DEVICE_DECODE_VIDEO_DECODER;

    sys_status =  MPM_DEVICE_FlushDevice(connection_handle, device_type);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_status));

    ret = 0;
XDEBUG_EXIT_POINT:
    return ret;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION connection_handle ,
				     int         fd,
				     const void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderSetDecodingMode");
    SYSTEM_STATUS sys_status;
    CDISERVER_DECODING_MODE mode = *(CDISERVER_DECODING_MODE *)data;
    if (mode.is_video_decoder_support_enhanced_modes)
    {
	sys_status = MPM_DEVICE_SetVideoDecoderStreamMode(
	    connection_handle, 
	    mode.video_decoder_mode);
	   
    }
    else
    {
	sys_status = MPM_DEVICE_SetVideoDecoderMode(
	    connection_handle,
	    mode.video_decoder_mode.u.skipMode);
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_SetVideoDecoderMode failed");
	return -1;
    }
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetRateBuffer(XCONNECTION connection_handle ,
				     int         fd,
				     void        *data)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetRateBuffer");
    SYSTEM_STATUS sys_status;

    sys_status = MPM_DEVICE_GetDeviceRateBuffer(connection_handle,
						MPM_DEVICE_DECODE_VIDEO_DECODER,
						(MPM_DEVICE_RATE_BUFFER*)data);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_GetDeviceRateBuffer failed");
	return -1;
    }
    return 0;
}

/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetPts(XCONNECTION connection_handle,
                                    int   fd,
                                    PTS  *p_pts)
{
    
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderGetPts");
    SYSTEM_STATUS sys_status;
    
    sys_status = MPM_DEVICE_GetVideoDecoderPTS(connection_handle, p_pts);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_GetVideoDecoderPTS failed");
	return -1;
    }
    return 0;    
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
                                   int         fd,
                                   ClockValue  *p_pts)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncGetValue");
    XDEBUG_TRACE1_1("fn from %s",__FILE__);

    SYSTEM_STATUS sys_status;

    sys_status = MPM_STC_GetCurrentStreamTime(
        connection_handle,
        p_pts);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        XDEBUG_TRACE1_0("MS_CDI_PROXY_ClockSyncGetValue failed");
        return -1;
    }
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetCaps(XCONNECTION connection_handle,
				  int fd,
				  uint32_t *features,
				  uint32_t *pcr_modes,
				  uint32_t *jitter_tolerance_max)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncGetCaps");
    SYSTEM_STATUS sys_status = 0;
    sys_status = MPM_DEVICE_GetClockSyncCaps(connection_handle, 
					     pcr_modes,
					     jitter_tolerance_max);    
    XDEBUG_TRACE1_1("GetClockCaps finished with res = %d",sys_status);
    
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_GetClockSyncCaps  failed");
	return -1;
    }
    
    return 0;
    
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncSetPcrMode(XCONNECTION 	 connection_handle ,
				     int         	 fd,
				     void        	 *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncSetPcrMode");
    XDEBUG_TRACE1_0("IN");
    SYSTEM_STATUS 				sys_status = 0;
    MPM_DEVICE_STREAM_TYPE 			mpm_stream_type;
    MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO 	*p_info = (MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO*)data;
    
    if(p_info->streaming_mode == E_STREAMING_MODE_LIVE)
    {
	mpm_stream_type = MPM_DEVICE_STREAM_LIVE;
    }
    else if(p_info->streaming_mode == E_STREAMING_MODE_PLAYBACK)
    {
	mpm_stream_type = MPM_DEVICE_STREAM_PLAY;
    }
    else
    {
	MS_ASSERT_ZERO("invalid streaming type");
	return -1;
    }

    sys_status = MPM_DEVICE_SetClockSyncMode(connection_handle, 
					     mpm_stream_type,
					     p_info->jitter_tolerance);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_SetClockSyncMode  failed");
	return -1;
    }
    
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_DecodersDiscardControl(XCONNECTION connection_handle,
					int         audio_fd,
					int         subtitles_fd,
                                        void  *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderDiscardControl");

    SYSTEM_STATUS sys_status;
    bool          discard_control;

	MS_ASSERT((audio_fd != -1) || (subtitles_fd != -1));

    if (data == 0)
    {
	discard_control = false;
    }
    else
    {
	discard_control = true;
    }

	if(audio_fd != -1)
	{

	    sys_status = MPM_DEVICE_SetDiscardControl(connection_handle ,
						      MPM_DEVICE_DECODE_AUDIO_DECODER,
						      discard_control);
	    if (!SYSTEM_STATUS_IS_OK(sys_status))
	    {
	        XDEBUG_TRACE1_0("MPM_DEVICE_SetDiscardControl for audio failed");
	        return -1;
	    }
	}

	if(subtitles_fd != -1)
	{
	    sys_status = MPM_DEVICE_SetDiscardControl(connection_handle ,
						      MPM_DEVICE_DECODE_CAPTION_DECODER,
						      discard_control);
	    if (!SYSTEM_STATUS_IS_OK(sys_status))
	    {
	        XDEBUG_TRACE1_0("MPM_DEVICE_SetDiscardControl for subtitles failed");
        	return -1;
	    }
	}
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION connection_handle ,
				   int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderStart");
    SYSTEM_STATUS sys_status;
    int           ret = -1;

    MPM_DEVICE_TYPE device_type = MPM_DEVICE_DECODE_AUDIO_DECODER;

    sys_status = MPM_DEVICE_StartDevice(connection_handle, device_type);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_status));

    ret = 0;    
XDEBUG_EXIT_POINT:
    return ret;

}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION connection_handle ,
				  int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderStop");
    SYSTEM_STATUS sys_status;
    int           ret = -1;

    MPM_DEVICE_TYPE device_type = MPM_DEVICE_DECODE_AUDIO_DECODER;

    sys_status = MPM_DEVICE_StopDevice(connection_handle, device_type);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_status));

    ret = 0;    
XDEBUG_EXIT_POINT:
    return ret;
}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderFlushRateBuffer");
    SYSTEM_STATUS sys_status;
    int           ret = -1;
    
    MPM_DEVICE_TYPE device_type = MPM_DEVICE_DECODE_AUDIO_DECODER;

    sys_status =  MPM_DEVICE_FlushDevice(connection_handle, device_type);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_status));

    ret = 0;
XDEBUG_EXIT_POINT:
    return ret;
}
/*===========================================================================*/

int MS_CDI_PROXY_AudioDecoderGetRateBuffer(XCONNECTION connection_handle ,
					   int         fd,
					   void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AudioDecoderGetRateBuffer");
    SYSTEM_STATUS sys_status;
    int           ret = -1;

    MPM_DEVICE_TYPE device_type = MPM_DEVICE_DECODE_AUDIO_DECODER;

    sys_status =  MPM_DEVICE_GetDeviceRateBuffer(connection_handle, device_type, (MPM_DEVICE_RATE_BUFFER *)data);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_status));

    ret = 0;
XDEBUG_EXIT_POINT:
    return ret;
}

int MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(XCONNECTION connection_handle ,
					       int         fd,
					       void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer");
    SYSTEM_STATUS sys_status;


    sys_status =  MPM_DEVICE_GetDeviceRateBuffer(
                                connection_handle,
				MPM_DEVICE_DECODE_CAPTION_DECODER,
				(MPM_DEVICE_RATE_BUFFER *)data);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_GetDeviceRateBuffer for subtitles failed");
	return -1;
    }
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
	XCONNECTION connection_handle,
	int fd,
	void        *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_VideoDecoderConfigureCodec");

    MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE video_decoder_config = *(MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE *)data;
    MPM_DEVICE_CODEC_CONFIG config; 
    uint32_t system_encoded_format = SYSTEM_STREAM_TYPE_ENC_UNDEF;     

    switch(video_decoder_config.encoding_type)
    {
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
            system_encoded_format = SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG1;
            break;
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
            system_encoded_format = SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG2;
            break;
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
            system_encoded_format = SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC;
            break;
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
            system_encoded_format = SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_P2;
            break;
        case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
            system_encoded_format = SYSTEM_STREAM_TYPE_VIDEO_ENC_VC1;
            break;
        default:
            XDEBUG_ERR1_1("Unsupported encoding type %lu", 
                                video_decoder_config.encoding_type);        
            break;
    }

    memset(&config, 0, sizeof(config));

    config.encodedFormat = system_encoded_format;
    config.u.videoDecoderConfig.flags = CDI_NO_FLAGS_SET;
    config.u.videoDecoderConfig.videoInfo.frameRate = video_decoder_config.frame_rate;
    config.u.videoDecoderConfig.videoInfo.resolution.width = CDI_WIDTH_UNKNOWN;
    config.u.videoDecoderConfig.videoInfo.resolution.height = CDI_HEIGHT_UNKNOWN;

    XDEBUG_TRACE1_2("Setting encoding=%lu, frame rate=%lu in the decoders", 
                        config.encodedFormat,
                        config.u.videoDecoderConfig.videoInfo.frameRate);
    
    SYSTEM_STATUS status = MPM_DEVICE_DecoderConfigureCodec(connection_handle,
							    MPM_DEVICE_DECODE_VIDEO_DECODER,
							    &config);
    return (SYSTEM_STATUS_IS_OK(status))? 0 : 1;
}

#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_ABR)

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *p_buf, 
				   size_t      num_bytes)
{
    SYSTEM_STATUS sys_status;
    
    sys_status = MPM_DEVICE_WriteDevice(connection_handle,
					MPM_DEVICE_DECODE_VIDEO_DECODER,
					(uint8_t *)p_buf,
					&num_bytes);
    
    return (SYSTEM_STATUS_IS_OK(sys_status) ? num_bytes : -1);
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *p_buf, 
				   size_t      num_bytes)
{
    SYSTEM_STATUS sys_status;

    MPM_DEVICE_TYPE device_type = MPM_DEVICE_DECODE_AUDIO_DECODER;

    sys_status = MPM_DEVICE_WriteDevice(connection_handle,
					device_type,
					(uint8_t *)p_buf,
					&num_bytes);
    
    return (SYSTEM_STATUS_IS_OK(sys_status) ? num_bytes : -1);

}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderWrite(XCONNECTION connection_handle ,
                                       int         fd,
                                       const void *p_buf,
                                       size_t      num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderWrite");
    SYSTEM_STATUS sys_status;

    XDEBUG_TRACE1_1("writing %d bytes to subtitles decoder", num_bytes);

    sys_status = MPM_DEVICE_WriteDevice(connection_handle,
                                        MPM_DEVICE_DECODE_CAPTION_DECODER,
                                        (uint8_t *)p_buf,
                                        &num_bytes);

    return (SYSTEM_STATUS_IS_OK(sys_status) ? num_bytes : -1);

}

#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderStart(XCONNECTION connection_handle ,
				       int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStart");
    SYSTEM_STATUS sys_status;

    sys_status = MPM_DEVICE_StartDevice(connection_handle ,
					MPM_DEVICE_DECODE_CAPTION_DECODER);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        XDEBUG_TRACE1_0("MPM_DEVICE_StartDevice subtitles decoder failed");
        return -1;
    }
    return 0;

}
/*===========================================================================*/

int MS_CDI_PROXY_SubtitlesDecoderStop(XCONNECTION connection_handle ,
                                  int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderStop");
    SYSTEM_STATUS sys_status;

    sys_status = MPM_DEVICE_StopDevice(connection_handle,
				       MPM_DEVICE_DECODE_CAPTION_DECODER);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        XDEBUG_TRACE1_0("MPM_DEVICE_StopDevice subtitles decoder failed");
        return -1;
    }
    return 0;

}

/*===========================================================================*/
int MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer");
    SYSTEM_STATUS sys_status;

    sys_status = MPM_DEVICE_FlushDevice(connection_handle,MPM_DEVICE_DECODE_CAPTION_DECODER);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_FlushSubtitlesDecoderRateBuffer failed");
	return -1;
    }
    return 0;
}
/*===========================================================================*/





/*===========================================================================*/
int MS_CDI_PROXY_RemuxStart(XCONNECTION connection_handle ,
			    int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RemuxStart");
    SYSTEM_STATUS sys_status;
    sys_status = MPM_DEVICE_StartDevice(connection_handle ,
				       MPM_DEVICE_DECODE_REMUX);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_StartDevice remux failed");
	return -1;
    }
    return 0;

}

/*===========================================================================*/
int MS_CDI_PROXY_RemuxStop(XCONNECTION connection_handle ,
			   int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RemuxStop");
    SYSTEM_STATUS sys_status;
    sys_status = MPM_DEVICE_StopDevice(connection_handle ,
				      MPM_DEVICE_DECODE_REMUX);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_TRACE1_0("MPM_DEVICE_StopDevice remux  failed");
	return -1;
    }
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStart(XCONNECTION connection_handle,
								  int         audio_encoder_fd,
								  int         video_encoder_fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_TranscodingStart");
    SYSTEM_STATUS sys_status;

	sys_status = MPM_DEVICE_StartDevice(connection_handle , 
										MPM_DEVICE_ENCODE_AUDIO_ENCODER); 
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
		XDEBUG_TRACE1_0("MPM_DEVICE_StartDevice audio encoder failed");
		return -1;
    }
	sys_status = MPM_DEVICE_StartDevice(connection_handle , 
										MPM_DEVICE_ENCODE_VIDEO_ENCODER); 
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
		XDEBUG_TRACE1_0("MPM_DEVICE_StartDevice audio encoder failed");
		return -1;
    }
    return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_TranscodingStop(XCONNECTION connection_handle ,
								 int         audio_encoder_fd,
								 int         video_encoder_fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_TranscodingStop");
    SYSTEM_STATUS sys_status = 0;

	sys_status = MPM_DEVICE_StopDevice(connection_handle , 
									   MPM_DEVICE_ENCODE_AUDIO_ENCODER); 
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
		XDEBUG_TRACE1_0("MPM_DEVICE_StopDevice audio encoder failed");
		return -1;
    }
	sys_status = MPM_DEVICE_StopDevice(connection_handle , 
									   MPM_DEVICE_ENCODE_VIDEO_ENCODER); 
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
		XDEBUG_TRACE1_0("MPM_DEVICE_StopDevice video encoder failed");
		return -1;
    }

    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_MuxerStart(XCONNECTION connection_handle,
							int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_MuxerStart");
    SYSTEM_STATUS sys_status;
/*    do we have to call mpm to start the pre-TOB chain @todo ilya */
	sys_status = MPM_DEVICE_StartDevice(connection_handle , 
										MPM_DEVICE_ENCODE_MUXER); 
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
		XDEBUG_TRACE1_0("MPM_DEVICE_StartDevice muxer failed");
		return -1;
    }
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_MuxerStop(XCONNECTION connection_handle ,
						   int         fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_MuxerStop");
    SYSTEM_STATUS sys_status = 0;
/*    do we have to call mpm to stop the pre-TOB chain @todo ilya */
    sys_status = MPM_DEVICE_StopDevice(connection_handle ,
									   MPM_DEVICE_ENCODE_MUXER);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
		XDEBUG_TRACE1_0("MPM_DEVICE_StopDevice muxer  failed");
		return -1;
    }
	/*flush done in cdi server upon this call*/
	
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_IoctlWait(XCONNECTION connectionHndl,
			   int fd,
			   int request,
			   void *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_IoctlWait");

    MS_ASSERT_ZERO("This API should never be called if working with "
		       "MS_CDI_PROXY - MPM - on Fusion!!!");
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_AbortStep(XCONNECTION connection_handle ,
			   int fd,
			   void *data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AbortStep");

    SYSTEM_STATUS sys_status;
	int dev_instance =-1;

    XDEBUG_TRACE1_0("MPM_DEVICE_AbortStep called");

	dev_instance = GetDeviceInstanceByFd(MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER , fd);	
	XERR_GO( (0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));

    if (device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].step_monitor_handle ==
	MPM_DEVICE_MONITOR_HANDLE_INVALID)
    {
	MS_ASSERT_ZERO("Invalid monitor_handle");
	return 1;
    }

    sys_status = MPM_DEVICE_VideoDecoderAbortStep(
	connection_handle,
	device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].step_monitor_handle);

    XDEBUG_TRACE1_1("MPM_DEVICE_AbortStep called with monitor %d",
		    device_event_handler[MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER][dev_instance].step_monitor_handle);

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
	/* acquire semaphore, release it on the callback... */
	MS_PORT_AcquireSemaphore(MS_CDI_PROXY_SyncSemaphore);
    }
    else
    {
	XDEBUG_WARN1_0("MPM_DEVICE_VideoDecoderAbortStep return error");
    }
	XDEBUG_EXIT_POINT:

    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushIFrame(XCONNECTION connection_handle,
					 int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_AddDeviceMonitor");
    
    int res = -1;


    XDEBUG_ASSERT_ZERO("currently not implemented");
    
/*     SYSTEM_STATUS sys_status; */
    
/*     sys_status = MPM_DEVICE_VideoDecoderFlushIFrame(connection_handle); */
    
/*     if(SYSTEM_STATUS_IS_OK(sys_status)) */
/*     { */
/* 	res = 0; */
/*     } */
/*     else */
/*     { */
/* 	res = 1; */
/* 	MS_ASSERT_ZERO("MS_CDI_PROXY_VideoDecoderFlushIFrame return error"); */
/*     } */

    return res;
    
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

    int                     ret_value = -1; /* error. Will be set to 0 if all went well. */
    SYSTEM_STATUS           mpm_status = MPM_STATUS_OK;
    MPM_DEVICE_MONITOR_INFO monitor_info;
    int dev_instance = -1;

    XDEBUG_TRACE1_1("MPM_DEVICE_AddDeviceMonitor_type=%d", device_type);


    /* Currently we only support video and audio events */
    MS_XERR_AB((device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) || 
			   (device_type ==MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER) ||
			   (device_type ==MS_CDI_PROXY_DEVICE_TYPE_MUXER) );

    /* Shouldn't register if already register */
    dev_instance = GetFreeEventHandlerSlotForDeviceRegistration(device_type);
	XDEBUG_TRACE2_1("dev_instance=%d",dev_instance);
   	XERR_GO((0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));

    /* Remove not supported in this function. Call RemoveDeviceMonitor directly. */
    MS_XERR_AB(events != 0);

    /* Updates not supported !!! Should be handled in the filter. */
    XERR_GO(device_event_handler[device_type][dev_instance].p_handler == NULL);


 /*    MPM has a bug when there are two device monitors active for different instances of the same device type.  */
/*     The fix in MPM is not simple and won`t be available for a while.  */
/*     MediaStreamer will workaround this bug. (CQ 1096286)  */
    if (device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER)
    {
	monitor_info.handler = (dev_instance == 0 ? MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper : MS_CDI_PROXY_VideoDecoderDeviceEventHandler_wrapper_2);
    }
    else if (device_type == MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER)
    { 
	monitor_info.handler = (dev_instance == 0 ? MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper : MS_CDI_PROXY_AudioDecoderDeviceEventHandler_wrapper_2);
    }
    else
    {
        monitor_info.handler = (dev_instance == 0 ? MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper : MS_CDI_PROXY_MuxerDeviceEventHandler_wrapper_2);
    }


    /* set the handler details */
    device_event_handler[device_type][dev_instance].p_handler = handler;
    device_event_handler[device_type][dev_instance].fd = fd;
    device_event_handler[device_type][dev_instance].registered_events = events;
    device_event_handler[device_type][dev_instance].device_type =
	ConvertMsProxyDeviceTypeToMpmType(device_type);


    monitor_info.events = events;
    monitor_info.h_user.p_user_data = p_user_data;
    
    mpm_status = MPM_DEVICE_AddDeviceMonitor(
	    connection_handle,
	ConvertMsProxyDeviceTypeToMpmType(device_type),
	monitor_info,
	&(device_event_handler[device_type][dev_instance].monitor_handle));
    
    XDEBUG_TRACE1_3("MPM_DEVICE_AddDeviceMonitor for event 0x%x, handle=0x%x with status 0x%x",
		    monitor_info.events,
		    device_event_handler[device_type][dev_instance].monitor_handle,
		    mpm_status);
    
    if(mpm_status != MPM_STATUS_OK)
    {
	XDEBUG_ERR1_0("MPM_DEVICE_AddDeviceMonitor failed ");	
	/* set the handler details */
	device_event_handler[device_type][dev_instance].p_handler = NULL;
	device_event_handler[device_type][dev_instance].fd = 0;
	device_event_handler[device_type][dev_instance].registered_events = 0;
    }

    ret_value = 0;
    
XDEBUG_EXIT_POINT:
    return ret_value;
}


/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION connection_handle ,
				     MS_CDI_PROXY_DEVICE_TYPE device_type,
				     int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RemoveDeviceMonitor");

    int           status     = 0;
    SYSTEM_STATUS mpm_status = MPM_STATUS_OK;
    int dev_instance         = -1;

    if ((device_type <= MS_CDI_PROXY_DEVICE_TYPE_INVALID) ||
	(device_type >= MS_CDI_PROXY_DEVICE_TYPE_LAST))
    {
	MS_ASSERT_ZERO("invalid device type");
	XERR_RAISE(status, -1);
    }
    
    XDEBUG_TRACE1_1("MPM_DEVICE_RemoveDeciveMonitor device_type=%d",
		    device_type);
    
    dev_instance = GetDeviceInstanceByFd(device_type , fd);
    XDEBUG_TRACE2_1("dev_instance=%d",dev_instance);
    XERR_GO((0 <= dev_instance ) && (MS_CDI_PROXY_MAX_DEVICE_INSTANCE > dev_instance ));
    
    /* remove handles */
    /* @todo currently only one handle is allowed per device type.
       doesn't support multiple playbacks */
    if (device_event_handler[device_type][dev_instance].p_handler == NULL)
    {
	MS_ASSERT_ZERO("remove non existing device monitor");
	XERR_RAISE(status, -1);
    }

    MS_ASSERT(device_event_handler[device_type][dev_instance].registered_events != 0);
    XDEBUG_TRACE2_1("MPM_DEVICE_RemoveDeciveMonitor registered_events=%d",
		    device_event_handler[device_type][dev_instance].registered_events);

    /* Currently MS registers only for VIDEO and AUDIO DECODERS or MUXER*/
    MS_ASSERT((device_type == MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER) 
			  || (device_type == MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER)
			  || (device_type == MS_CDI_PROXY_DEVICE_TYPE_MUXER));

	if (device_event_handler[device_type][dev_instance].monitor_handle !=
		MPM_DEVICE_MONITOR_HANDLE_INVALID)
	{
		XDEBUG_TRACE1_1("call MPM_DEVICE_RemoveDeviceMonitor for handle 0x%x",
			device_event_handler[device_type][dev_instance].monitor_handle);
	
		mpm_status = MPM_DEVICE_RemoveDeviceMonitor(
			device_event_handler[device_type][dev_instance].monitor_handle);
		
		if (mpm_status != MPM_STATUS_OK)
		{
			MS_ASSERT_ZERO("Failed to remove MPM monitor");
			/* do not jump to exit point, since we still need to
	       clear the device handle entry */
			status = -1;
		}
    }
    else
    {
		MS_ASSERT_ZERO("Invalid MPM monitor handle");
	/* do not jump to exit point, since we still need to
	   clear the device handle entry */
		status = -1;
	}




	/* clear the device handle entry */
	device_event_handler[device_type][dev_instance].p_handler = NULL;
	device_event_handler[device_type][dev_instance].monitor_handle =
		MPM_DEVICE_MONITOR_HANDLE_INVALID;
	device_event_handler[device_type][dev_instance].registered_events =
		0;
	device_event_handler[device_type][dev_instance].device_type =
		ConvertMsProxyDeviceTypeToMpmType(device_type);
	device_event_handler[device_type][dev_instance].fd = 0;
	
XDEBUG_EXIT_POINT:
	return status;
}

/*===========================================================================*/
int MS_CDI_PROXY_GetRealFD(int fd, int *p_read_fd)
{
	*p_read_fd = fd;
	return fd;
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
int MS_CDI_PROXY_ClockSyncSetAlarm(
	XCONNECTION                 connection_handle, 
	ClockValue                  clock_value, 
	MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback, 
	const void                       *p_user_data, 
	uint32_t                   *p_handle)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncSetAlarm");

	SYSTEM_STATUS sysStatus = MPM_STC_SetPtsAlarm(
	connection_handle,
	clock_value, 
	p_alarm_callback,
	(uint32_t)p_user_data,
	p_handle);
   
        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            if (MPM_STATUS_NOT_READY == sysStatus)
            {
                XDEBUG_WARN1_0("MS_CDI_PROXY_ClockSyncSetAlarm failed with NOT_READY"
                               "clock not primed in this case we won't get callback from MPM");
                p_alarm_callback(MPM_STC_TAG_INVALID, clock_value, (uint32_t)p_user_data);
                /*
                    Workaround: the clocksync is not primed and the alarm willnot get called, so call
                    the CB immediately and don't pass the error to upper layers.
                return -1;
                */
            }
            else    
            {
                XDEBUG_WARN1_0("MS_CDI_PROXY_ClockSyncSetAlarm failed - but maybe"
                               " it is because the value is in the past, return OK");
                /*
                    NL: workaround, in case the value is in the past MPM will call the CB immediately 
                    and return an error. so don't pass the error to upper layres
                return -1;
                */
            }
        }  
        return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncCancelAlarm(uint32_t alarm_handle)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncCancelAlarm");
    
	XDEBUG_ERR1_0("ClockSyncCancelAlarm NOT IMPLEMENTED YET");

	SYSTEM_STATUS sysStatus = MPM_STC_AbortPtsAlarm(alarm_handle);
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		XDEBUG_TRACE1_0("MS_CDI_PROXY_ClockSyncCancelAlarm failed");
		return -1;
	}
    
	return 0;
}

int MS_CDI_PROXY_RegisterTranscodeCapabilities(const void* capabilities, 
											   int device_id,
											   const char **source_names)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RegisterTranscodeCapabilities");
	SYSTEM_STATUS sysStatus;
	MPM_DEVICE_CAPABILITIES mpm_caps;
	mpm_caps.device_type=MPM_DEVICE_OUTPUT_TRANSCODE_OUTPUT;
	mpm_caps.u.transcode_output.device_id = device_id;
	mpm_caps.u.transcode_output.caps = *(TranscodeOutputCapsEx*)capabilities;
	mpm_caps.u.transcode_output.source = source_names;
	sysStatus = MPM_DEVICE_RegisterCapabilities(&mpm_caps);
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		XDEBUG_TRACE1_0("MPM_DEVICE_RegisterCapabilities failed!");
		return -1;
	}
    
	return 0;
}


/*===========================================================================*/
int MS_CDI_PROXY_RegisterCapabilities(MS_DEVICE_TYPE device_type,
				     const void* capabilities)
{
	MDM_DEVICE_TYPE dev_type = ConvertToMDMDevType(device_type);
	if (MDM_DEVICE_ID_INVALID == dev_type)
	{
		return -1;
	}
#ifdef ENABLE_IPTV_LIVE_HIJACKS
	if(device_type == E_MS_DEV_TYPE_IPTV_INPUT)
	{
	
	return 0;
	}
	else
	{
#endif
#ifdef ENABLE_TRANSCODING
		
#endif
	if (MDM_DEVICE_RegisterCapabilities(dev_type, capabilities) != MDM_STATUS_OK)
	{
	    return -1;
	}
	else
	{
	    return 0;
	}
#ifdef ENABLE_IPTV_LIVE_HIJACKS
	}
#endif

}

#ifdef MS_ENABLE_DRM_WITH_GPDMA
/*===========================================================================*/
int MS_CDI_PROXY_RegisterGPDMAChannelCapabilities(
    int  gpdma_id, int device_id,
    GPDMAChannelCapsEx *p_caps,
    char sources[][NDS_MAX_DEV_LENGTH], int sources_len,
    char sinks[][NDS_MAX_DEV_LENGTH], int sinks_len)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_RegisterGPDMAChannelCapabilities");
	MDM_DEVICE_GPDMA_CHANNEL        gpdma_details;

	int i, j;
	MS_ASSERT(sources_len <= MDM_DEVICE_MAX_GPDMA_CHANNEL_SOURCES &&
	      sources_len >= 0);
	MS_ASSERT(sinks_len <= MDM_DEVICE_MAX_GPDMA_CHANNEL_SINKS &&
	      sinks_len >= 0);

	gpdma_details.gpdma_id = gpdma_id;
	gpdma_details.device_id = device_id;
	gpdma_details.caps.capabilitySize = p_caps->capabilitySize;
	gpdma_details.caps.version = p_caps->version;
	gpdma_details.caps.capability = p_caps->capability;

	for(i=0; i<sources_len; i++){
		j = strlen(sources[i]);
		if (j >= MDM_MAX_DEV_LENGTH) /*strlen counts the str length without(!) the null terminate char */
		{
			MS_ASSERT_ZERO("source name is greater than MDM_MAX_DEV_LENGTH");
			return -1;
		}
		strncpy(gpdma_details.source[i], sources[i], j);
	        gpdma_details.source[i][j] = 0x0;
	        XDEBUG_TRACE1_2("sources #%d name: %s", i, gpdma_details.source[i]);
	}

	for(i=0; i<sinks_len; i++){
		j = strlen(sinks[i]);
		if (j >= MDM_MAX_DEV_LENGTH) /*strlen counts the string length without(!) the null terminate char */
		{
			MS_ASSERT_ZERO("sink name is greater than MDM_MAX_DEV_LENGTH");
			return -1;
		}
		strncpy(gpdma_details.sink[i], sinks[i], j);
                gpdma_details.sink[i][j] = 0x0;
	        XDEBUG_TRACE1_2("sink #%d name: %s", i, gpdma_details.sink[i]);
	}

	XDEBUG_TRACE1_2("Registering GPDMA channel within the MDM, gpdma %d, channel %d", gpdma_id, device_id);
	if (MDM_DEVICE_RegisterCapabilities(MDM_DEVICE_MEMORY_GPDMA_CHANNEL, &gpdma_details) != MDM_STATUS_OK)
	{
	XDEBUG_TRACE1_2("Can't register GPDMA %d, channel %d\n", gpdma_id, device_id);
	return -1;
	}
	XDEBUG_TRACE1_0("Registeration succeeded");

	return 0;
}
#endif/*  MS_ENABLE_DRM_WITH_GPDMA */

/*--------------------------------------------------------------------*/
int MS_CDI_PROXY_SetWmaExtraData(
	XCONNECTION    connection_handle,
	void           *p_wma_extra_data,
	uint32_t       p_wma_extra_data_size)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_SetWmaExtraData");

	MPM_DEVICE_CODEC_CONFIG config_data;
	uint32_t features;
	SYSTEM_STATUS sysStatus;
	XDEBUG_TRACE1_2("setting wma extra data - p_data = %x , size = %d",p_wma_extra_data,p_wma_extra_data_size);

	config_data.encodedFormat = SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA9; 
	config_data.u.audioDecoderConfig.u.waveFormatEx.data = p_wma_extra_data; 
	config_data.u.audioDecoderConfig.u.waveFormatEx.length = p_wma_extra_data_size; 

	sysStatus = MPM_DEVICE_GetDecoderSupportedCodecFeatures(connection_handle,
							    MPM_DEVICE_DECODE_AUDIO_DECODER,
							    SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA9,
							    &features);
    
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	XDEBUG_ERR1_0("MPM_DEVICE_GetDecoderSupportedCodecFeatures failed");
	return -1;
	}
    
	if(features & MPM_DEVICE_AUDIO_DECODER_CODEC_FEATURE_CONFIGURE)
	{
	sysStatus = MPM_DEVICE_DecoderConfigureCodec(connection_handle,MPM_DEVICE_DECODE_AUDIO_DECODER,&config_data);

	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("MPM_DEVICE_DecoderConfigureCodec failed");
	    return -1;
	}
    }

    else
    {
	MS_ASSERT_ZERO("setting wma extra data is not supported");

	}
	return 0;

}
/*--------------------------------------------------------------------*/

/*--------------------------------------------------------------------*/
PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type)
{
	XDEBUG_DEFINE_FUNC_INFO("ConvertToMDMDevType");

	MS_ASSERT((dev_type >= E_MS_DEV_TYPE_INVALID) &&
          (dev_type <= E_MS_DEV_TYPE_LAST));

	switch (dev_type)
	{
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    return MDM_DEVICE_DECODE_VIDEO_DECODER;
	    
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    return MDM_DEVICE_DECODE_AUDIO_DECODER;
	    
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	    return MDM_DEVICE_DECODE_CLOCK_SYNC;
	    
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	    return MDM_DEVICE_DEMUX_CHUNK_INPUT;
	    
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    return MDM_DEVICE_DEMUX_OUTPUT;
	    
	case E_MS_DEV_TYPE_REMUX:
	    return MDM_DEVICE_DEMUX_REMUX;
	case E_MS_DEV_TYPE_IPTV_INPUT:
	    return MDM_DEVICE_MISC_IPTV;
	case E_MS_DEV_TYPE_VIDEO_ENCODER: 
		return    MPM_DEVICE_ENCODE_VIDEO_ENCODER;
	case E_MS_DEV_TYPE_AUDIO_ENCODER: 
		return    MPM_DEVICE_ENCODE_AUDIO_ENCODER;
	case E_MS_DEV_TYPE_MUXER: 
		return    MPM_DEVICE_ENCODE_MUXER;
	case E_MS_DEV_TYPE_TRANSCODER: 
		return    MPM_DEVICE_OUTPUT_TRANSCODE_OUTPUT;
		 
#ifdef MS_ENABLE_DRM_WITH_GPDMA
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    return MDM_DEVICE_MEMORY_GPDMA_CHANNEL;
	case E_MS_DEV_TYPE_GPDMA:
	    return MDM_DEVICE_MEMORY_GPDMA;
	case E_MS_DEV_TYPE_CMD:
	    return MDM_DEVICE_MEMORY_CMD;
#else /* MS_ENABLE_DRM_WITH_GPDMA */
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_CMD:
#endif /* MS_ENABLE_DRM_WITH_GPDMA */ 
		 
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid device type");
	    break;
	}
    
	return MDM_DEVICE_ID_INVALID;
}

/*--------------------------------------------------------------------*/
PRVFUNC MPM_DEVICE_TYPE ConvertMsProxyDeviceTypeToMpmType(
	MS_CDI_PROXY_DEVICE_TYPE ms_device_type)
{
	XDEBUG_DEFINE_FUNC_INFO("ConvertMsProxyDeviceTypeToMpmType");

	switch(ms_device_type)
	{
	case MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER:
		return MPM_DEVICE_DECODE_VIDEO_DECODER;

	case MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER:
		return MPM_DEVICE_DECODE_AUDIO_DECODER;

	case MS_CDI_PROXY_DEVICE_TYPE_SUBTITLES_DECODER:
        return MPM_DEVICE_DECODE_CAPTION_DECODER;
	case MS_CDI_PROXY_DEVICE_TYPE_MUXER:
		return MPM_DEVICE_ENCODE_MUXER;

	case MS_CDI_PROXY_DEVICE_TYPE_INVALID:
	case MS_CDI_PROXY_DEVICE_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid device type");
		return MPM_DEVICE_TYPE_BASE;
	}

	MS_ASSERT_ZERO("Invalid device type");
	return MPM_DEVICE_TYPE_BASE;
}

PRVFUNC int GetDeviceInstanceByFd(MS_CDI_PROXY_DEVICE_TYPE ms_device_type,int fd)
{
	XDEBUG_DEFINE_FUNC_INFO("GetDeviceInstanceByFd"); 	
	int i 			= 0;
	int dev_instance 	=-1; 	
	
	for (i = 0; i<MS_CDI_PROXY_MAX_DEVICE_INSTANCE; i++)
	{
	  XDEBUG_TRACE1_2("device_event_handler fd=%d & instance=%d",device_event_handler[ms_device_type][i].fd,i);
		  if (device_event_handler[ms_device_type][i].fd == fd)
		  {
			  dev_instance = i;			 
			  break;
		  }
	}
	return dev_instance;
}
PRVFUNC int GetDeviceInstanceByMonitorHandle(MS_CDI_PROXY_DEVICE_TYPE ms_device_type,MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor)
{
	XDEBUG_DEFINE_FUNC_INFO("GetDeviceInstanceByMonitorHandle");
	int i 			= 0;
	int dev_instance 	=-1;
	
	for (i = 0; i<MS_CDI_PROXY_MAX_DEVICE_INSTANCE; i++)
	{
	  XDEBUG_TRACE1_3("device_event_handler monitor_handle = %d  : step_monitor_handle =%d : instance = %d",
	  	device_event_handler[ms_device_type][i].monitor_handle,device_event_handler[ms_device_type][i].step_monitor_handle,i);
	  
		/*Need to check "monitor_handle" or "step_monitor_handle" to find the relevant instance of the device as only one index is used per FD */
		/* MPM assings unique value to these handles*/
		if ((h_monitor == device_event_handler[ms_device_type][i].monitor_handle )||(h_monitor == device_event_handler[ms_device_type][i].step_monitor_handle))
		  {
			  dev_instance = i;			 
			  break;
		  }
	}
	return dev_instance;
}

PRVFUNC int GetFreeEventHandlerSlotForDeviceRegistration(MS_CDI_PROXY_DEVICE_TYPE ms_device_type)
{
	XDEBUG_DEFINE_FUNC_INFO("GetFreeEventHandlerSlotForDeviceRegistration");		
	int i			= 0;
	int dev_instance	=-1;		
		
	for (i = 0; i<MS_CDI_PROXY_MAX_DEVICE_INSTANCE; i++)
	{
		if (device_event_handler[ms_device_type][i].monitor_handle == MPM_DEVICE_MONITOR_HANDLE_INVALID)
		{
			XDEBUG_TRACE1_2("find free slot for registration - device_event_handler monitor_handle=%d & instance=%d",device_event_handler[ms_device_type][i].monitor_handle,i);
			dev_instance = i;
			break;
		}
		else
		{
			/* raise debug print, to notify slot in use */
			XDEBUG_TRACE1_2("non free slot, device_event_handler monitor_handle=%d & instance=%d",device_event_handler[ms_device_type][i].monitor_handle,i);
		}
	}
	return dev_instance;
}


int MS_CDI_PROXY_QueryPcmCodecEndianess(XCONNECTION connection_handle, uint32_t *endianes_supported)
{
    SYSTEM_STATUS system_status;
    MPM_DEVICE_CODEC_CAPS codec_configuraion;
    
    *endianes_supported = MS_PCM_FLAGS_NONE;

    codec_configuraion.encodedFormats = SYSTEM_STREAM_TYPE_AUDIO_ENC_PCM;
    
    system_status = MPM_DEVICE_GetCodecCapabilities(connection_handle, MPM_DEVICE_DECODE_AUDIO_DECODER, &codec_configuraion);

    if (SYSTEM_STATUS_IS_OK(system_status))
    {
	if(codec_configuraion.u.audioDecoderConfig.u.pcm.pcmFlags & SYSTEM_STREAM_TYPE_PCM_FORMAT_BE)
	{
	    *endianes_supported |= MS_PCM_FLAGS_BE;
	}
	if(codec_configuraion.u.audioDecoderConfig.u.pcm.pcmFlags & SYSTEM_STREAM_TYPE_PCM_FORMAT_LE)
	{
	    *endianes_supported |= MS_PCM_FLAGS_LE;
	}
    }

    return 0;
}

