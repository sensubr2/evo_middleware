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


/* open */
int CDL_openDevice(int mediaConnection,int CDL_DeviceType,int *cdiDeviceHandle)
{
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];
	int DeviceHandle = -1;

	/* get device entry */
	CDL_GetDeviceEntry(mediaConnection,CDL_DeviceType,cdiDeviceEntry);

	DeviceHandle = open(cdiDeviceEntry,  O_RDWR);
	
	if(DeviceHandle < 0)
    {
		CDL_TRACE(CDL_ERR, "openDevice: open(%s) failed, returned 0x%x",cdiDeviceEntry, DeviceHandle);
		return 1;
    }
	
	if (cdiDeviceHandle != (int)NULL)
		cdiDeviceHandle = (int *)DeviceHandle;

	/* update database with the new state */
	CDL_SetDeviceState(mediaConnection,CDL_DeviceType,CDL_DEVICE_STATUS_OPEN,(void*)DeviceHandle);

    CDL_TRACE(CDL_NORM, "openDevice: open(%s) return handle = 0x%x ",cdiDeviceEntry,DeviceHandle);
	return 0;
}

int CDL_openDevice_indexed(int mediaConnection,int CDL_DeviceType,int index1,int *cdiDeviceHandle)
{
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];
	int DeviceHandle = -1;

	/* get device entry */
	CDL_GetDeviceEntry_indexed(mediaConnection,CDL_DeviceType,index1,cdiDeviceEntry);

	DeviceHandle = open(cdiDeviceEntry,  O_RDWR);
	printf("Open device indexed : %s , handle = %d \n",cdiDeviceEntry,DeviceHandle);
	
	if(DeviceHandle < 0)
    {
		CDL_TRACE(CDL_ERR, "openDevice: open(%s) failed, returned 0x%x",cdiDeviceEntry, DeviceHandle);
		return 1;
    }
	
	 

	CDL_TRACE(CDL_NORM, "openDevice: open(%s) return handle = 0x%x ",cdiDeviceEntry,DeviceHandle);

	/* update database with the new state */
	CDL_SetDeviceState_indexed(mediaConnection,CDL_DeviceType,index1,CDL_DEVICE_STATUS_OPEN,(void*)DeviceHandle);

	/* Set output param */
	if (cdiDeviceHandle != NULL)
		cdiDeviceHandle = (int *)DeviceHandle;
    
	return 0;
}



/* open */
int CDL_closeDevice(int mediaConnection,int CDL_DeviceType)
{
	int  cdiDeviceHandle;

	/* get device entry */
	CDL_GetDeviceHandle(mediaConnection,CDL_DeviceType,&cdiDeviceHandle);

	CDL_TRACE(CDL_NORM, "CDL_closeDevice: close(%d) ",cdiDeviceHandle);
	if (close(cdiDeviceHandle) < 0)
	{
		CDL_TRACE(CDL_ERR, "CDL_closeDevice: close(%d) failed",cdiDeviceHandle);
		return 1;
	}
	
	/* update database with the new state */
	CDL_SetDeviceState(mediaConnection,CDL_DeviceType,CDL_DEVICE_STATUS_CLOSE,NULL);
	return 0;
}


int CDL_closeDevice_indexed(int mediaConnection,int CDL_DeviceType,int index1)
{
	int  cdiDeviceHandle;

	/* get device entry */
	CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DeviceType,index1,&cdiDeviceHandle);

	CDL_TRACE(CDL_NORM, "CDL_closeDevice: close(%d) ",cdiDeviceHandle);
	if (close(cdiDeviceHandle) < 0)
	{
		CDL_TRACE(CDL_ERR, "CDL_closeDevice: close(%d) failed",cdiDeviceHandle);
		return 1;
	}
	
	/* update database with the new state */
	CDL_SetDeviceState_indexed(mediaConnection,CDL_DeviceType,index1,CDL_DEVICE_STATUS_CLOSE,NULL);
	return 0;
}

/* Attach TS Chanel to TUNER */
int CDL_Attach_TSChanel_Tuner(int mediaConnection)
{
	int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];
	DeviceName deviceName;	

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceHandle);

	/* get Tuner entry */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_TUNER,cdiDeviceEntry);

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



/* Attach TS channel to Input buffer (chunk input) */
int CDL_Attach_TSChannel_InputBuffer(int mediaConnection)
{
	int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];	
	DeviceName deviceName;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceHandle);

	/* get Tuner entry */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_DEMUX_INPUT,cdiDeviceEntry);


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
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,&cdiDeviceHandle);
	
	/* get Output entry */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_DEMUX_OUTPUT,cdiDeviceEntry);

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
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,&cdiDeviceHandle);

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
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,&cdiDeviceHandle);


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
		CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);


		CDL_TRACE(CDL_NORM, "ioctl(DEMUX_ELEMENTRY_FILTER, DEMUX_START), ES Filter instance: %d",efIndex);
		if (ioctl (cdiDeviceHandle, DEMUX_START))
		{
			CDL_TRACE(CDL_ERR, "ioctl(DEMUX_ELEMENTRY_FILTER, DEMUX_START) - Failed");
			return 1;
		}
	
	}

	return 0;
}


int CDL_Stop_Demux_ElementryFilter(int mediaConnection)
{
	int      cdiDeviceHandle;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,&cdiDeviceHandle);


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
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,&cdiDeviceHandle);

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
	 CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,&cdiDeviceHandle);

	if (ioctl (cdiDeviceHandle, DEMUX_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(DEMUX_CLOCK_FILTER, DEMUX_STOP)");

	return 0;
}


int CDL_Set_VideoDecoder_SpeedNormal(int mediaConnection)
{
	int      cdiDeviceHandle;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,&cdiDeviceHandle);

	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_SET_DISPLAY_SPEED,1000))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_SET_DISPLAY_SPEED, 1000)");

	return 0;
}



int CDL_Set_VideoDecoder_Speed(int mediaConnection)
{
	int    cdiDeviceHandle;
	int    speed = 0;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,&cdiDeviceHandle);


	/* add pid to remux pid list */
	CDL_GetParam(mediaConnection,CDL_PARAM_SPEED,(void*)&speed);

	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_SET_DISPLAY_SPEED,speed))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_SET_DISPLAY_SPEED, %d)",speed);

	return 0;
}


/* Start the Video decoder */
int CDL_Start_VideoDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_START))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_START)");

	return 0;
}


/* Stop the Video decoder */
int CDL_Stop_VideoDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_STOP)");

	return 0;
}


/* Start the Video decoder */
int CDL_Start_AudioDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, AUDIO_DECODER_START))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(AUDIO_DECODER, AUDIO_DECODER_START)");

	return 0;
}

/* Stop the Video decoder */
int CDL_Stop_AudioDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, AUDIO_DECODER_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(AUDIO_DECODER, AUDIO_DECODER_STOP)");

	return 0;
}


/* Power on the LNB */
int CDL_Set_LNB_On(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, LNB_POWER_CONTROL, 1))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(LNB, LNB_POWER_CONTROL, 1)");

	return 0;
}

/* Power off the LNB */
int CDL_Set_LNB_Off(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, LNB_POWER_CONTROL, 0))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(LNB, LNB_POWER_CONTROL, 0)");

	return 0;
}


/* attach tuner to LNB */
int CDL_Attach_Tuner_LNB(int mediaConnection)
{
	int    cdiDeviceHandle;
	int    cdiDeviceID;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,&cdiDeviceHandle);

	/* Get device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_LNB,&cdiDeviceID);

	if (ioctl (cdiDeviceHandle, TUNER_ATTACH_LNB, cdiDeviceID))
	{	
		CDL_TRACE(CDL_ERR, "ioctl(LNB, TUNER_ATTACH_LNB, %d)",cdiDeviceID);
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(LNB, TUNER_ATTACH_LNB, %d)",cdiDeviceID);

	return 0;
}


/* attach tuner to LNB */
int CDL_Set_LNB(int mediaConnection)
{
	int    cdiDeviceHandle;
	int rv,power = 1;
	
	LNBConfiguration lnbconfig;
	int polarity;
	int band;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,&cdiDeviceHandle);


	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_LNB_POLARISATION,(void*)&polarity);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_LNB_BAND,(void*)&band);


	/* configure LNB polarisation*/
	switch (polarity)
	{
		case XL_POLARITY_VERTICAL:
			lnbconfig.polarisation = LNB_POLARISATION_VERTICAL;
			CDL_TRACE(CDL_NORM, "lnb polarisation type = LNB_POLARISATION_VERTICAL");
			break;
		case XL_POLARITY_HORIZONTAL:
			lnbconfig.polarisation = LNB_POLARISATION_HORIZONTAL;
			CDL_TRACE(CDL_NORM, "lnb polarisation type = LNB_POLARISATION_HORIZONTAL");
			break;
		case XL_POLARITY_LHCP:
			lnbconfig.polarisation = LNB_POLARISATION_LHCP;
			CDL_TRACE( CDL_NORM, "lnb polarisation type = LNB_POLARISATION_LHCP");
			break;
		case XL_POLARITY_RHCP:
			lnbconfig.polarisation = LNB_POLARISATION_RHCP;
			CDL_TRACE( CDL_NORM, "lnb polarisation type = LNB_POLARISATION_RHCP");
			break;
		case XL_POLARITY_NONE:
			lnbconfig.polarisation = LNB_POLARISATION_NONE;
			CDL_TRACE(CDL_NORM, "lnb polarisation type = LNB_POLARISATION_NONE");
			break;
		default :
			CDL_TRACE( CDL_ERR, "lnb polarisation type %d not suported !!!",polarity);
			return 1;
			break;
	} /* switch */


	/* configure LNB band*/
	switch (band)
	{
		case XL_LNB_BAND_NONE:
			lnbconfig.band = LNB_BAND_NONE;
			CDL_TRACE(CDL_NORM, "configureFEDevices: lnb band type = LNB_BAND_NONE");
			break;
		case XL_LNB_BAND_LOW:
			lnbconfig.band = LNB_BAND_LOW;
			CDL_TRACE(CDL_NORM, "configureFEDevices: lnb band type = LNB_BAND_LOW");
			break;
		case XL_LNB_BAND_HIGH:
			lnbconfig.band = LNB_BAND_HIGH;
			CDL_TRACE(CDL_NORM, "configureFEDevices: lnb band type = LNB_BAND_HIGH");
			break;
		default :
			CDL_TRACE(CDL_ERR, "configureFEDevices: lnb band type %d not suported !!!", band);
			return 1;
			break;
	} /* switch */
	


	if (ioctl (cdiDeviceHandle, LNB_CONFIGURE, &lnbconfig))
	{
		CDL_TRACE(CDL_ERR,"ioctl(0x%x, LNB_CONFIGURE, &lnbconfig) failed!\n",cdiDeviceHandle);
		return 1;
	}
	CDL_TRACE(CDL_NORM,"ioctl(0x%x, LNB_CONFIGURE, &lnbconfig)\n",cdiDeviceHandle);

	return 0;
}


/* Configure Tuner - Tune */
int CDL_Set_Tuner_Tune(int mediaConnection)
{
	int    cdiDeviceHandle;

	int Fec;
	int Modulation;
	int Inversion;
	int RollOff;
	int AmcOpIdentifier;
	int Transport;
	unsigned long Frequency;
	unsigned long SymbolRate;

	uint32_t tmp_freq = 1140000;
	uint32_t       fecRate;
	uint32_t       tunerModulation;
//	uint32_t       tuneAmcOpIdentifier;
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	TunerDssTune   DssTune;
	TunerDssStatus DssTunerStatus;
#endif
	TunerTune      tune;
	TunerStatus    tunerStatus;
	struct pollfd  tunerPoll;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,&cdiDeviceHandle);


	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_FEC,(void*)&Fec);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_MODULATION,(void*)&Modulation);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_INVERSION,(void*)&Inversion);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_ROLL_OFF,(void*)&RollOff);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_FREQUENCY,(void*)&Frequency);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_SYMBOL_RATE,(void*)&SymbolRate);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_SYMBOL_RATE,(void*)&AmcOpIdentifier);


	switch (Fec)
	{
		case XL_FEC_RATE_AUTO:
			fecRate = TUNER_FEC_AUTO;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_AUTO\n");
			break;
		 case XL_FEC_RATE_1_4:
			fecRate = TUNER_FEC_1_4;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_1_4\n");
			break;
		case XL_FEC_RATE_1_3:
			fecRate = TUNER_FEC_1_3;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_1_3\n");
			break;
		case XL_FEC_RATE_2_5:
			fecRate = TUNER_FEC_2_5;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_2_5\n");
			break;
		case XL_FEC_RATE_5_11:
			fecRate = TUNER_FEC_5_11;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_5_11\n");
			break;
		case XL_FEC_RATE_1_2:
			fecRate = TUNER_FEC_1_2;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_1_2\n");
			break;
		case XL_FEC_RATE_3_5:
			fecRate = TUNER_FEC_3_5;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_3_5\n");
			break;
		 case XL_FEC_RATE_2_3:
			fecRate = TUNER_FEC_2_3;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_2_3\n");
			break;
		case XL_FEC_RATE_3_4:
			fecRate = TUNER_FEC_3_4;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_3_4\n");
			break;
		case XL_FEC_RATE_4_5:
			fecRate = TUNER_FEC_4_5;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_4_5\n");
			break;
		case XL_FEC_RATE_5_6:
			fecRate = TUNER_FEC_5_6;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_5_6\n");
			break;
		case XL_FEC_RATE_6_7:
			fecRate = TUNER_FEC_6_7;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_6_7\n");
			break;
		case XL_FEC_RATE_7_8:
			fecRate = TUNER_FEC_7_8;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_7_8\n");
			break;
		case XL_FEC_RATE_8_9:
			fecRate = TUNER_FEC_8_9;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_8_9\n");
			break;
		case XL_FEC_RATE_9_10:
			fecRate = TUNER_FEC_9_10;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_9_10\n");
			break;
		case XL_FEC_RATE_NONE:
			fecRate = TUNER_FEC_NONE;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_NONE\n");
			break;
		default :
			CDL_TRACE(CDL_ERR, "FEC rate %d not suported !!!", Fec);
			return 1;
			break;
	} /* switch */

	switch (Modulation)
	{
		case XL_MODULATION_RATE_4_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............4_QAM");
			tunerModulation = TUNER_MODULATION_4_QAM;
			break;
		case XL_MODULATION_RATE_16_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............16_QAM");
			tunerModulation = TUNER_MODULATION_16_QAM;
			break;
		case XL_MODULATION_RATE_32_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............32_QAM");
			tunerModulation = TUNER_MODULATION_32_QAM;
			break;
		case XL_MODULATION_RATE_64_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............64_QAM");
			tunerModulation = TUNER_MODULATION_64_QAM;
			break;
		case XL_MODULATION_RATE_128_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............128_QAM");
			tunerModulation = TUNER_MODULATION_128_QAM;
			break;
		case XL_MODULATION_RATE_256_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............256_QAM");
			tunerModulation = TUNER_MODULATION_256_QAM;
			break;
		case XL_MODULATION_RATE_QPSK:
			CDL_TRACE(CDL_NORM, "modulation..............QPSK");
			tunerModulation = TUNER_MODULATION_QPSK;
			break;
		case XL_MODULATION_RATE_8PSK:
			CDL_TRACE(CDL_NORM, "modulation..............8PSK");
			tunerModulation = TUNER_MODULATION_8PSK;
			break;
		case XL_MODULATION_RATE_OQPSK:
			CDL_TRACE(CDL_NORM, "modulation..............OQPSK");
			tunerModulation = TUNER_MODULATION_OQPSK;
			break;
		case XL_MODULATION_RATE_16APSK:
			CDL_TRACE(CDL_NORM, "modulation..............16APSK");
			tunerModulation = TUNER_MODULATION_16APSK;
			break;
		case XL_MODULATION_RATE_32APSK:
			CDL_TRACE(CDL_NORM, "modulation..............32APSK");
			tunerModulation = TUNER_MODULATION_32APSK;
			break;
		case XL_MODULATION_RATE_NTSC_M:
			CDL_TRACE(CDL_NORM, "modulation..............NTSC_M");
			tunerModulation = TUNER_MODULATION_NTSC_M;
			break;
		case XL_MODULATION_RATE_8VSB:
			CDL_TRACE(CDL_NORM, "modulation..............8VSB");
			tunerModulation = TUNER_MODULATION_8VSB;
			break;
		case XL_MODULATION_RATE_16VSB:
			CDL_TRACE(CDL_NORM, "modulation..............16VSB");
			tunerModulation = TUNER_MODULATION_16VSB;
			break;
		case XL_MODULATION_RATE_2VSB:
			CDL_TRACE(CDL_NORM, "modulation..............2VSB");
			tunerModulation = TUNER_MODULATION_2VSB;
			break;
		case XL_MODULATION_RATE_4VSB:
			CDL_TRACE(CDL_NORM, "modulation..............4VSB");
			tunerModulation = TUNER_MODULATION_4VSB;
			break;
		case XL_MODULATION_RATE_E8VSB:
			CDL_TRACE(CDL_NORM, "modulation..............E8VSB");
			tunerModulation = TUNER_MODULATION_E8VSB;
			break;
		default:
			CDL_TRACE(CDL_ERR, "modulation %d not suported !!!", Modulation);
			return 1;
			break;
	}

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	/* only for AMC tuning */
	if (Transport == XL_TRANSPORT_SAT_AMC)
	{
		switch (AmcOpIdentifier)
		{
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_1:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_1");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_1;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_2:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_2");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_2;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_3:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_3");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_3;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_4:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_4");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_4;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_5:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_5");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_5;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_6:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_6");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_6;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_7:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_7");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_7;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_8:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_8");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_8;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_9:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_9");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_9;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_10:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_10");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_10;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_11:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_11");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_11;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_12:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_12");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_12;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_13:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_13");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_13;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_14:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_14");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_14;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_15:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_15");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_15;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_16:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_16");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_16;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_17:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_17");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_17;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_18:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_18");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_18;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_19:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_19");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_19;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_20:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_20");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_20;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_21:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_21");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_21;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_22:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_22");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_22;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_23:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_23");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_23;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_24:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_24");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_24;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_25:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_25");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_25;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_26:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_26");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_26;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_27:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_27");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_27;
				break;
			default:
				CDL_TRACE(CDL_ERR, "Amc Op Identifier %d not suported !!!", AmcOpIdentifier);
				return 1;
				break;
		}
	} 
#endif

	switch (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
				tune.mode = TUNER_MODE_SAT_DVB_S;
				tune.u.DVBS.frequency = (uint32_t)Frequency;
				tune.u.DVBS.symbolRate = (uint32_t)SymbolRate;
				tune.u.DVBS.fec = fecRate;
				tune.u.DVBS.inversion = TUNER_INVERSION_AUTO;
				CDL_TRACE(CDL_NORM, "Symbol Rate.............%lu",(unsigned long)tune.u.DVBS.symbolRate);
				CDL_TRACE(CDL_NORM, "Frequency  .............%lu",(unsigned long)tune.u.DVBS.frequency);
				CDL_TRACE(CDL_NORM, "Inversion...............TUNER_INVERSION_AUTO");
				CDL_TRACE(CDL_NORM, "Mode....................TUNER_MODE_SAT_DVB_S");
				break;
		case XL_TRANSPORT_SAT_DVB_S2:
				tune.mode = TUNER_MODE_SAT_DVB_S2;
				tune.u.DVBS2.modulation.qam = 0;
				tune.u.DVBS2.modulation.analogue = 0;
				tune.u.DVBS2.modulation.vsb = 0;
				tune.u.DVBS2.modulation.psk = tunerModulation;
				tune.u.DVBS2.frequency = (uint32_t)Frequency;
				tune.u.DVBS2.symbolRate = (uint32_t)SymbolRate;
				tune.u.DVBS2.fec = fecRate;
				tune.u.DVBS2.inversion = TUNER_INVERSION_AUTO;
				tune.u.DVBS2.rollOff = TUNER_ROLL_OFF_AUTO;
				CDL_TRACE(CDL_NORM, "Symbol Rate.............%lu", (unsigned long)tune.u.DVBS2.symbolRate);
				CDL_TRACE(CDL_NORM, "Frequency  .............%lu", (unsigned long)tune.u.DVBS2.frequency);
				CDL_TRACE(CDL_NORM, "Inversion...............TUNER_INVERSION_AUTO");
				CDL_TRACE(CDL_NORM, "rollOff.................TUNER_ROLL_OFF_AUTO");
				CDL_TRACE(CDL_NORM, "Mode....................TUNER_MODE_SAT_DVB_S2");
				break;
		case XL_TRANSPORT_TER_ATSC:
				tune.mode = TUNER_MODE_TER_ATSC;
				tune.u.ATSC.modulation.psk = 0;
				tune.u.ATSC.modulation.qam = 0;
				tune.u.ATSC.modulation.analogue = 0;
				tune.u.ATSC.modulation.vsb = tunerModulation;
				tune.u.ATSC.frequency = (uint32_t)Frequency;
				tune.u.ATSC.fec = fecRate;
				tune.u.ATSC.inversion = TUNER_INVERSION_AUTO;
				tunerStatus.mode = TUNER_MODE_TER_ATSC;
				CDL_TRACE(CDL_NORM, "configureFEDevices: Tuning TUNER_MODE_TER_ATSC... frequency = %lu", tune.u.ATSC.frequency);
				break;
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
				DssTune.mode = TUNER_MODE_SAT_AMC;
				DssTune.u.DssAmc.opIdentifier = tuneAmcOpIdentifier;
				DssTune.u.DssAmc.frequency = Frequency;
				DssTune.u.DssAmc.symbolRate = SymbolRate;
				DssTune.u.DssAmc.inversion = TUNER_INVERSION_AUTO;
				DssTune.u.DssAmc.rollOff    = TUNER_ROLL_OFF_0_20;
				/* seen in jethead and dont understand these 3 parameters */
				DssTune.u.DssAmc.pilotIndicator = 1;
				DssTune.u.DssAmc.goldCodeSeq = 1;
				memset(DssTune.u.DssAmc.plhuw, 0, sizeof(DssTune.u.DssAmc.plhuw));  /* don't know what to put here... */

				break;
		case XL_TRANSPORT_SAT_DSS:
				DssTune.mode = TUNER_MODE_SAT_DSS;
				DssTune.u.DssLegacy.frequency = Frequency;
				DssTune.u.DssLegacy.symbolRate = SymbolRate;
				DssTune.u.DssLegacy.fec = fecRate;
				DssTune.u.DssLegacy.inversion = TUNER_INVERSION_AUTO;
				DssTunerStatus.mode = TUNER_MODE_SAT_DSS;
				CDL_TRACE(CDL_NORM, "configureFEDevices: Tuning TUNER_MODE_SAT_DSS... frequency = %lu, symb_rate = %lu\n", DssTune.u.DssLegacy.frequency, DssTune.u.DssLegacy.symbolRate);
				break;
#endif
		default :
				CDL_TRACE(CDL_ERR, "Transport stream type %d not suported !!!",Transport);
				return 1;
				break;

	} /* switch */

	tunerStatus.mode  =  tune.mode;
	CDL_TRACE(CDL_NORM,"Tuning ....................................................\n");


	switch  (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
		case XL_TRANSPORT_SAT_DVB_S2:
		case XL_TRANSPORT_TER_ATSC:
			if (ioctl (cdiDeviceHandle, TUNER_TUNE, &tune))
			{
				CDL_TRACE(CDL_ERR,"ioctl(TUNER, TUNER_TUNE, &tune) failed!\n", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(TUNER, TUNER_TUNE, &tune) success!\n", cdiDeviceHandle);
			break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
		case XL_TRANSPORT_SAT_DSS:
			if (ioctl (cdiDeviceHandle, TUNER_TUNE_DSS, &DssTune))
			{
				CDL_TRACE(CDL_ERR,"ioctl(TUNER, TUNER_TUNE_DSS, &tune) failed!\n");
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(TUNER, TUNER_TUNE_DSS, &tune)!\n");
			break;
#endif 

		default:
			CDL_TRACE(CDL_ERR, "Transport stream type %d not suported !!!",Transport);
			return 1;
	}

	/* Wait for a tuner Lock */
	if (ioctl (cdiDeviceHandle, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_SYNC_LOCKED))
	{
		CDL_TRACE(CDL_NORM,"ioctl(0x%x, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_SYNC_LOCKED) failed!\n",cdiDeviceHandle);
		return 1;
	}

	tunerPoll.fd = cdiDeviceHandle;
	tunerPoll.events = POLLPRI;

	if (poll((void*)&tunerPoll,1,LOCK_TIMEOUT) == 0)
	{
		CDL_TRACE(CDL_NORM,"Tuner lock timeout !!! \n");
        CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
        return 1;
	}

	/* verify tunner is tuned properly */
	switch  (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
		case XL_TRANSPORT_SAT_DVB_S2:
		case XL_TRANSPORT_TER_ATSC:
			if (ioctl (cdiDeviceHandle, TUNER_GET_STATUS, &tunerStatus))
			{
				CDL_TRACE(CDL_ERR,"ioctl(0x%x, TUNER_GET_STATUS, &tunerStatus) failed!\n", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(0x%x, TUNER_GET_STATUS, &tunerStatus)\n", cdiDeviceHandle);
			break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
		case XL_TRANSPORT_SAT_DSS:
			if (ioctl (cdiDeviceHandle, TUNER_GET_DSS_STATUS, &DssTunerStatus))
			{
				CDL_TRACE(CDL_ERR,"ioctl(0x%x, TUNER_GET_DSS_STATUS, &DssTunerStatus) failed!\n", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(0x%x, TUNER_GET_DSS_STATUS, &DssTunerStatus) \n", cdiDeviceHandle);
			break;
#endif

		default:
			CDL_TRACE(CDL_ERR, "Transport stream type %d not suported !!!",Transport);
			return 1;
	}


	switch (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
			if (!(tunerStatus.u.DVBS.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
		case XL_TRANSPORT_SAT_DVB_S2:
			if (!(tunerStatus.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
		case XL_TRANSPORT_TER_ATSC:
			if (!(tunerStatus.u.ATSC.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
			if (!(DssTunerStatus.u.DssAmc.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
		case XL_TRANSPORT_SAT_DSS:
			if (!(DssTunerStatus.u.DssLegacy.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
#endif
		default :
			break;
	} /* switch */

	CDL_TRACE(CDL_NORM,"Tuner is LOCKED\n");
	return 0;
}



 /* set Demux TS mode */
int CDL_Set_Demux_TSMode(int mediaConnection)
{
	int cdiDeviceHandle;
	int tsMode;
	int Transport;	

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,&cdiDeviceHandle);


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
		CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i,&cdiDeviceHandle);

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
int CDL_Set_All_TPIDFilter_SetPid(int mediaConnection)
{
	int  cdiDeviceHandle;
	int  cdiDeviceID;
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
		CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i,&cdiDeviceHandle);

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
	    CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);
        
		/* get the equivalent TPID filter*/
        CDL_GetDeviceID_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i,(int *)&TPIDFilterID);
		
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


/* Set All Video Pids to ElemetryFilters */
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
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,cdiDeviceEntry);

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
	    CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);
	   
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
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,cdiDeviceEntry);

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
	    CDL_GetDeviceHandle_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,efIndex,&cdiDeviceHandle);
	   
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




/* connect clock filter to clock sync device */
int CDL_Attach_ClockFilter_SyncDevice(int mediaConnection)
{   	
    int  cdiDeviceHandle;
    int  cdiDeviceID;
  
    /* get Clock Filter Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,&cdiDeviceHandle);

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
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,&cdiDeviceHandle);
     
    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_PIDS_LIST,(void*)&pid_list);


	for (i=0;i<pid_list.Count;i++)
	{
        if (pid_list.Pids[i].Type != CDL_PID_TYPE_PCR)
            continue;

        /* we found PCR Pid !! */ 
		
		/* get the equivalent TPID filter*/
        CDL_GetDeviceID_indexed(mediaConnection,CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,i+1,&TPIDFilterID);
        	   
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
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DEMUX_REMUX,&cdiDeviceHandle);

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


/* connect Video Decoder to Clock Sync*/
int CDL_Attach_VideoDecoder_ClockSync(int mediaConnection)
{
    int  cdiDeviceHandle;
    int  cdiDeviceID;
	
    /* get Video Decider Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,&cdiDeviceHandle);

     /* get Clock Sync Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);

   CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIDEO_DECODER_ATTACH_CLOCK_SYNC, %d)", cdiDeviceHandle, cdiDeviceID);
	if ((ioctl (cdiDeviceHandle, VIDEO_DECODER_ATTACH_CLOCK_SYNC, cdiDeviceID)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_ATTACH_CLOCK_SYNC, %d) failed !!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}	
	return 0;
}


/* connect Audio Decoder to Clock Sync*/
int CDL_Attach_AudioDecoder_ClockSync(int mediaConnection)
{
    int  cdiDeviceHandle;
    int  cdiDeviceID;
	
    /* get Video Decider Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceHandle);

    /* get Clock Sync Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);
   
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_DECODER_ATTACH_CLOCK_SYNC, %d)", cdiDeviceHandle, cdiDeviceID);
	if ((ioctl (cdiDeviceHandle, AUDIO_DECODER_ATTACH_CLOCK_SYNC, cdiDeviceID)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_DECODER_ATTACH_CLOCK_SYNC, %d) failed !!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}	
	return 0;
}

/* connect CLOCK_SYNC to clock filter */
int CDL_Attach_ClockSync_ClockFilter(int mediaConnection)
{
	int  cdiDeviceHandle;
    char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];

    DeviceName sourceDeviceName;
	  
    /* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceHandle);
    
    /* get Video Decider Device Handle */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,cdiDeviceEntry);

    sourceDeviceName.name = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;
   
	if ((ioctl (cdiDeviceHandle, CLOCK_SYNC_SET_SOURCE, &sourceDeviceName)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, CLOCK_SYNC_SET_SOURCE, %s) failed !!!", cdiDeviceHandle, cdiDeviceEntry);
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, CLOCK_SYNC_SET_SOURCE, %s)", cdiDeviceHandle, cdiDeviceEntry);
	return 0;
}


/* connect CLOCK_SYNC to video decoder */
int CDL_Attach_ClockSync_VideoDecoder(int mediaConnection)
{
	int  cdiDeviceHandle;
    char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];

    DeviceName sourceDeviceName;
	  
    /* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceHandle);
    
    /* get Video Decoder Device Handle */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,cdiDeviceEntry);

    sourceDeviceName.name = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;
   
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, CLOCK_SYNC_SET_SOURCE, %s)", cdiDeviceHandle,sourceDeviceName.name);
	if ((ioctl (cdiDeviceHandle, CLOCK_SYNC_SET_SOURCE, &sourceDeviceName)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, CLOCK_SYNC_SET_SOURCE, %d) failed !!!", cdiDeviceHandle);
		return 1;
	}

	return 0;

}


/* connect DEVICE_SURFACE to video decoder */
int CDL_Attach_Surface_VideoDecoder(int mediaConnection)
{
	int  cdiDeviceHandle;
    char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];

    DeviceName sourceDeviceName;
	  
    /* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SURFACE,&cdiDeviceHandle);
    
    /* get Video Decoder Device Handle */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,cdiDeviceEntry);

    sourceDeviceName.name = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;
   
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SURFACE_ATTACH_DECODER, %d)", cdiDeviceHandle);
	if ((ioctl (cdiDeviceHandle, SURFACE_ATTACH_DECODER, &sourceDeviceName)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SURFACE_ATTACH_DECODER, %d) failed !!!", cdiDeviceHandle);
		return 1;
	}
	return 0;

}


/* configure surface */
int CDL_Set_Surface(int mediaConnection)
{
	int  cdiDeviceHandle;
     
    SurfaceConfiguration surfaceConfigure;
    int VideoCoding = 0;

    /* get Surface Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SURFACE,&cdiDeviceHandle);
 
	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);
  
	
	surfaceConfigure.pixelFormat = PIXEL_FORMAT_ARGB32_PACKED;
	/*surfaceConfigure.clutFormat = 0;*/
	surfaceConfigure.clutFormat = 0xFF;

    switch (VideoCoding)
	{
		case XL_VIDEO_ENCODING_SD:
			surfaceConfigure.dimension.width = 720;
			surfaceConfigure.dimension.height = 480;
			CDL_TRACE(CDL_NORM, "configure SD video 720x480");
			break;

		case XL_VIDEO_ENCODING_SD_720x576:
			surfaceConfigure.dimension.width = 720;
			surfaceConfigure.dimension.height = 576;
			CDL_TRACE(CDL_NORM, "configure SD video 720x576");
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			surfaceConfigure.dimension.width = 1280;
			surfaceConfigure.dimension.height = 720;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_5994");
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			surfaceConfigure.dimension.width = 720;
			surfaceConfigure.dimension.height = 480;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_60");
			break;

        case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			surfaceConfigure.dimension.width = 1280;
			surfaceConfigure.dimension.height = 720;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_50");
			break;		
					
		default :
			CDL_TRACE(CDL_ERR, "%d unknown video encoded format !!!", VideoCoding);
			return 1;
			break;
	} /* switch */


	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SURFACE_CONFIGURE, surfaceConfigure)", cdiDeviceHandle);
	if ((ioctl (cdiDeviceHandle, SURFACE_CONFIGURE, &surfaceConfigure)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SURFACE_CONFIGURE, surfaceConfigure) failed!!!", cdiDeviceHandle);
		return 1;
	}	
	return 0;

}

/* Attach viewport */
int CDL_Attach_Viewport_Surface(int mediaConnection)
{
	int  cdiDeviceHandle;
    int  cdiDeviceID;

    ViewportAttach viewportAttach;
	
    /* get Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,&cdiDeviceHandle);

    /* get Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_SURFACE,&cdiDeviceID);

    viewportAttach.surfaceId = cdiDeviceID;
	viewportAttach.flipFlag = VIEWPORT_FLIP_NONE;

	if ((ioctl (cdiDeviceHandle, VIEWPORT_ATTACH_SURFACE, &viewportAttach)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIEWPORT_ATTACH_SURFACE, surface %d) failed!!!", cdiDeviceHandle, viewportAttach.surfaceId);
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIEWPORT_ATTACH_SURFACE, surface %d)", cdiDeviceHandle, viewportAttach.surfaceId);

	return 0;

}

/* configure viewport */
int CDL_Set_Viewport_Coding(int mediaConnection)
{
	int  cdiDeviceHandle;
	ViewportWindows viewportWindows;
    int VideoCoding = 0;

    /* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,&cdiDeviceHandle);

    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);

    switch (VideoCoding)
	{
		case XL_VIDEO_ENCODING_SD:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.output.dimension.width = 720;
            viewportWindows.output.dimension.height = 480;
			CDL_TRACE(CDL_NORM, "Viewport configure SD video 720x480");
		case XL_VIDEO_ENCODING_SD_720x576:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = VIEWPORT_WINDOW_COORDINATE_TYPE_PIXEL;
			viewportWindows.output.dimension.width = 720;
            viewportWindows.output.dimension.height = 576;
			CDL_TRACE(CDL_NORM, "Viewport configure SD video 720x576");
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_5994");
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_60");
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_50");
			break;		
					
		default :
			CDL_TRACE(CDL_ERR, "%d unknown video encoded format !!!", VideoCoding);
			return 1;
			break;
	} /* switch */


    /* set windows */
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIEWPORT_SET_WINDOWS, viewportWindows)", cdiDeviceHandle);
	if (ioctl (cdiDeviceHandle, VIEWPORT_SET_WINDOWS, &viewportWindows))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIEWPORT_SET_WINDOWS, viewportWindows) failed!!!", cdiDeviceHandle);
		return 1;
	}

	return 0;

}



/* Attach viewport - Set Alpha */
int CDL_Set_Viewport_Alpha(int mediaConnection)
{
	int  cdiDeviceHandle;
	uint8_t globalAlpha;
    
    /* get ViewPort Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,&cdiDeviceHandle);

    /* set alpha (not sure why but saw in CDI) */
	globalAlpha = 255;
	if (ioctl (cdiDeviceHandle, VIEWPORT_SET_GLOBAL_ALPHA, &globalAlpha))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIEWPORT_SET_GLOBAL_ALPHA, %d) failed!!!", cdiDeviceHandle, globalAlpha);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIEWPORT_SET_GLOBAL_ALPHA, %d) ", cdiDeviceHandle, globalAlpha);

	return 0;

}



/* configure blender */
int CDL_Set_Blender(int mediaConnection)
{
    int     cdiDeviceHandle;
    Dimension displayDimension;
	
    /* get ViewPort Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_BLENDER,&cdiDeviceHandle);
    
    displayDimension.width = 720;
    displayDimension.height = 480;
	
    if (ioctl (cdiDeviceHandle, BLENDER_SET_CANVAS_DIMENSIONS, &displayDimension))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, BLENDER_SET_CANVAS_DIMENSIONS, displayDimension) failed!!!", cdiDeviceHandle);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, BLENDER_SET_CANVAS_DIMENSIONS, displayDimension {720x480}) ", cdiDeviceHandle);
	return 0;
}


/* set Blender Z-List */
int CDL_Set_Blender_Zlist(int mediaConnection)
{
    int    cdiDeviceHandle;
    int    cdiDeviceID;
    uint8_t zlist[100];
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_BLENDER,&cdiDeviceHandle);
															
     /* get Surface Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_SURFACE,&cdiDeviceID);
    
    /* set zlist of blender to surface */
	memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
	zlist[0] = (uint8_t)cdiDeviceID;

	if (ioctl (cdiDeviceHandle, BLENDER_SET_ZLIST, zlist))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) failed!!!", cdiDeviceHandle, zlist[0]);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) ", cdiDeviceHandle, zlist[0]);
	return 0;
}


/* set Blender Z-List */
int CDL_Set_Blender_Zlist_EX(int mediaConnection)
{
    int    cdiDeviceHandle;
    int    cdiDeviceID;
    uint8_t zlist[100];
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_BLENDER,&cdiDeviceHandle);

     /* get Viewport Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,&cdiDeviceID);
    
    /* set zlist of blender to surface */
	memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
	/*zlist[0] = (uint8_t)cdiDeviceID;*/
	zlist[1] = (uint8_t)cdiDeviceID;

	if (ioctl (cdiDeviceHandle, BLENDER_SET_ZLIST_EX, zlist))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) failed!!!", cdiDeviceHandle, zlist[0]);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) ", cdiDeviceHandle, zlist[0]);
	return 0;
}


/* Set_Audio Mixer (for spinto) */
int CDL_Set_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
    int  cdiDeviceID;
    AudioMixerAttachment audioMixerAttach;
	
    /* get Audio mixer Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,&cdiDeviceHandle);

     /* get Audio Decoder Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);
    
	audioMixerAttach.audioDecoderId = cdiDeviceID;
    audioMixerAttach.portIndex = 0; /* for now we only attach one output to a mixer so we always use 0 */

	if (ioctl (cdiDeviceHandle, AUDIO_MIXER_ATTACH_AUDIO_DECODER, &audioMixerAttach))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_MIXER_ATTACH_AUDIO_DECODER, %d) failed!!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_MIXER_ATTACH_AUDIO_DECODER, %d) ", cdiDeviceHandle, cdiDeviceID);
	return 0;
}

/* configure CDL_DEVICE_TYPE_DENC */
int CDL_Set_DencArgs(int mediaConnection)
{
    int  cdiDeviceHandle;
	DencStandardParams dencArg;

	/* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DENC,&cdiDeviceHandle);
        
	/* dencArg.standard      = DENC_STANDARD_PAL_N; */
	dencArg.standard = DENC_STANDARD_NTSC_M;
	/* dencArg.interlaced    = 1;*/ 
	dencArg.squarePixel   = 0;
	dencArg.interlaced    = 0;
	dencArg.fieldRate60Hz = 0;

	if (ioctl (cdiDeviceHandle, DENC_SET_STANDARD, &dencArg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DENC_SET_STANDARD, dencArg) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DENC_SET_STANDARD, dencArg) ", cdiDeviceHandle);
	return 0;
}


/* Attach Denc to */
int CDL_Attach_Denc_blender(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;
    
	DencAttachment dencAttach;   
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DENC,&cdiDeviceHandle);

	 /* get Blender Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_BLENDER,&cdiDeviceID);

    dencAttach.inputIndex = 0; /* always only using one channel */
	dencAttach.blenderId = cdiDeviceID;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DENC_ATTACH_BLENDER, dencAttach) ", cdiDeviceHandle);
	if (ioctl (cdiDeviceHandle, DENC_ATTACH_BLENDER, &dencAttach))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DENC_ATTACH_BLENDER, dencAttach) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	return 0;
}


/* Attach Denc to */
int CDL_Set_Denc_index(int mediaConnection)
{
    int  cdiDeviceHandle;
    
	uint8_t dencConfigIdx;
   
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DENC,&cdiDeviceHandle);

	
    dencConfigIdx = 0;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DENC_SET_DACS_CONFIGURATION, dencConfigIdx) ", cdiDeviceHandle);
	if (ioctl (cdiDeviceHandle, DENC_SET_DACS_CONFIGURATION, &dencConfigIdx))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DENC_SET_DACS_CONFIGURATION, dencConfigIdx) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	return 0;
}

/* onfigure CDL_DEVICE_TYPE_HDDAC */

int CDL_Set_HDDAC(int mediaConnection)
{
    int cdiDeviceHandle;
	int VideoCoding = 0;
	HDDACConfigurationEx hddacCfg;
    
	/* get HDDAC Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDDAC,&cdiDeviceHandle);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);


	switch (VideoCoding)
	{
		case XL_VIDEO_ENCODING_SD:
			hddacCfg.standard = HD_STANDARD_NONE;
			return 0; /* do not config HDDAC for SD connections */
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			hddacCfg.standard        = HD_STANDARD_1280x720_P_5994;
			hddacCfg.outputFormat    = HDDAC_OUTPUT_FORMAT_YCbCr;
		    hddacCfg.colourSpace     = HDDAC_COLOUR_SPACE_ITU_709;
		    hddacCfg.embeddedSynchro = 0;
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			hddacCfg.standard        = HD_STANDARD_1280x720_P_60;
			hddacCfg.outputFormat    = HDDAC_OUTPUT_FORMAT_YCbCr;
		    hddacCfg.colourSpace     = HDDAC_COLOUR_SPACE_ITU_709;
		    hddacCfg.embeddedSynchro = 0;
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			hddacCfg.standard        = HD_STANDARD_1280x720_P_50;
			hddacCfg.outputFormat    = HDDAC_OUTPUT_FORMAT_YCbCr;
		    hddacCfg.colourSpace     = HDDAC_COLOUR_SPACE_ITU_709;
		    hddacCfg.embeddedSynchro = 0;
			break;		
					
		default :
			return 1;
			break;
	}

	if (ioctl (cdiDeviceHandle, HDDAC_CONFIGURE_EX, &hddacCfg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, HDDAC_CONFIGURE_EX, hddacCfg) failed!!!", cdiDeviceHandle);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, HDDAC_CONFIGURE_EX, hddacCfg) ", cdiDeviceHandle);	    
	return 0;
}

/* configure AUDIO OUTPUT Speakers - only on SpinTo*/
int CDL_Set_AudioOutput_Speakers(int mediaConnection)
{
    int  cdiDeviceHandle;
	AudioSpeakerConfiguration spkr;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_OUTPUT,&cdiDeviceHandle);
	
	memset(&spkr, 0x00, sizeof(AudioSpeakerConfiguration));
    spkr.frontLeft  = AUDIO_OUTPUT_SPEAKER_TYPE_LARGE;
    spkr.frontRight = AUDIO_OUTPUT_SPEAKER_TYPE_LARGE;
    
	if( ioctl(cdiDeviceHandle, AUDIO_OUTPUT_SPEAKERS_CONFIGURE, &spkr ) < 0 ) 
	{
       	CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_OUTPUT_SPEAKERS_CONFIGURE,) ", cdiDeviceHandle);
		return 1;
   	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_OUTPUT_SPEAKERS_CONFIGURE,) ", cdiDeviceHandle);	    
	return 0;
}

/* Attach AUDIO OUTPUT to decoder*/
int CDL_Attach_AudioOutput_AudioDecoder(int mediaConnection)
{
    int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];	
	
	DeviceName sourceDeviceName;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_OUTPUT,&cdiDeviceHandle);

    /* get Video Decoder Device Handle */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,cdiDeviceEntry);
	 
	sourceDeviceName.name   = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) ", cdiDeviceHandle, sourceDeviceName.name);
	if (ioctl (cdiDeviceHandle, AUDIO_OUTPUT_ATTACH_SOURCE, &sourceDeviceName))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) failed!!!", cdiDeviceHandle, sourceDeviceName.name);
		return 1;
	}
	    
	return 0;
}

/* Attach AUDIO OUTPUT to audio mixer*/
int CDL_Attach_AudioOutput_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];	
	
	DeviceName sourceDeviceName;
	
    /* get Audio output Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_OUTPUT,&cdiDeviceHandle);

    /* get Audio Mixer entry */
	CDL_GetDeviceEntry(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,cdiDeviceEntry);
	 
	sourceDeviceName.name   = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) ", cdiDeviceHandle, sourceDeviceName.name);
	if (ioctl (cdiDeviceHandle, AUDIO_OUTPUT_ATTACH_SOURCE, &sourceDeviceName))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) failed!!!", cdiDeviceHandle, sourceDeviceName.name);
		return 1;
	}
	return 0;
}

	
/* configure SPDIF (dont know why this is always configured) */
int CDL_Attach_SPDIF_AudioDecoder(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;	
	
	SPDIFAttachments spdifAttachments;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SPDIF,&cdiDeviceHandle);

    /* get Audio Decoder Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);

	spdifAttachments.audioDecoderId = cdiDeviceID;
	spdifAttachments.audioMixerId = 0;

	/*configure SPDIF */
	if (ioctl(cdiDeviceHandle, SPDIF_FORMATTER_ATTACH, &spdifAttachments))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	} 

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) ", cdiDeviceHandle);	    
	return 0;
}


/* configure SPDIF (dont know why this is always configured) */
int CDL_Attach_SPDIF_AudioDecoder_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;	
	
	SPDIFAttachments spdifAttachments;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SPDIF,&cdiDeviceHandle);

    /* get Audio Decoder Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);
	spdifAttachments.audioDecoderId = cdiDeviceID;

	 /* get Audio Mixer Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,&cdiDeviceID);
	spdifAttachments.audioMixerId   = cdiDeviceID;

	/*configure SPDIF */
	if (ioctl(cdiDeviceHandle, SPDIF_FORMATTER_ATTACH, &spdifAttachments))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	} 
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) ", cdiDeviceHandle);
	return 0;
}

/* configure SPDIF (dont know why this is always configured) */
int CDL_Set_SPDIF(int mediaConnection)
{
    int  cdiDeviceHandle;
	
	SPDIFAudioConfiguration spidfAudioCfg;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SPDIF,&cdiDeviceHandle);

   	spidfAudioCfg.audioMode = DIGITAL_AUDIO_MODE_IEC60958;
	spidfAudioCfg.sourceDevice = 0; /*decoder */

	/*configure SPDIF */
	if (ioctl (cdiDeviceHandle, SPDIF_FORMATTER_SET_AUDIO_MODE, &spidfAudioCfg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SPDIF_FORMATTER_SET_AUDIO_MODE, spidfAudioCfg) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SPDIF_FORMATTER_SET_AUDIO_MODE, spidfAudioCfg) ", cdiDeviceHandle);
	return 0;
}



/* Attach HDMI AudioMixer */
int CDL_Attach_HDMI_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;	
	DVIHDMIAttachments hdmiAttachments;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,&cdiDeviceHandle);

	/* get Audio Decoder Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,&cdiDeviceID);

	hdmiAttachments.audioMixerId   = cdiDeviceID;
	
	
   	if (ioctl (cdiDeviceHandle, DVIHDMI_ATTACH_SOURCE, &hdmiAttachments))
	{
		CDL_TRACE(CDL_ERR, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	}
	  
	CDL_TRACE(CDL_NORM, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) ", cdiDeviceHandle);
	return 0;
}

/* Attach HDMI  */
int CDL_Attach_HDMI_none(int mediaConnection)
{
    int  cdiDeviceHandle;
	DVIHDMIAttachments hdmiAttachments;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,&cdiDeviceHandle);

	hdmiAttachments.audioMixerId   = DVIHDMI_CONNECTION_NONE;

   	if (ioctl (cdiDeviceHandle, DVIHDMI_ATTACH_SOURCE, &hdmiAttachments))
	{
		CDL_TRACE(CDL_ERR, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	}
	 
	CDL_TRACE(CDL_NORM, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) ", cdiDeviceHandle);
	return 0;
}


/* Config HDMI  */
int CDL_Set_HDMI_Resolution(int mediaConnection)
{
    int cdiDeviceHandle;
	int VideoCoding = 0;
	uint32_t dviHdmiResolution;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,&cdiDeviceHandle);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);


	switch (VideoCoding)
	{	case XL_VIDEO_ENCODING_SD:
			dviHdmiResolution = HD_STANDARD_NONE;
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			dviHdmiResolution = HD_STANDARD_1280x720_P_5994;
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			dviHdmiResolution = HD_STANDARD_1280x720_P_60;
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			dviHdmiResolution = HD_STANDARD_1280x720_P_50;
			break;		
					
		default :
			CDL_TRACE(CDL_ERR, "%d unknown video encoded format !!!", VideoCoding);
			return 1;
			break;
	} /* switch */

    if (ioctl (cdiDeviceHandle, DVIHDMI_CONFIGURE, &dviHdmiResolution))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DVIHDMI_CONFIGURE, HD_STANDARD_NONE) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DVIHDMI_CONFIGURE, HD_STANDARD_NONE) ", cdiDeviceHandle);
	return 0;
}


/* Config HDMI  */
int CDL_Set_HDMI_AudioMode(int mediaConnection)
{
    int  cdiDeviceHandle;
	DVIHDMIAudioConfiguration dviHdmiAudioCfg;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,&cdiDeviceHandle);

	dviHdmiAudioCfg.audioMode = DIGITAL_AUDIO_MODE_IEC60958;
	dviHdmiAudioCfg.sourceDevice = 0; /*decoder */

    if (ioctl (cdiDeviceHandle, DVIHDMI_SET_AUDIO_MODE, &dviHdmiAudioCfg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DVIHDMI_SET_AUDIO_MODE, dviHdmiAudioCfg) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DVIHDMI_SET_AUDIO_MODE, dviHdmiAudioCfg) ", cdiDeviceHandle);
	return 0;
}


/* Config HDMI  */
int CDL_Set_HDMI_StartAV(int mediaConnection)
{
    int  cdiDeviceHandle;
//	int  VideoCoding = 0;
		
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,&cdiDeviceHandle);


    if (ioctl (cdiDeviceHandle, DVIHDMI_START_AV))
	{
		CDL_TRACE(CDL_ERR, " ioctl(0x%x, DVIHDMI_START_AV) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, " ioctl(0x%x, DVIHDMI_START_AV) ", cdiDeviceHandle);
	return 0;
}


/*===========================================================================*/

int CDL_Set_AudioDecoder(int mediaConnection)
{
	int cdiDeviceHandle;
	int Transport = 0;
	int StreamFormat = 0;
	int AudioCoding = 0;
	AudioDecoderConfigurationEx audioConfigure;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceHandle);
	
	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_STREAM_FORMAT,(void*)&StreamFormat);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_AUDIO_CODING,(void*)&AudioCoding);

	
	audioConfigure.source		 = AUDIO_DECODER_INPUT_DEMUX;
	audioConfigure.streamId		 = AUDIO_DECODER_IGNORE_ID;
	audioConfigure.pcmFlags		 = 0;
	audioConfigure.pcmSampleRate = 0;
	audioConfigure.pcmSampleSize = 0;

    /*switch (Transport)
	{
        case XL_TRANSPORT_SAT_DVB_S:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, "stream format STREAM_FORMAT_MPEG1_PACKET");
            break;

        case XL_TRANSPORT_SAT_DVB_S2:
			* need to set proper settings *
            CDL_TRACE(CDL_NORM, "stream type (XL_TRANSPORT_SAT_DVB_S2) = dont know what to set");
	        return 1;
            break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
        case XL_TRANSPORT_TER_ATSC:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;

        case XL_TRANSPORT_SAT_DSS:
			audioConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_PES");
            break;
#endif
		default :
			CDL_TRACE(CDL_ERR, "transport stream type %d not suported !!!", Transport);
			return 1;
            break;
	}*/ /* switch */


	switch (StreamFormat)
	{
        case CDL_STREAM_FORMAT_MPEG1_PACKET:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, "stream format STREAM_FORMAT_MPEG1_PACKET");
            break;

        case CDL_STREAM_FORMAT_MPEG_PES:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case CDL_STREAM_FORMAT_DSS_MPEG_ES:
			audioConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_PES");
            break;
#endif
		default :
			CDL_TRACE(CDL_ERR, "transport stream type %d not suported !!!", Transport);
			return 1;
            break;
	} /* switch */
	
	switch (AudioCoding)
	{
		case XL_AUDIO_ENCODING_MPEG:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
			CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_MPEG");
			break;

		case XL_AUDIO_ENCODING_MPEG_LAYER3:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_LAYER3;
            CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_MPEG_LAYER3");
			break;

		case XL_AUDIO_ENCODING_PCM:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_PCM;
            CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_PCM");
			break;

		case XL_AUDIO_ENCODING_AC3:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_AC3;
            CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_AC3");
			break;
		case XL_AUDIO_ENCODING_DTS:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_DTS;
            CDL_TRACE(CDL_NORM, " audio format AUDIO_DECODER_ENCODED_DTS");
			break;

		case XL_AUDIO_ENCODING_MPEG2_AAC:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG2_AAC;
            CDL_TRACE(CDL_NORM, " audio format AUDIO_DECODER_ENCODED_MPEG2_AAC");
			break;

		case XL_AUDIO_ENCODING_MPEG4_AAC:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG4_AAC;
            CDL_TRACE(CDL_NORM, " audio format AUDIO_DECODER_ENCODED_MPEG4_AAC");
			break;

		default :
			CDL_TRACE(CDL_ERR, " %d unknown audio encoded format !!!", AudioCoding);
			return 1;
			break;
	} /* switch */

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_DECODER_CONFIGURE_EX) ", cdiDeviceHandle);
	if (ioctl(cdiDeviceHandle, AUDIO_DECODER_CONFIGURE_EX, &audioConfigure))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_DECODER_CONFIGURE_EX) failed!!!", cdiDeviceHandle);
		return 1;
	}

	
	return 0;
}




int CDL_Set_VideoDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	int    StreamFormat = 0;
	int    ElementryCoding = 0;
	uint32_t                    decoderCapsExVersion;
	VideoDecoderCapsEx          videoCapsEx;
	VideoDecoderCaps            videoCaps;
	VideoDecoderCapsV1          videoCapsV1;
	VideoDecoderConfigurationEx videoConfigure;


	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,&cdiDeviceHandle);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_STREAM_FORMAT,(void*)&StreamFormat);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_ELEMENTRY_CODING,(void*)&ElementryCoding);

    /* setup proper elementry stream configurations */
    switch (ElementryCoding)
	{
        case XL_ELEMENTRY_MPEG1:
            videoConfigure.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
            CDL_TRACE(CDL_NORM, "elemntry stream type = XL_ELEMENTRY_MPEG1");
            break;

        case XL_ELEMENTRY_MPEG2:
            videoConfigure.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
            CDL_TRACE(CDL_NORM, "elemntry stream type = XL_ELEMENTRY_MPEG2");
            break;

        case XL_ELEMENTRY_MPEG4_AVC:
            videoConfigure.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
            CDL_TRACE(CDL_NORM, "elemntry stream type = XL_ELEMENTRY_MPEG4_AVC");

			break;
		default :
            CDL_TRACE(CDL_ERR, "elemntry stream type %d not suported !!!", ElementryCoding);
			return 1;
            break;
	} /* switch */


	/* get cap version */
	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_GET_CAPS_EX_VERSIONS, &decoderCapsExVersion))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_GET_CAPS_EX_VERSIONS) failed!!!", cdiDeviceHandle);
		return 1;
	}
	/* Print Video Decoder Caps */
	CDL_TRACE(CDL_NORM,"---------      Video Decoder caps    ---------");
	switch (decoderCapsExVersion)
	{
        case VIDEO_DECODER_CAP_V0:
            CDL_TRACE(CDL_NORM, "VIDEO_DECODER_CAP_V0");
			/* get capabilities so we know what type of stream to send from the demux */
			videoCapsEx.version = VIDEO_DECODER_CAP_V0;
			videoCapsEx.capability = &videoCaps;
			videoCapsEx.capabilitySize = sizeof(videoCaps);
			if (ioctl (cdiDeviceHandle, VIDEO_DECODER_GET_CAPS_EX, &videoCapsEx))
			{
				CDL_TRACE(CDL_ERR, " ioctl(0x%x, VIDEO_DECODER_GET_CAPS_EX) failed!!!", cdiDeviceHandle);
				return 1;
			}
			
			CDL_TRACE(CDL_NORM,"stream PES.....[%d]",videoCaps.streamFormats & STREAM_FORMAT_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_ES.[%d]",videoCaps.streamFormats & STREAM_FORMAT_MPEG_ES);
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_PES.[%d]",videoCaps.streamFormats & STREAM_FORMAT_DSS_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_ES.[%d]",videoCaps.streamFormats & STREAM_FORMAT_DSS_MPEG_ES);
#endif
			CDL_TRACE(CDL_NORM,"stream MPEG1...[%d]",videoCaps.streamFormats & STREAM_FORMAT_MPEG1_PACKET);
			CDL_TRACE(CDL_NORM,"encoding MPEG1.[%d]",videoCaps.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1);
			CDL_TRACE(CDL_NORM,"encoding MPEG2.[%d]",videoCaps.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2);
			CDL_TRACE(CDL_NORM,"encoding MPEG4.[%d]",videoCaps.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC);
            break;

		case VIDEO_DECODER_CAP_V1:
            CDL_TRACE(CDL_NORM, "configureVideoDecoder: VIDEO_DECODER_CAP_V1");
            videoCapsEx.version = VIDEO_DECODER_CAP_V1;
			videoCapsEx.capability = &videoCapsV1;
			videoCapsEx.capabilitySize = sizeof(videoCapsV1);
			if (ioctl (cdiDeviceHandle, VIDEO_DECODER_GET_CAPS_EX, &videoCapsEx))
			{
				CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_GET_CAPS_EX) failed!!!", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"stream PES.....[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_ES.[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_MPEG_ES);
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_PES.[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_DSS_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_ES.[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_DSS_MPEG_ES);
#endif
			CDL_TRACE(CDL_NORM,"stream MPEG1...[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_MPEG1_PACKET);
			CDL_TRACE(CDL_NORM,"encoding MPEG1.[%d]",videoCapsV1.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1);
			CDL_TRACE(CDL_NORM,"encoding MPEG2.[%d]",videoCapsV1.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2);
			CDL_TRACE(CDL_NORM,"encoding MPEG4.[%d]",videoCapsV1.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC);
            break;
		default:
			CDL_TRACE(CDL_ERR, "configureVideoDecoder: unknown CAPS_EX_VERSIONS %d!!!", decoderCapsExVersion);
			break;
	}
	CDL_TRACE(CDL_NORM,"----------------------------------------------");

	/* setup proper transport stream configurations */
	/*switch (Transport)
	{
        case XL_TRANSPORT_SAT_DVB_S:
			videoConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, " stream format = STREAM_FORMAT_MPEG1_PACKET");
            break;

        case XL_TRANSPORT_SAT_DVB_S2:
			videoConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG1_PACKET");
            break;

		case XL_TRANSPORT_SAT_AMC:
        case XL_TRANSPORT_TER_ATSC:
            videoConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case XL_TRANSPORT_SAT_DSS:
            videoConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_ES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_ES");
            break;
#endif

		default :
			CDL_TRACE(CDL_ERR, "transport stream type %d not suported !!!", Transport);
			return 1;
            break;
	} *//* switch */

		/* setup proper transport stream configurations */
	switch (StreamFormat)
	{
        case CDL_STREAM_FORMAT_MPEG1_PACKET:
			videoConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, " stream format = STREAM_FORMAT_MPEG1_PACKET");
            break;

		case CDL_STREAM_FORMAT_MPEG_PES:
            videoConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case CDL_STREAM_FORMAT_DSS_MPEG_ES:
            videoConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_ES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_ES");
            break;
#endif

		default :
			CDL_TRACE(CDL_ERR, "Stream Format type %d not suported !!!", StreamFormat);
			return 1;
            break;
	} /* switch */
	
	/* configure DEVICE_VIDEO_DECODER */
	videoConfigure.source = VIDEO_DECODER_INPUT_DEMUX;
	videoConfigure.streamId = VIDEO_DECODER_IGNORE_ID;
	
	/* configure DEVICE_VIDEO_DECODER proper format*/
	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_CONFIGURE_EX, &videoConfigure))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_CONFIGURE_EX) failed!!!", cdiDeviceHandle);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIDEO_DECODER_CONFIGURE_EX) ", cdiDeviceHandle);	
	return 0;
}


/* OMER Additions */
/* Get LNB Caps */
int CDL_GetCaps_LNB(int mediaConnection)
{
	int  cdiDeviceHandle;
	LNBCaps caps;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,&cdiDeviceHandle);

	/* Get Caps from LNB */
	if (ioctl (cdiDeviceHandle, LNB_GET_CAPS, &caps))
	{
		printf("ERROR: ioctl(LNB_GET_CAPS) - failed ,errno=%d\n", errno);
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(LNB_GET_CAPS) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(LNB_GET_CAPS)");

	CDL_TRACE(CDL_NORM,"lnb caps = {diSEqC=0x%x, polarisations=0x%x, bands=0x%x}",
                caps.diSEqC,
                caps.polarisations,
                caps.bands);
	printf("lnb caps = {diSEqC=0x%x, polarisations=0x%x, bands=0x%x}\n",
                caps.diSEqC,
                caps.polarisations,
                caps.bands);
	return 0;
}


int CDL_GetCaps_TunerMode(int mediaConnection)
{
	int  cdiDeviceHandle;
	uint32_t tunermodes;
	cdlTunerCaps tunerCaps;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,&cdiDeviceHandle);

	/* Get Caps from LNB */
	if (ioctl (cdiDeviceHandle, TUNER_GET_MODES, &tunermodes))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_GET_MODES) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(TUNER_GET_MODES)");

	

	if (tunermodes & TUNER_MODE_SAT_DVB_S)
    {
        tunerCaps.mode = TUNER_MODE_SAT_DVB_S;
        CDL_TRACE(CDL_NORM, "tuner is used in TUNER_MODE_SAT_DVB_S mode");
    }
    else
    if (tunermodes & TUNER_MODE_TER_DVB_T)
    {
        tunerCaps.mode = TUNER_MODE_TER_DVB_T;
        CDL_TRACE(CDL_NORM, "tuner is used in TUNER_MODE_TER_DVB_T mode");
    }
    else
    if ((tunermodes & TUNER_MODE_CAB_ANNEX_A)
    ||  (tunermodes & TUNER_MODE_CAB_ANNEX_B)
    ||  (tunermodes & TUNER_MODE_CAB_ANNEX_C)
    ||  (tunermodes & TUNER_MODE_CAB_ANNEX_D))
    {
        tunerCaps.mode = TUNER_MODE_CAB_ANNEX_A;
        CDL_TRACE(CDL_NORM, "tuner is used in TUNER_MODE_CAB_ANNEX_* mode");
    }
    else
    {
        tunerCaps.mode = 0;
        CDL_TRACE(CDL_ERR, "tuner is used in an unknown mode");
    }

	// Save Tuner mode in global bag
	CDL_SetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void*)&tunerCaps);

	return 0;
}




int CDL_GetCaps_TunerCaps(int mediaConnection)
{
	int  cdiDeviceHandle;
	TunerCaps caps;           // CDI
	cdlTunerCaps tunerCaps;   // CDL

	
	

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,&cdiDeviceHandle);

	// Get Tuner mode from global bag
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	caps.mode = tunerCaps.mode;

	/* Get Caps from LNB */
	if (ioctl (cdiDeviceHandle, TUNER_GET_CAPS, &caps))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_GET_MODES) - failed ,errno=%d\n", errno);
		return 1;
	}

	 switch (caps.mode)
        {
        case TUNER_MODE_SAT_DVB_S:
			tunerCaps.frequencyMin       = caps.u.DVBS.frequencyMin;
			tunerCaps.frequencyMax	      = caps.u.DVBS.frequencyMax;
			tunerCaps.symbolRateMin      = caps.u.DVBS.symbolRateMin; 
			tunerCaps.symbolRateMax      = caps.u.DVBS.symbolRateMax;
			tunerCaps.fecs               = caps.u.DVBS.fecs;
			tunerCaps.carrierLockTimeMax = caps.u.DVBS.carrierLockTimeMax;
			tunerCaps.signalStrengthMin  = caps.u.DVBS.signalStrengthMin; 
			tunerCaps.signalStrengthMax  = caps.u.DVBS.signalStrengthMax;
			tunerCaps.numLNBConnections  = caps.u.DVBS.numLNBConnections;	
			CDL_TRACE(CDL_NORM, "tuner caps = {%d-%d, %d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBS.frequencyMin, caps.u.DVBS.frequencyMax,
                    caps.u.DVBS.symbolRateMin, caps.u.DVBS.symbolRateMax,
                    caps.u.DVBS.fecs,
                    caps.u.DVBS.carrierLockTimeMax,
                    caps.u.DVBS.signalStrengthMin, caps.u.DVBS.signalStrengthMax,
                    caps.u.DVBS.numLNBConnections);
            break;

        case TUNER_MODE_TER_DVB_T:
			tunerCaps.frequencyMin       = caps.u.DVBT.frequencyMin;
			tunerCaps.frequencyMax       = caps.u.DVBT.frequencyMax;
            tunerCaps.codeRates          = caps.u.DVBT.codeRates;
            tunerCaps.carrierLockTimeMax = caps.u.DVBT.carrierLockTimeMax;
            tunerCaps.signalStrengthMin  = caps.u.DVBT.signalStrengthMin;
			tunerCaps.signalStrengthMax  = caps.u.DVBT.signalStrengthMax;

			CDL_TRACE(CDL_NORM, "tuner caps = {%d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBT.frequencyMin, caps.u.DVBT.frequencyMax,
                    caps.u.DVBT.codeRates,
                    caps.u.DVBT.carrierLockTimeMax,
                    caps.u.DVBT.signalStrengthMin, caps.u.DVBT.signalStrengthMax);

        case TUNER_MODE_CAB_ANNEX_A:
			tunerCaps.frequencyMin       = caps.u.cable.frequencyMin;
			tunerCaps.frequencyMax       = caps.u.cable.frequencyMax;
            tunerCaps.symbolRateMin      = caps.u.cable.symbolRateMin;
			tunerCaps.symbolRateMax      = caps.u.cable.symbolRateMax;
            tunerCaps.carrierLockTimeMax = caps.u.cable.carrierLockTimeMax;
            tunerCaps.signalStrengthMin  = caps.u.cable.signalStrengthMin; 
			tunerCaps.signalStrengthMax  = caps.u.cable.signalStrengthMax;
			CDL_TRACE(CDL_NORM, "tuner caps = {%d-%d, %d-%d, %d, %d-%d}\n",
                    caps.u.cable.frequencyMin, caps.u.cable.frequencyMax,
                    caps.u.cable.symbolRateMin, caps.u.cable.symbolRateMax,
                    caps.u.cable.carrierLockTimeMax,
                    caps.u.cable.signalStrengthMin, caps.u.cable.signalStrengthMax);
            break;

        default:
            break;
	 }

	CDL_SetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);


	CDL_TRACE(CDL_NORM, "ioctl(TUNER_GET_MODES) - Return OK");

	return 0;
}


int CDL_Print_TunerCaps(int mediaConnection)
{
	cdlTunerCaps tunerCaps;
	
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	
	CDL_TRACE(CDL_NORM, "Tuner Caps: mode: %d,",tunerCaps.mode);
	CDL_TRACE(CDL_NORM, "Tuner Caps: frequencyMin: %d,",tunerCaps.frequencyMin);
	CDL_TRACE(CDL_NORM, "Tuner Caps: frequencyMax: %d,",tunerCaps.frequencyMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: symbolRateMin: %d,",tunerCaps.symbolRateMin);
	CDL_TRACE(CDL_NORM, "Tuner Caps: symbolRateMax: %d,",tunerCaps.symbolRateMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: fecs: %d,",tunerCaps.fecs);
	CDL_TRACE(CDL_NORM, "Tuner Caps: carrierLockTimeMax: %d,",tunerCaps.carrierLockTimeMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: signalStrengthMin: %d,",tunerCaps.signalStrengthMin);
	CDL_TRACE(CDL_NORM, "Tuner Caps: signalStrengthMax: %d,",tunerCaps.signalStrengthMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: numLNBConnections: %d,",tunerCaps.numLNBConnections);
	CDL_TRACE(CDL_NORM, "Tuner Caps: codeRates: %d,",tunerCaps.codeRates);
	return 0;
}





int CDL_GetCaps_TunerGetScanCaps(int mediaConnection)
{
	int  cdiDeviceHandle;
	TunerScanCaps caps;   // CDI struct
	cdlTunerCaps tunerCaps;   // CDL

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,&cdiDeviceHandle);

	// Get Tuner mode from global bag
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	caps.mode = tunerCaps.mode;

	/* Get Caps Scan caps from Tuner */
	if (ioctl (cdiDeviceHandle, TUNER_GET_SCAN_CAPS, &caps))
	{
		printf(" NATI: ERROR: ioctl(TUNER_GET_SCAN_CAPS) - failed ,errno=%d\n", errno);
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_GET_SCAN_CAPS) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(TUNER_GET_SCAN_CAPS) - OK");

	CDL_TRACE(CDL_NORM,"tuner scan caps = {mode: 0x%x, scanFeatures: 0x%x, carrierOffsetMax: %d}", caps.mode, caps.scanFeatures, caps.carrierOffsetMax);

	if ((caps.scanFeatures & (TUNER_FEATURE_SCAN_AUTOFEC|TUNER_FEATURE_SCAN_AUTOSYMBOLRATE|TUNER_FEATURE_SCAN_AUTOMODULATION))
        != (TUNER_FEATURE_SCAN_AUTOFEC|TUNER_FEATURE_SCAN_AUTOSYMBOLRATE|TUNER_FEATURE_SCAN_AUTOMODULATION))
    {
        CDL_TRACE(CDL_WARN," Tuner does not support full automatic scanning. Using default transponders.");
        return 1;
    }
	return 0;
}


int CDL_Set_TunerScanConfigure(int mediaConnection)
{
	int  cdiDeviceHandle;
	TunerScanConfigure config;  // CDI struct
	cdlTunerCaps tunerCaps;   // CDL

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,&cdiDeviceHandle);

	// Get Tuner mode from global bag
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	config.mode = tunerCaps.mode;
    config.modulations = 0;
    config.fecs = 0;
    config.numSymbolRates = 0;

	/* Get Caps Scan caps from Tuner */
	if (ioctl (cdiDeviceHandle, TUNER_SCAN_CONFIGURE, &config))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_SCAN_CONFIGURE) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(TUNER_SCAN_CONFIGURE) - OK");

	return 0;
}



