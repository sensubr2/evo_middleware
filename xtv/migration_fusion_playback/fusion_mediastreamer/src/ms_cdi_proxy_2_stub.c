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
 * @file   ms_cdi_proxy_2_stub.c
 * @author Ariel Zentner
 * @date   Thu Jul 27 11:46:09 2006
 * 
 * @brief Implements the calls to CDI proxy using the MediaStreamer stub
 * interface.
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_types.h"
#include "cdi_proxy_stub.h"
#include "ms_cdi_proxy.h" /* for MS_CDI_PROXY interface which this 
			     module implements */
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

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
    return ; 
}
/*===========================================================================*/

/*===========================================================================*/
int MS_CDI_PROXY_IoctlImmediate(int fd,
				int request,
				void *data)
{
    return  0 ;
}


/*===========================================================================*/
int MS_CDI_PROXY_IoctlWait(XCONNECTION connectionHndl,
			   int fd,
			   int request,
			   void *data)
{
    return  0 ;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStart(XCONNECTION connection_handle ,
				   int         fd)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderStop(XCONNECTION connection_handle ,
				   int         fd)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetEvents(XCONNECTION connection_handle ,
				       int         fd,
				       void        *data)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(XCONNECTION connection_handle ,
						    int         fd)
{
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    return  0 ;

}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *p_buf, 
				   size_t      nbyte)
{
    return nbyte;
}


/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderWrite(XCONNECTION connection_handle ,
				   int         fd,
				   const void *p_buf, 
				   size_t      nbyte)
{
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
    return  0 ;
}

/*===========================================================================*/

int MS_CDI_PROXY_AbortStep(XCONNECTION connectionHndl ,
			   int fd,
			   void *data)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderFlushIFrame(XCONNECTION connection_handle,
					 int fd)
{ 
    
    return 0;
    
}
/*===========================================================================*/
int MS_CDI_PROXY_AddDeviceMonitor(XCONNECTION 			 connection_handle,
                                  MS_CDI_PROXY_DEVICE_TYPE device_type,
				  int 				 fd,
				  int events,
				  const uint32_t priority,
				  void 				*p_user_data,
				  MS_CDI_PROXY_EVENT_HANDLER handler)
{

    return 0;

}

/*===========================================================================*/
int MS_CDI_PROXY_RemoveDeviceMonitor(XCONNECTION 	connection_handle,
                                     MS_CDI_PROXY_DEVICE_TYPE device_type,
				     int 		fd)
{
    return  0 ;
}
int MS_CDI_PROXY_ClockSyncSetAlarm(
    XCONNECTION                 connection_handle, 
    ClockValue                  clock_value, 
    MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback, 
    const void                       *p_user_data, 
    uint32_t                   *p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncSetAlarm");

    XDEBUG_ERR1_0("ClockSyncSetAlarm NOT IMPLEMENTED YET");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncCancelAlarm(uint32_t alarm_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_CDI_PROXY_ClockSyncCancelAlarm");
    
    XDEBUG_ERR1_0("ClockSyncCancelAlarm NOT IMPLEMENTED YET");
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_GetRealFD(int fd, int *p_read_fd)
{
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_CleanEvents(int fd, int *p_events)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_ActivateMonitor(int fd)
{

    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_DeActivateMonitor(int fd)
{
    return  0;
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
int MS_CDI_PROXY_VideoDecoderSetDecodingMode(XCONNECTION 	 connection_handle ,
				     int         		 fd,
				     const void        		*data)
{

    return 0;
}



/*===========================================================================*/
int MS_CDI_PROXY_RegisterCapabilities(MS_DEVICE_TYPE device_type,
        const void* capabilities)
{
    return -1;
}

/*===========================================================================*/
int MS_CDI_PROXY_RegisterGPDMAChannelCapabilities(
    int gpdma_id, int device_id,
    GPDMAChannelCapsEx *p_caps,
    char sources[][NDS_MAX_DEV_LENGTH], int sources_len,
    char sinks[][NDS_MAX_DEV_LENGTH], int sinks_len)
{
    return -1;
}

/*===========================================================================*/

int MS_CDI_PROXY_VideoDecoderGetRateBuffer(XCONNECTION connection_handle ,
					   int         fd,
					   void        *data)
{

    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderSetSpeed(XCONNECTION 	 connection_handle ,
				      int         	 fd,
				      void        	*data)
{
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderGetPts(XCONNECTION connection_handle,
                                    int         fd,
                                    PTS        *p_pts)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_ClockSyncGetValue(XCONNECTION connection_handle,
                                   int         fd,
                                   ClockValue  *p_pts)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStart(XCONNECTION 	connection_handle ,
				   int         	fd)
{
    return  0 ;
}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderStop(XCONNECTION 	connection_handle ,
				  int         	fd)
{
    return  0 ;
}
/*===========================================================================*/

int MS_CDI_PROXY_AudioDecoderDiscardControl(XCONNECTION  connection_handle ,
					    int         	 fd,
					    void        	*data)
{
    return 0;
}
/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderFlushRateBuffer(XCONNECTION connection_handle ,
					     int         fd)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_AudioDecoderGetRateBuffer(XCONNECTION connection_handle ,
					   int         fd,
					   void        *data)
{
    return 0;
}
/*===========================================================================*/

int MS_CDI_PROXY_RemuxStart(XCONNECTION connection_handle ,
			    int         fd)
{
    return  0 ;
}
/*===========================================================================*/
int MS_CDI_PROXY_RemuxStop(XCONNECTION connection_handle ,
			   int         fd)
{
    return  0 ;
}

/*===========================================================================*/
int MS_CDI_PROXY_Open(const char *pathname,
                              int flags)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_Close(int fd)
{
    return 0;
}

/*===========================================================================*/
int MS_CDI_PROXY_VideoDecoderConfigureCodec(
	XCONNECTION connection_handle,
	int fd,
        void        *data)
{
    return 0;
}
