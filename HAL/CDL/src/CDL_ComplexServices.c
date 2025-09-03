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

#include <stdio.h>
#include <string.h>

#include "CDL_Debug.h"
#include "CDL_DeviceManager.h"
#include "CDL_BasicServices.h"
#include "CDL_external_api.h"


static int CDL_attachAndConfigurePlaybackDevices(int MediaConnection);
static int CDL_attachAndConfigureRecordDevices(int MediaConnection);
static int CDL_attachAndConfigureLiveDevices(MediaConnection);

/*
int setupLNB(int MediaConnection)
{
	int cdiDeviceHandle;
	
	//CDL_openDevice(MediaConnection,CDL_DEVICE_TYPE_LNB,&cdiDeviceHandle);
	CDL_GetCaps_LNB(MediaConnection);

	CDL_TRACE(CDL_NORM,"Setup LNB finished LNB (FD %d)",cdiDeviceHandle);
	printf("NATI: Setup LNB finished LNB (FD %d)",cdiDeviceHandle);
	return 0;
}
*/


/**************************************************************************************************/
/***				External CDL functions														***/
/**************************************************************************************************/
int CDL_setupTuner(int MediaConnection)
{
	int tuner_handle;
	int lnb_handle;
	int lnb_id;

	printf ("NATI: Start setup tuner\n");
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_TUNER,0,&tuner_handle);
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_LNB,0,&lnb_handle);
	CDL_GetDeviceID(MediaConnection,CDL_DEVICE_TYPE_LNB,&lnb_id);

	CDL_GetCaps_TunerMode(MediaConnection,tuner_handle);
	CDL_Attach_Tuner_LNB(tuner_handle,lnb_id);

	printf ("NATI: Start scan network\n");
	CDL_Set_LNB(MediaConnection,lnb_handle);
	return CDL_Set_Tuner_Tune(MediaConnection,tuner_handle);
}

int CDL_attachAndConfigure(int connection_handle)
{
	int connection_type;
	int status = 0;

	//connection_type = get connection type by handle
	connection_type = CDL_get_connection_type(connection_handle);
	
	switch(connection_type)
	{
	case E_CDL_CON_TYPE_LIVE:
		/*configure live devices*/
		status = CDL_attachAndConfigureLiveDevices(connection_handle);
		break;
	case E_CDL_CON_TYPE_RECORD:
		/*configure record devices*/
		status = CDL_attachAndConfigureRecordDevices(connection_handle);
		break;
	case E_CDL_CON_TYPE_PLAYBACK:
	case E_CDL_CON_TYPE_PLAYIP:
		/*configure playback devices*/
		status = CDL_attachAndConfigurePlaybackDevices(connection_handle);
		break;
	default:
		status = -1;
	}
	return status;
}


/**************************************************************************************************/
/***				Private functions															***/
/**************************************************************************************************/

int CDL_attachAndConfigurePlaybackDevices(int MediaConnection)
{
	//printf("Start CDL_attachAndConfigurePlaybackDevices\n");

	int tschannel_handle;
	int cdiDeviceHandle;
	int cdiDeviceID;
	char device_string[CDL_MAX_DEVICE_ENTRY];

	/* denc */
	CDL_Set_DencArgs(MediaConnection);
	CDL_Attach_Denc_blender(MediaConnection);
	CDL_Set_Denc_index(MediaConnection);


	/* Set Ts mode */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,0,&tschannel_handle);
	CDL_Set_Demux_TSMode(MediaConnection,tschannel_handle);


	/* Attach all Tpid filters to TS Channel*/
	CDL_Attach_All_TPIDFilter_TSChannel(MediaConnection);

	/* Demux Attach Source */
	CDL_Attach_TSChannel_InputBuffer(MediaConnection);
	/*CDL_Attach_TSChanel_Tuner(0);*/

	/* Config Video Decoder EX */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);
	CDL_Set_VideoDecoder(MediaConnection,cdiDeviceHandle);

	/* Config Audio Decoder */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);
	CDL_Set_AudioDecoder(MediaConnection,cdiDeviceHandle);

	/* Attach Video decoder to Clock Sync */
	/* get Video Decider Device Handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);
     /* get Clock Sync Device Handle */
	CDL_GetDeviceID(MediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);
	CDL_Attach_VideoDecoder_ClockSync(MediaConnection,cdiDeviceHandle,cdiDeviceID);

	/* Attach Audio decoder to Clock Sync */
	/* get Video Decider Device Handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);
     /* get Clock Sync Device Handle */
	CDL_GetDeviceID(MediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);
	CDL_Attach_AudioDecoder_ClockSync(MediaConnection,cdiDeviceHandle,cdiDeviceID);

	/* Set Clock Sync Source as Video Decoder */
	/* Get device handle and string*/
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,0,&cdiDeviceHandle);
	CDL_GetDevice_string(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,device_string);
	CDL_Attach_ClockSync_VideoDecoder(MediaConnection,cdiDeviceHandle,device_string);

	/* Set Pids in all All_TPID Filters */
	CDL_Set_All_TPIDFilter_SetPid(MediaConnection,0,0);

	/* Attach All Elementry Filters (Video or Audio Pids only) to TPID Filters  */
    CDL_Attach_All_ElemetnryFilter_TPIDFilter_AV(MediaConnection);

	CDL_Set_All_ElemetryFilters_VideoPids(MediaConnection);

	CDL_Set_All_ElemetryFilters_AudioPids(MediaConnection);  /* audioElementyFilterSettings.streamType = 0x03;, Error should be 0x04*/


	/* surface */
	/* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_SURFACE,0,&cdiDeviceHandle);
	CDL_GetDevice_string(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,device_string);
	CDL_Attach_Surface_VideoDecoder(MediaConnection,cdiDeviceHandle,device_string);

	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_SURFACE,0,&cdiDeviceHandle);
	CDL_Set_Surface(MediaConnection,cdiDeviceHandle);

	/* viewport */
	CDL_Attach_Viewport_Surface(MediaConnection); /*in smp_issue4_4.c - viewport_attach.surfaceId = 1;*/
	CDL_Set_Viewport_Coding(MediaConnection);

	/* blender */
	CDL_Set_Blender(MediaConnection);
	CDL_Set_Blender_Zlist_EX(MediaConnection);

	/* audio output */
	CDL_Attach_AudioOutput_AudioDecoder(MediaConnection);


	CDL_Start_All_Demux_ElementryFilter(MediaConnection);

	printf("End CDL_attachAndConfigurePlaybackDevices\n");


	return 0;
}

int CDL_attachAndConfigureRecordDevices(int MediaConnection)
{
	int tschannel_handle;
	int cdiDeviceHandle;
	int cdiDeviceID;
	char device_string[CDL_MAX_DEVICE_ENTRY];

	/* Set Ts mode */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,0,&tschannel_handle);
	CDL_Set_Demux_TSMode(MediaConnection,tschannel_handle);

	/* Attach Tuner to TSchannel*/
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,0,&cdiDeviceHandle);
	CDL_GetDevice_string(MediaConnection,CDL_DEVICE_TYPE_TUNER,device_string);
	CDL_Attach_TSChanel_Tuner(MediaConnection,cdiDeviceHandle,device_string);

	
	/* Attach all Tpid filters to TS Channel*/
	CDL_Attach_All_TPIDFilter_TSChannel(MediaConnection);

	/* Set Pids in all All_TPID Filters */
	CDL_Set_All_TPIDFilter_SetPid(MediaConnection,0,0);

	printf("CDL_Attach_Demux_Remux_TSChannel(MediaConnection);\n");
	CDL_Attach_Demux_Remux_TSChannel(MediaConnection);

	/* Attach Remux to output buffer */
	CDL_Attach_Remux_OutputBuffer(MediaConnection);

	/* Set Remux */
	CDL_Set_Remux_normal (MediaConnection);

	CDL_Set_Demux_Remux_addAllPids(MediaConnection);
/* Attach Remux to TSchannel*/
	/* Attach all Tpid filters to TS Channel
	CDL_Attach_All_TPIDFilter_TSChannel(MediaConnection);*/


	return 0;
}



int	CDL_attachAndConfigureLiveDevices(MediaConnection)
{
	int tschannel_handle;
	int cdiDeviceHandle;
	int cdiDeviceID;
	char device_string[CDL_MAX_DEVICE_ENTRY];

	/* denc */
	CDL_Set_DencArgs(MediaConnection);
	CDL_Attach_Denc_blender(MediaConnection);
	CDL_Set_Denc_index(MediaConnection);


	/* Set Ts mode */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,0,&tschannel_handle);
	CDL_Set_Demux_TSMode(MediaConnection,tschannel_handle);

	/* Attach Tuner to TSchannel*/
	/* Get device handle and string*/
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,0,&cdiDeviceHandle);
	CDL_GetDevice_string(MediaConnection,CDL_DEVICE_TYPE_TUNER,device_string);
	CDL_Attach_TSChanel_Tuner(MediaConnection,cdiDeviceHandle,device_string);

	
	/* Attach all Tpid filters to TS Channel*/
	CDL_Attach_All_TPIDFilter_TSChannel(MediaConnection);


/*********************************************************************************/
	/* Config Video Decoder EX */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);
	CDL_Set_VideoDecoder(MediaConnection,cdiDeviceHandle);

	/* Config Audio Decoder */
	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);
	CDL_Set_AudioDecoder(MediaConnection,cdiDeviceHandle);

	/* Attach Video decoder to Clock Sync */
	/* get Video Decider Device Handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);
     /* get Clock Sync Device Handle */
	CDL_GetDeviceID(MediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);
	CDL_Attach_VideoDecoder_ClockSync(MediaConnection,cdiDeviceHandle,cdiDeviceID);

	/* Attach Audio decoder to Clock Sync */
	/* get Video Decider Device Handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);
     /* get Clock Sync Device Handle */
	CDL_GetDeviceID(MediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,&cdiDeviceID);
	CDL_Attach_AudioDecoder_ClockSync(MediaConnection,cdiDeviceHandle,cdiDeviceID);

	/* Set Clock Sync Source as Video Decoder */
	/* Get device handle and string*/
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_CLOCK_SYNC,0,&cdiDeviceHandle);
	CDL_GetDevice_string(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,device_string);
	CDL_Attach_ClockSync_VideoDecoder(MediaConnection,cdiDeviceHandle,device_string);


/*********************************************************************************/
	/* surface */
	/* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_SURFACE,0,&cdiDeviceHandle);
	CDL_GetDevice_string(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,device_string);
	CDL_Attach_Surface_VideoDecoder(MediaConnection,cdiDeviceHandle,device_string);

	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_SURFACE,0,&cdiDeviceHandle);
	CDL_Set_Surface(MediaConnection,cdiDeviceHandle);

	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);
	CDL_Start_VideoDecoder(MediaConnection,cdiDeviceHandle);

	/* Get device handle */
	CDL_GetDeviceHandle(MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);
	CDL_Start_AudioDecoder(MediaConnection,cdiDeviceHandle);

	/* Set Pids in all All_TPID Filters */
	CDL_Set_All_TPIDFilter_SetPid(MediaConnection,0,0);

	/* Attach All Elementry Filters (Video or Audio Pids only) to TPID Filters  */
    CDL_Attach_All_ElemetnryFilter_TPIDFilter_AV(MediaConnection);

	CDL_Set_All_ElemetryFilters_VideoPids(MediaConnection);

	CDL_Set_All_ElemetryFilters_AudioPids(MediaConnection);  /* audioElementyFilterSettings.streamType = 0x03;, Error should be 0x04*/

	/* viewport */
	CDL_Attach_Viewport_Surface(MediaConnection); /*in smp_issue4_4.c - viewport_attach.surfaceId = 1;*/
	CDL_Set_Viewport_Coding(MediaConnection);

	/* blender */
	CDL_Set_Blender(MediaConnection);
	CDL_Set_Blender_Zlist_EX(MediaConnection);

	/* audio output */
	CDL_Attach_AudioOutput_AudioDecoder(MediaConnection);

	CDL_Start_All_Demux_ElementryFilter(MediaConnection);

	printf("End 2\n");

	return 0;
}

/** ADD 2 AFTER EOF */

