/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/

/* Standard */
#include <stdio.h>
#include <string.h>

/* CDL */
#include "CDL_Debug.h"
#include "CDL_DeviceManager.h"
#include "CDL_ParameterBag.h"
#include "CDL_BasicServices.h"
//#include "CDL_stubs.h"

/* CDI */
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <poll.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/select.h>
#include <poll.h>
#include <errno.h>
#include <common.h>
#include <lnb.h>
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	#include <dsstuner.h>
	#include <dssdemuxcommon.h>
	#include <dssdemuxcontrol.h>
	#include <dssdemuxtschannel.h>
	#include <dssdemuxelementaryfilter.h>
	#include <dssdecoderstreamformat.h>
#else
	#include <tuner.h>
	#include <demuxcommon.h>
	#include <demuxcontrol.h>
	#include <demuxtschannel.h>
	#include <demuxelementaryfilter.h>
#endif
#include <demuxtpidfilter.h>
#include <demuxclockfilter.h>
#include <demuxremux.h>
#include <clocksync.h>
#include <decoderstreamformat.h>
#include <videodecoder.h>
#include <audiodecoder.h>
#include <surface.h>
#include <blender.h>
#include <denc.h>
#include <audiooutput.h>
#include <scart.h>
#include <spdifformatter.h>
#include <digitaloutput.h>
#include <audiomixer.h>
#include <dvihdmi.h>
#include <hddac.h>
#include <viewport.h>


#ifdef _COMP_ST5100
#include <stropts.h>
//	extern int ioctl( int file, int command, ...  );
#endif
#ifdef _COMP_STBS
#include <stropts.h>
//	extern int ioctl( int file, int command, ...  );
#endif



/*===========================================================================*/



/* Attach TS channel to Input buffer (chunk input) */
int CDL_Attach_TSChannel_InputBuffer(int mediaConnection)
{
	int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];	
	DeviceName deviceName;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,0,&cdiDeviceHandle);

	/* get Tuner entry */
	CDL_GetDevice_string(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT,cdiDeviceEntry);


	deviceName.name = cdiDeviceEntry;
	deviceName.length = strlen(deviceName.name)+1;

	/* connect TS channel to source device */
	if (ioctl (cdiDeviceHandle, DEMUX_ATTACH_SOURCE, &deviceName))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_TS_CHANNEL,DEMUX_ATTACH_SOURCE,%s)",cdiDeviceEntry);
	return 0;
}


/* Configure TS Channel *
int CDL_ Set_TSChannel_TSMode(int mediaConnection)
{
	int cdiDeviceHandle;
	int tsMode;
	int Transport;

	* Get device handle *
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceHandle);

	* Get operation parameters *
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

    * set TS mode. remove this (done in configuredemux) in v5*
    switch (Transport)
    {
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case XL_TRANSPORT_SAT_DSS:
            tsMode = DEMUX_TS_MODE_DSS;
            break;
#endif
        case XL_TRANSPORT_TER_ATSC:
            tsMode = DEMUX_TS_MODE_MPEG;
            break;
        case XL_TRANSPORT_SAT_DVB_S:
            tsMode = DEMUX_TS_MODE_MPEG;
            break;
        default :
            return 1;
            break;
    } * switch *

    if (ioctl (cdiDeviceHandle, DEMUX_TSCHANNEL_SET_TS_MODE, tsMode))
    {
        return 1;
    }

	return 0;
}
*/


int CDL_Attach_Remux_OutputBuffer(int mediaConnection)
{

	int          cdiDeviceHandle;
	char         cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];
	DeviceName   deviceName;	

    /* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,0,&cdiDeviceHandle);
	
	/* get Output entry */
	CDL_GetDevice_string(mediaConnection,CDL_DEVICE_TYPE_DEMUX_OUTPUT,cdiDeviceEntry);

	deviceName.name   = cdiDeviceEntry;
	deviceName.length = strlen(deviceName.name)+1;

	/* connect remux to output device */
	if (ioctl (cdiDeviceHandle, DEMUX_ATTACH_SINK, &deviceName))
	{
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_REMUX, DEMUX_ATTACH_SINK, %s)",cdiDeviceEntry);
	return 0;
}



/* Configure the remux */
int CDL_Set_Remux_normal(int mediaConnection)
{
	int cdiDeviceHandle;
	
    /* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,0,&cdiDeviceHandle);

	/* set remux mode to normal */
	if (ioctl (cdiDeviceHandle, DEMUX_REMUX_CONFIGURE, DEMUX_REMUX_MODE_NORMAL))
    {
  		return 1;
	}
    CDL_TRACE(CDL_NORM, "ioctl(DEMUX_REMUX, DEMUX_REMUX_CONFIGURE, DEMUX_REMUX_MODE_NORMAL)");
	return 0;
}


int CDL_Set_Demux_Remux_addAllPids(int mediaConnection)
{
	int      cdiDeviceHandle;
	uint32_t pid;
	PidList  pid_list;
	int i =0;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,0,&cdiDeviceHandle);


	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);
	
	for (i=0;i<pid_list.Count;i++)
	{
        pid = pid_list.Pids[i].Value;
		if (ioctl (cdiDeviceHandle, DEMUX_REMUX_ADD_TPID,&pid))
    	{
        	return 1;
    	}
		CDL_TRACE(CDL_NORM, "ioctl(DEMUX_REMUX, DEMUX_REMUX_ADD_TPID, %d)",pid_list.Pids[i].Value);
	}

	
	return 0;
}


int CDL_Stop_Demux_ElementryFilter(int mediaConnection)
{
	int      cdiDeviceHandle;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,0,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, DEMUX_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_ELEMENTRY_FILTER, DEMUX_STOP)");

	return 0;
}


int CDL_Start_Demux_ClockFilter(int mediaConnection)
{
	int      cdiDeviceHandle;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,0,&cdiDeviceHandle);

	if (ioctl (cdiDeviceHandle, DEMUX_START))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_CLOCK_FILTER, DEMUX_START)");

	return 0;
}

int CDL_Stop_Demux_ClockFilter(int mediaConnection)
{
	int      cdiDeviceHandle;

	/* Get device handle */
	 CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,0,&cdiDeviceHandle);

	if (ioctl (cdiDeviceHandle, DEMUX_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_CLOCK_FILTER, DEMUX_STOP)");

	return 0;
}


/* connect clock filter to clock sync device */
int CDL_Attach_ClockFilter_SyncDevice(int mediaConnection)
{   	
    int  cdiDeviceHandle;
    int  cdiDeviceID;
  
    /* get Clock Filter Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,0,&cdiDeviceHandle);

     /* get Clock Filter Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);
   
	if ((ioctl (cdiDeviceHandle, DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, &cdiDeviceID)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, %d) failed !!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, %d)", cdiDeviceHandle, cdiDeviceID);
	return 0;
}


/* Attach ClockFilter (PCR Pid) to TPID filter*/
int CDL_Attach_ClockFilter_TPIDfilter(int mediaConnection)
{	
    int  cdiDeviceHandle;
    int i=0;  
//	int efIndex =0;
//    int numOfPids = 0;
	PidList pid_list;
    int TPIDFilterID;
   
    /* get Clock Filter Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,0,&cdiDeviceHandle);
     
    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);


	for (i=0;i<pid_list.Count;i++)
	{
        if (pid_list.Pids[i].Type != CDL_PID_TYPE_PCR)
            continue;

        /* we found PCR Pid !! */ 
		
		/* get the equivalent TPID filter*/
        //CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,(i+1),&TPIDFilterID);
		/*PATCH*/
        TPIDFilterID = i;
		CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,&TPIDFilterID);
        if (ioctl (cdiDeviceHandle, DEMUX_ATTACH_TPIDFILTER, &TPIDFilterID))
		{
			CDL_TRACE(CDL_ERR,"ioctl(0x%x, DEMUX_ATTACH_TPIDFILTER, %d) failed!", cdiDeviceHandle, TPIDFilterID);
			return 1;
		}
		CDL_TRACE(CDL_NORM,"ioctl(0x%x, DEMUX_ATTACH_TPIDFILTER, %d) ", cdiDeviceHandle, TPIDFilterID);
    }

	return 0;
}


/* connect clock filter to clock sync device */
int CDL_Attach_Demux_Remux_TSChannel(int mediaConnection)
{   	
    int  cdiDeviceHandle;
    int  cdiDeviceID;
   
    /* get Clock Filter Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,0,&cdiDeviceHandle);

     /* get Clock Filter Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceID);
   
	if ((ioctl (cdiDeviceHandle, DEMUX_ATTACH_TSCHANNEL, &cdiDeviceID)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DEMUX_ATTACH_TSCHANNEL, %d) failed !!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DEMUX_ATTACH_TSCHANNEL, %d)", cdiDeviceHandle, cdiDeviceID);
	return 0;
}






/*****************************************************************************************************************/

 /* set Demux TS mode */
int CDL_Set_Demux_TSMode(int mediaConnection,int cdiDeviceHandle)
{
	int tsMode;
	int Transport;	



	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

    /* set TS mode. remove this (done in configuredemux) in v5*/
    switch (Transport)
    {
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case XL_TRANSPORT_SAT_DSS:
            tsMode = DEMUX_TS_MODE_DSS;
            break;
#endif
       
        case XL_TRANSPORT_SAT_DVB_S:
		case XL_TRANSPORT_SAT_DVB_S2:
		case XL_TRANSPORT_SAT_AMC:
		case XL_TRANSPORT_TER_ATSC:
            tsMode = DEMUX_TS_MODE_MPEG;
            break;
        default :
            return 1;
            break;
    } /* switch */


    if (ioctl (cdiDeviceHandle, DEMUX_SET_TS_MODE, &tsMode))
	{
        CDL_TRACE(CDL_ERR,"ioctl(0x%x, DEMUX_SET_TS_MODE, %d) failed!!!", cdiDeviceHandle, tsMode);
        return 1;
    }
	CDL_TRACE(CDL_NORM,"ioctl(0x%x, DEMUX_SET_TS_MODE, %d) ", cdiDeviceHandle, tsMode);

	return 0;
}

/* Attach TS Chanel to TUNER */
int CDL_Attach_TSChanel_Tuner(int mediaConnection, int  cdiDeviceHandle,char* cdiDeviceEntry)
{
	DeviceName deviceName;	

	deviceName.name   = cdiDeviceEntry;
	deviceName.length = strlen(deviceName.name)+1;



	/* connect TS channel to source device */
	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_TS_CHANNEL,DEMUX_ATTACH_SOURCE,%s)",cdiDeviceEntry);
	if (ioctl (cdiDeviceHandle, DEMUX_ATTACH_SOURCE, &deviceName))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(DEMUX_TS_CHANNEL(%d),DEMUX_ATTACH_SOURCE,%s) - failed",cdiDeviceHandle,cdiDeviceEntry);
		return 1;
	}

	
	return 0;
}

/* attach All TPID Filter to TS channel */
int CDL_Attach_All_TPIDFilter_TSChannel(int mediaConnection)
{
	int  cdiDeviceHandle;
	int  cdiDeviceID;
	int  i=0;
	uint8_t tsDeviceId = 0;
	PidList pid_list;
   
	
	/* Get device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceID);
	tsDeviceId = (uint8_t)cdiDeviceID;

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);

   	for (i=0;i<pid_list.Count;i++)
	{
		/* Get device handle */
		CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i,&cdiDeviceHandle);

		CDL_TRACE(CDL_NORM,"ioctl(0x%x, DEMUX_ATTACH_TSCHANNEL, %d) pidInstance = %d", cdiDeviceHandle, tsDeviceId, i);
		if (ioctl (cdiDeviceHandle, DEMUX_ATTACH_TSCHANNEL, &tsDeviceId))
		{
     		CDL_TRACE(CDL_ERR,"ioctl(0x%x, DEMUX_ATTACH_TSCHANNEL, %d) failed! pidInstance = %d", cdiDeviceHandle, tsDeviceId, i);
     		return 1;
		}
	}

	return 0;
}

/* set All TPIDFilter - PID to filter */
int CDL_Set_All_TPIDFilter_SetPid(int mediaConnection,int cdiDeviceHandle,int cdiDeviceID)
{
	int  i =0;
	uint8_t tsDeviceId = 0;
    uint32_t pid;
	PidList pid_list;

	
	/* Get device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceID);
	tsDeviceId = (uint8_t)cdiDeviceID;

    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);
	
	for (i=0;i<pid_list.Count;i++)
	{
		/* Get device handle */
		CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i,&cdiDeviceHandle);

        pid = pid_list.Pids[i].Value;

		CDL_TRACE(CDL_NORM,"ioctl(0x%x, DEMUX_TPIDFILTER_SET_TPID, %d) pidInstance = %d, pid = 0x%X", cdiDeviceHandle, tsDeviceId, i,pid);
		if (ioctl (cdiDeviceHandle, DEMUX_TPIDFILTER_SET_TPID, &pid))
		{
     		CDL_TRACE(CDL_ERR,"ioctl(0x%x, DEMUX_TPIDFILTER_SET_TPID, %d) failed! pidInstance = %d", cdiDeviceHandle, tsDeviceId, i);
     		return 1;
		}
	}

	return 0;
}

/* Attach All Elementry Filters (Video or Audio Pids only) to TPIDFilters  */
int CDL_Attach_All_ElemetnryFilter_TPIDFilter_AV(int mediaConnection)
{
	int cdiDeviceHandle;
	int i = 0;
	int efIndex = -1;
//	int numOfPids = 0;
    uint32_t TPIDFilterID;
	PidList pid_list;
    

    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);


	for (i=0;i<pid_list.Count;i++)
	{
		// search for Video or Audio pids
        if ((pid_list.Pids[i].Type != CDL_PID_TYPE_VIDEO) && (pid_list.Pids[i].Type != CDL_PID_TYPE_AUDIO))
            continue;

        /* we found Video Pid or Audio pid !! */
		efIndex++;

       
        /* Get device Hanlde */
	    CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);
        
		/* get the equivalent TPID filter
        CDL_GetDeviceID_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i,(int *)&TPIDFilterID);*/
		/*PATCH*/
        TPIDFilterID = i;
		CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,&TPIDFilterID);
		/* attach to TPID filter */
		CDL_TRACE(CDL_NORM,"ioctl(0x%x, DEMUX_ATTACH_TPIDFILTER, %d), Elementary Filter:%d, TPDI Filter:%d", cdiDeviceHandle, TPIDFilterID,efIndex,i);
		if (ioctl (cdiDeviceHandle, DEMUX_ATTACH_TPIDFILTER, &TPIDFilterID))
		{
			CDL_TRACE(CDL_ERR,"ioctl(0x%x, DEMUX_ATTACH_TPIDFILTER, %d) failed!1", cdiDeviceHandle, TPIDFilterID);
			return 1;
		}
		 
		
    }

	return 0;
}

int CDL_Set_All_ElemetryFilters_VideoPids(int mediaConnection)
{
	int      cdiDeviceHandle;
    char	 cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];
	int      Transport = 0;
//	int      numOfPids = 0;
	PidList  pid_list;
    int      efIndex = -1;
	int      i=0;
	DemuxElementaryfilter videoElementyFilterSettings;

    /* get Video Decoder entry */
	CDL_GetDevice_string(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,cdiDeviceEntry);

    videoElementyFilterSettings.outputDevice.name = cdiDeviceEntry;
	videoElementyFilterSettings.outputDevice.length = strlen(cdiDeviceEntry) + 1;

    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

    switch (Transport)
    {
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case XL_TRANSPORT_SAT_DSS:
            //tsMode = DEMUX_TS_MODE_DSS;
			videoElementyFilterSettings.streamType = DEMUX_ELEMENTARYFILTER_STREAMTYPE_DSS_VIDEO;
            videoElementyFilterSettings.filterMode = DEMUX_ELEMENTARYFILTER_MODE_ES;
            CDL_TRACE(CDL_NORM, "video elementry stream type = DEMUX_ELEMENTARYFILTER_MODE_ES");
            break;

        case XL_TRANSPORT_TER_ATSC:
#ifdef XTVLITE_CONFIG_PLATFORM_SPINTO	    
	        videoElementyFilterSettings.streamType = DEMUX_STREAM_TYPE_UNDEFINED;
#else /* curently only pace - this should be removed*/
	        videoElementyFilterSettings.streamType = DEMUX_ELEMENTARYFILTER_STREAMTYPE_DSS_VIDEO;
#endif	
            videoElementyFilterSettings.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
            CDL_TRACE(CDL_NORM, "video elementry stream type = DEMUX_ELEMENTARYFILTER_MODE_PES");
            break;
#endif

        case XL_TRANSPORT_SAT_DVB_S:
            videoElementyFilterSettings.streamType = 0x02;    /* MPEG2 video (from 13818-1) */ /*DEMUX_STREAM_TYPE_UNDEFINED;*/
			videoElementyFilterSettings.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;     
            CDL_TRACE(CDL_NORM, "video elementry stream type = DEMUX_ELEMENTARYFILTER_MODE_PES");
            break;
        default :
            return 1;
            break;
    } /* switch */

	
    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);

	for (i=0;i<pid_list.Count;i++)
	{
		// search for Video or Audio pids
        if ((pid_list.Pids[i].Type != CDL_PID_TYPE_VIDEO) && (pid_list.Pids[i].Type != CDL_PID_TYPE_AUDIO))
            continue;

        /* we found Video Pid or Audio pid !! */
		efIndex++;


		/* search for Video Pids only */
        if (pid_list.Pids[i].Type != CDL_PID_TYPE_VIDEO)
            continue;

        /* we found Video Pid !! */

       
        /* Get device ID */
	    CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);
	   
        /* connect elementry filter to video decoder device */
	    CDL_TRACE(CDL_NORM, "ioctl(0x%x, DEMUX_ELEMENTARYFILTER_SET_FILTER, videoElementyFilterSettings), Elementary Filter:%d", cdiDeviceHandle, efIndex);
		if ((ioctl (cdiDeviceHandle, DEMUX_ELEMENTARYFILTER_SET_FILTER, &videoElementyFilterSettings)))
	    {
		    CDL_TRACE(CDL_ERR, "ioctl(0x%x, DEMUX_ELEMENTARYFILTER_SET_FILTER, videoElementyFilterSettings) failed !!!", cdiDeviceHandle);
		    return 1;
		}
    }

	return 0;
}

/* Set All audio Pids to ElemetryFilters */
int CDL_Set_All_ElemetryFilters_AudioPids(int mediaConnection)
{
	int  cdiDeviceHandle;
    char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];
	int Transport = 0;
//   int numOfPids = 0;
	PidList pid_list;
    int efIndex = -1;
	int i=0;
	DemuxElementaryfilter audioElementyFilterSettings;

    /* get Audio Decoder entry */
	CDL_GetDevice_string(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,cdiDeviceEntry);

    audioElementyFilterSettings.outputDevice.name = cdiDeviceEntry;
	audioElementyFilterSettings.outputDevice.length = strlen(cdiDeviceEntry) + 1;

    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

    switch (Transport)
    {
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case XL_TRANSPORT_SAT_DSS:
            //tsMode = DEMUX_TS_MODE_DSS;
			audioElementyFilterSettings.streamType = DEMUX_ELEMENTARYFILTER_STREAMTYPE_DSS_AUDIO;
            audioElementyFilterSettings.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
            CDL_TRACE(CDL_NORM, "audio elementry stream type = DEMUX_ELEMENTARYFILTER_MODE_ES");
            break;

        case XL_TRANSPORT_TER_ATSC:
#ifdef XTVLITE_CONFIG_PLATFORM_SPINTO	    
	         audioElementyFilterSettings.streamType = DEMUX_STREAM_TYPE_UNDEFINED;
#else /* curently only pace - this should be removed*/
	         audioElementyFilterSettings.streamType = DEMUX_ELEMENTARYFILTER_STREAMTYPE_DSS_AUDIO;
#endif	
             audioElementyFilterSettings.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
             CDL_TRACE(CDL_NORM, "audio elementry stream type = DEMUX_ELEMENTARYFILTER_MODE_PES");
            break;
#endif

        case XL_TRANSPORT_SAT_DVB_S:
            audioElementyFilterSettings.streamType = 0x04;    /* MPEG2 video (from 13818-1) */ /*DEMUX_STREAM_TYPE_UNDEFINED;*/
			audioElementyFilterSettings.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;     
            CDL_TRACE(CDL_NORM, "audio elementry stream type = DEMUX_ELEMENTARYFILTER_MODE_PES");
            break;
        default :
            return 1;
            break;
    } /* switch */

    
    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);

	for (i=0;i<pid_list.Count;i++)
	{
		// search for Video or Audio pids
        if ((pid_list.Pids[i].Type != CDL_PID_TYPE_VIDEO) && (pid_list.Pids[i].Type != CDL_PID_TYPE_AUDIO))
            continue;

        /* we found Video Pid or Audio pid !! */
		efIndex++;


        if (pid_list.Pids[i].Type != CDL_PID_TYPE_AUDIO)
            continue;
        /* we found Audio Pid !! */


        /* Get device ID */
	    CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);
	   
        /* connect elementry filter to video decoder device */
		CDL_TRACE(CDL_NORM, "ioctl(0x%x, DEMUX_ELEMENTARYFILTER_SET_FILTER, audioElementyFilterSettings), Elementary Filter:%d", cdiDeviceHandle, efIndex);
	    if ((ioctl (cdiDeviceHandle, DEMUX_ELEMENTARYFILTER_SET_FILTER, &audioElementyFilterSettings)))
	    {
		    CDL_TRACE(CDL_ERR, "ioctl(0x%x, DEMUX_ELEMENTARYFILTER_SET_FILTER, audioElementyFilterSettings) failed !!!", cdiDeviceHandle);
		    return 1;
	    }
    }

	return 0;
}

int CDL_Start_All_Demux_ElementryFilter(int mediaConnection)
{
	int      cdiDeviceHandle;
	PidList  pid_list;
	int      efIndex =-1;
	int i=0;
	

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);


	for (i=0;i<pid_list.Count;i++)
	{
		// search for Video or Audio pids
        if ((pid_list.Pids[i].Type != CDL_PID_TYPE_VIDEO) && (pid_list.Pids[i].Type != CDL_PID_TYPE_AUDIO))
            continue;

        /* we found Video Pid or Audio pid !! */
		efIndex++;

		/* Get device handle */
		CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);


		CDL_TRACE(CDL_NORM, "ioctl(DEMUX_ELEMENTRY_FILTER, DEMUX_START), ES Filter instance: %d",efIndex);
		if (ioctl (cdiDeviceHandle, DEMUX_START))
		{
			CDL_TRACE(CDL_ERR, "ioctl(DEMUX_ELEMENTRY_FILTER, DEMUX_START) - Failed");
			return 1;
		}
	
	}

	return 0;
}
